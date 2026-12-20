# MINI EntryNav2 JCW Gauge auf Deutsch

**Entwicklungsstand vom 20. Dezember 2026 · Keine Installationsfreigabe.** Die deutsche Oberfläche wurde auf dem Entwicklungsrechner getestet. Die Prüfung mit den BMW-Laufzeitbibliotheken und am Fahrzeug steht aus. Für K1927D1R ist die Kompatibilität offen.

[Alle 16 Ansichten und beide Menüs](docs/de/README.md) · [Änderungen und Prüfergebnisse](docs/de/Tests.md) · [Originaldokumentation auf Englisch](README.en.md)

![JCW-Ring mit deutschen Beschriftungen und simulierten Werten](docs/de/jcw-sport.png)

## Sprachauswahl

Sobald iDrive über `vehicle.language` den Wert `1` meldet, zeigt die App die Instrumente auf Deutsch. Auch bei gleichbleibenden Messwerten aktualisiert sie die sichtbare Seite beim nächsten Zeichnen. Bis zur ersten gültigen Meldung und bei anderen Sprachen bleibt die ursprüngliche chinesische bzw. zweisprachige Gestaltung erhalten. Eine fehlerhafte Meldung lässt die zuletzt erkannte Sprache bestehen.

iDrive wählt die Menütexte aus seiner Textdatenbank. Auf der Instrumentenseite schaltet der Renderer die Beschriftungen, Zustände, Schalthinweise, Warntexte und Dezimaltrennzeichen um. Messwerte, Zeitmessung und Grenzwerte bleiben gleich. Die 6,1 s in der Anzeige für 0–100 km/h sind die übernommene JCW-Referenz und kein Messwert des eigenen Fahrzeugs.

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
