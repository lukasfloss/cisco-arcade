# Optional DOOM (Freedoom) Patch for CP-9971

This folder contains the optional patch applied on top of [dennishilk/cisco9951-doom](https://github.com/dennishilk/cisco9951-doom) (`doomgeneric`) to optimize rendering and unify controls on the Cisco CP-9971:

- **`video.patch`** + **`phone_video.h`**:
  - Direct indexed 320×200 → 640×400 2× framebuffer blitter (`DG_DrawIndexed`) with periodic black margin refresh.
  - Top-left FPS counter (`x = 8..138`, clear of Cisco's top-right loading spinner), toggled with `0`.
  - Unified two-handed controls (`D-Pad` = move/turn, `6`/`5` = Fire, `4`/`#` = Use/Door, `9` = Run, `7` = Automap, `1`/`3` = cyclic weapon switch, `2` = Shotgun, `8` = Rocket Launcher, `Back` = ESC, `OK` = Enter, `*` / Red Handset = clean exit back to Cisco Arcade).
  - Live hardware Volume+/Volume-/Mute forwarding over `fd 9` (`op=5`) to the local audio mixer.
- **`play-local`**:
  - Session launcher script that extracts `game.gz` and `freedoom2.wad.gz` into `/tmp` RAM and persists `doomsav*.dsg` savegames back to `/mnt/flash2/freedoom/saves/` (keeping at least 250 KiB of free flash headroom).

No WAD files or precompiled binaries are included; obtain the Free/Open-Source [Freedoom](https://freedoom.github.io/) WAD separately.
