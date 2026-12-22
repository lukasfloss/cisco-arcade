# Cisco Arcade

Eine gemeinsame Startseite für das Cisco CP-9971. Alle neun Kacheln sind gleichzeitig sichtbar. Die acht Arcade-Spiele, ihre Grafik und ihre Klänge stecken im statischen ARMv6-Programm. Kachel 1 startet die vorhandene lokale Freedoom-Installation. Die Arcade funktioniert auch ohne Freedoom. Zum Spielen sind weder Internetzugang noch VM nötig.

**Stand vom 22.12.2026** – Die Zielversion ist für das CP-9971 gebaut. Die Tests laufen mit einem ARM1136-Prozessor in QEMU und simulierten Geräten. Der echte Telefonbildschirm, die Tasten, der Menüeintrag und die Lautsprecherausgabe warten auf den Hardwaretest. Am bestehenden Freedoom-Paket ändert sich nichts.

## Spielen

Drücke im Startmenü **1 bis 9** für einen Direktstart. Die Kacheln sind wie der Ziffernblock angeordnet. Alternativ mit dem **Steuerkreuz** auswählen und mit der **mittleren Taste (OK)** bestätigen. Die **5** startet hier immer Minenfeld.

In der Arcade öffnet **#** die Einstellungen oder pausiert das laufende Arcade-Spiel. **0** schaltet die FPS-Anzeige um. **Stern** oder **Zurück** bricht die Partie ab und führt zur Auswahl. Im Hauptmenü verlässt dieselbe Taste die Arcade. **Rot auflegen** beendet die Arcade. Während Freedoom läuft, gelten dessen eigene Tasten. Die rote Taste beendet dann Freedoom und bringt die Spieleauswahl zurück.

| Taste | Spiel | So geht es |
| --- | --- | --- |
| 1 | Freedoom | Start dauert etwa 25 Sekunden. Mit der roten Auflegen-Taste zurück zur Spieleauswahl. |
| 2 | Kabelwurm | Mit 2/4/6/8 lenken, 5 für Turbo halten. Sammle 32 Pakete. Jedes fünfte bringt sechs Sekunden lang dreifache Punkte. |
| 3 | Puls Duell | Mit 2/8 das Paddel bewegen, mit 5 aufschlagen. Das goldene Tor beschleunigt den Ball. Wer zuerst fünf Tore erzielt, gewinnt. |
| 4 | Farbfunk | Mit 4/6 schieben und mit 2 oder 5 drehen. 8 beschleunigt, 9 lässt sofort fallen. Vier zusammenhängende Steine gleicher Farbe lösen sich auf. Bilde Ketten und räume 128 Steine ab. |
| 5 | Minenfeld | Mit 5 öffnen und mit 7 oder 9 markieren. Das erste Feld und seine Nachbarn bleiben frei. Auf einer Zahl öffnet 5 die Nachbarfelder, falls die Zahl der Flaggen stimmt. Eine falsch platzierte Flagge kann dabei die Runde kosten. |
| 6 | Fusion | Schiebe Zahlen mit 2/4/6/8 zusammen, bis du 2048 erreichst. 7 nimmt einmal pro Spiel einen Zug zurück. Zwei Fusionen laden die nächste Kachel auf 4, drei oder mehr auf 8. |
| 7 | Echo 123 | Warte auf TIPPE und wiederhole die Ziffernfolge mit 1 bis 9. Die zwölf Runden lassen sich auch allein mit dem Leuchtsignal spielen. |
| 8 | Prisma | Mit 5 starten und mit 4/6 bewegen. Räume drei Felder ab. Fange Boni für ein breiteres Paddel oder einen einmaligen Schutzboden. |
| 9 | Nova Wache | Mit 2/4/6/8 fliegen und 5 zum Feuern halten. Nach sechs Treffern löscht 7 gegnerische Schüsse und gibt kurz Schutz. Überstehe sechs Wellen. |

**Ton** lässt sich im Menü über **#** einstellen. 4/6 ändern die Lautstärke der Arcade-Spiele. 2/8 wählen für Freedoom zwischen Musik mit Effekten, nur Effekten oder stumm. Bei Arcade-Lautstärke 0 oder einem Start ohne Ton bleibt auch Freedoom stumm. 5 schließt die Einstellungen.

**Rekorde** zählen für abgeschlossene Arcade-Partien. 5 startet nach dem Ergebnis erneut. Rekorde und Optionen benötigen zusammen 48 Byte in `arcade.sav` im Arbeitsverzeichnis. Bei einer Änderung wird die Datei atomar ersetzt. Abgebrochene Partien werden verworfen. Ein Speicherschreibfehler wird angezeigt. Die Arcade liest die Rekorde der ersten Version. Vor einem Wechsel zurück die Datei sichern, da die erste Version den erweiterten Datensatz für die Freedoom-Tonwahl nicht lesen kann.

## Zielprogramm

Das Archiv enthält `arcade`, die Anleitung, die musl-Lizenzhinweise und Prüfsummen. Der normale Programmstart ist stumm. Der lokale Launcher muss ein eigenes beschreibbares Arbeitsverzeichnis und autorisierten Zugriff auf das 640 × 480 große 32-Bit-Display und den Raven-Ziffernblock bereitstellen. Die Anwendung prüft das Bildformat, sperrt das Tastenfeld exklusiv und sichert das vorherige Bild in einem Elternprozess. Die Spielschleife rechnet mit 50 Schritten pro Sekunde, zeichnet regulär jeden zweiten Schritt und zusätzlich bei Eingaben. Die FPS-Anzeige misst Zeichendurchläufe.

Für einen vorhandenen lokalen Telefon-Launcher bietet `--xml` eine optionale HTTP-Antwort über eine bereits angenommene Loopback-Verbindung an. Mit `http://127.0.0.1:8096/hub` öffnet sich die Spieleauswahl direkt mit Ton. `/silent` startet direkt ohne Ton. `/launch` bietet weiterhin die Auswahl „Mit Ton“, „Ohne Ton“ und „Ton stoppen“. Für `--sound` muss der lokale Audioempfänger bereits aktiv sein. Die Audioausgabe verwendet ausschließlich Loopback, UDP 20480 und G.711 µ-Law mit 8 kHz in 20-ms-Paketen. Der Empfänger lässt sich über „Ton stoppen“ beenden. Das Programm öffnet selbst keinen eingehenden Netzwerkport. Ein Launcher und ein Eintrag im Telefonmenü werden durch das Archiv nicht eingerichtet.

**Freedoom** muss mit seinem kompatiblen Starter unter `127.0.0.1:8095` und der Datei `/mnt/flash2/freedoom/guard` bereits vorhanden sein. Das Archiv enthält keine Kopie des Spiels oder seiner WAD. Beim Start speichert die Arcade ihre Einstellungen und gibt die Tasten und den Ton frei. Bis zum Ende der Partie wartet sie ohne Zeitlimit auf die Freigabe durch den Starter. Danach zeichnet sie die Auswahl neu. Wenn der Starter fehlt, führt OK aus dem Hinweis zurück zu den acht eigenständigen Spielen.

## Aus dem Quellcode bauen

Die Entwicklungsumgebung benötigt Bash, GNU tar, gzip, Python 3, Node.js für die Bildausgabe, den Debian-Crosscompiler `gcc-arm-linux-gnueabi`, passende binutils, `qemu-arm` und ein entpacktes `musl-dev` für Debian armel. Getestet mit GCC 14 und musl 1.2.5. Im Projektverzeichnis ausführen, wobei MUSL_ROOT auf das Verzeichnis oberhalb von usr zeigt.

```sh
MUSL_ROOT=/pfad/zum/armel-sysroot bash tools/build.sh
(cd dist && sha256sum -c SHA256SUMS)
```

Der Build erzeugt zwei identische Zielprogramme, prüft CPU-Attribute und statische Bindung, führt die Tests aus und schreibt das Archiv und die Bildschirmabzüge nach `dist/`. Für die Integrationstests müssen ein freier lokaler TCP-Port für die XML-Tests sowie TCP 8095 und UDP 20480 auf dem Testrechner frei sein. Die Tests verwenden ausschließlich 127.0.0.1. Die Dateiversion für die Tests tauscht Framebuffer, Gerätegrößenprüfung und Tastaturzugriff gegen eine Datei, eine FIFO und eine Dateisperre aus. Produktionsprogramme greifen auf keine Testdateien zu. Der Test für den Spielwechsel verwendet standardmäßig einen nachgebildeten Starter. Optional kann `FREEDOOM_FIXTURE` auf den absoluten Pfad eines für `APPDIR="."` gebauten ARM-Starters zeigen. Auch in diesem Test ersetzt ein kurzes Testprogramm die eigentliche Freedoom-Partie.

## Referenzen

- Die [Raven-Tastenbelegung des CP-9951](https://github.com/dennishilk/cisco9951-doom/blob/HEAD/docs/keypad-reverse-engineering.md) diente zum Abgleich mit den Eingabedaten des CP-9971.
- [Cisco Unified IP Phone Services Application Development Notes](https://www.cisco.com/en/US/docs/voice_ip_comm/cuipph/all_models/xsi/9_1_1/xsidevguide911.pdf#page=73) beschreibt den RTP-Empfänger.
- Privates Hobbyprojekt ohne Verbindung zum Hersteller.
