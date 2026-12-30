# Installing GodotFootball

This page takes you from nothing to a running match, and expects that you have never built a program before. The computer plays both teams; you pick them and give
them their tactics.

- [What you need](#what-you-need)
- [Typing the commands](#typing-the-commands)
- [Linux](#linux) · [Windows](#windows)
- [Starting a match](#starting-a-match)
- [When something goes wrong](#when-something-goes-wrong)

## What you need

- A PC with a 64-bit Intel or AMD processor (x86_64), Linux or Windows, and a graphics card with Vulkan.
- **Your own PES 2021 (PC)**, running on this PC (on Linux under Proton or Wine). Its `PES2021.exe` must be the same version as the one this project was made
  from; another is refused. Its folder is only read, never written.
- About 11 GB of free disk space: 5 GB for the build, 4 GB for two copies of PES's memory, and under 1 GB for the source and Godot (the program that draws the
  match; it is downloaded for you on Linux).
- A network connection while you install.
- On Linux, your password for `sudo` (running one command as administrator).
- Time: the long step of the build took 19 minutes on a Ryzen 7 5800X3D with four jobs, and 8 minutes with twelve. Its last part needs up to 3.5 GB of free
  memory for a few minutes.

This is a developer build. It has been tried on one PC and with one copy of PES, with GCC 16, clang 23 and Python 3.14.

## Typing the commands

The grey boxes hold commands. On Linux you type them into a **terminal** (also called console or Konsole), on Windows into a **command prompt**
(press the Windows key, type `cmd`, press `Enter`).

- Copy one line, paste it (in most Linux terminals `Ctrl+Shift+V`), press `Enter`, and wait until the terminal is ready for the next line again. A line can
  take many minutes.
- `/path/to/...` and `PATH\TO\...` stand for a place on your PC: put your own there. Keep the quotes around a place whose name has spaces.
- `$HOME` (Linux) and `%USERPROFILE%` (Windows) stand for your own home folder. Type them as they are.
- The Linux commands are for the shell `bash`. If yours is another (Garuda and CachyOS come with `fish`), type `bash` and press `Enter` first, in every new
  terminal.
- A command failed when its last lines say `error`, `Error`, `FAILED` or `not found`. Look it up in [When something goes wrong](#when-something-goes-wrong) before
  going on.

Your **PES folder** is the one that holds `PES2021.exe` and a folder `Data`. In Steam: right-click the game, Manage, Browse local files.

## Linux

For Windows, go to [Windows](#windows).

### 1. Install the programs that build

On Arch, Garuda, EndeavourOS, Manjaro and CachyOS:

```bash
sudo pacman -S --needed base-devel cmake ninja clang lld zlib python git curl unzip
```

On Ubuntu, Debian and Mint (the names exist in Ubuntu 24.04; the build itself has **not been tried** there):

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build clang lld zlib1g-dev python3 python3-venv git curl unzip
```

You type your password (nothing shows while you type) and answer `Y` if asked. It ends without a line that starts with `error` or `E:`. Then:

```bash
cmake --version
```

It must say 3.24 or newer.

### 2. Get the source

```bash
cd
git clone https://github.com/zocram4cc/GodotFootball.git
cd GodotFootball
git submodule update --init
```

You see `Cloning into 'GodotFootball'...` and, at the end, `Submodule path 'extern/godot-cpp': checked out '...'`. The project is now in the folder
`GodotFootball` in your home folder.

### 3. Take the program image

The **program image** is PES's program as it stands in memory while it runs. The match is built from it. Start PES 2021, go to its **main menu**, leave it
there, and in the terminal:

```bash
sudo python3 tools/pes21_import/dump_image.py $HOME/pes_full.bin
```

You see one line like this, and afterwards a file `pes_full.bin` of about 0.5 GB is in your home folder:

```text
pid 1234: 0x140000000..0x..., ... maps, 0 unreadable chunks -> .../pes_full.bin
```

The script only reads PES's memory. You can close PES now; you do not need to do this again. The image is made from your game: do not share it.

### 4. Get two Python libraries

`capstone` is needed to build, `unicorn` to run the parts of PES's start that are not translated. They go into a folder of their own, `gf-venv`. Type the
version of `unicorn` as shown: with the newer ones (2.1.2 to 2.1.4) PES's own start fails.

```bash
python3 -m venv $HOME/gf-venv
$HOME/gf-venv/bin/pip install capstone unicorn==2.1.1
```

Near the end there is a line that starts `Successfully installed` (a notice about a newer `pip` after it does not matter).

### 5. Build

First tell the build where the image and that Python are. **This line comes before the other commands, in every new terminal in which you build or play.**
`PES_EXE` is the image from step 3, not `PES2021.exe`.

```bash
cd "$HOME/GodotFootball"
export PES_EXE=$HOME/pes_full.bin GF_DIFF_PYTHON=$HOME/gf-venv/bin/python
```

Nothing is shown. Now look over the project and write down what to build:

```bash
cmake -S . -B build -G Ninja
```

It downloads a test library and ends with `-- Configuring done`, `-- Generating done` and `-- Build files have been written to: .../GodotFootball/build`.

Build the tools and the part that plugs into Godot:

```bash
cmake --build build
```

Lines like `[12/1298] Building CXX object ...` count up, for a few minutes. It is done when the two numbers are the same and the terminal is ready again, with no
line `FAILED`.

Build PES's match. This translates about 76,000 functions from your image and is the long step:

```bash
CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --build build --target pes_match pes_match_emulate
```

It says `translated ... of ... functions`, then `translated ... functions into ... units`, then `compiled ... of ... units`, and ends like the step before. If it
is interrupted, run the line again: it goes on where it was. Then:

```bash
ls build/apps
```

must list `pes_match` and `pes_match_emulate`. Go on with [Starting a match](#starting-a-match).

## Windows

> **Windows has only been tried under Wine** (Wine 11, on one PC). **It has never run on a real Windows PC.** Expect trouble. [More about it](windows.md).

The programs for Windows are **built on Linux**. A Linux inside Windows ([WSL](https://learn.microsoft.com/en-us/windows/wsl/install)) should do as well; this has
not been tried.

### 1. On Windows: install two programs

- [Godot 4.8](https://github.com/godotengine/godot-builds/releases/tag/4.8-stable): download `Godot_v4.8-stable_win64.exe.zip`.
- [Python 3](https://www.python.org/downloads/windows/), installed so that `python` works in a command prompt: `python --version` must answer with a version.

### 2. On Windows: take the program image

Download [the source as a zip](https://github.com/zocram4cc/GodotFootball/archive/refs/heads/main.zip) and unpack it. Start PES 2021, go to its **main menu**,
leave it there, open a command prompt, go into the unpacked folder (the one that holds `tools`) and take the image:

```bat
cd /d "%USERPROFILE%\Downloads\GodotFootball-main"
python tools\pes21_import\dump_image.py %USERPROFILE%\pes_full.bin
```

You see one line that ends `0 unreadable chunks -> ...\pes_full.bin`, and `pes_full.bin` is in your user folder. If Windows refuses, run the command prompt as
administrator. An image taken on Linux is the same thing. PES's program is in this file: do not share it.

### 3. On Linux or in WSL: build

Do Linux steps [1](#1-install-the-programs-that-build), [2](#2-get-the-source) and [4](#4-get-two-python-libraries) above, and install the compiler that makes
Windows programs. It has been tried with version 16 only.

```bash
sudo pacman -S --needed mingw-w64-gcc         # Arch and its relatives
sudo apt install g++-mingw-w64-x86-64         # Ubuntu and Debian: an older version, not tried
```

Then copy `pes_full.bin` from step 2 into your home folder on Linux. For WSL, do it in the Windows file manager, which shows WSL's files under **Linux** in its
left bar (`home`, then your name).

```bash
cd "$HOME/GodotFootball"
export PES_EXE=$HOME/pes_full.bin GF_DIFF_PYTHON=$HOME/gf-venv/bin/python
cmake -S . -B build-windows -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/windows.cmake
cmake --build build-windows
CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --build build-windows --target pes_match pes_match_emulate
```

What you see is as in [Linux step 5](#5-build). This leaves `libgodotfootball.dll` in `godot/bin`, and `pes_match.exe`, `pes_match_emulate.exe` and `unicorn.dll`
in `build-windows/apps`. Keep the folder names: the game looks for the files there.

Copy the whole folder `GodotFootball`, with what you built, into your Windows user folder (again with the file manager). Go on with
[Starting a match](#starting-a-match).

## Starting a match

### On Linux

The game reads your PES saves (your teams and settings) and never writes them. PES under Proton or Wine usually keeps them not in your `Documents`, but in a folder
that Proton or Wine made for it. Find them:

```bash
find "$HOME" -name SYSTEM00000000 -path '*eFootball PES 2021*' -printf '%TY-%Tm-%Td  %h\n' 2>/dev/null | sort
```

Each line shows a date and a folder. Take the folder on the last line, the one you played last. If nothing is shown, your Steam library may be on another disk: put
that disk's folder in place of `"$HOME"`. Then start the game, with that folder after `PES_SAVES=`:

```bash
cd "$HOME/GodotFootball"
export PES_EXE=$HOME/pes_full.bin GF_DIFF_PYTHON=$HOME/gf-venv/bin/python
export PES_SAVES="/path/to/eFootball PES 2021 SEASON UPDATE/1234567890/save"
tools/godot.sh res://match/pes_match.tscn -- --pes21-root "/path/to/PES 2021"
```

If the folder is in your own `Documents/KONAMI`, the game finds it by itself and you can leave the `PES_SAVES` line out.

Give the places in full (starting with `/` or `$HOME`). The first time, Godot 4.8 is downloaded and checked and reads the project, which can take a few minutes. Some
lines starting `ERROR:` may go by while it reads; they do not matter if the game's window opens.

### On Windows

Unpack Godot's zip into the project's folder. Then in a command prompt, with your PES folder in the place of `PATH\TO\PES 2021`:

```bat
cd /d "%USERPROFILE%\GodotFootball"
Godot_v4.8-stable_win64_console.exe --headless --path godot --import --quit-after 300
Godot_v4.8-stable_win64.exe --path godot res://match/pes_match.tscn -- --pes21-root "PATH\TO\PES 2021" --pes-image %USERPROFILE%\pes_full.bin
```

The second line is needed once only.

### What you see

1. A window. The first time it says `PES 2021 starts for the first time, or your saves have changed.`: PES's own start runs for a minute or two and leaves the
   **start state** every match begins from (3.5 GB in Godot's user folder), with the teams of your PES saves.
2. PES's own menus. Choose the teams and the rest with the arrow keys, `Enter` and `Escape`, or the mouse (`R` picks a random team), then **Kick Off**.
3. The match. `Space` skips a scene, such as the walk-in or a celebration, and `Escape` stops the match; [the other keys](../README.md#during-the-match). After the match the menus come back.

Godot's user folder is `$HOME/.local/share/godot/app_userdata/GodotFootball` on Linux and `%APPDATA%\Godot\app_userdata\GodotFootball` on Windows. In it,
[`system.conf`](system-file.md) holds the game's settings, at first [the ones you have in PES](system-file.md#your-pes-2021-settings), and the folder `matches`
gets a [file of every match](match-file.md) you play.

To play again later, type the same lines; the Windows line with `--import` is not needed.

## When something goes wrong

In the tables, `...` stands for a place or a number that differs on your PC.

### On the game's screen

The game shows these on a black screen; any key closes it. The page also names the README's "From checkout to a running match", which leads here.

| you see | what to do |
|---|---|
| `No PES 2021 folder is named: start with  -- --pes21-root DIR` | Add `-- --pes21-root "/path/to/PES 2021"` at the end of the line that starts the game, with the two `--` as shown. |
| `... is not PES 2021's folder: it lacks PES2021.exe or Data.` | The place after `--pes21-root` is wrong. Give the folder that holds `PES2021.exe` and `Data`, with quotes around it. |
| `The start state does not exist:` | You named one with `--pes-state` or `PES_STATE`. Leave that out (`unset PES_STATE`, on Windows `set PES_STATE=`); the game then makes its own. |
| `No program image is named: start with  --pes-image FILE  or set PES_EXE` | Type the `export PES_EXE=...` line in this terminal, or add `--pes-image /path/to/pes_full.bin`. |
| `The program image does not exist:` | The place in `PES_EXE` or after `--pes-image` is wrong, or you have not taken the image. |
| `The match program is not built yet:` | Do the build. If the name below ends in `pes_match_emulate`, `unicorn` was missing: do Linux step 4, then in step 5 the `export` line, `cmake -S . -B build -G Ninja` and the line with `pes_match_emulate`. |
| `The match program cannot start from this state and image:` | The line below says why. `the image is not the one tools/pes21_import/dump_image.py takes from the PES 2021 this was translated from`: `PES_EXE` is not the image (`PES2021.exe` itself is not), or your PES is another version. `the state has no ...`: delete the folder `pes_start` (below) and start again. |
| `PES's start needs Python 3, which was not found.` | Install Python 3 so that `python3` (Windows: `python`) works in a terminal. |
| `PES's own start failed; this file says how far it came:` | Read the last lines of the named file. If it says `PES 2021's saves were not found`, set `PES_SAVES` as under [Starting a match](#starting-a-match). If not, delete the folder `pes_start` (below) and try once more, and if it fails again, report it with that file. |
| `PES 2021's data cannot be read from this folder:` or `PES 2021's menus did not load from this folder:` | The PES folder is incomplete or changed. Check that PES itself still runs; in Steam you can let it verify the game's files. |
| `This edit save cannot be read:` | The place after `--edit-save` must be your `EDIT00000000` file. |
| `The match program did not start:` | The named program cannot be run. Build again. |

`pes_start` is in Godot's user folder: on Linux `$HOME/.local/share/godot/app_userdata/GodotFootball`, on Windows `%APPDATA%\Godot\app_userdata\GodotFootball`.
Its log is `pes_start.log` beside it.

### In the terminal, while installing

| you see | what to do |
|---|---|
| `The source directory ... does not contain a CMakeLists.txt file.` (naming `extern/godot-cpp`) | `git submodule update --init`, then the `cmake` line again. |
| `dump_image: no PES2021.exe process found (start PES 2021 and reach the main menu first)`, on Windows `dump_image: PES2021.exe does not run (...)` | Start PES and wait in its main menu. |
| `PermissionError: [Errno 13] Permission denied: '/proc/.../mem'` | Put `sudo` in front. |
| `dump_image: Windows refuses to read process ... run this as administrator` | Right-click Command Prompt, "Run as administrator", and run the line again. |
| `dump_image: ... exists (use --force to overwrite)` | There is an image already. Use it, or add `--force` to take it anew. |
| `ninja: error: unknown target 'pes_match'` | `PES_EXE` was not set at the first `cmake -S` line, and setting it later is not noticed. Type the `export` line, then `cmake -S . -B build -G Ninja -DPES_EXE="$PES_EXE"` (for Windows: `build-windows`), and build again. |
| `unicorn ...: PES's own start fails with it.` | Run the command the message names, then the `cmake -S` line again. If you had built before, delete `build/apps/pes_match_emulate` and build again. |
| `ninja: error: unknown target 'pes_match_emulate'` | `unicorn` was not found. Do Linux step 4, type the `export` line, then `cmake -S . -B build -G Ninja` and build again. |
| `... listed functions cannot be in the layer:` with `ModuleNotFoundError("No module named 'capstone'")` below | Type the `export` line (`GF_DIFF_PYTHON`) in this terminal and do step 4, then build again. |
| `there is no clang++ in PATH: the layer is compiled with it` | Install `clang` (step 1). |
| `... is not an image of the running game: make one with tools/pes21_import/dump_image.py` | `PES_EXE` names `PES2021.exe` or another wrong file. It must be the image from step 3. |
| `... is not from the PES2021.exe this was made from (it differs in: ...) ...` | Your PES is not the one this project was made from, which carries the 4chan Cup's changes. That PES cannot be used. If you use mods that change the running game, start PES without them and take the image again. |
| `there is no file ...: --exe takes the dump of the running game` | The place in `PES_EXE` is wrong. |
| the build stops with `Killed`, or the PC freezes | Out of memory. Run the line again with `CMAKE_BUILD_PARALLEL_LEVEL=2`. |

For anything else, keep the terminal's last lines and report them on [the project's page](https://github.com/zocram4cc/GodotFootball/issues).
