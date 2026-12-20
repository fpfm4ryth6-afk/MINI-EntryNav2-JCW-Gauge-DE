# JCW Gauge – deutsche Lokalisierung

Entwicklungszweig des Originalprojekts [cerary/MINI-EntryNav2-JCW-Gauge](https://github.com/cerary/MINI-EntryNav2-JCW-Gauge). Die ursprüngliche Lizenz (PolyForm Noncommercial 1.0.0), alle Urheberhinweise und die SIL OFL 1.1 der Schriftressourcen bleiben erhalten. Grundlage ist auch [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2).

## Status: Entwicklung, nicht installationsfertig

- Deutsche Menütexte für die iDrive-Sprache Deutsch und Erkennung der deutschen Seitentitel im Renderer.
- Die vier Anzeigedesigns, Messwerte, Grenzwerte und Fahrzeugkommunikation bleiben unverändert.
- Die Instrumentenbeschriftungen im Bildrenderer und die Glyphen-Atlanten sind noch nicht lokalisiert.
- Ressourcen- und Host-Tests sind ergänzt, aber noch nicht ausgeführt. ARM-Build und Fahrzeugtest stehen aus. Keine bestätigte Kompatibilität mit K1927D1R.

Die lokalisierten Menüressourcen werden beim Build über `toolchain/jcw_resources.py` erzeugt. Die bestehende XML-Rückfallbeschriftung bleibt unverändert. Kein fertiges Firmware-Update und keine OEM-Bibliotheken enthalten. Nicht am Fahrzeug installieren, bevor die Zielhardware und der Wiederherstellungsweg geprüft wurden.

Inoffizielles, nicht kommerzielles Community-Projekt; keine Verbindung zu BMW oder MINI.
