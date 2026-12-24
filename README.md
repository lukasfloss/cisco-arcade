# CP-9971 IP-Phone Arcade

> **Disclaimer:** Unofficial community hobby project. Not affiliated with, endorsed by, or connected to Cisco Systems, Inc., Nintendo Co., Ltd., or id Software LLC (DOOM). All trademarks belong to their respective owners. No copyrighted ROMs or WAD files are included in this repository.

A standalone, **100% offline native gaming console** for **Cisco CP-9971** IP phones (ARMv6, Linux `2.6.18`, 640×480 32-bit framebuffer). Everything compiles into two tiny, statically linked musl ARMv6 binaries (`~198 KiB` for the Arcade + 18 built-in games, `~200 KiB` for the optional Game Boy / Game Boy Color emulator) with zero external server or VM required at runtime.

![CP-9971 IP-Phone Arcade Main Menu](docs/menu.png)

## Features

- **18 Built-in Native C11 Games** packed into a single ~198 KiB static ARMv6 binary (no external assets, procedural graphics & synthesized sound):
  - **Arcade & Action:** *Kabelwurm* (Snake), *Puls Duell* (Pong), *Farbfunk* (Falling Color Blocks), *Prisma* (Breakout), *Nova Wache* (Space Shooter), *Mampfer* (Pac-Man style), *Fluss-Sprint* (Frogger style), *Turbo-Spur* (OutRun-style Racer), *Raumfels* (Asteroids style)
  - **Puzzle & Strategy:** *Minenfeld* (Minesweeper), *Fusion* (2048), *Echo 123* (DTMF Memory), *Lagermeister* (Sokoban, 12 levels), *Mini-Schach* (8×8 Chess with native 2-ply Alpha-Beta CPU)
  - **Homelab / IT Specials:** *Cable Chaos* (6×6 network pipe puzzle), *Packet Loss* (firewall maze), *Helpdesk* (9-rack SLA panic), *Serverraum* (3D Raycaster)
- **Dynamic Game Boy / Game Boy Color Launcher (`gbc/`):**
  - Drop up to **8** user-supplied `.gb`, `.gbc`, `.gb.xz`, `.gbc.xz`, `.gb.gz`, or `.gbc.gz` regular files (filename `< 64` bytes) into `/mnt/flash2/gb/` and CP-9971 Arcade automatically discovers them in alphabetical order on Page 1.
  - Built on **gnuboy** (GPL-2.0) + **XZ Embedded** with 3× integer scaling (`480×432` centered in `640×480`), clean dark borders without on-screen overlay buttons, dirty-row rendering, light auto-frameskip, CGB H-Blank HDMA & MBC5 bank-0 fixes, atomic `.sav`/`.rtc` persistence, collision-safe save naming, and PackBits-RLE quick save states (`.st`).
- **Optional Local Freedoom Handoff (Tile 1):**
  - Tile 1 cleanly hands off `/dev/fb1`, `/dev/input/keypad0`, and audio to an optional local Freedoom launcher listening on `127.0.0.1:8095` (`/music`, `/sound`, `/silent` + lock file `/mnt/flash2/freedoom/guard`, options written to `/tmp/cp9971-arcade/doom-opts`).
  - No Freedoom launcher, binary, or WAD is bundled here; without it, Tile 1 shows a friendly error dialog and all 18 built-in games plus the GBC emulator work completely standalone.
- **Native CP-9971 Hardware Integration:**
  - **Framebuffer (`/dev/fb1`):** 640×480×32 full-frame repaint prevents phone UI bleed-through; parent guard process restores the original phone UI byte-for-byte on exit or crash.
  - **Touchscreen (`/dev/input/touchscreen0`):** Native parser for the phone's factory-calibrated 20-byte `TsSample` driver packets (`640×480`) for menu navigation, options, and touch-friendly games (*Minesweeper*, *Chess*, *Cable Chaos*, *Helpdesk*, *Echo 123*) — without cluttered on-screen overlay buttons.
  - **Hardware Volume & Mute Keys:** Physical Volume Up (`0x021e`), Volume Down (`0x021f`), and Microphone Mute (`0x022a`) work live across Arcade and GBC, syncing volume through a `0700`-protected `/tmp/cp9971-arcade/arcade.vol` (skipped in `/silent` mode so silent launches never overwrite saved volume).
  - **Real Phone LEDs (`/dev/led1`):** Red Microphone Mute LED (`led 30`), MWI flash (`led 33`) on new high score, and Line LED (`led 9`) for win, game-over, and GBC turbo feedback.
  - **Handset Boss-Key (`/dev/input/hookswitch0`):** Lifting the handset automatically pauses running Arcade & GBC games; replacing it resumes.
  - **Local Loopback Audio:** 8 kHz G.711 µ-Law RTP audio streamed locally to `127.0.0.1:20480` via the phone's native `RTPRx` XML trigger.

![Sample Games](docs/games.png)

## Unified Two-Handed Controls

Left hand on the physical **D-Pad**, right hand on the **numeric keypad**:

| Key | Arcade & Built-in Games | Options (`#`) | Game Boy / GBC |
|---|---|---|---|
| **D-Pad** | Move / Navigate | Up/Down: Row, Left/Right: Value | D-Pad |
| **OK** | Primary Action / Start | Activate / Cycle | **A** |
| **Back** (next to D-Pad) | Secondary Action (Flag / Undo / Cancel / Nova / Hyperspace) / Resume Pause / Back in submenus | Back to Lobby | **B** |
| **6 / 5** | `5` = Primary Action | `6` = Value +, `5` = Activate | **A** |
| **4** | Left (keypad) | Value − | **B** |
| **2 / 8** | Up / Down (keypad) | Row Up / Down | – |
| **9** | Drop / Restart (game-specific) | – | **Start** |
| **7** | Secondary Action (alt to Back) | – | **Select** |
| **1 / 3** | Menu shortcut | – | `1` = Load State, `3` = Turbo |
| **#** | Pause / Open Options | Back to Lobby | **Save State** (+ SRAM) |
| **`*`** | Back to Lobby (in Lobby: Quit) | Back to Lobby | Save & Return to Arcade |
| **Red Handset** | Quit Arcade completely | Quit Arcade completely | Save & Return to Arcade |
| **0** | Toggle FPS counter | Toggle FPS counter | Toggle FPS counter |
| **Vol+ / Vol− / Mute** | Live volume + red Mute LED | Live volume + Mute LED | Live volume + Mute LED |

## Building from Source

Requires Bash, GNU `tar`, `gzip`, `arm-linux-gnueabi-gcc` & `arm-linux-gnueabi-binutils` (tested with GCC 14), an unpacked Debian `armel` `musl-dev` sysroot (`MUSL_ROOT`), `qemu-arm` (`arm1136`), and Python 3 (with stdlib `lzma`). Integration tests bind loopback TCP `127.0.0.1:8095`, an ephemeral local TCP port, and UDP `127.0.0.1:20480`.

```sh
# Build, verify reproducibility, and run all ARM1136 QEMU tests for CP-9971 Arcade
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
   - Optional: place up to 8 of your own `.gb`/`.gbc`/`.gbc.xz` regular ROM files (`< 64` bytes filename) in `/mnt/flash2/gb/`.
2. Install the loopback `xinetd` service:
   - Copy `deploy/arcade.xinetd` to `/usr/local/etc/arcade` (binds strictly to `127.0.0.1:8096`).
3. Add the Applications menu entry from `deploy/sep-snippet.xml` to your phone's `SEP<MAC>.cnf.xml` (`http://127.0.0.1:8096/hub`).
4. Launch via **Applications → CP-9971 Arcade** on the phone.

## Licensing & Credits

- **CP-9971 IP-Phone Arcade** (`src/`, `tests/`, `tools/`, `deploy/`, `docs/`, `gbc/test_gbc.py`): **MIT License** — see [LICENSE](LICENSE).
- **Game Boy / GBC Emulator** (`gbc/core/`, `gbc/cp9971_sys.c`): Derived from [rofl0r/gnuboy](https://github.com/rofl0r/gnuboy), licensed under **GPL-2.0-only** — see [gbc/core/COPYING](gbc/core/COPYING). If you distribute compiled `gbc` binaries, you must include the GPL-2.0 license text (`dist/GBC-GPL-2.0.txt`) and provide corresponding complete source code.
  - Bundled inside `gbc/core/`: `miniz` by Rich Geldreich (MIT / Public Domain) and `inflate.c` (Public Domain).
- **XZ Decompressor** (`gbc/core/xz/`): **XZ Embedded** by Lasse Collin and Igor Pavlov — Public Domain.
- Hardware reference & inspiration: [dennishilk/cisco9951-doom](https://github.com/dennishilk/cisco9951-doom) and [Cisco Unified IP Phone Services Application Development Notes](https://www.cisco.com/en/US/docs/voice_ip_comm/cuipph/all_models/xsi/9_1_1/xsidevguide911.pdf#page=73).
