#!/usr/bin/env python3
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Diagram of the two native RHMI menus using the real XML and German text DB."""
from pathlib import Path
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile

from jcw_resources import generate


def diagram(directory):
    generate(directory)
    with zipfile.ZipFile(directory / "GaugeApp_ALL_Texts.zip") as archive:
        texts = dict(line.split("=", 1) for line in archive.read("de.txt").decode().splitlines())
    xml = ET.parse(directory / "GaugeApp.xml")
    labels = {m.get("id"): texts[m.get("textId")] for m in xml.iter("textIdModel")}
    root = ET.Element("svg", xmlns="http://www.w3.org/2000/svg", viewBox="0 0 1280 480",
                      width="1280", height="480")
    ET.SubElement(root, "title").text = "JCW Gauge · Deutsche iDrive-Menüstruktur (Schema)"

    def text(x, y, value, size, color, weight="normal"):
        ET.SubElement(root, "text", x=str(x), y=str(y), fill=color,
                      **{"font-family": "DejaVu Sans, sans-serif", "font-size": str(size),
                         "font-weight": weight}).text = value

    def rect(x, y, w, h, color):
        ET.SubElement(root, "rect", x=str(x), y=str(y), width=str(w), height=str(h), fill=color)

    rect(0, 0, 1280, 480, "#090b10")
    for x, sid, group in [(52, "10", "optionComponents"), (676, "18", "components")]:
        state = xml.find(f".//hmiState[@id='{sid}']")
        title = "OPTION" if sid == "10" else labels[state.get("textModel")]
        text(x, 56, title, 30, "#f6f8fb", "bold")
        rect(x, 76, 550, 2, "#f54e51")
        menu = state.find(group)
        for i, button in enumerate(menu.findall("button")):
            y = 93 + 57*i
            more = button.get("action") == "19"
            rect(x, y, 550, 54, "#82252b" if more else "#181e27")
            text(x + 18, y + 36, labels[button.get("model")], 23, "#ffffff")
            if more:
                text(x + 510, y + 36, "›", 30, "#ffffff")
        text(x + 4, 407, labels[menu.find("label").get("model")], 16, "#a4afbe")
    text(52, 458, "JCW Gauge    /    Menüstruktur aus den RHMI-Ressourcen    /    Schematische Darstellung",
         16, "#a4afbe")
    ET.indent(root)
    return ET.tostring(root, encoding="utf-8", xml_declaration=True) + b"\n"


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        Path(sys.argv[1]).write_bytes(diagram(Path(tmp)))
