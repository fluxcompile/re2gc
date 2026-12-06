Resident Evil 2 (GameCube)
==========================

A matching decompilation of Resident Evil 2 for the GameCube.

This repository does **not** contain the game's disc files. An existing copy of the game is required.

Supported versions:

- `GHAE08`: Rev 0 (USA)

It builds the following files:

- `main.dol`: `sha1: 6f637ac92eb90ee605abf36f2ddd574f3e2029d1`
- `leon.rel`: `sha1: 82eb11912c92e748907f763482821fcc8dd23ee6`
- `claire.rel`: `sha1: 52b9c3e59c720dd455af8962e520f25f092daf51`

The two RELs are the game itself, compiled twice from the same source, with the differences under `#ifdef CLAIRE`.

Dependencies
============

Windows
-------

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

macOS
-----

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Linux
-----

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Building
========

- Clone the repository.

- Copy your game's disc image to `orig/GHAE08`.
  - Supported formats: ISO (GCM), RVZ, WIA, WBFS, CISO, NFS, GCZ, TGC
  - After the initial build, the disc image can be deleted to save space.

- Configure:

  ```sh
  python configure.py
  ```

- Build:

  ```sh
  ninja
  ```

  The last step compares the binaries with `config/GHAE08/build.sha1`. When they are identical to the originals, it prints
  `OK` for each of them, followed by the progress percentages. If one differs, it prints `FAILED` and the build stops.

Diffing
=======

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set
`Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source
files, headers, `configure.py`, `splits.txt` or `symbols.txt`.
