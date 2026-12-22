#!/usr/bin/env python3
"""I'M LOSING MY MARBLES: draws the boards and writes ma_levels.inc.

Each board is made of floor: lanes (a line with a width) and rooms (any shape). The walls are worked out from the floor, so they
can run at any angle. Then come the holes, the drops with planks over them, and the things that move.
Run it from this folder:  python3 gen.py   (needs shapely)
"""
import math
import sys

from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

T_HOLE, T_SLIDE, T_ORBIT, T_SAFE, T_GATE, T_DOOR, T_SPARE1, T_SPARE2, T_ROOF = range(1, 10)      # the spares were the power-ups, which are gone
LANE = 30          # the clear width of an ordinary lane, wall to wall
WALL = 3           # half a wall
MAX_W, MAX_H = 960, 544


class Level:
    def __init__(self, name, dark=False):
        self.name, self.dark = name, dark
        self.floor, self.cut, self.drops, self.planks, self.things, self.route, self.extra = [], [], [], [], [], [], []
        self.start = self.end = None

    # ---- floor
    def lane(self, pts, w=LANE, route=True):
        self.floor.append(LineString(pts).buffer(w / 2, cap_style='square', join_style='mitre', mitre_limit=3))
        if route:
            for p in pts:
                if not self.route or tuple(self.route[-1]) != tuple(p):
                    self.route.append(tuple(p))
        return self

    def room(self, pts):
        self.floor.append(Polygon(pts))
        return self

    def rect(self, x0, y0, x1, y1):
        return self.room([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])

    def disc(self, x, y, r, n=24):
        self.floor.append(Polygon([(x + r * math.cos(i * 2 * math.pi / n), y + r * math.sin(i * 2 * math.pi / n)) for i in range(n)]))
        return self

    def wall(self, pts):                  # a thin wall standing on the floor, along a line
        self.extra.append(list(pts))
        return self

    def block(self, pts):                 # something solid in the middle of the floor
        self.cut.append(Polygon(pts))
        return self

    def pillar(self, x, y, r, n=8):
        return self.block([(x + r * math.cos((i + .5) * 2 * math.pi / n), y + r * math.sin((i + .5) * 2 * math.pi / n)) for i in range(n)])

    def drop(self, pts):                  # floor that's a drop: the marble falls if its middle goes over
        self.floor.append(Polygon(pts))
        self.drops.append(Polygon(pts))
        return self

    def pad(self, x0, y0, x1, y1):           # a flat landing in the middle of a drop
        self.planks.append(Polygon([(x0, y0), (x1, y0), (x1, y1), (x0, y1)]))
        return self.rect(x0, y0, x1, y1)

    def plank(self, pts, w):              # a plank over a drop
        self.planks.append(LineString(pts).buffer(w / 2, cap_style='flat', join_style='mitre', mitre_limit=3))
        return self

    # ---- things
    def hole(self, x, y):
        self.things.append([T_HOLE, x, y])
        return self

    def slide(self, a, b, period, phase=0.0):      # a hole that glides from a to b and back
        self.things.append([T_SLIDE, a[0], a[1], b[0], b[1], round(period * 10), round(phase * 256) % 256])
        return self

    def orbit(self, c, r, period, phase=0.0, way=1):
        self.things.append([T_ORBIT, c[0], c[1], r, round(period * 10), round(phase * 256) % 256, way])
        return self

    def safe(self, x, y):
        self.things.append([T_SAFE, x, y])
        return self

    def gate(self, at, d, length, period, phase=0.0):      # a bar that slides out of a wall at 'at', towards d, and back
        self.things.append([T_GATE, at[0], at[1], d[0], d[1], length, round(period * 10), round(phase * 256) % 256])
        return self

    def door(self, c, half, speed, a0=0):           # a bar turning about its middle, speed in degrees a second
        self.things.append([T_DOOR, c[0], c[1], half, speed, a0])
        return self

    def roof(self, x0, y0, x1, y1):
        self.things.append([T_ROOF, x0, y0, x1, y1])
        return self

    def go(self, x, y):
        self.start = (x, y)
        return self

    def finish(self, x, y):
        self.end = (x, y)
        return self

    def way(self, pts):                  # the way through, if the lanes don't say it
        self.route = [tuple(p) for p in pts]
        return self

    # ---- making it
    def build(self):
        safes = [t for t in self.things if t[0] == T_SAFE]       # a checkpoint never sits on a hole
        self.things = [t for t in self.things if not (t[0] == T_HOLE and any(math.hypot(t[1] - q[1], t[2] - q[2]) < 20 for q in safes))]
        floor = unary_union([f.buffer(0) for f in self.floor])
        if self.cut:
            floor = floor.difference(unary_union(self.cut))
        if floor.geom_type != 'Polygon':
            raise SystemExit(f'{self.name}: the floor is in pieces ({floor.geom_type})')
        outer = floor.buffer(WALL, join_style='mitre', mitre_limit=3)
        x0, y0, x1, y1 = outer.bounds
        ox, oy = WALL + 1 - math.floor(x0), WALL + 1 - math.floor(y0)
        w, h = math.ceil(x1 - x0) + 2 * (WALL + 1), math.ceil(y1 - y0) + 2 * (WALL + 1)
        if w > MAX_W or h > MAX_H:
            raise SystemExit(f'{self.name}: {w} x {h} is bigger than {MAX_W} x {MAX_H}')

        def mv(p):
            return (round(p[0] + ox), round(p[1] + oy))
        walls = []
        for ring in [outer.exterior] + list(outer.interiors):
            pts = [mv(p) for p in LineString(ring.coords).simplify(0.35).coords]
            for a, b in zip(pts, pts[1:]):
                if a != b:
                    walls.append(a + b)
        for line in self.extra:
            pts = [mv(p) for p in line]
            for a, b in zip(pts, pts[1:]):
                walls.append(a + b)
        polys = []
        for kind, shapes in ((0, self.drops), (1, self.planks)):
            for sh in shapes:
                pts = [mv(p) for p in list(sh.exterior.coords)[:-1]]
                polys.append([kind, len(pts)] + [c for p in pts for c in p])
        things = []
        for t in self.things:
            k = t[0]
            t = list(t)
            if k in (T_HOLE, T_SAFE, T_DOOR, T_ORBIT, T_SLIDE, T_GATE):
                t[1], t[2] = mv((t[1], t[2]))
            if k == T_SLIDE:
                t[3], t[4] = mv((t[3], t[4]))
            if k == T_ROOF:
                t[1], t[2] = mv((t[1], t[2]))
                t[3], t[4] = mv((t[3], t[4]))
            things.append([int(round(v)) for v in t] + [0] * (8 - len(t)))
        # holes first, so what's drawn later sits on top
        things.sort(key=lambda t: 0 if t[0] in (T_HOLE, T_SLIDE, T_ORBIT) else 1)
        route = [mv(p) for p in self.route]
        start, end = mv(self.start or self.route[0]), mv(self.end or self.route[-1])
        for name, p in (('start', start), ('finish', end)):
            if not floor.buffer(-4).contains(Point(p[0] - ox, p[1] - oy)):
                raise SystemExit(f'{self.name}: the {name} is not on the floor')
        n_holes = sum(1 for t in things if t[0] in (T_HOLE, T_SLIDE, T_ORBIT))
        assert n_holes <= 96 and sum(1 for t in things if t[0] == T_GATE) <= 16 and sum(1 for t in things if t[0] == T_DOOR) <= 12 and sum(1 for t in things if t[0] == T_SAFE) <= 10, (self.name, n_holes)
        assert len(walls) < 2000 and len(things) < 200 and len(polys) < 200 and len(route) <= 96, (self.name, len(walls), len(things), len(route))
        self.out = dict(name=self.name, w=w, h=h, start=start, end=end, walls=walls, things=things, polys=polys, route=route, flags=1 if self.dark else 0)
        return self.out


def write(levels, path):
    out = ['/* made by host/gen.py. Edit that, not this */']
    rows = []
    for i, L in enumerate(levels):
        d = L.build()
        flat = lambda a: ', '.join(str(v) for r in a for v in r) or '0'
        out.append(f'static const int16_t W{i}[] = {{{flat(d["walls"])}}};')
        out.append(f'static const int16_t T{i}[] = {{{flat(d["things"])}}};')
        out.append(f'static const int16_t P{i}[] = {{{flat(d["polys"])}}};')
        out.append(f'static const int16_t R{i}[] = {{{flat(d["route"])}}};')
        rows.append(f'    {{"{d["name"]}", {d["w"]}, {d["h"]}, {d["start"][0]}, {d["start"][1]}, {d["end"][0]}, {d["end"][1]}, '
                    f'{len(d["walls"])}, {len(d["things"])}, {len(d["polys"])}, {len(d["route"])}, {d["flags"]}, W{i}, T{i}, P{i}, R{i}}},')
    out.append(f'static const ma_level_t LEVEL[MA_LEVELS] = {{')
    out += rows
    out.append('};')
    open(path, 'w').write('\n'.join(out) + '\n')


if __name__ == '__main__':
    from levels import LEVELS
    if len(LEVELS) != 20:
        print(f'warning: {len(LEVELS)} levels', file=sys.stderr)
    write(LEVELS, '../applications/poom_app_pack/src/ma_levels.inc')
    for L in LEVELS:
        d = L.out
        print(f'{d["name"]:20s} {d["w"]:4d} x {d["h"]:3d}  walls {len(d["walls"]):3d}  things {len(d["things"]):3d}')
