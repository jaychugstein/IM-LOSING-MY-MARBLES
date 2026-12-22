import sys
from simlib import *
g = Game()
os.makedirs('/tmp/boards', exist_ok=True)
for i in (range(20) if len(sys.argv) < 2 else map(int, sys.argv[1:])):
    im = whole_board(g, i)
    im.save(f'/tmp/boards/{i+1:02d}.png')
