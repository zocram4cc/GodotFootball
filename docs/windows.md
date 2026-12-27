# The game on Windows

The programs for Windows are built on Linux; a Linux inside Windows (WSL) should do as well. They have been tried under Wine 11 on one PC, not yet on a
Windows PC. There, matches ran from the walk-in to the final whistle, with picture and sound, as fast as on Linux.

What you need is what [the README](../README.md) lists, with these differences:

- **For the build**, besides the README's list: MinGW-w64's GCC (`x86_64-w64-mingw32-g++`; tried with 16).
- **On Windows**: [Godot 4.8](https://github.com/godotengine/godot-builds/releases/tag/4.8-stable) (`win64.exe.zip`) and
  [Python 3](https://www.python.org/downloads/windows/), installed so that `python` works in a command prompt. The program image needs no `sudo` there.

## 1. The program image

Start PES 2021, go to its main menu, and in a command prompt:

```bat
python tools\pes21_import\dump_image.py %USERPROFILE%\pes_full.bin
```

If Windows refuses, run the prompt as administrator. An image taken on Linux is the same thing.

## 2. The build, on Linux or in WSL

Steps 1 and 3 of the README first (the source; the Python environment with `capstone`). Then:

```bash
export PES_EXE=/path/to/pes_full.bin GF_DIFF_PYTHON=/path/to/venv/bin/python
cmake -S . -B build-windows -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/windows.cmake
cmake --build build-windows
CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --build build-windows --target pes_match pes_match_emulate
```

This leaves `godot/bin/libgodotfootball.dll` and, in `build-windows/apps`, `pes_match.exe`, `pes_match_emulate.exe` and `unicorn.dll`. Keep the folder's name:
the game looks for them there. If you built in WSL's own disk, copy the whole project folder to a Windows disk.

## 3. Play

In a command prompt in the project's folder, with your PES folder in the place of `%PES_FOLDER%`; the first line once only:

```bat
Godot_v4.8-stable_win64_console.exe --headless --path godot --import
Godot_v4.8-stable_win64.exe --path godot res://match/pes_match.tscn -- --pes21-root "%PES_FOLDER%" --pes-image %USERPROFILE%\pes_full.bin
```

The first start takes about two minutes: PES's own start runs once and leaves its state in Godot's user folder (3.5 GB). Your saves in `Documents\KONAMI` are only read.
Keys and the rest: [README](../README.md).

## How it differs inside

- What the two systems do differently is in `src/os`: files, memory at fixed addresses, a program run beside this one, its input and output.
- PES's memory must lie at PES's own addresses, which begin and end at pages of 4 KiB. Windows lays files into memory only by blocks of 64 KiB, so there the ranges are
  reserved and each page is filled when it is first touched (`src/os/fixed_memory_windows.cpp`).
- Sines, logarithms and the like come from Windows' own `ucrtbase`, as in PES. Linux's differ from it now and then in the last digit, so the same seed gives
  matches that can part from each other after a while. The same state and seed gave the same 5,995 frames on both, but for such last digits.
- The developer's tools `pes_match_reads` and `pes_match_check` are Linux's only.
