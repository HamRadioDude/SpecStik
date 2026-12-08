#!/usr/bin/env python3
"""Convert the simulator's PPM frames in a folder to PNG (2x, for README use)."""
import sys, os
from PIL import Image

d = sys.argv[1]
for name in sorted(os.listdir(d)):
    if not name.endswith('.ppm'):
        continue
    p = os.path.join(d, name)
    im = Image.open(p)
    im = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    im.save(p[:-4] + '.png', optimize=True)
    os.remove(p)
