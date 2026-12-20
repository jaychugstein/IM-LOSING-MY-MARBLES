/* I'M LOSING MY MARBLES: the part that doesn't touch any hardware. SPDX-License-Identifier: MIT. By Jay Chugstein. */
#ifndef MARBLE_CORE_H
#define MARBLE_CORE_H
#include <stdbool.h>
#include <stdint.h>
#define MA_W 128
#define MA_H 64
#define MA_LEDS 9
#define MA_RATE 208.0f        /* motion readings a second */
#define MA_COLS 12
#define MA_ROWS 7
#define MA_CELLS 84
#define MA_LEVELS 15
enum { MA_A = 0, MA_B, MA_UP, MA_DOWN, MA_LEFT, MA_RIGHT };
enum { S_TITLE = 0, S_BAG, S_PICK, S_REST, S_MAP, S_COUNT, S_ROLL, S_FALL, S_DROP, S_LOOK, S_WIN, S_SCORE, S_DONE, S_OVER, S_SKEE, S_FOUND, S_LEVELS, S_HELP, S_MENU };
enum { P_NONE = 0, P_SMALL, P_FLOAT };
typedef struct { int16_t x0, y0, x1, y1; } ma_wall_t;
typedef struct { int16_t x, y; } ma_spot_t;
typedef struct { int16_t x, y; bool tall; float at, phase; } ma_gate_t;      /* at: 0 is open, 1 is shut */
typedef struct { int16_t x, y; uint8_t blink; float r; int16_t hx, hy; int8_t sx, sy; } ma_hole_t;
typedef struct { int16_t x, y; uint8_t kind; float gone; } ma_gift_t;
typedef struct { int16_t x, y; int8_t way; float a; } ma_door_t;            /* a bar that turns about its middle */
#define MA_TRAY 7
enum { K_SHOW = 0, K_LANE, K_AIR, K_BOARD, K_SUNK, K_OVER };
typedef struct { float lit; uint8_t kind; } ma_loose_t;
typedef struct { uint8_t part, worth; uint16_t total, best; float s, z, vz, still; bool best_now, won, free, again; uint8_t kept, rolled; } ma_skee_t;      /* kept: the most marbles you've ever finished the last level with */
typedef struct {
    uint8_t fb[MA_W * MA_H / 8], leds[MA_LEDS][3];
    uint16_t tone; uint8_t loud;
    bool quit, save_dirty, no_chip, mute, unlit;
    uint32_t best[MA_LEVELS]; uint8_t reached, bag[3], had[3], picked, look, was, page, row, ask, from, from_beats; float from_st, from_ready; bool told; ma_loose_t tray[MA_TRAY]; ma_skee_t sk; bool roll_now; uint16_t perfect; uint8_t outs, found; bool onward; float worn, eyex, eyey, nx, ny; bool choose, champ, clam, fresh_prize; bool laid; float orbit, fx, fy, was_tx, was_ty, seen; float since; float slide, full, pull, most, lag, bounce, shove, drag, bite, hang, ax, ay;      /* best times, in thousandths of a second. 0 is none yet */
    /* the hand */
    bool primed, level_known; uint8_t up;           /* up: 0 +x, 1 -x, 2 +y, 3 -y */
    float ga[3], gs[3], aa[3], as[3], eg, ea;
    float grav[3], flat[3], bias[3], sum[6]; uint32_t sum_n; bool adding; float part[3], lo[2], hi[2], took, rate, one, fix[2], sure; uint8_t part_n, parts, tries;
    float ang[2], off[2], tilt, shake, still_s, ready_s, turn_s, rest; float tx, ty;      /* tx, ty: degrees tipped right and down */
    /* the board */
    uint8_t level, cols, rows, plank; int8_t idx[MA_ROWS][MA_COLS], under[MA_ROWS][MA_COLS]; char kind[MA_ROWS][MA_COLS]; uint8_t join[MA_ROWS][MA_COLS];
    ma_spot_t cell[MA_CELLS]; char step[MA_CELLS + 1]; uint8_t cells, holes, walls, gates, gifts, doors;
    ma_hole_t hole[MA_CELLS]; ma_wall_t wall[150]; ma_gate_t gate[10]; ma_gift_t gift[12]; ma_door_t door[10]; float crumb[MA_ROWS][MA_COLS];
    /* the marble */
    float x, y, vx, vy, r, m[9], size, cx, cy, hx, hy, bx, by, near, rolled, hit, power_s, sparks; uint8_t at, saved, lost, power; int8_t pc, pr; bool below, hid;
    uint8_t scene; float st, t, clock; uint32_t time; bool record;
    uint32_t now, note_ms, rnd; char note[22], tmp[16]; float flash, pop[MA_LEDS][3], pop_s; uint8_t beats;
    const uint16_t *tune; uint8_t tune_i; float tune_s; uint8_t tick;
} ma_t;
void ma_init(ma_t *g, uint32_t seed, uint32_t now_ms);
void ma_motion(ma_t *g, const float acc_mg[3], const float gyro_dps[3]);
void ma_press(ma_t *g, uint8_t button, uint32_t now_ms);
void ma_tick(ma_t *g, float dt, uint32_t now_ms);
#endif
