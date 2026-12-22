"""The pretend player: plays a level with a marble, the way a careful person might, and says how it went."""
import random
import sys
import time

from simlib import *


def play(level, kind, seed=1, shaky=0.0, slow=0.0, most=15, limit=300, film=None, horizon=.8):
    """shaky: degrees of wobble in the hand. slow: seconds before the hand does what the head decided"""
    rnd = random.Random(seed)
    G = Game(seed)
    lib.sim_start(G.g, level, kind)
    t, falls, want, queue, wob = 0.0, 0, (0, 0), [], [0.0, 0.0]
    spots = []
    dt = 1 / 30
    frame = 0
    while t < limit:
        if frame % 3 == 0:
            want = G.think(horizon, most)[:2]
        queue.append(want)
        lag = int(slow / dt)
        tx, ty = queue[-1 - lag] if len(queue) > lag else (0, 0)
        if shaky:
            for i in range(2):
                wob[i] += (rnd.gauss(0, 1) * shaky * .5 - wob[i] * .15)
            tx, ty = tx + wob[0], ty + wob[1]
        ev = lib.sim_frame(G.g, dt, tx, ty)
        if film is not None and frame % 2 == 0:
            lib.sim_draw_play(G.g)
            film.append((G.fb(), G.leds()))
        t += dt
        frame += 1
        if ev & EV_WIN:
            return dict(won=True, time=round(t, 1), falls=falls, spots=spots)
        if ev & EV_FALL:
            falls += 1
            st = G.state()
            spots.append((round(st['x']), round(st['y'])))
            if falls >= 12:
                return dict(won=False, time=round(t, 1), falls=falls, spots=spots, where=(round(st['x']), round(st['y'])), prog=round(st['prog']))
            lib.sim_respawn(G.g)
            queue.clear()
    st = G.state()
    return dict(won=False, time=round(t, 1), falls=falls, stuck=(round(st['x']), round(st['y'])), prog=round(st['prog']), plen=round(st['plen']))


if __name__ == '__main__':
    lv = int(sys.argv[1])
    kinds = [int(k) for k in sys.argv[2].split(',')] if len(sys.argv) > 2 else [0, 1, 2, 9]
    for k in kinds:
        t0 = time.time()
        r = play(lv, k)
        print(level_name(lv)[0], KINDS[k], r, f'{time.time() - t0:.1f}s', flush=True)
