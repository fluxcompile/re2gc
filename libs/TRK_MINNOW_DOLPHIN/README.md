# MetroTRK (TRK_MINNOW_DOLPHIN)

CodeWarrior's MetroTRK debugger stub, as linked into main.dol (`0x80051F7C`–`0x80058C40`, plus `.init`).

Source: Animal Crossing decompilation, [ACreTeam/ac-decomp](https://github.com/ACreTeam/ac-decomp)
(CC0, see `LICENSE`), commit `986dce2514c2d4a2ba5fefb75360fa3e4f3a04c0`:

- `*.c`, `*.s` from `src/static/TRK_MINNOW_DOLPHIN/` (the US build, not the `2.6/` Australian sources)
- `include/PowerPC_EABI_Support/MetroTRK/` from `include/PowerPC_EABI_Support/MetroTRK/`
- `include/dolphin/trk.h`, `include/amcstubs/AmcExi2Stubs.h`, `include/OdemuExi2/odemuexi/DebuggerDriver.h`
  from the same paths under `include/`

Built with GC/1.3 and `cflags_trk` in `configure.py` (AC's TRK flags).

## Local changes

- `include/types.h` is new. It replaces AC's project-wide `types.h` with only what TRK uses, and defines
  `size_t` as `unsigned long` (MSL's type) before the SDK libc's `stddef.h` can define it as `unsigned int`.
  With `unsigned int`, the inlined `TRKReadBuffer` in six `msgbuf.c` functions compiles differently.
- `include/PowerPC_EABI_Support/MetroTRK/trktypes.h` includes `types.h` and typedefs `OSTime` before
  `dolphin/os/OSInterrupt.h`, which this repo's SDK header needs. It still doesn't include `dolphin/os.h`: in
  AC, `OSReport` is undeclared in `usr_put.c`, and the implicit call is what makes `usr_puts_serial` match (a
  prototyped variadic call adds a `crclr`).
- `dolphin_trk_glue.c`: `nullptr` → `NULL`.
- Dropped `include/PowerPC_EABI_Support/MetroTRK/custconn/` (needs `NdevExi2A`, used by none of these files).
