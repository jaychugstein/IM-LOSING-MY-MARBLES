/* I'M LOSING MY MARBLES: the part that doesn't touch any hardware. SPDX-License-Identifier: MIT. By Jay Chugstein. */
#ifndef MARBLE_CORE_H
#define MARBLE_CORE_H
#include <stdbool.h>
#include <stdint.h>
#define MA_W 128
#define MA_H 64
#define MA_LEDS 9
#define MA_RATE 208.0f        /* motion readings a second */
#define MA_LEVELS 20
#define MA_MAP_W 960          /* the biggest board, in dots */
#define MA_MAP_H 544
#define MA_HOLES 96
#define MA_NEAR 40
enum { MA_A = 0, MA_B, MA_UP, MA_DOWN, MA_LEFT, MA_RIGHT };
enum { S_TITLE = 0, S_BAG, S_PICK, S_REST, S_MAP, S_COUNT, S_ROLL, S_FALL, S_DROP, S_LOOK, S_WIN, S_SCORE, S_DONE, S_OVER, S_SKEE, S_FOUND, S_LEVELS, S_HELP, S_MENU };
enum { P_NONE = 0 };      /* there are no power-ups. power stays P_NONE, so the lights always show the marble */
typedef struct { float x0, y0, x1, y1, t; } ma_wall_t;                       /* a straight wall at any angle, t thick each side of its line */
typedef struct { int16_t x, y; } ma_spot_t;
typedef struct { int16_t x, y, dx, dy; uint8_t len, shut, period, phase; float at; } ma_gate_t;     /* a bar that slides out of the wall and back. at: 0 open, 1 shut */
typedef struct { float x, y, r; int16_t ax, ay, bx, by; uint8_t how, period, phase; int8_t way; } ma_hole_t;      /* how: 0 still, 1 slides a to b and back, 2 goes round a with radius bx */
typedef struct { int16_t x, y; int8_t way; uint8_t len; float a, speed; } ma_door_t;              /* a bar that turns about its middle */
#define MA_TRAY 7
enum { K_SHOW = 0, K_LANE, K_AIR, K_BOARD, K_SUNK, K_OVER };
typedef struct { float lit; uint8_t kind; } ma_loose_t;
typedef struct { uint8_t part, worth; uint16_t total, best; float s, z, vz, still, view, oy; bool best_now, won, free, again; uint8_t kept, rolled; } ma_skee_t;      /* kept: the most marbles you've ever finished the last level with */
typedef struct {
    uint8_t fb[MA_W * MA_H / 8], leds[MA_LEDS][3];
    uint16_t tone; uint8_t loud;
    bool quit, save_dirty, no_chip, mute, unlit;
    uint32_t best[MA_LEVELS]; uint8_t reached, bag[3], had[3], picked, look, was, page, row, ask, from, from_beats; float from_st, from_ready; bool told; ma_loose_t tray[MA_TRAY]; ma_skee_t sk; bool roll_now; uint32_t perfect; uint8_t outs, found; bool onward; float worn, eyex, eyey, nx, ny; bool choose, champ, clam, fresh_prize; bool laid; float orbit, fx, fy, was_tx, was_ty, seen; float since; float slide, full, pull, most, lag, bounce, shove, drag, bite, hang, ax, ay;      /* best times, in thousandths of a second. 0 is none yet */
    /* the hand */
    bool primed, level_known; uint8_t up;           /* up: 0 +x, 1 -x, 2 +y, 3 -y */
    float ga[3], gs[3], aa[3], as[3], eg, ea;
    float grav[3], flat[3], bias[3], sum[6]; uint32_t sum_n; bool adding; float part[3], lo[2], hi[2], took, rate, one, fix[2], sure; uint8_t part_n, parts, tries;
    float ang[2], off[2], tilt, shake, still_s, ready_s, turn_s, rest; float tx, ty;      /* tx, ty: degrees tipped right and down */
    float egf, eaf, force_s; bool lie, force; uint8_t why; uint16_t hush_n, wild_n; uint32_t skip_n, reads; float gl, al, reads_s, reads_t; bool peek, lifted, direct; uint8_t chip_tries;      /* direct, tries: how the game is reading the motion chip, for the WHAT I FEEL page. peek: the page that shows what the motion chip feels */      /* egf, eaf: the quietest the chip has been lately. why: 1 tipped, 2 shaky. force: A pressed to find level where it is */
    /* the board */
    uint8_t level, safes, saved_n, gates, doors, holes, ways; int16_t bw, bh; uint8_t *map;      /* map: what every dot of the board is, two bits each. Built once per level */
    ma_spot_t safe[10], way[96], start, end; float wlen[96]; ma_hole_t hole[MA_HOLES]; ma_gate_t gate[16]; ma_door_t door[12]; int16_t roof[10][4]; uint8_t roofs;
    float prog, plen;
    /* the marble */
    float x, y, vx, vy, r, m[9], size, cx, cy, hx, hy, bx, by, near, rolled, hit, power_s, sparks, turned; uint8_t saved, lost, power; bool hid;
    uint8_t scene; float st, t, clock; uint32_t time; bool record;
    uint32_t now, note_ms, rnd; char note[22], tmp[16]; float flash, pop[MA_LEDS][3], pop_s, save_s; uint8_t beats;
    const uint16_t *tune; uint8_t tune_i; float tune_s; uint8_t tick;
} ma_t;
void ma_init(ma_t *g, uint32_t seed, uint32_t now_ms);
void ma_motion(ma_t *g, const float acc_mg[3], const float gyro_dps[3]);
bool ma_fast_turn(const ma_t *g);      /* true while rolling: the turning sensor then reads up to 500 degrees a second. Finding level reads up to 125, like 1.1 */
void ma_press(ma_t *g, uint8_t button, uint32_t now_ms);
void ma_tick(ma_t *g, float dt, uint32_t now_ms);
#endif
