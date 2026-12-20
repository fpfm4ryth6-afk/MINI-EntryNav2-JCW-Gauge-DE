"""Offline tests using synthetic ELF headers. No BMW software or cross-compiler."""
import io
from pathlib import Path
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / 'toolchain'
sys.path.insert(0, str(TOOLS))
from jcw_arm import OEM, stage


def fixture(machine=40, flags=0x5000400):
    header = struct.pack('<16sHHIIIIIHHHHHH', b'\x7fELF\x01\x01\x01', 3, machine, 1,
                         0, 52, 0, flags, 52, 32, 1, 0, 0, 0)
    return header + bytes(32) + b'synthetic data'


class Runtime(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.archive = self.root / 'private folder' / 'runtime.tar'
        self.archive.parent.mkdir()
        self.files = {name: fixture() + soname.encode() for soname, name in OEM.items()}
        self.first = next(iter(self.files))

    def pack(self):
        with tarfile.open(self.archive, 'w') as archive:
            for name, data in self.files.items():
                member = tarfile.TarInfo(name)
                if data is None:
                    member.type = tarfile.SYMTYPE
                    member.linkname = 'other-file'
                    archive.addfile(member)
                else:
                    member.size = len(data)
                    archive.addfile(member, io.BytesIO(data))

    def cli(self, command):
        return subprocess.run([sys.executable, '-B', TOOLS / 'jcw_arm.py', command,
                               '--runtime', self.archive, '--package', self.root / 'app.tar'],
                              capture_output=True, text=True, cwd=self.root)

    def test_read_only(self):
        self.assertEqual(len(OEM), 10)
        self.files = {'./' + name: data for name, data in self.files.items()}
        self.files['../irrelevant'] = b'ignore'
        self.pack()
        before = self.archive.read_bytes()
        result = self.cli('check-runtime')
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('10 runtime files', result.stdout)
        self.assertNotIn('private folder', result.stdout)
        self.assertEqual(self.archive.read_bytes(), before)
        self.assertEqual(set(self.root.rglob('*')), {self.archive.parent, self.archive})

    def test_staged_bytes(self):
        self.files[self.first] = fixture(flags=0x5000000)
        self.files['../irrelevant'] = b'ignore'
        self.pack()
        work = self.root / 'work'
        work.mkdir()
        stage(self.archive, work)
        self.assertEqual({p.name: p.read_bytes() for p in work.iterdir()},
                         {soname: self.files[name] for soname, name in OEM.items()})
        self.assertFalse((self.root / 'irrelevant').exists())

    def test_missing_stops_all_commands(self):
        del self.files[self.first]
        self.pack()
        for command in ('check-runtime', 'build', 'verify'):
            with self.subTest(command=command):
                result = self.cli(command)
                self.assertEqual(result.returncode, 1)
                self.assertIn('missing runtime files: ' + self.first, result.stderr)
                self.assertFalse((self.root / 'app.tar').exists())

    def test_duplicate(self):
        self.files['./' + self.first] = fixture()
        self.pack()
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            stage(self.archive)

    def test_symbolic_link(self):
        self.files[self.first] = None
        self.pack()
        with self.assertRaisesRegex(ValueError, 'regular'):
            stage(self.archive)

    def test_invalid_headers(self):
        for label, data in [('empty', b''), ('truncated', fixture()[:60]),
                            ('x86', fixture(machine=3)), ('soft-float', fixture(flags=0x5000200)),
                            ('old EABI', fixture(flags=0x4000400))]:
            with self.subTest(header=label):
                self.files[self.first] = data
                self.pack()
                with self.assertRaisesRegex(ValueError, self.first):
                    stage(self.archive)

    def test_invalid_tar(self):
        self.archive.write_bytes(b'wrong format')
        result = self.cli('check-runtime')
        self.assertEqual(result.returncode, 1)
        self.assertIn('FAIL:', result.stderr)
        self.assertNotIn('Traceback', result.stderr)


if __name__ == '__main__':
    unittest.main()
