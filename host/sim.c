/* I'M LOSING MY MARBLES on a computer: the whole game, a pretend motion chip, and a pretend player.
   Built as a library that host/*.py drives:  cc -O2 -shared -fPIC -o sim.so sim.c -lm */
#include "../applications/poom_app_pack/src/marble_core.c"
#include <stdlib.h>

static uint8_t s_map[MA_MAP_W * MA_MAP_H / 4];
static void dist_field(ma_t *g);
ma_t *sim_new(uint32_t seed) { ma_t *g = calloc(1, sizeof(ma_t)); g->map = s_map; g->up = 2; memset(g->bag, 0xFF, 3); ma_init(g, seed, 0); return g; }
int sim_size(void) { return (int)sizeof(ma_t); }
void sim_motion(ma_t *g, float ax, float ay, float az, float gx, float gy, float gz) { const float a[3] = {ax, ay, az}, d[3] = {gx, gy, gz}; ma_motion(g, a, d); }
void sim_press(ma_t *g, int b, uint32_t now) { ma_press(g, (uint8_t)b, now); }
void sim_tick(ma_t *g, float dt, uint32_t now) { ma_tick(g, dt, now); }
uint8_t *sim_fb(ma_t *g) { return g->fb; }
uint8_t *sim_leds(ma_t *g) { return &g->leds[0][0]; }
int sim_scene(ma_t *g) { return g->scene; }
int sim_tone(ma_t *g) { return g->loud ? g->tone : 0; }
void sim_unlock(ma_t *g) { g->champ = g->clam = true; g->outs = 99; g->perfect = ALL_PERFECT; g->reached = MA_LEVELS - 1; }
void sim_bag(ma_t *g, int a, int b, int c) { g->bag[0] = (uint8_t)a; g->bag[1] = (uint8_t)b; g->bag[2] = (uint8_t)c; }
/* the board itself, a screen at a time */
void sim_load(ma_t *g, int level) { load(g, level); }
void sim_board(ma_t *g, float ox, float oy, float s) { board(g, ox, oy, s, false); }
int sim_bw(ma_t *g) { return g->bw; }
int sim_bh(ma_t *g) { return g->bh; }
int sim_level_info(int i, char *name) { strcpy(name, LEVEL[i].name); return LEVEL[i].flags; }
void sim_float_state(ma_t *g, float *o) { o[0] = g->x; o[1] = g->y; o[2] = g->vx; o[3] = g->vy; o[4] = g->cx; o[5] = g->cy; o[6] = g->prog; o[7] = g->plen; o[8] = g->clock; o[9] = (float)g->lost; o[10] = (float)g->saved; o[11] = g->near; o[12] = g->tx; o[13] = g->ty; o[14] = g->rest; o[15] = g->sure; o[16] = g->ang[0]; o[17] = g->ang[1]; o[18] = (float)g->level; o[19] = g->st; }
/* ------------------------------------------------------------------ a level, played straight, with the tilt set directly */
static ma_wall_t s_w[MA_NEAR];
/* one frame of rolling, the same as S_ROLL. Returns the events */
static int frame_(ma_t *g, float dt, float tx, float ty)
{
    int ev = 0; const int steps = (int)clampf(ceilf(dt * 240), 1, 24); g->hit = 0; machines(g, dt); int m = close_(g, s_w, MA_NEAR); float ox = g->x, oy = g->y;
    for (int i = 0; i < steps && !(ev & (EV_FALL | EV_WIN)); ++i) { const float u = ((float)i + .5f) / (float)steps; g->tx = g->was_tx + ((tx - g->was_tx) * u); g->ty = g->was_ty + ((ty - g->was_ty) * u); ev |= roll_(g, s_w, m, dt / (float)steps); if (fabsf(g->x - ox) + fabsf(g->y - oy) > 6) { m = close_(g, s_w, MA_NEAR); ox = g->x; oy = g->y; } }
    g->tx = tx; g->ty = ty; g->was_tx = tx; g->was_ty = ty; g->clock += dt; progress_(g);
    return ev;
}
void sim_start(ma_t *g, int level, int kind)
{
    g->bag[0] = g->bag[1] = g->bag[2] = (uint8_t)kind; load(g, level); g->saved = g->lost = 0; g->worn = 0; g->clock = 0; place(g, 0); aim(g, 0, true); g->scene = S_ROLL; g->was_tx = g->was_ty = 0; dist_field(g);
}
int sim_frame(ma_t *g, float dt, float tx, float ty) { const int ev = frame_(g, dt, tx, ty); aim(g, dt, false); g->t += dt; lights(g, dt); return ev; }
void sim_respawn(ma_t *g) { g->lost++; g->worn = 0; place(g, g->saved); g->was_tx = g->was_ty = 0; }
void sim_draw_play(ma_t *g) { g->scene = S_ROLL; play_view(g); }
/* how far every dot is from the finish, going round walls and still holes. Only the pretend player uses it */
static float s_dist[MA_MAP_W * MA_MAP_H];
static int s_heap[MA_MAP_W * MA_MAP_H * 4], s_hn;
static void hpush(int i) { int k = s_hn++; s_heap[k] = i; while (k && s_dist[s_heap[(k - 1) / 2]] > s_dist[s_heap[k]]) { int p = (k - 1) / 2, t = s_heap[p]; s_heap[p] = s_heap[k]; s_heap[k] = t; k = p; } }
static int hpop(void) { int r = s_heap[0]; s_heap[0] = s_heap[--s_hn]; int k = 0; for (;;) { int a = 2 * k + 1, b = a + 1, m = k; if (a < s_hn && s_dist[s_heap[a]] < s_dist[s_heap[m]]) m = a; if (b < s_hn && s_dist[s_heap[b]] < s_dist[s_heap[m]]) m = b; if (m == k) break; int t = s_heap[m]; s_heap[m] = s_heap[k]; s_heap[k] = t; k = m; } return r; }
static void dist_field(ma_t *g)
{
    const int W = g->bw, H = g->bh; static uint8_t ok[MA_MAP_W * MA_MAP_H];
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const int c = mp_(g, x, y); ok[y * W + x] = c == MP_FLOOR ? 1 : (c == MP_DROP ? 2 : 0); s_dist[y * W + x] = 1e9f; }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (!ok[y * W + x]) continue; else {      /* keep clear of walls by a little */
        for (int k = 0; k < g->holes; ++k) if (!g->hole[k].how) { const float dx = (float)x - g->hole[k].x, dy = (float)y - g->hole[k].y; if (dx * dx + dy * dy < 9 * 9) ok[y * W + x] = 0; }
    }
    s_hn = 0; const int e = g->end.y * W + g->end.x; s_dist[e] = 0; hpush(e);
    while (s_hn) {
        const int i = hpop(), x = i % W, y = i / W; const float d = s_dist[i];
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) { if (!dx && !dy) continue; const int u = x + dx, v = y + dy; if (u < 0 || v < 0 || u >= W || v >= H || !ok[v * W + u]) continue; const float n = d + (((dx && dy) ? 1.4142f : 1) * (ok[v * W + u] == 2 ? 80 : 1)); if (n < s_dist[v * W + u] && s_hn < MA_MAP_W * MA_MAP_H * 4 - 1) { s_dist[v * W + u] = n; hpush(v * W + u); } }
    }
}
static float togo_(const ma_t *g) { const int x = (int)g->x, y = (int)g->y; if (x < 0 || y < 0 || x >= g->bw || y >= g->bh) return 1e6f; const float d = s_dist[y * g->bw + x]; return d > 1e8f ? 1e6f : d; }
float sim_togo(ma_t *g) { return togo_(g); }
/* ------------------------------------------------------------------ the pretend player: tries each way of tipping a little into the future */
#define DIRS 16
static ma_t s_try;
static float try_(const ma_t *g, float tx, float ty, float horizon, float dt, int brake)
{
    ma_t *t = &s_try; memcpy(t, g, sizeof(ma_t)); const float p0 = -togo_(g); float best = -1e9f;
    for (float s = 0; s < horizon; s += dt) {
        float ax = tx, ay = ty;
        if (brake && s > horizon * .5f) { const float v = sqrtf((t->vx * t->vx) + (t->vy * t->vy)) + .001f; ax = -t->vx / v * 12; ay = -t->vy / v * 12; if (v < 15) ax = ay = 0; }
        const int ev = frame_(t, dt, ax, ay);
        if (ev & EV_WIN) return 5000 - s * 10;
        if (ev & EV_FALL) return -2000 + (s * 300) + (-togo_(t) - p0);
        best = -togo_(t) - p0;
    }
    const float v = sqrtf((t->vx * t->vx) + (t->vy * t->vy)); return best - (t->near < 6 ? (6 - t->near) * 3 : 0) - (v > 150 ? (v - 150) * .1f : 0);
}
/* the best tilt just now. care: how far ahead it looks, in seconds */
void sim_think(ma_t *g, float horizon, float most, float *out)
{
    float best = -1e9f, bx = 0, by = 0; const float dt = 1.0f / 30;
    for (int m = 0; m <= 3; ++m) for (int d = 0; d < (m ? DIRS : 1); ++d) {
        const float mag = m * most / 3, a = (float)d * TAU / DIRS, tx = cosf(a) * mag, ty = sinf(a) * mag;
        const float s = fmaxf(try_(g, tx, ty, horizon, dt, 0), try_(g, tx, ty, horizon, dt, 1));
        if (s > best) { best = s; bx = tx; by = ty; }
    }
    out[0] = bx; out[1] = by; out[2] = best;
}
int sim_mp(ma_t *g, int x, int y) { return mp_(g, x, y); } float sim_dist(ma_t *g, int x, int y) { return s_dist[y * g->bw + x]; }
/* the bonus, played straight */
void sim_skee(ma_t *g, int kind, int lost) { g->bag[0] = g->bag[1] = g->bag[2] = (uint8_t)kind; feel(g); skee(g, lost); }
int sim_skee_frame(ma_t *g, float dt, float tx, float ty) { g->t += dt; g->tx = tx; g->ty = ty; sk_tick(g, dt); lights(g, dt); return g->sk.part; }
void sim_skee_state(ma_t *g, float *o) { o[0] = g->x; o[1] = g->y; o[2] = g->sk.z; o[3] = (float)g->sk.part; o[4] = (float)g->sk.total; o[5] = g->cy; o[6] = g->sk.view; }
