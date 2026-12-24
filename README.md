# Cisco Arcade (CP-9971)

> **Disclaimer:** Unofficial community hobby project. Not affiliated with, endorsed by, or connected to Cisco Systems, Inc. or Nintendo Co., Ltd. No copyrighted ROMs or WAD files are included in this repository.

A standalone, **100% offline native gaming console** for the **Cisco CP-9971** IP phone (ARMv6, Linux `2.6.18`, 640×480 32-bit framebuffer). Everything compiles into two tiny, statically linked musl ARMv6 binaries (`~198 KiB` for the Arcade + 18 built-in games, `~200 KiB` for the optional Game Boy / Game Boy Color emulator) with zero external server or VM required at runtime.

![Cisco Arcade Main Menu](docs/menu.png)

## Features

- **18 Built-in Native C11 Games** packed into a single ~198 KiB static ARMv6 binary (no external assets, procedural graphics & synthesized sound):
  - **Arcade & Action:** *Kabelwurm* (Snake), *Puls Duell* (Pong), *Farbfunk* (Falling Color Blocks), *Prisma* (Breakout), *Nova Wache* (Space Shooter), *Mampfer* (Pac-Man style), *Fluss-Sprint* (Frogger style), *Turbo-Spur* (OutRun-style Racer), *Raumfels* (Asteroids style)
  - **Puzzle & Strategy:** *Minenfeld* (Minesweeper), *Fusion* (2048), *Echo 123* (DTMF Memory), *Lagermeister* (Sokoban, 12 levels), *Mini-Schach* (8×8 Chess with native 2-ply Alpha-Beta CPU)
  - **Homelab / IT Specials:** *Cable Chaos* (6×6 network pipe puzzle), *Packet Loss* (firewall maze), *Helpdesk* (9-rack SLA panic), *Serverraum* (3D Raycaster)
- **Dynamic Game Boy / Game Boy Color Launcher (`gbc/`):**
  - Drop any `.gb`, `.gbc`, `.gb.xz`, `.gbc.xz`, `.gb.gz`, or `.gbc.gz` ROMs (user-supplied) into `/mnt/flash2/gb/` and Cisco Arcade automatically discovers and displays them on Page 1.
  - Built on **gnuboy** (GPLv2) + **XZ Embedded** with 3× integer scaling (`480×432` centered in `640×480`), dirty-row rendering, light auto-frameskip, CGB H-Blank HDMA & MBC5 bank-0 fixes, atomic `.sav`/`.rtc` persistence, and PackBits-RLE quick save states (`.st`).
- **Optional DOOM (Freedoom) Handoff (`doom-patch/`):**
  - Tile 1 hands off display, keypad, and audio cleanly to a local Freedoom launcher on `127.0.0.1:8095` with level (`MAP01..MAP32`) and skill selection, persistent `.dsg` saves, and live volume synchronization.
- **Native CP-9971 Hardware Integration:**
  - **Framebuffer (`/dev/fb1`):** 640×480×32 full-frame repaint prevents Cisco UI bleed-through; parent guard process restores the original phone UI byte-for-byte on exit or crash.
  - **Touchscreen (`/dev/input/touchscreen0`):** Native parser for Cisco's factory-calibrated 20-byte `TsSample` driver packets (`640×480`) for menu navigation, options, and touch-friendly games (*Minesweeper*, *Chess*, *Cable Chaos*, *Helpdesk*, *Echo 123*) — without cluttered on-screen overlay buttons.
  - **Hardware Volume & Mute Keys:** Physical Volume Up (`0x021e`), Volume Down (`0x021f`), and Microphone Mute (`0x022a`) work live across Arcade, GBC, and DOOM with `/tmp/arcade.vol` state sync.
  - **Real Phone LEDs (`/dev/led1`):** Red Microphone Mute LED (`led 30`), MWI flash (`led 33`) on win/high score, and Line LED (`led 9`) for win/game-over/turbo feedback.
  - **Handset Boss-Key (`/dev/input/hookswitch0`):** Lifting the handset automatically pauses running Arcade & GBC games; replacing it resumes.
  - **Local Loopback Audio:** 8 kHz G.711 µ-Law RTP audio streamed locally to `127.0.0.1:20480` via Cisco's native `RTPRx` XML trigger.

![Sample Games](docs/games.png)

## Unified Two-Handed Controls

Left hand on the physical **D-Pad**, right hand on the **numeric keypad**:

| Key | Arcade & Built-in Games | Options (`#`) | Game Boy / GBC | DOOM (v3 patch) |
|---|---|---|---|---|
| **D-Pad** | Move / Navigate | Up/Down: Row, Left/Right: Value | D-Pad | Move / Turn |
| **OK** | Primary Action / Start | Activate / Cycle | **A** | Enter |
| **Back** (next to D-Pad) | Secondary Action (Flag / Undo / Cancel / Nova / Hyperspace) / Resume Pause / Back in submenus | Back to Lobby | **B** | **ESC** (Menu) |
| **6 / 5** | `5` = Primary Action | – | **A** | **Fire** |
| **4** | Left (keypad) | Value − | **B** | **Use / Door** |
| **9** | Drop / Restart (game-specific) | – | **Start** | **Run** |
| **7** | Secondary Action (alt to Back) | – | **Select** | **Automap** |
| **1 / 3** | Menu shortcut | – | `1` = Load State, `3` = Turbo | Weapon Prev / Next (`2` = Shotgun, `8` = Rocket) |
| **#** | Pause / Open Options | Close | **Save State** (+ SRAM) | Use / Door |
| **`*` / Red Handset** | `*` = Back to Lobby, Red = Quit Arcade | Close | Save & Return to Arcade | Clean exit to Arcade |
| **0** | Toggle FPS counter | – | Toggle FPS counter | Toggle FPS counter |
| **Vol+ / Vol− / Mute** | Live volume + red Mute LED | Live volume + Mute LED | Live volume + Mute LED | Live volume + Mute LED |

## Building from Source

Requires `arm-linux-gnueabi-gcc` (tested with GCC 14), an unpacked Debian `armel` `musl-dev` sysroot (`MUSL_ROOT`), `qemu-arm` (`arm1136`), and Python 3.

```sh
# Build, verify reproducibility, and run all ARM1136 QEMU tests for Cisco Arcade
MUSL_ROOT=/path/to/armel-musl-sysroot bash tools/build.sh

# Build, verify reproducibility, and run ARM1136 QEMU tests for the GBC emulator
MUSL_ROOT=/path/to/armel-musl-sysroot bash tools/build_gbc.sh
```

Both scripts build each binary twice and assert byte-identical output, verify `Tag_CPU_arch: v6`, `-mno-unaligned-access`, and full static linking (`musl`), and execute automated unit + QEMU ARM1136 tests.

## Deploying to a CP-9971

> **Prerequisite:** Shell access to your own CP-9971 running a compatible firmware (tested on `sip9971.9-2-1`, Linux `2.6.18_pro500`, `/mnt/flash2` writable).

1. Copy the compiled binaries to the phone:
   - `dist/arcade` + `deploy/run-xml` → `/mnt/flash2/arcade/` (`chmod 755`)
   - `dist/gbc` → `/mnt/flash2/gb/` (`chmod 755`)
   - Optional: place your own `.gb`/`.gbc`/`.gbc.xz` ROMs in `/mnt/flash2/gb/` (up to 8 ROMs are auto-discovered).
2. Install the loopback `xinetd` service:
   - Copy `deploy/arcade.xinetd` to `/usr/local/etc/arcade` (binds strictly to `127.0.0.1:8096`).
3. Add the Applications menu entry from `deploy/sep-snippet.xml` to your phone's `SEP<MAC>.cnf.xml` (`http://127.0.0.1:8096/hub`).
4. Launch via **Applications → Cisco Arcade** on the phone.

## Licensing & Credits

- **Cisco Arcade** (`src/`, `tests/`, `tools/`, `deploy/`, `doom-patch/`): **MIT License** — see [LICENSE](LICENSE).
- **Game Boy / GBC Emulator** (`gbc/core/`, `gbc/cp9971_sys.c`): Based on **gnuboy**, licensed under **GPL-2.0** — see [gbc/core/COPYING](gbc/core/COPYING).
- **XZ Decompressor** (`gbc/core/xz/`): **XZ Embedded** by Lasse Collin — Public Domain.
- Hardware reference & inspiration: [dennishilk/cisco9951-doom](https://github.com/dennishilk/cisco9951-doom) and [Cisco Unified IP Phone Services Application Development Notes](https://www.cisco.com/en/US/docs/voice_ip_comm/cuipph/all_models/xsi/9_1_1/xsidevguide911.pdf#page=73).
