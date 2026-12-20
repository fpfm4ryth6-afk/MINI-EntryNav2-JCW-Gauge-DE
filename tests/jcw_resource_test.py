"""Exercise the JCW generator independently of the upstream multi-resolution generator."""
import io, re, subprocess, sys, tempfile, unittest, xml.etree.ElementTree as ET, zipfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

class Resources(unittest.TestCase):
    def test_german_glyphs(self):
        for name, sizes in [('atlas', (12,13,14,15,16,17,18,20,23)),
                            ('race_atlas', (11,13,15,18,24,32,38,52))]:
            directory = ROOT / 'res/jcw-native'
            base = (directory / (name + '.inc')).read_text(encoding='utf-8')
            extra = (directory / (name + '_de.inc')).read_text(encoding='utf-8')
            base_keys = {(int(n), chr(int(c))) for c,n in re.findall(r'^\{(\d+),(\d+),',base,re.M)}
            data = bytes(map(int, re.findall(r'\d+',extra.split('{',1)[1].split('}',1)[0])))
            rows = re.findall(r'^\{([\d,-]+)\},',extra,re.M)
            keys = []
            offset = 0
            for row in rows:
                code,n,w,h,x,y,advance,start = map(int,row.split(','))
                keys.append((n,chr(code)))
                self.assertEqual(start,offset)
                offset += (w*h+1)//2
                self.assertGreater(advance,0)
                self.assertTrue(any(data[start:offset]))
            self.assertEqual(keys, sorted(set(keys)))
            self.assertEqual(offset, len(data))
            self.assertFalse(base_keys.intersection(keys))
            for n in sizes:
                for c in 'ÄÖÜäöüßØ':
                    self.assertIn((n,c), keys)
            for n,c in base_keys:
                if c == '.':
                    self.assertIn((n,','), keys)

    def test_localized_format_strings(self):
        formats = re.compile(r'%(?:[.0-9]*[dfcs]|%)')
        for filename in ('jcw_draw.cpp', 'jcw_themes.cpp'):
            src = (ROOT / 'src' / filename).read_text(encoding='utf-8')
            translations = re.compile(r'p\.tr\("([^"]*)", "([^"]*)"\)')
            for original,de in translations.findall(src):
                self.assertEqual(formats.findall(original), formats.findall(de), original)
            rendered = translations.sub(lambda m: '"' + m[2] + '"', src)
            self.assertNotRegex(rendered, r'"[^"\n]*[\u3400-\u9fff]')
            self.assertIn('"Built By TAO · Github.com/cerary"', rendered)

    def test_menu_diagram(self):
        with tempfile.TemporaryDirectory() as d:
            output = Path(d) / 'menus.svg'
            subprocess.run([sys.executable, ROOT/'toolchain/jcw_menu_preview.py',output],check=True)
            labels = [x.text for x in ET.parse(output).iter('{http://www.w3.org/2000/svg}text')]
            self.assertEqual(labels.count('Anzeigedesign'), 2)
            self.assertEqual(labels.count('Built By TAO · Github.com/cerary'), 2)
            self.assertIn('Verbrauch & Fahrt', labels)
            self.assertIn('JCW-Ring', labels)

    def test_target(self):
        with tempfile.TemporaryDirectory() as d:
            cmd = [sys.executable, str(ROOT/'toolchain/jcw_resources.py'), d]
            self.assertEqual(subprocess.run(cmd).returncode, 0)
            first = {p.name:p.read_bytes() for p in Path(d).iterdir()}
            subprocess.run(cmd, check=True)
            self.assertEqual(first, {p.name:p.read_bytes() for p in Path(d).iterdir()})
            with zipfile.ZipFile(io.BytesIO(first['GaugeApp_ALL_Texts.zip'])) as z:
                def entries(lang):
                    return dict(line.split('=', 1) for line in z.read(lang + '.txt').decode('utf-8').splitlines())
                de = entries('de')
                self.assertEqual({k: de[k] for k in ('260','262','263','264','265','270')}, {
                    '260':'Sportinstrumente', '262':'Verbrauch & Fahrt', '263':'Fahrleistungen',
                    '264':'Fahrzeugstatus', '265':'Anzeigedesign', '270':'JCW-Ring'})
                self.assertEqual(de['251'], 'Built By TAO · Github.com/cerary')
                self.assertEqual(de['251'], entries('zh-CN')['251'])
                self.assertEqual([de[str(i)] for i in range(270,274)],
                                 ['JCW-Ring', 'BMW M4 GT4', 'F1 PCU-8D', 'WRC Rally1'])
                for name in z.namelist():
                    if name != 'de.txt':
                        self.assertEqual(entries(name[:-4])['260'], '运动仪表')
                self.assertEqual(entries('zh-CN')['260'], '运动仪表')
                self.assertEqual(set(de), set(entries('en-UK')))
            xml = ET.fromstring(first['GaugeApp.xml'])
            self.assertEqual(xml.find('.//entryButton').get('action'), '8')
            self.assertEqual(xml.find('.//hmiAction[@id="8"]').get('target'), '10')
            states = {s.get('id'):s for s in xml.iter('hmiState')}
            self.assertEqual(set(states), {'10','15','16','17','18'})
            for state, model in [('10','99'),('15','1099'),('16','2099'),('17','3099')]:
                nodes = states[state].findall('./components/*')
                self.assertEqual([(x.tag,x.get('model')) for x in nodes], [('image',model)])
                self.assertEqual({p.get('id'):p.get('value') for p in nodes[0].iter('property')},
                    {'2':'false','3':'true','9':'1280','10':'480','20':'0','21':'0'})
            self.assertEqual([b.get('action') for b in states['10'].findall('./optionComponents/button')], ['8','11','13','14','19'])
            self.assertEqual([(c.tag,c.get('id'),c.get('model')) for c in states['10'].findall('./optionComponents/*')[4:]],
                [('separator','605',None),('button','614','85'),('separator','606',None),('label','607','47')])
            # Theme selector state 18: 4 strict 1:1 raAction buttons (30..33) + credit footer
            theme_btns = states['18'].findall('./components/button')
            self.assertEqual([(b.get('action'), b.get('text')) for b in theme_btns],
                [('30','JCW 圆环'),('31','BMW M4 GT4'),('32','F1 PCU-8D'),('33','WRC Rally1')])
            # Global RHMI ID uniqueness across actions, models, events, states, components (excluding <property>)
            all_ids = [el.get('id') for el in xml.iter() if el.tag != 'property' and el.get('id') is not None]
            self.assertEqual(len(all_ids), len(set(all_ids)), f'duplicate RHMI IDs: {all_ids}')
            self.assertEqual([(x.get('id'),x.get('target')) for x in xml.iter('focusEvent')], [('90','10'),('92','15'),('93','16'),('94','17')])

if __name__ == '__main__': unittest.main()
