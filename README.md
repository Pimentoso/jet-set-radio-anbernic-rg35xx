# Jet Set Radio for Anbernic RG35XX H

A native ARM64 port of the European Dreamcast release for **KNULLI**. It runs offline at 640×480, targets 30 FPS and supports the built-in controls, stereo audio, vibration and local saves. It uses KNULLI’s SDL2 and OpenGL ES libraries. No emulator or PortMaster installation is required.

Tested on the RG35XX H with KNULLI build 20260511. Other RG35XX models and firmware builds are unverified.

## Install

1. Get **jet-set-radio-knulli.zip** from [Releases](https://github.com/Pimentoso/jet-set-radio-anbernic-rg35xx/releases) when available, or [build it locally](#build-from-source).
2. Extract the ZIP directly into `roms/ports/` on the SD card. Over the network, open `\\KNULLI\share\roms\ports`. The launcher should sit directly inside `ports/`.
3. Copy the **GDI and all three BIN tracks** from your own **Jet Set Radio (Europe) PAL V1.002** Dreamcast dump into `ports/jetsetradio/`. Keep the track filenames exactly as listed in the GDI, including spaces and capitalization.
4. Launch **Jet Set Radio** under **Ports**. Refresh the game lists or restart the handheld if the entry is missing.

The game reads the disc files directly. Leave them on the card. Only the three-track raw dump with 2,352-byte sectors is supported. CHD, CDI and other regions will not work.

Example layout with shortened filenames

```text
roms/ports/
├── Jet Set Radio.sh
└── jetsetradio/
    ├── jsr-knulli
    ├── README.md
    ├── NOTICES.txt
    ├── Jet Set Radio.gdi
    ├── track01.bin
    ├── track02.bin
    └── track03.bin
```

## Play and update

Use the left stick to skate. Press **Start** to skip the opening. Hold **Select** and press **Start** to quit.

The launcher creates `jetsetradio/vmu/` for saves. Back it up before changing cards. To update, quit the game and unzip the new archive over the same Ports folder, allowing replacement. The archive only replaces the launcher, executable, README and notices. Your saves and disc files stay in place.

If the game returns immediately to Ports, check that the card is writable, the launcher is in the right folder, and exactly one GDI is present across `jetsetradio/` and the older `jetsetradio/disc/` layout. To see startup errors, run `bash "Jet Set Radio.sh"` from the Ports folder in a terminal. The release creates no run logs.

## Build from source

The tested build host is an Apple Silicon Mac with Xcode Command Line Tools, Python 3.12, Homebrew LLVM 18 and Docker with Linux ARM64 support. Run all commands from the repository root. The compiler uses the game and SDK sources from the upstream decompilation submodule. A disc is needed to play or run the game tests.

Clone with Git so the build can use the relative symlinks and the pinned dependency.

```bash
git clone --recurse-submodules https://github.com/Pimentoso/jet-set-radio-anbernic-rg35xx.git
cd jet-set-radio-anbernic-rg35xx
```

For an existing checkout, run `git submodule update --init --recursive` after pulling. The submodule tracks upstream `main` for maintainers and records a specific commit for reproducible builds. The release ZIP needs no Git checkout.

Prepare the local images once with Docker running.

```bash
brew install llvm@18
docker build --platform linux/arm64 -t jsr-knulli-probe - < port/rg35xxh-knulli/Dockerfile
docker build --platform linux/arm64 -t jsr-knulli-device - < port/rg35xxh-knulli/Dockerfile.device
docker build --platform linux/arm64 -t jsr-knulli-xvfb - < port/rg35xxh-knulli/Dockerfile.test
```

Compile and package the release.

```bash
python3 port/rg35xxh-knulli/compile_game.py
python3 port/rg35xxh-knulli/package.py
```

The output is **`build/rg35xxh-knulli/jet-set-radio-knulli.zip`**. The compiler and linker in `port/rg35xxh-knulli/` target Linux ARM64.

Run the ABI checks and test the actual ZIP with a local disc dump. The package test uses a disposable save and needs about 1.2 GB of temporary space. Replace the disc directory with an absolute path to the folder containing the GDI and tracks if they are elsewhere.

```bash
bash port/rg35xxh-knulli/check_abi.sh
bash port/rg35xxh-knulli/test_package.sh "$PWD/gamedata"
```

See [HANDOFF.md](HANDOFF.md) for the code layout, additional tests and known limitations.

## Credits

Jet Set Radio was developed by Smilebit and published by SEGA. This is an unofficial fan project. Game assets and disc images are supplied by the player.

- [Jet Set Radio decompilation](https://github.com/consolesplayingconsoles/jet-set-radio-decomp/tree/main) by Francesc Montserrat and contributors. Port adaptations from the [Apple Silicon and KNULLI development fork](https://github.com/Pimentoso/jet-set-radio-decomp).
- [dc-decomp-kickoff](https://github.com/consolesplayingconsoles/dc-decomp-kickoff) v3.1 for the native build and SH-4 calling convention tools.
- [SH-4 numeric library and notices](https://github.com/consolesplayingconsoles/jet-set-radio-decomp/blob/main/port/third_party/sa_numeric/NOTICE.md) from reshaped’s Sonic Adventure project.
