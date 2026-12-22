# RG35XX H development handoff

## Start here

This repository builds Jet Set Radio for KNULLI on the Anbernic RG35XX H. Read [README.md](README.md) for the install layout, supported disc and build commands. Start with `git status --short`. Keep private game files, captures, saves and credentials out of Git. The release archive belongs in the ignored build directory.

The starting snapshot came from the working tree of `Pimentoso/jet-set-radio-decomp`, branch `rg35xxh-knulli-port`, based on `e924b913841d3c6661d0d1d547430eb28dce61e3`. It includes changes that were staged there after that commit, including the two story fixes below. This is a separate Git history. Do not edit the old checkout as part of routine work here.

The original repository also builds a Dreamcast executable and a Mac application. Those targets, the decompilation tests and the Katana SDK workflow stay there. This repo has its own Linux ARM64 build. When sending shared changes upstream, keep the Mac renderer and compiler paths working. The last upstream comparison matched the parent Mac engine and both aspect ratios byte for byte.

## Upstream dependency

Run `git submodule update --init --recursive` before building. The `decomp/` submodule points at [upstream main](https://github.com/consolesplayingconsoles/jet-set-radio-decomp/tree/main). Relative symlinks expose its game and SDK sources, root metadata, numeric library and unchanged runtime headers. Editing through those links modifies the submodule. Keep handheld changes in the parent repository. The modified runtime, ARM64 compiler and selected kickoff tools remain local. The upstream checkout does not ship the required kickoff tools.

To evaluate a new upstream revision, start with a clean submodule, run `git submodule update --remote decomp`, then review `git diff --submodule=log` and check for runtime changes that need porting. Review the ABI tables below, rebuild from scratch and run the package and ABI tests before staging the new pin with `git add decomp`. To return to the recorded revision before staging, use `git submodule update decomp`.

## Release status

- Hardware tested on KNULLI build 20260511 with SDL2 2.32.8, Mali-G31 and the mali-fbdev backend. The display is 640×480. The goal is 30 FPS. The owner found gameplay acceptably smooth, with audio, input and vibration working. Performance varies by scene.
- The owner confirmed that the New Game narration now follows the comic. PAL camera and caption callbacks advance by one tick per frame on Linux. Avoid changing the global clock or audio rate to tune a single scene.
- The comic could turn into garbled pixels depending on the random title skater. Kamui compacts textures using a 2 KiB stack buffer. Channel 2 DMA must recognize the native game stack as well as RAM mirrors. See `ch2_dma` in `port/runtime/hw.c`. The external package test forces skater 1 and compares the second page against VRAM at frame 600. It failed on the old release and passed after the repair.
- Professor K’s studio crashed at frame 678 in a targeted replay. `njCnkEasyDrawObject` selects between callbacks before storing one in a 32-bit guest slot. Linux must store the guest address before LLVM select or phi nodes obscure the function. See `port/rg35xxh-knulli/arm_ir.cpp` and the two choices in `abi_guest.c`. An isolated hardware test jumped to chapter 0, played the studio sequence and reached The Hunt. The complete route from a fresh save through Gum and Tab was not replayed after the fix.
- Before the submodule migration, the standalone build reproduced all 1,107 object files and the previous ZIP byte for byte. The ZIP had SHA-256 `1607a49edb2e5fcfbd9176d0837eaca6b2700bc2b3c4aad60ec30c2c52b5537c`. The previous session left the installed handheld version unchanged. Confirm what the owner has installed before assuming either fix is on the device.
- Submodule migration at upstream `43a0c62` changed only `FUN_8c24d658.o` of 1,107 game objects. Keep the `symbols.txt` link for its two drawing counters. The new ZIP SHA-256 is `c7260737967366fa851b64cd3bea1d4871a4791785236455820805788f96618c`. Local ABI and package tests passed, including New Game texture verification. This revision has not been tested on the handheld.
- Useful next playtest is a fresh New Game through both tutorials, Professor K and the first mission, followed by save, quit and reload. Full campaign completion and other devices are unverified.

## Build and tests

Use the Docker image preparation and build steps in the README. Run from the repo root. If switching build flags or changing source analysis, use a fresh build directory. The linker variants share `build/rg35xxh-knulli/host/`, so run them sequentially.

```bash
python3 port/rg35xxh-knulli/compile_game.py
python3 port/rg35xxh-knulli/package.py
bash port/rg35xxh-knulli/check_abi.sh
bash port/rg35xxh-knulli/test_package.sh "$PWD/gamedata"
```

The Mac used during migration also has the owner’s PAL dump in the sibling checkout. If present, pass `"$PWD/../3rdparty/jet-set-radio-decomp/gamedata"` to the package test instead. It mounts the source read-only. No disc is needed to compile. Do not commit the GDI, tracks, extracted files or original executable.

The ZIP must contain only `Jet Set Radio.sh`, `jetsetradio/jsr-knulli`, `jetsetradio/README.md` and `jetsetradio/NOTICES.txt`. `package.py` links with `--device --release`, strips the executable and checks for debug strings. The package test checks invalid discs, save preservation, permissions, changing video frames, correct texture data and quiet startup. Its test library lives only in the temporary container.

For a narration check, build the validation variant and run a disposable session. Use an absolute path for `JSR_DISC_DIR`. Replace the final argument path with the capture directory printed by boot.sh.

```bash
export JSR_DISC_DIR="$PWD/gamedata"
bash port/rg35xxh-knulli/link.sh --device --validate
bash port/rg35xxh-knulli/boot.sh --validate --keys 60:S,280:S,340:S,400:S --seconds 83 --headless
python3 port/rg35xxh-knulli/validate.py build/rg35xxh-knulli/run.XXXXXX --intro
```

A separate run without scripted input captures title music for `validate.py --audio`. The optional `--reference /path/to/LET_F1.ADX` compares the stereo channels with FFmpeg. For replay comparisons, `--trace` expects an original PAL Flycast P-record log.

Use `link.sh --device` for the diagnostic SDL2 executable or `link.sh --device --timing` for `jsr-timing`. The diagnostic executable uses the same filename as the release. Always regenerate the ZIP using `package.py`. Do not distribute test binaries, debug environment switches, timing markers or launcher logs.

The validation executable can report missing bodies for `FUN_8c28d872` and `FUN_8c28dd1e`. These are SH-4 operand-cache operations implemented in inline assembly in the Dreamcast version. They were also reported in successful runs before the migration. Keep diagnostic output confined to development builds.

## Source map

| Location | Purpose |
| --- | --- |
| `src/`, `sdk/` | Reverse-engineered game and library C. Prefer fixing host behavior in the runtime and compiler. |
| `functions.txt`, `globals.txt`, `symbols.txt`, `sdk.txt`, `layout.txt` | Guest address and library metadata used by the build. |
| `tools/` | Required subset of dc-decomp-kickoff v3.1. The SH-4 ABI reader uses two checked-in analysis tables, described below. |
| `port/runtime/` | Guest memory, hardware emulation, sound, VMU, controls, rendering and SH-4 fallback. |
| `port/rg35xxh-knulli/` | Linux ARM64 compiler, LLVM lowering, dispatch generation, stereo checks, launcher, packaging, Docker images, tests, SDL2 adapter, raw GDI loader and GLES worker. Its README is the player guide bundled in the ZIP. |
| `port/third_party/sa_numeric/` | SH-4 math and attribution. Preserve the notices. |

The old toolchain generated `frame_reads.json` and `forwarded.json` in `build/native/` by inspecting the original executable. This repo keeps those small tables under `tools/10-port/` and loads them directly. If updating the decomp, regenerate both from the corresponding upstream sources and disc, review the differences and rebuild all objects. Do not substitute empty tables.

## Handheld boundaries

The owner restricts writes on the device to `/userdata/roms/ports/jetsetradio/` and the single launcher `/userdata/roms/ports/Jet Set Radio.sh`. Stop and ask before any operation elsewhere. Never change firmware, frontend settings, libraries or other games. Keep test saves, temporary files and logs in a fresh subfolder of the game directory. Do not treat earlier idle-device approval as current. Confirm the handheld is idle before taking over the screen. Use dummy audio for automated tests, disable core dumps and point HOME, TMPDIR and the XDG directories into the test folder. Clean up only the files created by the test. Keep real saves untouched.

For an owner-requested update, quit the game, upload the release archive inside `jetsetradio/`, and extract from the Ports folder using `unzip -o jetsetradio/update.zip`. Verify the four archive entries first. There is no need to replace disc files or saves.
