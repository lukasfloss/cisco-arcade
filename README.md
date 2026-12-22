# Cisco Arcade

Eigenständige, offline spielbare Sammlung für den Cisco CP-9971. Alle acht Spiele stecken im selben statischen ARMv6-Programm. Die Grafik entsteht im Programm, alle Töne kommen aus zwei Oszillatoren. Auf dem Telefon braucht es weder Spieldaten aus Freedoom noch einen Emulator, einen externen Server oder einen Internetzugang.

**Stand vom 22.12.2026** – Die Zielversion ist für das CP-9971 gebaut. Die Tests laufen mit einem ARM1136-Prozessor in QEMU und simulierten Geräten. Der echte Telefonbildschirm, die Tasten, der Menüeintrag und die Lautsprecherausgabe warten auf den Hardwaretest. Am bestehenden Freedoom-Paket ändert sich nichts.

## Spielen

Mit dem Steuerkreuz oder **2, 4, 6 und 8** navigieren. Mit **5** oder der mittleren Taste starten. **#** öffnet im Hauptmenü die Einstellungen und pausiert im Spiel. **0** schaltet die FPS-Anzeige um. **Stern** oder **Zurück** bricht die Partie ab und geht ins Menü. Im Hauptmenü verlässt dieselbe Taste die Arcade. **Rot auflegen** beendet das Programm sofort.

| Spiel | So geht es |
| --- | --- |
| Kabelwurm | Mit 2/4/6/8 lenken, 5 für Turbo halten. Sammle 32 Pakete. Jedes fünfte bringt sechs Sekunden lang dreifache Punkte. |
| Puls Duell | Mit 2/8 das Paddel bewegen, mit 5 aufschlagen. Das goldene Tor beschleunigt den Ball. Wer zuerst fünf Tore erzielt, gewinnt. |
| Farbfunk | Mit 4/6 schieben und mit 2 oder 5 drehen. 8 beschleunigt, 9 lässt sofort fallen. Vier zusammenhängende Steine gleicher Farbe lösen sich auf. Bilde Ketten und räume 128 Steine ab. |
| Minenfeld | Mit 5 öffnen und mit 7 oder 9 markieren. Das erste Feld und seine Nachbarn bleiben frei. Auf einer Zahl öffnet 5 die Nachbarfelder, falls die Zahl der Flaggen stimmt. Eine falsch platzierte Flagge kann dabei die Runde kosten. |
| Fusion | Schiebe Zahlen mit 2/4/6/8 zusammen, bis du 2048 erreichst. 7 nimmt einmal pro Spiel einen Zug zurück. Zwei Fusionen laden die nächste Kachel auf 4, drei oder mehr auf 8. |
| Echo 123 | Warte auf TIPPE und wiederhole die Ziffernfolge mit 1 bis 9. Die zwölf Runden lassen sich auch allein mit dem Leuchtsignal spielen. |
| Prisma | Mit 5 starten und mit 4/6 bewegen. Räume drei Felder ab. Fange Boni für ein breiteres Paddel oder einen einmaligen Schutzboden. |
| Nova Wache | Mit 2/4/6/8 fliegen und 5 zum Feuern halten. Nach sechs Treffern löscht 7 gegnerische Schüsse und gibt kurz Schutz. Überstehe sechs Wellen. |

**Rekorde** zählen für abgeschlossene Partien. 5 startet nach dem Ergebnis erneut. In den Einstellungen wählt 4/6 die Lautstärke von aus bis Stufe 4. Rekorde und Optionen benötigen zusammen 48 Byte in `arcade.sav` im Arbeitsverzeichnis. Bei einer Änderung wird die Datei atomar ersetzt. Abgebrochene Partien werden verworfen. Ein Speicherschreibfehler wird angezeigt.

## Zielprogramm

Das Archiv enthält `arcade`, die Anleitung, die musl-Lizenzhinweise und Prüfsummen. Der normale Programmstart ist stumm. Der lokale Launcher muss ein eigenes beschreibbares Arbeitsverzeichnis und autorisierten Zugriff auf das 640 × 480 große 32-Bit-Display und den Raven-Ziffernblock bereitstellen. Die Anwendung prüft das Bildformat, sperrt das Tastenfeld exklusiv und sichert das vorherige Bild in einem Elternprozess. Die Spielschleife rechnet mit 50 Schritten pro Sekunde, zeichnet regulär jeden zweiten Schritt und zusätzlich bei Eingaben. Die FPS-Anzeige misst Zeichendurchläufe.

Für einen vorhandenen lokalen Telefon-Launcher bietet `--xml` eine optionale HTTP-Antwort über eine bereits angenommene Loopback-Verbindung an. Die Einstiegsadresse ist `http://127.0.0.1:8096/launch`. Die Menüpunkte sind „Mit Ton“, „Ohne Ton“ und „Ton stoppen“. Für `--sound` muss der lokale Audioempfänger bereits aktiv sein. Die Audioausgabe verwendet ausschließlich Loopback, UDP 20480 und G.711 µ-Law mit 8 kHz in 20-ms-Paketen. Der Empfänger lässt sich über „Ton stoppen“ beenden. Das Programm öffnet selbst keinen eingehenden Netzwerkport. Ein Launcher und ein Eintrag im Telefonmenü werden durch das Archiv nicht eingerichtet.

## Aus dem Quellcode bauen

Die Entwicklungsumgebung benötigt Bash, GNU tar, gzip, Python 3, Node.js für die Bildausgabe, den Debian-Crosscompiler `gcc-arm-linux-gnueabi`, passende binutils, `qemu-arm` und ein entpacktes `musl-dev` für Debian armel. Getestet mit GCC 14 und musl 1.2.5. Im Projektverzeichnis ausführen, wobei MUSL_ROOT auf das Verzeichnis oberhalb von usr zeigt.

```sh
MUSL_ROOT=/pfad/zum/armel-sysroot bash tools/build.sh
(cd dist && sha256sum -c SHA256SUMS)
```

Der Build erzeugt zwei identische Zielprogramme, prüft CPU-Attribute und statische Bindung, führt die Tests aus und schreibt das Archiv und die Bildschirmabzüge nach `dist/`. Für die Integrationstests müssen lokale TCP-Sockets und UDP 20480 auf dem Testrechner frei sein. Die Tests verwenden ausschließlich 127.0.0.1. Die Dateiversion für die Tests tauscht Framebuffer, Gerätegrößenprüfung und Tastaturzugriff gegen eine Datei, eine FIFO und eine Dateisperre aus. Produktionsprogramme greifen auf keine Testdateien zu.

## Referenzen

- Die [Raven-Tastenbelegung des CP-9951](https://github.com/dennishilk/cisco9951-doom/blob/HEAD/docs/keypad-reverse-engineering.md) diente zum Abgleich mit den Eingabedaten des CP-9971.
- [Cisco Unified IP Phone Services Application Development Notes](https://www.cisco.com/en/US/docs/voice_ip_comm/cuipph/all_models/xsi/9_1_1/xsidevguide911.pdf#page=73) beschreibt den RTP-Empfänger.
- Privates Hobbyprojekt ohne Verbindung zum Hersteller.
