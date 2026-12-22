"""The twenty boards of I'M LOSING MY MARBLES, one idea each until the last few.

Numbers are in dots. A lane is 30 dots wide inside its walls, about three marbles. A hole is 14 across.
Holes on one side of a lane sit 8 from its middle, which leaves a gap of about one and a half marbles."""
import math

from shapely.geometry import Point

from gen import Level


def at(a, b, t, side=0.0):
    """a spot t of the way from a to b, moved 'side' dots to the left of the way"""
    dx, dy = b[0] - a[0], b[1] - a[1]
    l = math.hypot(dx, dy)
    return (round(a[0] + dx * t + dy / l * side), round(a[1] + dy * t - dx / l * side))


def tip(a, b, c, out=14):
    """the outside tip of the bend at b"""
    u = ((a[0] - b[0]) / math.hypot(a[0] - b[0], a[1] - b[1]), (a[1] - b[1]) / math.hypot(a[0] - b[0], a[1] - b[1]))
    v = ((c[0] - b[0]) / math.hypot(c[0] - b[0], c[1] - b[1]), (c[1] - b[1]) / math.hypot(c[0] - b[0], c[1] - b[1]))
    m = math.hypot(u[0] + v[0], u[1] + v[1])
    return (round(b[0] - (u[0] + v[0]) / m * out), round(b[1] - (u[1] + v[1]) / m * out))


def snake(rows, x0, x1, c=30):
    """a road back and forth across the board, with its corners cut off at 45 degrees"""
    p = []
    for i, y in enumerate(rows):
        a, b = (x0, x1) if i % 2 == 0 else (x1, x0)
        s = 1 if b > a else -1
        p.append((a, y) if i == 0 else (a + s * c, y))
        if i < len(rows) - 1:
            n = rows[i + 1]
            p += [(b - s * c, y), (b, y + c), (b, n - c)]
        else:
            p.append((b, y))
    return p


def along(p, ts):
    """spots along a road, ts being fractions of its whole length: (a, b, t) on the piece from a to b"""
    lens = [math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(p, p[1:])]
    out = []
    for t in ts:
        d = t * sum(lens)
        for i, l in enumerate(lens):
            if d <= l or i == len(lens) - 1:
                out.append((p[i], p[i + 1], min(1, d / l)))
                break
            d -= l
    return out


def holes_along(L, p, ts, side=8):
    for k, (a, b, t) in enumerate(along(p, ts)):
        L.hole(*at(a, b, t, side if k % 2 == 0 else -side))


# 1 -------------------------------------------------------------------------------------------
def first_roll():
    """A long, gentle road with slanted bends. Holes wait on the outside of the bends, where you'd run wide."""
    L = Level('FIRST ROLL')
    p = [(20, 30), (280, 30), (340, 90), (560, 90), (620, 30), (880, 30), (920, 70), (920, 160), (880, 200), (640, 200), (580, 260), (360, 260),
         (300, 200), (80, 200), (40, 240), (40, 340), (80, 380), (300, 380), (360, 440), (600, 440), (660, 380), (880, 380), (920, 420), (920, 470),
         (880, 505), (700, 505)]
    L.lane(p, w=34)
    for i in (2, 4, 9, 11, 13, 17, 19, 21):
        L.hole(*tip(p[i - 1], p[i], p[i + 1], 12))
    L.hole(*at(p[0], p[1], .5, 9)).hole(*at(p[3], p[4], .5, -9)).hole(*at(p[10], p[11], .5, 9)).hole(*at(p[13], p[14], .5, -9))
    L.hole(*at(p[17], p[18], .5, -9)).hole(*at(p[20], p[21], .35, 9)).hole(*at(p[20], p[21], .7, -9))
    L.safe(760, 30).safe(200, 200).safe(480, 440)
    return L.go(*p[0]).finish(*p[-1])


# 2 -------------------------------------------------------------------------------------------
def drifters():
    """Holes glide back and forth across the road. Watch the rhythm, then go. They get quicker as you go."""
    L = Level('THE DRIFTERS')
    p = [(20, 40), (420, 40), (500, 130), (900, 130), (900, 230), (500, 230), (420, 320), (40, 320), (40, 420), (420, 420), (500, 500), (900, 500)]
    L.lane(p, w=46)
    spots = along(p, [i / 27 for i in range(1, 27)])
    for k, (a, b, t) in enumerate(spots):
        if k in (6, 12, 19):
            L.safe(*at(a, b, t))
            continue
        L.slide(at(a, b, t, 12), at(a, b, t, -12), 3.4 - k * .04, (k * .37) % 1)
    return L.go(*p[0]).finish(*p[-1])


# 3 -------------------------------------------------------------------------------------------
def waves():
    """The road rolls like waves, four times across. Holes wait on the outside of every crest, where you'd swing wide."""
    L = Level('MAKING WAVES')
    rows, A, lam = (70, 200, 330, 460), 30, 200
    fine, coarse = [], []
    for j, y0 in enumerate(rows):
        xs = list(range(110, 831, 10))
        if j % 2:
            xs = xs[::-1]
        row = [(x, round(y0 + A * math.sin((x - 110) / lam * 2 * math.pi + j * math.pi))) for x in xs]
        if j:                                                  # round the end, from the last row
            a, b = fine[-1], row[0]
            side = 1 if j % 2 else -1
            cx, cy, r = a[0], (a[1] + b[1]) / 2, (b[1] - a[1]) / 2
            fine += [(round(cx + side * r * math.sin(k * math.pi / 8)), round(cy - r * math.cos(k * math.pi / 8))) for k in range(1, 8)]
            coarse += [(round(cx + side * r), round(cy))]
        fine += row
        coarse += row[::6] + [row[-1]]
        for k, x in enumerate(range(160, 800, 100)):               # crests and troughs
            y = y0 + A * math.sin((x - 110) / lam * 2 * math.pi + j * math.pi)
            up = math.sin((x - 110) / lam * 2 * math.pi + j * math.pi) < 0
            L.hole(x, round(y + (-8 if up else 8)))
    L.lane(fine, w=32, route=False)
    L.way(coarse)
    L.safe(895, 135).safe(45, 265).safe(895, 395)
    return L.go(*fine[0]).finish(*fine[-1])


# 4 -------------------------------------------------------------------------------------------
def high_wire():
    """Planks over the drop, some of them slanted. They start wide and get narrower."""
    L = Level('HIGH WIRE')
    L.lane([(20, 60), (100, 60)])
    L.drop([(105, 15), (930, 15), (930, 525), (105, 525)])
    pads = [(110, 60), (300, 60), (390, 210), (200, 330), (200, 480), (480, 480), (560, 310), (720, 210), (720, 60), (890, 60), (890, 330), (760, 480), (900, 480)]
    widths = [40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 30]
    for (a, b), w in zip(zip(pads, pads[1:]), widths):
        L.plank([a, b], w)
    for x, y in pads:
        L.pad(x - 28, y - 28, x + 28, y + 28)
    L.safe(*pads[4]).safe(*pads[8]).safe(*pads[10])
    L.way([(20, 60)] + pads)
    return L.go(20, 60).finish(*pads[-1])


# 5 -------------------------------------------------------------------------------------------
def underpass():
    """Roofs over the road, and holes under them you can't see. Watch the lights: they flicker orange when a hole is close."""
    L = Level('THE UNDERPASS')
    p = snake([40, 170, 300, 430], 20, 910, 40)
    L.lane(p, w=34)

    def roof(x0, x1, y):
        L.roof(x0, y - 18, x1, y + 18)
        lo, hi = min(x0, x1), max(x0, x1)
        for k, x in enumerate(range(lo + 22, hi - 10, 58)):
            L.hole(x, y + (9 if k % 2 == 0 else -9))
    roof(120, 230, 40)
    holes_along(L, [(250, 40), (480, 40)], [.3, .7])
    roof(500, 650, 40)
    holes_along(L, [(670, 40), (860, 40)], [.5])
    L.safe(910, 105)
    roof(620, 830, 170)
    holes_along(L, [(600, 170), (100, 170)], [.2, .5, .8])
    L.safe(20, 235)
    roof(100, 270, 300)
    roof(370, 580, 300)
    holes_along(L, [(600, 300), (860, 300)], [.5])
    L.safe(910, 365)
    roof(540, 850, 430)
    holes_along(L, [(520, 430), (60, 430)], [.25, .55, .8])
    return L.go(*p[0]).finish(*p[-1])


# 6 -------------------------------------------------------------------------------------------
def switchbacks():
    """Down the mountain in sharp switchbacks, much more than a right angle each, then back up the other side. A hole waits in every tip."""
    L = Level('SWITCHBACKS')
    down = [(30, 25), (380, 70), (40, 125), (390, 180), (40, 235), (390, 290), (40, 345), (390, 400), (40, 455), (60, 505)]
    up = [(500, 505), (890, 455), (540, 400), (890, 345), (540, 290), (890, 235), (540, 180), (890, 125), (540, 70), (900, 25)]
    p = down + up
    L.lane(p)
    for i in range(1, len(p) - 1):
        if i in (9, 10):
            continue
        L.hole(*tip(p[i - 1], p[i], p[i + 1], 16))
    L.hole(*at(p[9], p[10], .5, 8)).hole(*at(p[9], p[10], .25, -8)).hole(*at(p[9], p[10], .75, -8))
    L.safe(215, 207).safe(280, 505).safe(715, 262)
    return L.go(*p[0]).finish(*p[-1])


# 7 -------------------------------------------------------------------------------------------
def spiral():
    """In round a square spiral to the middle, then back out between your own tracks. Holes line the edges."""
    L = Level('THE SPIRAL')
    s = 56

    def ring(k):
        return 30 + k * s, 640 - k * s, 30 + k * s, 500 - k * s
    L0, R0, T0, B0 = ring(0)
    L1, R1, T1, B1 = ring(1)
    L2, R2, T2, B2 = ring(2)
    L3, R3, T3, B3 = ring(3)
    a = [(L0 - 10, T0), (R0, T0), (R0, B0), (L0, B0), (L0, T2), (R2, T2), (R2, B2), (L2, B2)]
    b = [(L3, B3), (R3, B3), (R3, T3), (L1, T3), (L1, B1), (R1, B1), (R1, T1), (L1, T1), (L0 - 10, T1)]
    p = a + b
    L.lane(p)
    for i, (u, v) in enumerate(zip(p, p[1:])):
        l = math.hypot(v[0] - u[0], v[1] - u[1])
        n = int(l // 120)
        for k in range(n):
            L.hole(*at(u, v, (k + .6) / (n + .2), 8 if (i + k) % 2 else -8))
    L.safe(*at(a[2], a[3], .5)).safe(*at(a[5], a[6], .9)).safe(*at(b[3], b[4], .5)).safe(*at(b[5], b[6], .5))
    return L.go(L0 - 6, T0).finish(L0 - 4, T1)


# 8 -------------------------------------------------------------------------------------------
def gates():
    """Fifteen rooms, and a bar in every doorway that slides across and back. Wait in the room for your gap."""
    L = Level('MIND THE GATE')
    W, H, gx, gy = 150, 140, 30, 30
    xs = [(20 + i * (W + gx), 20 + i * (W + gx) + W) for i in range(5)]
    ys = [(20 + j * (H + gy), 20 + j * (H + gy) + H) for j in range(3)]
    for y0, y1 in ys:
        for x0, x1 in xs:
            L.rect(x0, y0, x1, y1)
    order = [(0, 0), (1, 0), (2, 0), (3, 0), (4, 0), (4, 1), (3, 1), (2, 1), (1, 1), (0, 1), (0, 2), (1, 2), (2, 2), (3, 2), (4, 2)]
    cen = {(i, j): ((xs[i][0] + xs[i][1]) // 2, (ys[j][0] + ys[j][1]) // 2) for i in range(5) for j in range(3)}
    for n, (a, b) in enumerate(zip(order, order[1:])):
        (xa, ya), (xb, yb) = cen[a], cen[b]
        per, ph = 2.4 + (n % 4) * .3, (n * .29) % 1
        if ya == yb:                                        # a doorway in the side wall
            x = (xs[min(a[0], b[0])][1] + xs[max(a[0], b[0])][0]) // 2
            L.lane([(x - 20, ya), (x + 20, ya)], route=False)
            L.gate((x, ya - 15), (0, 1), 30, per, ph)
        else:                                               # a doorway in the floor
            y = (ys[min(a[1], b[1])][1] + ys[max(a[1], b[1])][0]) // 2
            L.lane([(xa, y - 20), (xa, y + 20)], route=False)
            L.gate((xa - 15, y), (1, 0), 30, per, ph)
    holes = {(1, 0): [(0, -25), (0, 25)], (2, 0): [(-30, 0), (30, 0), (0, -40)], (3, 0): [(0, 0), (-45, 35), (45, -35)], (4, 0): [(-40, -30), (40, 30)],
             (4, 1): [(0, 0), (-50, -40), (50, 40)], (3, 1): [(0, -20), (0, 20), (-50, 0)], (2, 1): [(-25, -25), (25, 25), (25, -25)], (1, 1): [(0, 0), (40, -40)],
             (0, 1): [(-40, 30), (40, 30), (0, -30)], (0, 2): [(0, 0), (-45, -40)], (1, 2): [(-30, 25), (30, -25), (0, 45)], (2, 2): [(0, -30), (0, 30), (-50, 0), (50, 0)],
             (3, 2): [(-35, 0), (35, 0), (0, 40), (0, -40)]}
    for c, hs in holes.items():
        for dx, dy in hs:
            L.hole(cen[c][0] + dx, cen[c][1] + dy)
    L.safe(cen[(4, 0)][0] + 50, cen[(4, 0)][1] - 45).safe(cen[(0, 1)][0] - 50, cen[(0, 1)][1] - 45)
    L.way([cen[o] for o in order])
    return L.go(cen[(0, 0)][0] - 40, cen[(0, 0)][1]).finish(*cen[(4, 2)])


# 9 -------------------------------------------------------------------------------------------
def doors():
    """Revolving doors. They push you round with them. Time it and step through."""
    L = Level('REVOLVING DOORS')
    p = snake([40, 180, 320, 460], 20, 910, 50)
    L.lane(p, w=36)
    for k, (a, b, t) in enumerate(along(p, [i / 15 for i in range(1, 15)])):
        if k in (4, 9):
            L.safe(*at(a, b, t))
            continue
        L.door(at(a, b, t), 15, (70 + k * 4) * (1 if k % 2 else -1), (k * 37) % 180)
    return L.go(*p[0]).finish(*p[-1])


# 10 ------------------------------------------------------------------------------------------
def patrol():
    """Holes patrol up and down the road. Duck into a side pocket and let them pass."""
    L = Level('HOLE PATROL')
    p = snake([40, 180, 320, 460], 20, 910, 50)
    L.lane(p)
    rows = [(40, 20, 860), (180, 860, 70), (320, 70, 860), (460, 860, 70)]
    for j, (y, a, b) in enumerate(rows):
        lo, hi = min(a, b), max(a, b)
        for n, x in enumerate(range(lo + 90, hi - 40, 140)):
            side = 1 if (n + j) % 2 else -1
            L.rect(x - 15, y + side * 10, x + 15, y + side * 45) if side > 0 else L.rect(x - 15, y - 45, x + 15, y - 10)
        per = 7.0 - j * .6
        L.slide((a + (40 if j == 0 else 0), y), (b, y), per, .25)
        if j >= 1:
            L.slide((b, y), (a, y), per, .75)
    L.safe(910, 110).safe(20, 250).safe(910, 390)
    return L.go(*p[0]).finish(*p[-1])


# 11 ------------------------------------------------------------------------------------------
def rush_hour():
    """Cross town three times. Holes drive up and down the cross streets like traffic. Barriers come down at the corners."""
    L = Level('RUSH HOUR')
    rows = (100, 265, 430)
    p = [(20, 100), (920, 100), (920, 265), (20, 265), (20, 430), (920, 430)]
    L.lane(p)
    for j, y in enumerate(rows):
        for i, x in enumerate(range(110 + (45 if j == 1 else 0), 860, 95)):
            L.lane([(x, y - 62), (x, y + 62)], route=False)
            per = (3.0, 2.2, 2.6, 1.9, 2.4, 2.0, 2.8, 1.8)[(i + j) % 8] - j * .15
            ph = ((i * .37) + j * .2) % 1
            L.slide((x, y - 55), (x, y + 55), per, ph)
            if (i + j) % 3 == 1:
                L.slide((x, y + 55), (x, y - 55), per, (ph + .25) % 1)
    L.gate((905, 182), (1, 0), 30, 2.2, 0).gate((5, 348), (1, 0), 30, 2.4, .5)
    L.safe(920, 140).safe(20, 300)
    return L.go(*p[0]).finish(*p[-1])


# 12 ------------------------------------------------------------------------------------------
def tightrope():
    """Long, thin planks over the drop. Slow and steady."""
    L = Level('TIGHTROPE')
    L.lane([(20, 60), (100, 60)])
    L.drop([(105, 15), (930, 15), (930, 525), (105, 525)])
    pads = [(110, 60), (330, 130), (330, 330), (140, 470), (440, 480), (560, 280), (460, 90), (740, 70), (860, 250), (720, 470), (900, 470)]
    widths = [28, 27, 26, 26, 25, 25, 24, 24, 23, 22]
    for (a, b), w in zip(zip(pads, pads[1:]), widths):
        L.plank([a, b], w)
    for x, y in pads:
        L.pad(x - 27, y - 27, x + 27, y + 27)
    L.safe(*pads[3]).safe(*pads[6]).safe(*pads[8])
    L.way([(20, 60)] + pads)
    return L.go(20, 60).finish(*pads[-1])


# 13 ------------------------------------------------------------------------------------------
def diamond_mine():
    """Rooms turned on their corners, joined tip to tip. A hole sits right on the shortcut through each, and another squeezes one side."""
    L = Level('DIAMOND MINE')
    r = 60
    grid = [(i, j) for j in range(3) for i in (range(6) if j % 2 == 0 else range(5, -1, -1))]
    cen = [(70 + i * 160, 75 + j * 190) for i, j in grid]
    for x, y in cen:
        L.room([(x, y - r), (x + r, y), (x, y + r), (x - r, y)])
    for a, b in zip(cen, cen[1:]):
        L.lane([a, b], w=24, route=False)
    for n, (x, y) in enumerate(cen):
        if n in (6, 12):
            L.safe(x, y)
            continue
        if n == 0:
            continue
        a = cen[n - 1]
        b = cen[n + 1] if n + 1 < len(cen) else (x + 60, y)
        ux, uy = b[0] - a[0], b[1] - a[1]
        l = math.hypot(ux, uy)
        s = 1 if n % 2 else -1
        L.hole(round(x + uy / l * 16 * s), round(y - ux / l * 16 * s))      # just off the straight line, so you swing round it
        if n % 3 == 0:                                      # now and then, one side is shut too
            L.hole(round(x - uy / l * 38 * s), round(y + ux / l * 38 * s))
    L.way(cen)
    return L.go(cen[0][0] - 30, cen[0][1]).finish(cen[-1][0] + 30, cen[-1][1])


# 14 ------------------------------------------------------------------------------------------
def needle():
    """Holes in pairs, with just room between. Thread them, on the slant."""
    L = Level('THREAD THE NEEDLE')
    p = [(20, 40), (300, 40), (460, 200), (180, 260), (420, 360), (160, 500), (520, 500), (680, 340), (540, 180), (720, 30), (920, 140), (920, 500)]
    L.lane(p, w=44)
    for i, (a, b) in enumerate(zip(p, p[1:])):
        n = max(1, int(math.hypot(b[0] - a[0], b[1] - a[1]) / 130))
        for k in range(n):
            if i in (4, 8) and k == 0:
                L.safe(*at(a, b, .15))
                continue
            t = .5 if n == 1 else .28 + .44 * k / (n - 1)
            L.hole(*at(a, b, t, 15)).hole(*at(a, b, t, -15))
    return L.go(*p[0]).finish(*p[-1])


# 15 ------------------------------------------------------------------------------------------
def lights_out():
    """Dark. You see a little round your marble. Remember the way, and watch the lights: they flicker when a hole is close."""
    L = Level('LIGHTS OUT', dark=True)
    main = [(20, 40), (200, 40), (200, 150), (380, 150), (380, 40), (560, 40), (640, 120), (640, 240), (460, 240), (460, 360), (260, 360), (200, 420),
            (200, 500), (560, 500), (620, 420), (760, 420), (760, 200), (900, 200), (900, 500)]
    L.lane(main)
    for dead in ([(200, 150), (200, 300)], [(560, 40), (900, 40)], [(460, 240), (300, 240)], [(260, 360), (60, 360), (60, 480)], [(760, 200), (760, 80)], [(620, 420), (620, 300)]):
        L.lane(dead, route=False)
    L.hole(200, 288).hole(888, 40).hole(312, 240).hole(60, 468).hole(760, 92).hole(620, 312)
    for i, (a, b) in enumerate(zip(main, main[1:])):
        l = math.hypot(b[0] - a[0], b[1] - a[1])
        n = int(l // 110)
        for k in range(n):
            L.hole(*at(a, b, (k + .55) / (n + .1), 8 if (i + k) % 2 else -8))
    L.safe(380, 95).safe(460, 300).safe(560, 500).safe(900, 260)
    return L.go(*main[0]).finish(*main[-1])


# 16 ------------------------------------------------------------------------------------------
def heart():
    """Round a big heart, then a smaller one inside it. Holes wait on the outside of the curves."""
    L = Level('HEARTBREAKER')
    def h(t, sx, sy, cx=480, cy=250):
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        return (round(cx + x * sx), round(cy - y * sy))
    n = 64
    outer = [h(.5 + (2 * math.pi - 1.0) * k / n, 26, 15.5) for k in range(n + 1)]
    inner = [h(2 * math.pi - .62 - (2 * math.pi - 1.24) * k / 44, 14, 7.5, 480, 282) for k in range(45)]
    L.lane(outer + inner, w=30, route=False)
    p = outer[::2] + [outer[-1]] + inner[::2] + [inner[-1]]
    L.way(p)
    for k in range(4, n - 2, 4):
        a, b = outer[k], outer[k + 1]
        L.hole(*at(a, b, .5, 9 if (k // 4) % 2 else -9))
    for k in range(4, 42, 5):
        a, b = inner[k], inner[k + 1]
        L.hole(*at(a, b, .5, 9 if (k // 5) % 2 else -9))
    L.safe(*outer[20]).safe(*outer[44]).safe(*inner[22])
    return L.go(*outer[0]).finish(*inner[-1])


# 17 ------------------------------------------------------------------------------------------
def orbits():
    """Holes circle round nine posts in three halls. Slip between them as they go by."""
    L = Level('ORBITS')
    ys = ((30, 170), (200, 340), (370, 510))
    for y0, y1 in ys:
        L.rect(30, y0, 930, y1)
    L.lane([(880, 160), (880, 210)], route=False)
    L.lane([(80, 330), (80, 380)], route=False)
    n = 0
    for j, (y0, y1) in enumerate(ys):
        y = (y0 + y1) // 2
        for x in (230, 480, 730):
            w = 1 if n % 2 else -1
            per = 3.2 - n * .1
            L.pillar(x, y, 11)
            L.orbit((x, y), 30, per, n * .13, w).orbit((x, y), 30, per, n * .13 + .5, w)
            L.orbit((x, y), 58, per * 1.6, n * .21, -w).orbit((x, y), 58, per * 1.6, n * .21 + .5, -w)
            if j == 2:
                L.orbit((x, y), 58, per * 1.6, n * .21 + .25, -w)
            n += 1
    L.safe(880, 185).safe(80, 355)
    L.way([(60, 100), (355, 100), (605, 100), (880, 100), (880, 185), (880, 270), (605, 270), (355, 270), (80, 270), (80, 355), (80, 440), (355, 440), (605, 440), (900, 440)])
    return L.go(60, 100).finish(900, 440)


# 18 ------------------------------------------------------------------------------------------
def cliff_road():
    """Roads round the rims of two quarries, with no rail. One side is a wall, the other is the drop, and holes keep pushing you to the edge."""
    L = Level('CLIFF ROAD')
    rx, ry = 190, 205
    roads = []
    for cx, cy, a0, a1 in ((250, 265, 120, 400), (690, 265, 140, -140)):
        L.drop([(round(cx + rx * math.cos(math.radians(a))), round(cy + ry * math.sin(math.radians(a)))) for a in range(0, 360, 10)])
        step = 20 if a1 > a0 else -20
        road = [(round(cx + (rx + 18) * math.cos(math.radians(a))), round(cy + (ry + 18) * math.sin(math.radians(a)))) for a in range(a0, a1 + step, step)]
        L.lane(road, w=46, route=False)
        for k in range(1, len(road) - 1, 2):
            q = at(road[k], road[k + 1], .5)
            d = (q[0] - cx, q[1] - cy)
            n = math.hypot(*d)
            h = (round(q[0] + d[0] / n * 12), round(q[1] + d[1] / n * 12))
            if not 410 < h[0] < 530:              # none where the two roads come close
                L.hole(*h)
        roads.append(road)
    L.lane([roads[0][-1], roads[1][0]], w=46, route=False)
    L.safe(*roads[0][7]).safe(*at(roads[0][-1], roads[1][0], .5)).safe(*roads[1][7])
    L.way(roads[0] + roads[1])
    return L.go(*roads[0][0]).finish(*roads[1][-1])


# 19 ------------------------------------------------------------------------------------------
def gauntlet():
    """One of everything, one after another."""
    L = Level('THE GAUNTLET')
    L.lane([(20, 40), (330, 40)])
    L.slide((80, 28), (80, 52), 1.9).slide((140, 52), (140, 28), 1.9, .5)
    L.door((220, 40), 14, 95)
    L.gate((280, 25), (0, 1), 30, 2.4)
    L.drop([(340, 15), (520, 15), (520, 200), (340, 200)])
    L.pad(320, 20, 345, 60)
    L.plank([(335, 40), (505, 180)], 20)
    L.pad(490, 165, 545, 215)
    L.safe(517, 190)
    L.lane([(517, 200), (517, 300)])
    L.room([(440, 290), (700, 290), (700, 510), (440, 510)])
    L.pillar(570, 400, 12)
    L.orbit((570, 400), 36, 3.0, 0, 1).orbit((570, 400), 36, 3.0, .5, 1).orbit((570, 400), 75, 5.0, .25, -1).orbit((570, 400), 75, 5.0, .75, -1)
    L.lane([(690, 480), (920, 480)], w=36).lane([(920, 480), (920, 220)])
    for t in (.25, .5, .75):
        L.hole(*at((690, 480), (920, 480), t, 13)).hole(*at((690, 480), (920, 480), t, -13))
    L.safe(920, 420)
    L.slide((907, 360), (933, 360), 1.7).slide((933, 300), (907, 300), 1.7, .5)
    L.lane([(920, 220), (920, 40), (600, 40)], w=34).lane([(600, 40), (600, 240), (840, 240), (840, 110), (690, 110)])
    L.safe(920, 180)
    L.roof(780, 22, 905, 58)
    L.hole(810, 49).hole(865, 31)
    L.door((700, 40), 14, -110, 45)
    for k, y in enumerate((90, 140, 190)):
        L.slide((590, y), (610, y), 1.8 + k * .2, k * .3)
    L.safe(600, 240)
    L.gate((720, 225), (0, 1), 30, 2.2, .3)
    for y in (200, 150):
        L.hole(826, y).hole(854, y)
    L.slide((820, 110), (710, 110), 2.4)
    L.way([(20, 40), (330, 40), (517, 190), (517, 300), (570, 450), (690, 480), (920, 480), (920, 40), (600, 40), (600, 240), (840, 240), (840, 110), (690, 110)])
    return L.go(20, 40).finish(694, 110)


# 20 ------------------------------------------------------------------------------------------
def the_poom():
    """The POOM itself. In at the USB port, under the d-pad past its six lights, up into the screen, out round A and B
    and the three lights by them, back over the top through the speaker, and out at the power button."""
    L = Level('THE POOM')
    L.room([(70, 50), (880, 50), (920, 90), (920, 470), (880, 510), (70, 510), (30, 470), (30, 90)])     # the body, corners rounded off
    L.lane([(10, 280), (40, 280)], w=26, route=False)                                                        # the USB port
    L.rect(70, 15, 120, 55)                                                                                  # the power button
    L.block([(140, 240), (200, 240), (200, 180), (260, 180), (260, 240), (320, 240), (320, 300), (260, 300), (260, 360), (200, 360), (200, 300), (140, 300)])   # the d-pad
    for x0, y0, x1, y1 in ((370, 90, 590, 110), (370, 110, 390, 250), (370, 300, 390, 340), (570, 110, 590, 185), (570, 235, 590, 340), (390, 320, 570, 340)):
        L.block([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])                                                    # the screen's case, open on both sides
    L.wall([(30, 240), (140, 240)]).wall([(320, 240), (370, 240)]).wall([(590, 340), (590, 510)]).wall([(590, 160), (870, 160)])
    for i in range(6):                                                                                       # six lights under the d-pad
        L.hole(145 + i * 36, 440 + (8 if i % 2 else -8))
    L.slide((400, 380), (560, 380), 2.6).slide((560, 470), (400, 470), 2.6, .5)
    L.slide((410, 140), (550, 140), 2.2).slide((550, 290), (410, 290), 2.2, .5).orbit((480, 215), 42, 3.0).orbit((480, 215), 42, 3.0, .5)   # the screen
    L.pillar(690, 330, 24)                                                                                   # B
    L.pillar(800, 260, 24)                                                                                   # A
    L.orbit((690, 330), 44, 3.4, 0, 1).orbit((690, 330), 44, 3.4, .5, 1).orbit((800, 260), 44, 3.0, .25, -1).orbit((800, 260), 44, 3.0, .75, -1)
    for i in range(3):                                                                                       # three lights by the buttons
        L.hole(700 + i * 45, 450)
    for j, y in enumerate((75, 105, 135)):                                                                   # the speaker grille
        for x in range(620 + (20 if j % 2 else 0), 860, 40):
            L.hole(x, y)
    L.slide((420, 70), (560, 70), 2.0)
    L.slide((60, 110), (60, 220), 2.4).slide((330, 140), (330, 220), 2.4, .5).orbit((150, 130), 30, 2.8)
    L.safe(345, 470).safe(615, 210).safe(895, 330).safe(400, 70)
    L.way([(15, 280), (90, 330), (90, 470), (345, 470), (345, 275), (400, 275), (480, 215), (560, 210), (615, 210), (630, 300), (640, 450), (850, 470),
           (895, 400), (895, 110), (600, 110), (480, 70), (250, 70), (100, 120), (95, 35)])
    return L.go(15, 280).finish(95, 32)



LEVELS = [first_roll(), drifters(), waves(), high_wire(), underpass(), switchbacks(), spiral(), gates(), doors(), patrol(),
          rush_hour(), tightrope(), diamond_mine(), needle(), lights_out(), heart(), orbits(), cliff_road(), gauntlet(), the_poom()]
