"""Shrinks the drawn pictures to what the project keeps.   python pack.py <drawn folder> <import folder>"""
import glob, os, shutil, sys
from PIL import Image, ImageFile

ImageFile.MAXBLOCK = 1 << 25
SMALL = {'Plain', 'Paper', 'Bronze', 'Rope'}
QUALITY = {'C': 90, 'N': 84, 'M': 78}

total = 0
for path in sorted(glob.glob(os.path.join(sys.argv[1], 'T_*.jpg'))):
    name = os.path.basename(path)
    _, subject, kind = name[:-4].split('_')
    picture = Image.open(path)
    if subject in SMALL:
        picture = picture.resize((1024, 1024), Image.LANCZOS)
    out = os.path.join(sys.argv[2], name)
    picture.save(out, quality=QUALITY[kind], subsampling=0 if kind == 'N' else 2, optimize=True)
    total += os.path.getsize(out)
for path in glob.glob(os.path.join(sys.argv[1], 'T_*_C.png')):
    total += os.path.getsize(shutil.copy(path, sys.argv[2]))
print('%.0f MB' % (total / 1e6))
