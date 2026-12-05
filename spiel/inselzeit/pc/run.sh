#!/bin/sh
# Spielt ein Testskript ab und wandelt die Bildschirmfotos in PNG um.
# Aufruf: pc/run.sh pc/tests/rundgang.txt [ausgabeordner]
set -e
cd "$(dirname "$0")"
make -s
OUT=${2:-out}
rm -rf "$OUT"
INSEL_SCRIPT="$(realpath "$1" 2>/dev/null || echo "../$1")" INSEL_OUT="$OUT" INSEL_ASSETS=assets ./inselzeit_pc
python3 -c "
import glob, os
from PIL import Image
for f in glob.glob('$OUT/*.ppm'):
    Image.open(f).save(f[:-4] + '.png'); os.remove(f)
"
