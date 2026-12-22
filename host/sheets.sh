python3 gen.py > /dev/null && cc -O2 -Wall -Wno-unused-function -Wno-comment -shared -fPIC -o sim.so sim.c -lm 2>&1 | grep -E "error|warning" | head; python3 boards.py && python3 -c "
from PIL import Image
import glob
fs=sorted(glob.glob('/tmp/boards/[0-9]*.png'))
for k in range(0,20,4):
    ims=[Image.open(f) for f in fs[k:k+4]]
    sheet=Image.new('L',(1220, 740),128)
    for j,im in enumerate(ims): sheet.paste(im,((j%2)*610,(j//2)*370))
    sheet.save(f'/tmp/boards/sheet{k//4}.png')
"
