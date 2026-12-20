# MINI EntryNav2 JCW Gauge auf Deutsch

**Entwicklungsstand vom 20. Dezember 2026 · Keine Installationsfreigabe.** Die deutsche Oberfläche wurde auf dem Entwicklungsrechner getestet. Die Prüfung mit den BMW-Laufzeitbibliotheken und am Fahrzeug steht aus.

[Alle 16 Ansichten und beide Menüs](docs/de/README.md) · [Änderungen und Prüfergebnisse](docs/de/Tests.md) · [Originaldokumentation auf Englisch](README.en.md)

![JCW-Ring mit deutschen Beschriftungen und simulierten Werten](docs/de/jcw-sport.png)

## Sprachauswahl

Sobald iDrive über `vehicle.language` den Wert `1` meldet, zeigt die App die Instrumente auf Deutsch. Auch bei gleichbleibenden Messwerten aktualisiert sie die sichtbare Seite beim nächsten Zeichnen. Bis zur ersten gültigen Meldung und bei anderen Sprachen bleibt die ursprüngliche chinesische bzw. zweisprachige Gestaltung erhalten. Eine fehlerhafte Meldung lässt die zuletzt erkannte Sprache bestehen.

iDrive wählt die Menütexte aus seiner Textdatenbank. Auf der Instrumentenseite schaltet der Renderer die Beschriftungen, Zustände, Schalthinweise, Warntexte und Dezimaltrennzeichen um. Messwerte, Zeitmessung und Grenzwerte bleiben gleich. Die 6,1 s in der Anzeige für 0–100 km/h sind die übernommene JCW-Referenz und kein Messwert des eigenen Fahrzeugs.

## Lokale Prüfung unter Windows

Für den ersten Überblick bleibt das ENET-Kabel abgezogen. Mit `Windows + R` und `winver` lässt sich die Windows-Version anzeigen. Mit `Windows + R` und `ncpa.cpl` lässt sich nachsehen, ob Windows einen kabelgebundenen Ethernet-Adapter erkennt. Es genügt, die Einträge anzusehen. Eine vorhandene Netzwerkkarte sagt nichts über die Unterstützung von Plugins durch die Headunit aus.

### Vorhandenes Laufzeitarchiv prüfen

Nur falls bereits ein autorisiert erstelltes `runtime.tar` der Ziel-Headunit vorliegt, kann es lokal geprüft werden. Dafür genügen die Projektdateien und Python ab 3.9. Im Projektordner in der Eingabeaufforderung den Beispielpfad durch den eigenen Archivpfad ersetzen. Bei einer Python-Installation ohne `py` kann alternativ `python` verwendet werden, sofern es auf die passende Version verweist.

```bat
py -3 -B toolchain\jcw_arm.py check-runtime --runtime "D:\MINI\runtime.tar"
```

Der Befehl liest das Archiv ohne Fahrzeugverbindung. Er entpackt keine Dateien und benötigt weder Zig noch LLVM. Die [zehn erwarteten Dateipfade](toolchain/jcw_arm.py) stehen in der Tabelle `OEM`. Ein Backup der Codierwerte enthält diese Bibliotheken nicht. Liegt kein Laufzeitarchiv vor, entfällt dieser Schritt.

- `PASS` bestätigt, dass die zehn Dateien jeweils einmal vorhanden sind und die geprüften Angaben im ARM-ELF-Kopf plausibel sind. Die exportierten Funktionen, der Plugin-Start und die Anzeige am Fahrzeug bleiben offen.
- `FAIL` nennt den Fehler. Bei fehlenden Bibliotheken die Herkunft und die Verzeichnisstruktur des Archivs prüfen. Keine Dateien aus anderen Firmwareständen ergänzen.

Das Archiv außerhalb des Projektordners aufbewahren. Originalbibliotheken, Fahrzeugidentnummern, persönliche Dateipfade und ungefilterte Protokolle gehören nicht auf GitHub.

## Entwicklung

Auf dem Branch `develop/de-localization` lassen sich Tests und Vorschauen ohne Verbindung zum Fahrzeug ausführen. Dafür werden GNU Make, ein C++-Compiler, zlib-Entwicklungsdateien und Python ab 3.9 benötigt.

```sh
make check
make previews
python3 tests/compare_jcw.py
```

Der Bildvergleich benötigt den Ausgangscommit `6ad4195` in der lokalen Git-Historie. Mit Zig und GNU readelf kompiliert `make arm-check` alle Module in einem temporären Verzeichnis für EntryNav2. Die [Anleitung für den vollständigen Offline-Build](docs/JCW_EntryNav2_build.md) beschreibt die zusätzlich benötigten Originalbibliotheken. Die älteren Ziele `make db` und `make entrynav2-dist` verwenden andere Ressourcen.

## Herkunft und Lizenz

Die Instrumente stammen von [TAO / cerary](https://github.com/cerary/MINI-EntryNav2-JCW-Gauge). Das Projekt baut auf dem [PluginApp-Framework von MGD4096](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2) auf. Deutsche Lokalisierung durch Revbyte. Der sichtbare Originalhinweis „Built By TAO · Github.com/cerary“ bleibt erhalten.

Für den Quellcode gilt die [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/). Die [Schriftressourcen](res/jcw-native/README.md) von Adobe und den Barlow Project Authors stehen unter der [SIL Open Font License 1.1](res/jcw-native/OFL.txt). Inoffizielles Community-Projekt ohne Verbindung zu BMW oder MINI.
