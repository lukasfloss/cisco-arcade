# Cisco Arcade

Eine vollständig offline laufende Spielekonsole für das **Cisco CP-9971** (ARMv6, Linux `2.6.18`, 640 × 480 Display). Alle **24 Spiele** starten direkt aus einem gemeinsamen 3-Seiten-Vollbildmenü — ohne externe VM, ohne Server und ohne Internetzugang.

## Spieleübersicht (24 Titel auf 3 Seiten)

### Seite 1 — Highlights & Klassiker
| Taste | Spiel | Beschreibung |
|---|---|---|
| 1 | **DOOM** | Lokaler Freedoom-Port (v3) mit Level-/Skill-Auswahl, persistenten Saves (`.dsg`), Musik/Effekten und Live-Lautstärke |
| 2 | **POKEMON** | Game Boy Color (`pokemon.gbc.xz`) über integrierten `gnuboy`-Emulator inkl. SRAM (`.sav`), RTC (`.rtc`) & Save States (`.st`) |
| 3 | **MARIO DX** | Game Boy Color (`mario_dx.gbc.xz`) inkl. `.sav` & Save States |
| 4 | **MARIO LAND 2** | Game Boy (`mario_2.gb.xz`) inkl. `.sav` & Save States |
| 5 | **PINBALL 3D** | Game Boy Color (`pinball.gbc.xz`) mit CGB-H-Blank-HDMA- & MBC5-Fix |
| 6 | **TETRIS DX** | Game Boy Color (`tetris.gbc.xz`) inkl. `.sav` & Save States |
| 7 | **KABELWURM** | Snake mit Turbo-Boost und Bonuspaketen |
| 8 | **PULS DUELL** | Tischtennis gegen die CPU bis fünf Tore |
| 9 | **FARBFUNK** | Fallende Farbblöcke mit Kettenreaktionen (Ziel: 128 Steine) |

### Seite 2 — Arcade & Klassiker
| Taste | Spiel | Beschreibung |
|---|---|---|
| 1 | **MINENFELD** | 14 Minen auf 11 × 9 Feldern (Tasten & Touch) |
| 2 | **FUSION** | 2048-Zahlenpuzzle mit einmaligem Undo |
| 3 | **ECHO 123** | DTMF-Ton- und Lichtfolgen nachspielen (Tasten & Touch) |
| 4 | **PRISMA** | Breakout mit Power-ups über drei Level |
| 5 | **NOVA WACHE** | Weltraum-Shooter über sechs Angriffswellen |
| 6 | **MAMPFER** | Pac-Man-Stil mit vier Power-Pillen und drei Leveln |
| 7 | **FLUSS-SPRINT** | Frogger-Stil über Fahrspuren und Baumstämme |
| 8 | **LAGERMEISTER** | Sokoban mit 12 Leveln, Undo und Neustart |
| 9 | **TURBO-SPUR** | OutRun-Style-Racer mit Nitro-Boost (3.000 m Ziel) |

### Seite 3 — Action, Schach & Homelab-Specials
| Taste | Spiel | Beschreibung |
|---|---|---|
| 1 | **RAUMFELS** | Asteroids-Stil mit Schub, Laser und Hyperspace |
| 2 | **MINI-SCHACH** | 8×8-Schach gegen native 2-Ply Alpha-Beta-CPU (Tasten & Touch) |
| 3 | **CABLE CHAOS** | 6×6-Netzwerk-Kabelpuzzle (Tasten & Touch) |
| 4 | **PACKET LOSS** | Netzwerkpaket an Firewalls vorbei zum Gateway steuern |
| 5 | **HELPDESK** | 9 Racks direkt auf 1–9 oder Touch: 30 IT-Tickets vor SLA-Ablauf lösen |
| 6 | **SERVERRAUM** | Eigener 3D-Raycaster: überhitzte Racks kühlen und Ausgang finden |

> **Hinweis:** ROM-Dateien (`.gb`/`.gbc`/`.xz`) und WAD-Dateien sind aus urheberrechtlichen Gründen nicht Bestandteil dieses Repositories.

## Vereinheitlichte Zweihand-Steuerung

Linke Hand auf dem **Steuerkreuz**, rechte Hand auf dem **Nummernblock**:

| Taste | Arcade / Spiele | Optionen (`#`) | Game Boy / GBC | DOOM v3 |
|---|---|---|---|---|
| **Steuerkreuz** | Bewegen / Navigieren | Hoch/Runter: Zeile, Links/Rechts: Wert | D-Pad | Bewegen / Drehen |
| **OK** | Hauptaktion / Start | Zeile auslösen / wechseln | **A** | Enter |
| **Zurück** (neben Kreuz) | Zweitaktion (Flagge, Undo, Abbruch, Nova, Hyperspace) / Pause weiter / Untermenü zurück | Zurück zur Lobby | **B** | **ESC** (Menü) |
| **6 / 5** | `5` = Hauptaktion | – | **A** | **Feuer** |
| **4** | Links (Nummernblock) | Wert − | **B** | **Benutzen / Tür** |
| **9** | Drop / Neustart (je Spiel) | – | **Start** | **Rennen** |
| **7** | Zweitaktion (alternativ zu Zurück) | – | **Select** | **Automap** |
| **1 / 3** | Direktwahl im Menü | – | `1` = Load State, `3` = Turbo | Waffe zurück / vor (`2` = Schrotflinte, `8` = Raketenwerfer) |
| **#** | Pause / Optionen | Schließen | **Save State** (+ SRAM) | Benutzen / Tür |
| **`*` / Roter Hörer** | `*` = zurück zur Lobby, Rot = Arcade beenden | Schließen | Speichern & Menü | Sauber zurück zur Arcade |
| **0** | FPS-Zähler an/aus | – | FPS-Zähler an/aus | FPS-Zähler an/aus |
| **Lauter / Leiser / Mute** | Live-Lautstärke + rote Mute-LED | Live-Lautstärke + Mute-LED | Live-Lautstärke + Mute-LED | Live-Lautstärke + Mute-LED |

## CP-9971 Hardware-Integration

- **Framebuffer (`/dev/fb1`):** 640 × 480 × 32-Bit mit Vollbild-Refresh gegen Durchblitzen der Cisco-Oberfläche; GBC rendert 3× skaliert (`480 × 432`) mit Dirty-Row-Updates und sauberem dunklem Rahmen.
- **Eingabe (`/dev/input/keypad0`):** Exklusiver Zugriff (`EVIOCGRAB`), geordnete Event-Queue, Hardware-Lautstärke (`0x021e`/`0x021f`) und Mikrofon-Mute (`0x022a`).
- **Touchscreen (`/dev/input/touchscreen0`):** Direktes Auslesen von Ciscos werkskalibrierten 20-Byte-`TsSample`-Paketen (`640 × 480`) für Menü, Optionen, Minenfeld, Mini-Schach, Cable Chaos, Helpdesk und Echo 123 — ohne aufgemalte Overlay-Buttons.
- **Audio:** 8 kHz G.711 µ-Law in 20-ms-RTP-Paketen über Loopback (`127.0.0.1:20480`) mit Volume-Sync (`/tmp/arcade.vol`) über Arcade, GBC und DOOM hinweg.
- **LEDs (`/dev/led1`):** Rote Mikrofon-Mute-LED (`30`), MWI-Flash (`33`) bei Sieg/Rekord sowie Line-LED (`9`) bei Sieg, Game Over und GBC-Turbo.
- **Hörer-Boss-Key (`/dev/input/hookswitch0`):** Abnehmen des Hörers pausiert laufende Arcade- und GBC-Spiele automatisch; Auflegen setzt fort.
- **Persistenz:** Atomare Saves über `fsync` + `rename` — `arcade.sav` (`CA04`, 88 Byte, abwärtskompatibel zu `CA01`–`CA03`), GBC `.sav`/`.rtc` + PackBits-RLE-Save-States (`.st`).

## Aus dem Quellcode bauen

Benötigt werden `arm-linux-gnueabi-gcc` (getestet mit GCC 14), ein entpacktes Debian-`armel` `musl-dev`-Sysroot (`MUSL_ROOT`), `qemu-arm` (`arm1136`), Python 3 und Node.js (optional für Screenshots).

### Cisco Arcade (`arcade`)
```sh
MUSL_ROOT=/pfad/zum/armel-sysroot bash tools/build.sh
```
Wichtige Compiler-Flags für das CP-9971 (`ARMv6`, Linux `2.6.18`): `-mcpu=arm1136j-s -marm -mfloat-abi=soft -mno-unaligned-access -static -no-pie`.

### Game Boy / GBC Emulator (`gbc`)
```sh
# Statischer ARMv6-Build mit musl-gcc.specs, -DIS_LITTLE_ENDIAN und -mno-unaligned-access
arm-linux-gnueabi-gcc -specs=/pfad/zu/musl.specs -DIS_LITTLE_ENDIAN \
  -mcpu=arm1136j-s -marm -mfloat-abi=soft -mno-unaligned-access -O2 \
  -ffunction-sections -fdata-sections -fno-common \
  -Igbc/core -Igbc/core/xz -static -no-pie -Wl,--gc-sections,--build-id=none -s \
  gbc/cp9971_sys.c gbc/core/*.c gbc/core/xz/*.c -o dist/gbc

# End-to-End-Test auf ARM1136 (inkl. .gbc.xz, CGB-Farben, 32 KiB SRAM + RTC)
python3 gbc/test_gbc.py dist/gbc
```

## Lizenzen & Referenzen

- Eigener Arcade-Quellcode (`src/`, `tests/`, `tools/`, `gbc/cp9971_sys.c`): Privates Hobbyprojekt ohne Verbindung zu Cisco.
- `gbc/core/` basiert auf **gnuboy** (GPLv2, siehe `gbc/core/COPYING`) und **XZ Embedded** (`gbc/core/xz/`, Public Domain).
- [Raven-Tastenbelegung des CP-9951](https://github.com/dennishilk/cisco9951-doom/blob/HEAD/docs/keypad-reverse-engineering.md)
- [Cisco Unified IP Phone Services Application Development Notes](https://www.cisco.com/en/US/docs/voice_ip_comm/cuipph/all_models/xsi/9_1_1/xsidevguide911.pdf#page=73)
