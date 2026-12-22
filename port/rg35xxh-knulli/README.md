# Jet Set Radio for KNULLI

Native ARM64 port for the Anbernic RG35XX H. Runs offline at 640×480
using KNULLI's SDL2 and Mali graphics driver.

## Install

1. Unzip **jet-set-radio-knulli.zip** directly into `roms/ports/` on the SD
   card. Over the network, open `\\KNULLI\share\roms\ports`. The archive
   adds `Jet Set Radio.sh` and the `jetsetradio` folder.
2. Copy your **Jet Set Radio (Europe) PAL V1.002** Dreamcast dump into
   `roms/ports/jetsetradio/`. Copy the **.gdi and all three .bin tracks**
   together. Keep the filenames referenced by the GDI, including spaces
   and capitalization. The GDI itself can have any name.
3. Launch **Jet Set Radio** from **Ports**. If it is missing, update the
   game lists in EmulationStation or restart the handheld.

Example layout with simplified track names:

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

The port reads the original disc directly. **Keep the GDI and tracks on
the card.** No extraction, emulator, PortMaster or internet connection is
required. Game files are supplied by the player. Use the three-track raw
2352-byte sector dump. CHD, CDI and other regions are unsupported.

## Play and update

- Use the left stick to skate. Press **Start** to skip the opening.
- Hold **Select** and press **Start** to quit.
- Saves are under `jetsetradio/vmu/`. Back up that folder before changing
  cards. To update, quit the game and unzip the new archive over the same
  Ports folder. The ZIP contains no saves, settings or disc files.
- Existing test installs can keep their files in `jetsetradio/disc/`.
  Use just one GDI across both locations. The old extracted `data/`
  folder is no longer needed.

## Clean install after testing

Quit the game. Back up the GDI, all three BIN files and the entire
`vmu/` folder. Remove the old `jetsetradio/` folder and `Jet Set Radio.sh`,
then follow **Install** and restore `vmu/`. You can restore the whole
`disc/` folder instead of copying the four disc files individually.
Leave behind the extracted data, test executables and old logs.

## Troubleshooting

If the game returns to Ports, check the launcher location, card write
access, disc revision and exact track filenames. To see startup errors,
run `bash "Jet Set Radio.sh"` from the Ports folder in a terminal.
The release creates no run logs.
