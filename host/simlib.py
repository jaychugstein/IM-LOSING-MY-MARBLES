"""Drives sim.so: the game on a computer, pictures of it, and the pretend player."""
import ctypes
import math
import os
import random

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
lib = ctypes.CDLL(os.path.join(HERE, 'sim.so'))
P = ctypes.c_void_p
lib.sim_new.restype = P
lib.sim_new.argtypes = [ctypes.c_uint32]
for n, a in dict(sim_motion=[P] + [ctypes.c_float] * 6, sim_press=[P, ctypes.c_int, ctypes.c_uint32], sim_tick=[P, ctypes.c_float, ctypes.c_uint32],
                 sim_load=[P, ctypes.c_int], sim_board=[P, ctypes.c_float, ctypes.c_float, ctypes.c_float], sim_start=[P, ctypes.c_int, ctypes.c_int],
                 sim_respawn=[P], sim_draw_play=[P], sim_unlock=[P], sim_bag=[P, ctypes.c_int, ctypes.c_int, ctypes.c_int]).items():
    getattr(lib, n).argtypes = a
    getattr(lib, n).restype = None
for n in ('sim_fb', 'sim_leds'):
    getattr(lib, n).restype = ctypes.POINTER(ctypes.c_uint8)
    getattr(lib, n).argtypes = [P]
for n in ('sim_scene', 'sim_bw', 'sim_bh', 'sim_tone'):
    getattr(lib, n).restype = ctypes.c_int
    getattr(lib, n).argtypes = [P]
lib.sim_frame.restype = ctypes.c_int
lib.sim_frame.argtypes = [P, ctypes.c_float, ctypes.c_float, ctypes.c_float]
lib.sim_float_state.argtypes = [P, ctypes.POINTER(ctypes.c_float)]
lib.sim_think.argtypes = [P, ctypes.c_float, ctypes.c_float, ctypes.POINTER(ctypes.c_float)]
lib.sim_level_info.argtypes = [ctypes.c_int, ctypes.c_char_p]
lib.sim_level_info.restype = ctypes.c_int

KINDS = ["CAT'S EYE", 'BUMBLEBEE', 'OXBLOOD', 'GALAXY', 'CORKSCREW', 'ONIONSKIN', 'LATTICINIO', 'AGGIE', 'STEELY', 'SULPHIDE', 'LUTZ', 'GLASS EYE', 'CLAMBROTH', 'JAWBREAKER']
SCENES = 'TITLE BAG PICK REST MAP COUNT ROLL FALL DROP LOOK WIN SCORE DONE OVER SKEE FOUND LEVELS HELP MENU'.split()
EV_FALL, EV_WIN = 2, 8


def level_name(i):
    b = ctypes.create_string_buffer(40)
    f = lib.sim_level_info(i, b)
    return b.value.decode(), f


class Game:
    def __init__(self, seed=1):
        self.g = lib.sim_new(seed)
        self.now = 0

    def fb(self):
        p = lib.sim_fb(self.g)
        return bytes(p[i] for i in range(1024))

    def leds(self):
        p = lib.sim_leds(self.g)
        return [(p[i * 3], p[i * 3 + 1], p[i * 3 + 2]) for i in range(9)]

    def state(self):
        a = (ctypes.c_float * 20)()
        lib.sim_float_state(self.g, a)
        k = 'x y vx vy cx cy prog plen clock lost saved near tx ty rest sure ang0 ang1 level st'.split()
        return dict(zip(k, list(a)))

    def scene(self):
        return SCENES[lib.sim_scene(self.g)]

    def think(self, horizon=.8, most=16):
        a = (ctypes.c_float * 3)()
        lib.sim_think(self.g, horizon, most, a)
        return a[0], a[1], a[2]


def fb_image(fb, scale=1):
    im = Image.new('L', (128, 64))
    px = im.load()
    for y in range(64):
        for x in range(128):
            px[x, y] = 255 if (fb[(y >> 3) * 128 + x] >> (y & 7)) & 1 else 0
    if scale != 1:
        im = im.resize((128 * scale, 64 * scale), Image.NEAREST)
    return im


ORD = [2, 3, 4, 5, 1, 0, 8, 7, 6]


def frame_with_leds(fb, leds, scale=3):
    """the screen, with the POOM's two groups of lights drawn under it: six under the d-pad, three by A and B"""
    scr = fb_image(fb, scale).convert('RGB')
    W = 128 * scale
    im = Image.new('RGB', (W, 64 * scale + 22 * scale // 2 + 8), (20, 20, 24))
    im.paste(scr, (0, 0))
    d = ImageDraw.Draw(im)
    y = 64 * scale + 6 + 4 * scale // 2
    for i, c in enumerate(leds):
        p = ORD[i]
        r = 3 * scale // 2 + 1
        x = (14 + p * 12) * scale // 2 * 1 if p < 6 else (W - (100 - (p - 6) * 12) * scale // 2 * 0) - (3 - (p - 6)) * 12 * scale // 2 - 6
        g = tuple(min(255, int(v * 1.0 + 30)) for v in c)
        d.ellipse([x - r - 2, y - r - 2, x + r + 2, y + r + 2], fill=tuple(int(v * .35) + 20 for v in c))
        d.ellipse([x - r, y - r, x + r, y + r], fill=g)
    return im


def whole_board(game, level):
    """the whole board at full size, pieced together from screens"""
    lib.sim_load(game.g, level)
    W, H = lib.sim_bw(game.g), lib.sim_bh(game.g)
    im = Image.new('L', (W, H))
    for oy in range(0, H, 64):
        for ox in range(0, W, 128):
            lib.sim_board(game.g, ox, oy, 1.0)
            im.paste(fb_image(game.fb()), (ox, oy))
    return im
