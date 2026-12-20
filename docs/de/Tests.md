# Deutsche Lokalisierung · Änderungen und Testbericht

**20. Dezember 2026 · Revbyte · Entwicklungsstand ohne Installationsfreigabe**

Ausgangsstand auf `develop/de-localization` ist [6ad4195](https://github.com/fpfm4ryth6-afk/MINI-EntryNav2-JCW-Gauge-DE/commit/6ad41953056a854af9863dd8ca75b0e876296ed3). Dort waren die deutschen iDrive-Menütexte und Seitentitel bereits vorhanden. Die neuen Tests liefen lokal unter Linux. [Vorschau aller Seiten](README.md)

## Änderungen am Renderer

- [render.cpp](../../src/render.cpp) übernimmt die bereits empfangene iDrive-Sprache unter der vorhandenen Datensperre. Der Wert `1` aktiviert Deutsch. Die Sprache gehört zum Vergleich der letzten erfolgreichen Ausgabe jeder Seite. Eine fehlgeschlagene Übertragung wird erneut versucht. Ein Wechsel zwischen zwei anderen Sprachen löst allein keinen neuen Frame aus.
- [jcw_draw.hpp](../../src/jcw_draw.hpp) ergänzt die Sprache im internen Anzeigezustand. [jcw_draw.cpp](../../src/jcw_draw.cpp) berücksichtigt sie auch im Schlüssel für den statischen Hintergrund. Die Bewegungsspur der G-Kraft bleibt beim Sprachwechsel erhalten.
- [jcw_themes.cpp](../../src/jcw_themes.cpp) und der JCW-Ring verwenden deutsche Beschriftungen, Einheiten, Status- und Warntexte. Wo das Original zwei Sprachen nebeneinander zeigt, stehen im deutschen Layout Bezeichnung und Einheit bzw. Zusatzangabe. Lange Texte im Ring wurden gekürzt oder in einer kleineren vorhandenen Schriftgröße gesetzt. Die Textpuffer für zusammengesetzte Anzeigen wurden erweitert.
- [jcw_text.hpp](../../src/jcw_text.hpp) bündelt UTF-8-Dekodierung und Schriftzugriff. Das Dezimalkomma entsteht erst beim Zeichnen. Der Prozess behält seine Zahleneinstellungen. Die Originalatlanten bleiben unverändert. Zwei [Ergänzungstabellen](../../res/jcw-native/README.md) liefern 228 bzw. 80 zusätzliche Glyphen mit zusammen 52.419 Byte Pixeldaten.
- Die Makefiles berücksichtigen die Ergänzungstabellen und binden Tests, [Vorschauen](../../tests/jcw_preview.cpp), [Menüschema](../../toolchain/jcw_menu_preview.py) und [ARM-Prüfung](../../toolchain/jcw_arm.py) ein. Die deutsche, englische und chinesische Dokumentation weisen auf den Entwicklungsstand hin.

Die Änderungen betreffen keine CDS-Abonnements, Messwertberechnungen, Schwellenwerte, Speicherroutinen, Sichtbarkeitsregeln oder Absturzsperren. Der Vergleich mit dem Ausgangsstand ergab für die entsprechenden Quelldateien, die Originalatlanten, die OFL-Datei und die Verzeichnisse `plugin/` und `package/` keine Änderungen. Im Renderer sind die Messwertaufnahme, Geometrie, Farbverläufe und Zeitsteuerung erhalten.

## Ausgeführte Prüfungen

Verwendet wurden Linux x86-64, GCC 14.2.0, GNU readelf 2.44, Python 3.12.16, Pillow 13.0.0 für die Schriftgenerierung und Zig 0.17.1. Die Testdaten sind synthetisch.

| Prüfung | Ergebnis |
|---|---|
| `make check` nach sauberem Test-Build | Bestanden. Vier Python-Tests, Pixel-, Anzeigezustands-, Statistik- und CDS-Tests sowie Plugin-Lebenszyklus für die simulierten NBT-Evo- und EntryNav2-Umgebungen. Die OEM-Prüfung wurde separat als übersprungen gemeldet. |
| Sprachauswahl und Hintergrund | Alle 16 Ansichten wechseln zur deutschen Darstellung und zurück. Kalter und bereits gefüllter Hintergrundspeicher liefern für Deutsch dieselben Pixel. Bei der Umschaltung bleiben die 48 Messwertfelder und 30 Verlaufseinträge samt Gültigkeit gleich. |
| Simulierte iDrive-Ereignisse | Die Meldung `vehicle.language = 1` ändert die dekodierte PNG-Ausgabe auch bei konstanten Sensorwerten. Eine Fehlermeldung behält Deutsch bei. Der Wert `3` stellt das ursprüngliche Bild wieder her. Beim simulierten Wechsel zu CarPlay bzw. einer anderen App bleibt die Bildausgabe aus. |
| Deutsche Instrumente | 4 Designs × 4 Seiten × 6 Datenlagen ergeben 96 erfolgreich gerenderte Bilder ohne fehlende Glyphen oder chinesische Zeichen. Das größte native PNG war 389.397 Byte groß und blieb unter 1 MiB. |
| Zustände und Animationen | Geprüft wurden unter anderem fehlende Werte, Nullwerte, Standverbrauch, laufende Zeitmessung, Schaltwechsel, niedriger Tank- und Batteriestand, Lenkung, Verlaufslücken und das Ausblenden der G-Spur nach vier Sekunden. Der GT4-Warnbalken wurde jeweils knapp unter und an den bestehenden Grenzen für Öl und Kühlmittel geprüft. |
| `python3 tests/compare_jcw.py` | 96 von 96 unveränderten Sprachansichten waren im direkten RGBA-Vergleich pixelgleich mit `6ad4195`. Der Test baut beide Renderer mit demselben Compiler. |
| `make previews` und Schrifterzeugung | 16 PNG-Dateien und das SVG-Menüschema ließen sich identisch neu erzeugen. Beide Ergänzungstabellen waren nach erneuter Generierung bytegleich. |
| Installationsskripte und Absturzschutz | Die vorhandenen Skripttests für Linux und QNX bestanden in temporären Testverzeichnissen. Die simulierte EntryNav2-Absturzsperre verweigerte den vierten schnellen Start wie vorgesehen. |
| AddressSanitizer und UndefinedBehaviorSanitizer | Beide Renderprogramme liefen ohne gemeldeten Fehler durch. LeakSanitizer konnte unter der Prozessüberwachung nicht starten. Die separate Speicherprüfung erfolgte deshalb mit Valgrind (siehe unten). |
| `make arm-check` | 8 von 8 C++-Modulen für `arm-linux-gnueabihf.2.15` kompiliert. Für jede Objektdatei wurden ELF32, Little Endian, ARM, EABI5, Cortex-A15, NEON und die VFP-Registerübergabe bestätigt. |
| Schutz vor unvollständigem Build | `build` und `verify` ohne `--runtime` brachen erwartungsgemäß vor dem Linken ab. Die Prüfung hinterließ kein Installationspaket. |

Der frühere, separat abgelegte Pixeltest scheiterte schon bei `6ad4195` an der Annahme eines undurchsichtigen Hintergrunds. Er verwendete außerdem die frühere Ringmitte und eine veraltete Dauer der G-Spur. Der aktualisierte Test prüft die transparente Ausgabe, die aktuelle Ringmitte bei (542, 240) und vier Sekunden Ausblendzeit. Die alten PPM-Beispiele ersetzt die PNG-Vorschau. Die bekannte Compilerwarnung in `src/engine_data.cpp` zum Vergleich zweier Enum-Typen in einer statischen Prüfung bleibt bestehen.

## Wiederholen

```sh
make -C tests clean
make check
make previews
python3 tests/compare_jcw.py
make arm-check
```

Der Bildvergleich benötigt den Ausgangscommit in der lokalen Historie. Die [Schrifterzeugung](../../res/jcw-native/README.md) ist nur bei Änderungen am Zeichensatz nötig. Für die zusätzlichen Laufzeitprüfungen wurden die folgenden Befehle nach `make check` ausgeführt.

```sh
for test in jcw_draw_pixels jcw_preview; do
  g++ -std=gnu++98 -O1 -g -DJCW_CHECK_TEXT -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc \
    -o "tests/build/san-$test" "tests/$test.cpp" src/jcw_draw.cpp src/jcw_themes.cpp -lz
  ASAN_OPTIONS=detect_leaks=0 "tests/build/san-$test"
done
```

## Nachprüfung vom 20. Dezember 2026

Beim ersten Versuch mit Zig 0.17.1 und `-O2` war `NDEBUG` gesetzt. Dadurch übersprang der Compiler die Prüfbedingungen in `assert` und auch die darin enthaltenen Schreibaufrufe der Vorschau. Die erzeugten Dateien waren leer. Dieser Lauf zählt nicht als Nachweis. Die vorherigen Host-Tests mit GCC waren davon nicht betroffen.

Die beiden eigenständigen Renderprogramme aktivieren ihre Prüfbedingungen jetzt auch mit optimiertem Zig-Build. Die PNG-Ausgabe prüft Öffnen, Schreiben und Schließen unabhängig von `assert`. Ein fehlendes Zielverzeichnis löste im Negativtest den erwarteten Fehler aus. Der Produktivcode blieb gegenüber [a2cfb5f](https://github.com/fpfm4ryth6-afk/MINI-EntryNav2-JCW-Gauge-DE/commit/a2cfb5fdd95027616281b0676b16d3e13626c935) unverändert.

| Nachprüfung | Ergebnis |
|---|---|
| Host | `make check`, `make previews` und der Vergleich aller 96 Originalansichten bestanden erneut. Die OEM-Tests bleiben ausgenommen. |
| Valgrind Memcheck 3.24.0, Linux x86-64 | Der Pixeltest gab 11 von 11 Speicherblöcken frei, die Vorschautests 506 von 506. Beide Programme meldeten 0 Fehler und 0 verbleibende Bytes. Das Ergebnis gilt für diese Testläufe. |
| ARM-Emulation mit QEMU 10.0.13 | Der Pixeltest und die 96 deutschen Renderfälle bestanden auf einem emulierten Cortex-A15. Die 16 Vorschau-PNGs stimmten bytegenau mit den abgelegten Host-Bildern überein. |
| LLVM 19.1.7 | `llvm-ifs` erzeugte aus einer eigenen ARM-Testbibliothek eine ELF-Schnittstelle mit dem erwarteten exportierten Symbol. Es wurden keine BMW-Dateien verwendet. |

Für die Emulation wurden nur die beiden Testprogramme mit den Renderern statisch kompiliert. Verwendet wurden Zig 0.17.1, `-target arm-linux-musleabihf -mcpu=cortex_a15+neon -O2 -DJCW_CHECK_TEXT` und für die Vorschau zlib 1.3.1. Die Ausführung mit `qemu-arm -cpu cortex-a15` prüft den Renderer unabhängig von der BMW-Laufzeit. Das eigentliche Plugin benötigt weiterhin die oben genannte glibc-Zielumgebung.

Die Speicherprüfung lässt sich nach `make check` mit installiertem Valgrind wiederholen.

```sh
for test in jcw_draw_pixels jcw_preview; do
  valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all \
    --errors-for-leak-kinds=all --error-exitcode=11 "tests/build/$test" || exit 1
done
```

## Laufzeitarchiv lokal prüfen · 20. Dezember 2026

Der neue Befehl [`check-runtime`](../../README.de.md#vorhandenes-laufzeitarchiv-prüfen) arbeitet offline. Auch `build` und `verify` prüfen vor der Kompilierung die zehn benötigten Bibliotheken. Die Prüfung akzeptiert einen führenden Pfadteil `./`, weist doppelte Einträge und Verweise zurück und kontrolliert die ELF-Kennung, ARM, EABI5 und die Grenzen der Programmkopftabelle. Explizites Soft-Float wird abgelehnt. Fehlende Angaben zum Float-ABI bleiben für ältere Bibliotheken zulässig. Die Prüfung kann weder die Echtheit noch die vollständige Binärkompatibilität bestätigen.

| Prüfung unter Linux mit Python 3.12.16 | Ergebnis |
|---|---|
| [Sieben Tests](../../tests/jcw_runtime_test.py) mit künstlichen Dateiköpfen | Alle bestanden. Das Archiv blieb unverändert. Geprüft wurden auch die bytegenaue Übernahme in den temporären Build-Ordner sowie fehlende, doppelte, verlinkte, abgeschnittene, falsch formatierte und architekturfremde Eingaben. |
| Lokale ARM-Testbibliothek | Dieselbe selbst kompilierte Testbibliothek wurde unter allen zehn erwarteten Pfaden in ein temporäres Archiv gelegt. Die Vorprüfung bestand. Alle zehn Kopien stimmten bytegenau mit dem Testobjekt überein. |
| `make check` und `make arm-check` | Host-Tests einschließlich der 96 deutschen Renderfälle bestanden. Beide Prüfungen gegen die fehlenden Fahrzeugbibliotheken wurden übersprungen. 8 von 8 ARM-Objekten bestanden die Prüfung. |
| Schutz vor versehentlicher Aufnahme ins Repository | `git check-ignore` bestätigte die Regeln für `runtime.tar`, `runtime.tar.gz` und `runtime.tgz`. |

Es gab keinen Lauf unter Windows, mit einer Originalbibliothek oder am Fahrzeug. Für diese Änderung blieben die Fahrzeugsoftware, der C++-Quellcode und der Installer unverändert.

## Offene Prüfungen vor einer Freigabe

1. Für einen vollständigen [Offline-Build](../JCW_EntryNav2_build.md) fehlt noch ein autorisiertes `runtime.tar` der Ziel-Headunit. Die Originalbibliotheken bleiben lokal und gehören nicht ins öffentliche Repository. Die Tests konnten daher weder die BMW-Imports gegen die Originalbibliotheken noch ein fertig verlinktes Plugin oder sein Paket prüfen.
2. Auf einer geeigneten Test-Headunit müssen Laden, Start und Beenden des Plugins sowie der Wechsel der iDrive-Sprache und der Menüs geprüft werden. Der erste Startbildschirm kann vor der ersten Sprachmeldung die Originaltexte anzeigen.
3. Am stehenden Fahrzeug sind der tatsächliche Bildausschnitt, die Lesbarkeit, die Bedienung und die Rückkehr aus anderen Ansichten zu prüfen. Die Ergebnisse gelten jeweils für die geprüfte Kombination aus Firmware und Display.

Es wurde kein Installationspaket zur Nutzung am Fahrzeug veröffentlicht.
