# Deutsche Instrumentenansichten

Alle 16 Bilder stammen aus dem C++-Renderer des Entwicklungszweigs. Sie zeigen dieselben simulierten Daten bei 1280 × 480 Pixeln. Für die Vorschau liegt hinter der transparenten Anzeige ein dunkler Hintergrund. iDrive bestimmt im Fahrzeug den tatsächlichen Hintergrund und den sichtbaren Ausschnitt.

[Projektübersicht](../../README.de.md) · [Testbericht](Tests.md) · [JCW-Ring](#jcw-ring) · [BMW M4 GT4](#bmw-m4-gt4) · [F1 PCU-8D](#f1-pcu-8d) · [WRC Rally1](#wrc-rally1)

## JCW-Ring

| Sportinstrumente | Verbrauch & Fahrt |
|---|---|
| ![JCW-Ring mit Schalthinweis und G-Kraft](jcw-sport.png) | ![JCW-Ring mit Momentanverbrauch und Fahrzeit](jcw-fahrt.png) |
| **Fahrleistungen** | **Fahrzeugstatus** |
| ![JCW-Ring mit letzter Zeit und Bestzeit](jcw-zeiten.png) | ![JCW-Ring mit Lenkwinkel und Temperaturen](jcw-fahrzeug.png) |

## BMW M4 GT4

| Sportinstrumente | Verbrauch & Fahrt |
|---|---|
| ![GT4 mit Schaltleuchten und Pedalwerten](gt4-sport.png) | ![GT4 mit Verbrauchsverlauf](gt4-fahrt.png) |
| **Fahrleistungen** | **Fahrzeugstatus** |
| ![GT4 mit Beschleunigungszeiten und Bremsweg](gt4-zeiten.png) | ![GT4 mit Motorstatus und Bordcomputer](gt4-fahrzeug.png) |

## F1 PCU-8D

| Sportinstrumente | Verbrauch & Fahrt |
|---|---|
| ![F1 mit Gaspedal, Bremse und Drehzahl](f1-sport.png) | ![F1 mit Tankinhalt und Reichweite](f1-fahrt.png) |
| **Fahrleistungen** | **Fahrzeugstatus** |
| ![F1 mit Fahrleistungen](f1-zeiten.png) | ![F1 mit Lenkwinkel und Innenraumtemperatur](f1-fahrzeug.png) |

## WRC Rally1

| Sportinstrumente | Verbrauch & Fahrt |
|---|---|
| ![WRC mit Gang und Schalthinweis](wrc-sport.png) | ![WRC mit Etappenverbrauch](wrc-fahrt.png) |
| **Fahrleistungen** | **Fahrzeugstatus** |
| ![WRC mit Beschleunigungszeiten](wrc-zeiten.png) | ![WRC mit Motorstatus und Batterie](wrc-fahrzeug.png) |

## Menüs in iDrive

Das Schema zeigt die Reihenfolge und Texte aus der erzeugten RHMI-Konfiguration und der deutschen Textdatenbank. Die Headunit zeichnet die Menüs selbst. Schrift, Farben und Fokusdarstellung können daher abweichen.

![Optionsmenü und Auswahl der vier Anzeigedesigns](menues.svg)

Mit `make previews` lassen sich die PNG-Dateien und das Menübild neu erzeugen. Die [Beispieldaten](../../tests/jcw_preview.cpp) sind fest hinterlegt.
