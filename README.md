# 86Box libretro core

[86Box](https://86box.net), the low level emulator of IBM PC compatibles from 1981 to the late 1990s, as a libretro core for RetroArch and other libretro frontends.

This is a fork of [86Box/86Box](https://github.com/86Box/86Box). The branch `libretro` keeps 86Box as it is and adds the core on top: the frontend is in `src/libretro`, built with `-D LIBRETRO=ON`. 86Box's own README is [README-86Box.md](README-86Box.md).

**Upstream:** 86Box 7.0, `master` at ed0ff7fb6, merged on 16 December 2026 (`upstream.version`). RetroArch shows the core's version as `7.0 ed0ff7f (libretro core <commit>)`.

## Installing

- The core for your platform from the [releases](https://github.com/WizzardSK/86box-libretro/releases) (Linux x86_64 and aarch64, Windows x86_64, macOS arm64), unzipped into RetroArch's cores folder, and [`86box_libretro.info`](86box_libretro.info) into its info folder.
- The 86Box ROM set ([86Box/roms](https://github.com/86Box/roms)) goes into `system/86box/roms`. A machine only starts when its ROM is in the set.

## Content

- A disk, floppy or CD image (`.img`, `.vhd`, `.iso`, `.cue`, `.chd`, `.ima`, ...): the machine is picked by the core options. A hard disk image goes on the primary IDE channel, a CD image in the CD-ROM drive (secondary channel), a floppy image in drive A:.
- A machine's own `86box.cfg`, as 86Box writes it; its disks are where that file says. A file with only `[Machine]` `machine = ibmpc82` and `[Video]` `gfxcard = cga` boots an IBM PC 5150 into Cassette BASIC.
- An `.m3u` listing several images (one per line, relative to the `.m3u`): the first floppy goes in drive A:, the first CD in the CD-ROM drive and a hard disk on the primary channel. The machine's folder is named after the `.m3u`.

The configuration, a new hard disk and the machine's CMOS settings are kept in RetroArch's saves folder, in `86box/<content name>/` (under the core's own folder when RetroArch sorts saves by core).

## Disc Control

Floppies and CDs of an `.m3u` can be swapped from RetroArch's Disc Control menu: eject, pick an image, close the tray, and it goes into the drive of its kind. Images can also be appended there from the file browser, for example the second floppy of an installer or a driver CD.

## Controls

- RetroArch's keyboard and mouse (port 1) go to the emulated machine. Use RetroArch's Game Focus (Scroll Lock by default) so that RetroArch's hotkeys don't take the keys.
- The RetroPads appear to 86Box as joysticks "RetroPad 1" to "RetroPad 4", which the machine's game port configuration in `86box.cfg` can use.
- Shutting down the guest (Windows 98's Shut Down, for example) closes the content.

## Core options

- **Machine**: a CPU group - 8088/8086, 286, 386SX, 386DX, 486, 486 PCI, Pentium (Socket 4/5), Pentium MMX/K6 (Socket 7), K6-2/K6-III (Super Socket 7), Pentium Pro/II/Celeron (Socket 8, Slot 1, Socket 370). Each group starts with a well-known board (an IBM PC 5150, an AMI 286, an Amstrad MegaPC, an ASUS 386, a VL-Bus 486, a PCI 486, Intel's Zappa, an ASUS P55T2P4, an ASUS P5A, an ASUS P2B-LS).
- **All Machines**: the board of each group, from every machine 86Box emulates; picking a board there also sets Machine to its group. The core gives the board the fastest CPU it takes, memory for its era, and the graphics card, sound card, hard disk controller and mouse it has built in, or ones that fit its bus.
- **Hardware**: CPU speed, memory, graphics card (about 100, ISA to AGP), a 3dfx Voodoo, sound card (about 90), mouse and a network card (SLiRP, outgoing connections). A part the board cannot take, such as a PCI card in an ISA machine, stays automatic, with a message.
- **New Hard Disk**: with a CD or floppy as content, a blank hard disk (504 MB to 127 GB) to install to. On Linux and macOS the file only takes the space written to it, on Windows the whole size.
- **Dynamic Recompiler**: the CPU recompiler on or off.

A change of the machine or its parts takes effect at Restart Content.

## Status

- Linux x86_64 and aarch64, Windows x86_64 and macOS arm64 are built by CI (`.github/workflows/libretro.yml`). Linux aarch64 is tested in RetroArch.
- Libraries: on Linux glib, freetype, libpng, libsndfile and zlib come from the system; on Windows and macOS they are built into the core. libslirp (`src/libretro/deps/slirp`) and zstd are built into the core everywhere.
- Not yet: savestates, Android.
- Buildbot: `.gitlab-ci.yml` builds Linux x64 and aarch64 on the libretro buildbot; its images still need `libsndfile1-dev`. `.github/workflows/buildbot-preflight.yml` runs the same build on GitHub.

## License

86Box is released under the GNU General Public License, version 2 or later, as is this core; see `COPYING`.

The core can be supported on [Ko-fi](https://ko-fi.com/wizzardsk).
