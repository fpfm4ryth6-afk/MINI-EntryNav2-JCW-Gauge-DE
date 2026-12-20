#!/usr/bin/env python3
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Compare original-mode RGBA frames to the pre-localization source with the same compiler."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = '6ad41953056a854af9863dd8ca75b0e876296ed3'
FILES = ('src/jcw_draw.cpp', 'src/jcw_themes.cpp', 'src/jcw_draw.hpp', 'src/jcw_png.hpp',
         'res/jcw-native/atlas.inc', 'res/jcw-native/race_atlas.inc')


def build(directory, target):
    subprocess.run([os.environ.get('CXX', 'g++'), '-std=gnu++98', '-O2', '-DJCW_COMPARE',
                    '-I', directory / 'src', ROOT / 'tests/jcw_preview.cpp',
                    directory / FILES[0], directory / FILES[1], '-o', target, '-lz'], check=True)


def compare(work):
    for name in FILES:
        path = work / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(subprocess.check_output(['git', 'show', BASE + ':' + name], cwd=ROOT))
    build(work, work / 'before')
    build(ROOT, work / 'after')
    with subprocess.Popen([work / 'before'], stdout=subprocess.PIPE) as before, \
         subprocess.Popen([work / 'after'], stdout=subprocess.PIPE) as after:
        size = 1280 * 480 * 4
        for frame in range(96):
            original = before.stdout.read(size)
            if len(original) != size or original != after.stdout.read(size):
                raise SystemExit(f'Original mode differs at frame {frame}')
        if before.stdout.read() or after.stdout.read() or before.wait() or after.wait():
            raise SystemExit('Unexpected renderer output or process failure')
    print(f'PASS: 96 original-mode RGBA frames identical to {BASE[:7]}')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        compare(Path(tmp))
