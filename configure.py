#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GHAE08",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
# re2gc patch: in a git worktree build/tools etc. can be junctions to the main
# checkout's, which ninja here has no record of, so it would re-download dtk over the main checkout's copy (in
# use, so the build fails). Use the shared tools directly unless a path was given.
import os as _os
_tools = _os.path.join(str(args.build_dir), "tools")
if _os.path.isdir(_tools) and _os.path.realpath(_tools) != _os.path.abspath(_tools):
    _exe = ".exe" if is_windows() else ""
    _given = lambda p: p is not None
    if not _given(config.dtk_path):
        config.dtk_path = Path(_tools, "dtk" + _exe)
    if not _given(config.objdiff_path):
        config.objdiff_path = Path(_tools, "objdiff-cli" + _exe)
    if not _given(config.sjiswrap_path) and is_windows():
        config.sjiswrap_path = Path(_tools, "sjiswrap.exe")
    if not _given(config.binutils_path):
        config.binutils_path = Path(str(args.build_dir), "binutils")
    if not _given(config.compilers_path):
        config.compilers_path = Path(str(args.build_dir), "compilers")
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.0"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# CodeWarrior runtime and MSL C flags (libs/PowerPC_EABI_Support, from zeldaret/tww)
_msl_inc = "libs/PowerPC_EABI_Support"
cflags_runtime = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION"))],
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-common off",
    "-inline deferred,auto",
    "-char signed",
    f"-i {_msl_inc}/include",
    "-i libs/dolphin/include",
    f"-i {_msl_inc}/MSL/MSL_C/MSL_Common/Include",
    f"-i {_msl_inc}/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    f"-i {_msl_inc}/MSL/MSL_C/PPC_EABI/Include",
    f"-i {_msl_inc}/MSL/MSL_C++/MSL_Common/Include",
    f"-i {_msl_inc}/Runtime/Inc",
    "-DVERSION=0",
]

# MetroTRK flags (libs/TRK_MINNOW_DOLPHIN, from ACreTeam/ac-decomp; built with GC/1.3 like AC)
cflags_trk = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION", "-inline"))],
    "-sdata 0",
    "-sdata2 0",
    "-inline auto,deferred",
    "-rostr",
    "-char signed",
    "-use_lmw_stmw on",
    "-i libs/TRK_MINNOW_DOLPHIN/include",
    "-i libs/dolphin/include",
    "-i libs/dolphin/include/libc",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

# Game code (leon.rel / claire.rel): built without optimization.
# Pinned by matching Sce_aot_init and Event_init: GC/1.3.2 with -O0,p
# (other versions and -O0,s use _savegpr for 3 saved registers).
cflags_game = [
    *[f for f in cflags_rel if f not in ("-O4,p", "-inline auto")],
    "-O0,p",
    "-inline auto",
]

# MusyX library flags
cflags_musyx = [
    *cflags_base,
    "-Cpp_exceptions on",  # main.dol has extab/extabindex for every MusyX file
    "-str reuse,pool,readonly",
    "-fp_contract off",
    "-i libs/musyx/include",
    "-i libs/musyx/include/compat",
    "-i libs/musyx/include/compat/libc",
    "-DMUSY_TARGET=1",
    "-DMUSY_VERSION_MAJOR=1",
    "-DMUSY_VERSION_MINOR=5",
    "-DMUSY_VERSION_PATCH=4",
]

# Most of RE2's MusyX matches 1.5.3 code paths: hw_dspctrl, synthmacros and synthvoice only match
# as 1.5.3, while stream.c only matches as 1.5.4.
cflags_musyx_153 = [
    f if f != "-DMUSY_VERSION_PATCH=4" else "-DMUSY_VERSION_PATCH=3" for f in cflags_musyx
]

config.linker_version = "GC/1.3.2"

# HAL sysdolphin (HSD) flags: libs/sysdolphin, from the Melee decomp's baselib (see libs/sysdolphin/README.md).
# Melee builds it with GC/1.2.5n; RE2's copy is a later revision built with GC/1.3.2.
cflags_hsd = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION"))],
    "-cwd source",
    "-DMUST_MATCH",
    "-i libs/sysdolphin/src",
    "-i libs/sysdolphin/include",
    "-i libs/sysdolphin/include/MSL",
    "-i libs/sysdolphin/src/sysdolphin",
]


# HVQM4 movie decoder (Hudson): GC/1.2.5; the audio half inlines explicitly only and keeps its data out of .sdata.
cflags_hvqm4 = [*[f for f in cflags_hsd if not f.startswith("-inline")], "-inline on"]


# Dolphin SDK flags: the 12/17/2001 SDK's release build (libs/dolphin, from doldecomp/dolsdk2001-dec)
cflags_sdk = [
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-enum int",
    "-O4,p",
    "-inline auto",
    "-char unsigned",
    '-pragma "cats off"',
    "-maxerrors 1",
    "-nosyspath",
    "-I-",
    "-i libs/dolphin/include",
    "-i libs/dolphin/include/libc",
    "-ir libs/dolphin/src",
    "-DRELEASE",
]


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_sdk,
        "src_dir": "libs/dolphin/src",
        "strip_prefix": "dolphin/",
        "progress_category": "sdk",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        # HAL sysdolphin base library (libs/sysdolphin, from doldecomp/melee; see its README).
        "lib": "sysdolphin",
        "src_dir": "libs/sysdolphin/src",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_hsd,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "sysdolphin/baselib/id.c"),
            Object(
                Matching,
                "sysdolphin/baselib/hvqm4adec.c",
                mw_version="GC/1.2.5",
                cflags=[*cflags_hvqm4, "-sdata 0", "-sdata2 0"],
            ),
            Object(
                Matching,
                "sysdolphin/baselib/hvqm4dec.c",
                mw_version="GC/1.2.5",
                cflags=[*cflags_hvqm4, "-inline auto"],
            ),
            Object(Matching, "sysdolphin/baselib/debugperf.c"),
            Object(Matching, "sysdolphin/baselib/debugdisp.c"),
            Object(Matching, "sysdolphin/baselib/debugdraw.c"),
            Object(Matching, "sysdolphin/baselib/bytecode.c"),
            Object(Matching, "sysdolphin/baselib/leak.c"),
            Object(Matching, "sysdolphin/baselib/debug.c"),
            Object(Matching, "sysdolphin/baselib/displayfunc.c"),
            Object(Matching, "sysdolphin/baselib/cobj.c"),
            Object(Matching, "sysdolphin/baselib/jobj.c"),
            Object(Matching, "sysdolphin/baselib/class.c"),
            Object(Matching, "sysdolphin/baselib/lobj.c"),
            Object(Matching, "sysdolphin/baselib/state.c"),
            Object(Matching, "sysdolphin/baselib/tev.c"),
            Object(Matching, "sysdolphin/baselib/aobj.c"),
            Object(Matching, "sysdolphin/baselib/object.c"),
            Object(Matching, "sysdolphin/baselib/perf.c"),
            Object(Matching, "sysdolphin/baselib/wobj.c"),
            Object(Matching, "sysdolphin/baselib/objalloc.c"),
            Object(Matching, "sysdolphin/baselib/util.c"),
            Object(Matching, "sysdolphin/baselib/rumble.c"),
            Object(Matching, "sysdolphin/baselib/spline.c"),
            Object(Matching, "sysdolphin/baselib/mtx.c"),
            Object(Matching, "sysdolphin/baselib/pobj.c"),
            Object(Matching, "sysdolphin/baselib/random.c"),
            Object(Matching, "sysdolphin/baselib/list.c"),
            Object(Matching, "sysdolphin/baselib/memory.c"),
            Object(Matching, "sysdolphin/baselib/shadow.c"),
            Object(Matching, "sysdolphin/baselib/fobj.c"),
            Object(Matching, "sysdolphin/baselib/initialize.c"),
            Object(Matching, "sysdolphin/baselib/video.c"),
            Object(Matching, "sysdolphin/baselib/controller.c"),
            Object(Matching, "sysdolphin/baselib/robj.c"),
        ],
    },
    {
        # MusyX sound library: CC0 source from AxioDL/musyx (libs/musyx/LICENSE).
        # Built like RE2's copy: GC/1.2.5n, MusyX 1.5.4.
        "lib": "musyx",
        "src_dir": "libs/musyx/src",
        "strip_prefix": "musyx/",
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_musyx,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "musyx/runtime/seq.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synth.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/seq_api.c"),
            Object(Matching, "musyx/runtime/snd_synthapi.c"),
            Object(Matching, "musyx/runtime/stream.c"),
            Object(Matching, "musyx/runtime/synthdata.c"),
            Object(Matching, "musyx/runtime/synthmacros.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synthvoice.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synth_ac.c"),
            Object(Matching, "musyx/runtime/synth_dbtab.c"),
            Object(Matching, "musyx/runtime/synth_adsr.c"),
            Object(Matching, "musyx/runtime/synth_vsamples.c"),
            Object(Matching, "musyx/runtime/s_data.c"),
            Object(Matching, "musyx/runtime/hw_dspctrl.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/hw_volconv.c"),
            Object(Matching, "musyx/runtime/snd3d.c"),
            Object(Matching, "musyx/runtime/snd_init.c"),
            Object(Matching, "musyx/runtime/snd_math.c"),
            Object(Matching, "musyx/runtime/snd_midictrl.c"),
            Object(Matching, "musyx/runtime/snd_service.c"),
            Object(Matching, "musyx/runtime/hardware.c"),
            Object(Matching, "musyx/runtime/hw_aramdma.c"),
            Object(Matching, "musyx/runtime/hw_dolphin.c"),
            Object(Matching, "musyx/runtime/hw_memory.c"),
            Object(Matching, "musyx/runtime/dsp_import.c"),
        ],
    },
    # Dolphin SDK 12/17/2001, split from main.dol. Sources: libs/dolphin.
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "OdemuExi2",
        [
            Object(Matching, "dolphin/OdemuExi2/DebuggerDriver.c", extra_cflags=["-inline deferred"]),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            Object(Matching, "dolphin/odenotstub/odenotstub.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/os/OS.c"),
            Object(Matching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSAlloc.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(Matching, "dolphin/os/OSFont.c"),
            Object(Matching, "dolphin/os/OSInterrupt.c"),
            Object(Matching, "dolphin/os/OSLink.c"),
            Object(Matching, "dolphin/os/OSMemory.c"),
            Object(Matching, "dolphin/os/OSMutex.c"),
            Object(Matching, "dolphin/os/OSReset.c"),
            Object(Matching, "dolphin/os/OSResetSW.c"),
            Object(Matching, "dolphin/os/OSThread.c"),
            Object(Matching, "dolphin/os/OSTime.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSReboot.c"),
            Object(Matching, "dolphin/os/OSRtc.c"),
            Object(Matching, "dolphin/os/OSSync.c"),
            Object(Matching, "dolphin/os/__start.c"),
            Object(Matching, "dolphin/os/__ppc_eabi_init.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "dolphin/exi/EXIBios.c"),
            Object(Matching, "dolphin/exi/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/si/SIBios.c"),
            Object(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/vi/vi.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/mtx/mtx.c", extra_cflags=["-char signed"], mw_version="GC/1.2.5"),  # needs 1.2.5: epilogue order in PSMTXRotAxisRad/C_MTXLookAt
            Object(Matching, "dolphin/mtx/mtxvec.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/mtx/mtx44.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/mtx/vec.c", extra_cflags=["-char signed"]),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            Object(Matching, "dolphin/dvd/dvdlow.c"),
            Object(Matching, "dolphin/dvd/dvdfs.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/dvd/dvd.c"),
            Object(Matching, "dolphin/dvd/dvdqueue.c"),
            Object(Matching, "dolphin/dvd/dvderror.c"),
            Object(Matching, "dolphin/dvd/fstload.c", extra_cflags=["-char signed"]),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/ar/ar.c"),
            Object(Matching, "dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/dsp/dsp.c"),
            Object(Matching, "dolphin/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/card/CARDBios.c"),
            Object(Matching, "dolphin/card/CARDUnlock.c"),
            Object(Matching, "dolphin/card/CARDRdwr.c"),
            Object(Matching, "dolphin/card/CARDBlock.c"),
            Object(Matching, "dolphin/card/CARDDir.c"),
            Object(Matching, "dolphin/card/CARDCheck.c"),
            Object(Matching, "dolphin/card/CARDMount.c"),
            Object(Matching, "dolphin/card/CARDFormat.c"),
            Object(Matching, "dolphin/card/CARDOpen.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/card/CARDCreate.c"),
            Object(Matching, "dolphin/card/CARDRead.c"),
            Object(Matching, "dolphin/card/CARDWrite.c"),
            Object(Matching, "dolphin/card/CARDDelete.c"),
            Object(Matching, "dolphin/card/CARDStat.c"),
            Object(Matching, "dolphin/card/CARDRename.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/card/CARDNet.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/gx/GXInit.c"),
            Object(Matching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXBump.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(Matching, "dolphin/gx/GXStubs.c"),
            Object(Matching, "dolphin/gx/GXTransform.c"),
            Object(Matching, "dolphin/gx/GXPerf.c"),
        ],
    ),
    {
        "lib": "game",
        # Scenario differences use #ifdef CLAIRE; module_cflags (a tools/project.py patch) builds
        # those files a second time for claire.rel with -DCLAIRE.
        # GC/1.3.2r: room.c needs it (1.3.2 pools float constants differently); every other unit matches too.
        "mw_version": "GC/1.3.2r",
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(Matching, "game/sys_main.c"),
            Object(Matching, "game/sys_atan.c"),
            Object(Matching, "game/sys_frame.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_heap.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_line.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_print.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_pad.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_mem.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_aram.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_dvd.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sys_dvderr.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/player.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/libgte.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/joint.c"),
            Object(Matching, "game/om.c"),
            Object(Matching, "game/door.c"),
            Object(Matching, "game/oma.c"),
            Object(Matching, "game/game.c"),
            Object(Matching, "game/em_set.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/em_sub.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/em_sub2.c"),
            Object(Matching, "game/esp.c"),
            Object(Matching, "game/esp_r.c"),
            Object(Matching, "game/oba.c"),
            Object(Matching, "game/pad.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/pl_wep.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/pl_wep2.c"),
            Object(Matching, "game/osp.c"),
            Object(Matching, "game/pc_sys.c"),
            Object(Matching, "game/pc_event.c"),
            Object(Matching, "game/trans.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/main.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/cut_ck.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/gc_stub.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/md_sub.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/next.c"),
            Object(Matching, "game/sabun.c"),
            Object(Matching, "game/mojidisp.c"),
            Object(Matching, "game/monitor.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/movie_sfd.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/room.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/root_ck.c"),
            Object(Matching, "game/sca.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/sce0.c"),
            Object(Matching, "game/sce1.c"),
            Object(Matching, "game/sce2.c"),
            Object(Matching, "game/sce_at.c"),
            Object(Matching, "game/spl_auto.c"),
            Object(Matching, "game/sub.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/SND.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL", "-DCLAIRE"]}),
            Object(Matching, "game/spl.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/spl_sce.c"),
            Object(Matching, "game/spl_sp.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/status.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/st_sub00.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/st_sub01.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/st_sub02.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/st_sub04.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/moji_sub.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/config.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/diedemo.c"),
            Object(Matching, "game/diespr.c"),
            Object(Matching, "game/ending.c"),
            Object(Matching, "game/mem_card.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/opening.c"),
            Object(Matching, "game/bopening.c"),
            Object(Matching, "game/select.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/title.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/file_load.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/spr.c"),
            Object(Matching, "game/result.c"),
            Object(Matching, "game/em21.c", module_cflags={"claire": ["-DCLAIRE"]}),
            Object(Matching, "game/em2c.c"),
            Object(Matching, "game/em2d.c"),
            Object(Matching, "game/em2b.c"),
            Object(Matching, "game/em2e.c"),
            Object(Matching, "game/em28.c"),
            Object(Matching, "game/em3a.c"),
            Object(Matching, "game/em3b.c"),
            Object(Matching, "game/em3e.c"),
            Object(Matching, "game/em3f.c"),
            Object(Matching, "game/shiba01.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/gc_misc.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/gx_model.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/mc_card.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/mc_main.c"),
            Object(Matching, "game/gx_tex.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/emd_test.c"),
            Object(Matching, "game/byteorder.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/snd_sub.c", module_cflags={"claire": ["-DCLAIRE"], "main": ["-DDOL"]}),
            Object(Matching, "game/movie_sub_HVQM.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/stream_pcm.c", module_cflags={"main": ["-DDOL"], "claire": ["-DCLAIRE"]}),
            Object(Matching, "game/d_put.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/shi_han.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/dol/sys_init.c"),  # main.dol only
            Object(Matching, "game/dol/main.c"),  # main.dol only
            Object(Matching, "game/dol/boot_title.c"),  # main.dol only
            Object(Matching, "game/dol/fade.c"),  # main.dol only
            Object(Matching, "game/hvqm_bufa.c"),
            Object(Matching, "game/hvqm_bufv.c"),
            Object(Matching, "game/HVQM4PlayerEx.c"),
            Object(Matching, "game/hvqm_alloc.c"),
            Object(Matching, "game/spr_test.c"),
            Object(Matching, "game/tera_mem.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/tera_list.c"),
            Object(Matching, "game/tera_eff.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/tera_view.c", module_cflags={"main": ["-DDOL"]}),
            Object(Matching, "game/em33.c"),
            Object(Matching, "game/em20.c"),
            Object(Matching, "game/em10.c"),
            Object(Matching, "game/em25.c"),
            Object(Matching, "game/em23.c"),
            Object(Matching, "game/em22.c"),
            Object(Matching, "game/em24.c"),
            Object(Matching, "game/em26.c"),
            Object(Matching, "game/em29.c"),
            Object(Matching, "game/em27.c"),
            Object(Matching, "game/em2a.c"),
            Object(Matching, "game/em37.c"),
            Object(Matching, "game/em38.c"),
            Object(Matching, "game/em2f.c"),
            Object(Matching, "game/em31.c"),
            Object(Matching, "game/em30.c"),
            Object(Matching, "game/em34.c"),
            Object(Matching, "game/em36.c"),
        ],
    },
    {
        # CodeWarrior runtime and MSL C: CC0 source from zeldaret/tww (libs/PowerPC_EABI_Support/LICENSE),
        # built like RE2's copy: GC/1.3.
        "lib": "Runtime.PPCEABI.H",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__init_cpp_exceptions.cpp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/GCN_mem_alloc.c", extra_cflags=["-str nopool"]),
        ],
    },
    {
        "lib": "MSL_C.PPCEABI.bare.H",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/abort_exit.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/alloc.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/errno.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ctype.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/rand.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/float.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/uart_console_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/math_ppc.c"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "TRK_MINNOW_DOLPHIN/mainloop.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/nubevent.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/nubinit.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msg.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msgbuf.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/serpoll.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/usr_put.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dispatch.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msghndlr.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/support.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mutex_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/notify.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/flush_cache.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mem_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targimpl.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targsupp.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/__exception.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mpc_7xx_603e.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/main_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk_glue.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targcont.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/target_options.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mslsupp.c"),
        ],
    },
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
