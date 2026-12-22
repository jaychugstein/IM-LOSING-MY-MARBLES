/* ---------------------------------------------------------------- the boards */
/* Every board is drawn as straight walls at any angle, holes, drops with planks over them, and things that move.
   host/gen.py draws them out and checks them; the numbers end up in ma_levels.inc */
#define BALL 5.5f             /* these match the drawing to the dot: 11 dots across, and 7 when it's shrunk */
#define HOLE 7.0f
#define LIP 3.0f              /* how far out from a hole you start to feel it */
#define WALL_T 3.0f           /* a wall is 6 dots thick: 3 each side of its line */
#define GATE_T 2.5f
#define DOOR_T 1.5f
#define BW ((int)g->bw)
#define BH ((int)g->bh)
enum { TH_HOLE = 1, TH_SLIDE, TH_ORBIT, TH_SAFE, TH_GATE, TH_DOOR, TH_SPARE1, TH_SPARE2, TH_ROOF };      /* the spares were the power-ups, which are gone */
enum { PO_DROP = 0, PO_PLANK };
enum { MP_FLOOR = 0, MP_WALL, MP_OUT, MP_DROP };
#define LV_DARK 1
/* name, size, start, finish; then the walls (x0 y0 x1 y1 each), the things (8 numbers each: what, then where and how),
   the drops and planks (what, how many corners, then the corners), and the way through, which only the lights use */
typedef struct { const char *name; int16_t w, h, sx, sy, ex, ey; uint16_t walls, things, polys, ways; uint8_t flags; const int16_t *wall, *thing, *poly, *way; } ma_level_t;
#include "ma_levels.inc"
static void move_holes(ma_t *g);
static uint32_t rnd(ma_t *g) { g->rnd ^= g->rnd << 13; g->rnd ^= g->rnd >> 17; g->rnd ^= g->rnd << 5; return g->rnd; }
/* ---- the map: two bits a dot */
static int mp_(const ma_t *g, int x, int y) { if (x < 0 || y < 0 || x >= BW || y >= BH || !g->map) return MP_OUT; const int i = (y * BW) + x; return (g->map[i >> 2] >> ((i & 3) * 2)) & 3; }
static void mp_set(ma_t *g, int x, int y, int v) { if (x < 0 || y < 0 || x >= BW || y >= BH) return; const int i = (y * BW) + x; uint8_t *q = &g->map[i >> 2]; const int s = (i & 3) * 2; *q = (uint8_t)((*q & ~(3 << s)) | (v << s)); }
static bool inside_(const int16_t *p, int n, float x, float y)      /* is a spot inside a shape with n corners */
{
    bool in = false; for (int i = 0, j = n - 1; i < n; j = i++) { const float xi = p[i * 2], yi = p[(i * 2) + 1], xj = p[j * 2], yj = p[(j * 2) + 1]; if (((yi > y) != (yj > y)) && (x < ((xj - xi) * (y - yi) / (yj - yi)) + xi)) in = !in; }
    return in;
}
/* how far a spot is from a wall's line, and which way is off it */
static float seg_gap(float x0, float y0, float x1, float y1, float x, float y, float *nx, float *ny)
{
    const float ux = x1 - x0, uy = y1 - y0, l = (ux * ux) + (uy * uy); float k = l > .001f ? (((x - x0) * ux) + ((y - y0) * uy)) / l : 0; k = k < 0 ? 0 : (k > 1 ? 1 : k);
    const float dx = x - (x0 + (ux * k)), dy = y - (y0 + (uy * k)), d = sqrtf((dx * dx) + (dy * dy)); if (d > .0001f) { *nx = dx / d; *ny = dy / d; } else { *nx = 0; *ny = -1; } return d;
}
static float gap_(const ma_wall_t *w, float x, float y) { float nx, ny; return seg_gap(w->x0, w->y0, w->x1, w->y1, x, y, &nx, &ny) - w->t; }
static void build_map(ma_t *g, const ma_level_t *L)
{
    const int n = (BW * BH + 3) / 4; (void)memset(g->map, 0, (size_t)n);
    for (int k = 0, at = 0; k < L->polys; ++k) {      /* the drops, then the planks over them */
        const int16_t *p = &L->poly[at + 2]; const int c = L->poly[at + 1], what = L->poly[at]; int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999;
        for (int i = 0; i < c; ++i) { x0 = p[i * 2] < x0 ? p[i * 2] : x0; x1 = p[i * 2] > x1 ? p[i * 2] : x1; y0 = p[(i * 2) + 1] < y0 ? p[(i * 2) + 1] : y0; y1 = p[(i * 2) + 1] > y1 ? p[(i * 2) + 1] : y1; }
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) if (inside_(p, c, (float)x + .5f, (float)y + .5f)) mp_set(g, x, y, what == PO_DROP ? MP_DROP : MP_FLOOR);
        at += 2 + (c * 2);
    }
    for (int k = 0; k < L->walls; ++k) {              /* exactly where the marble bumps into them */
        const int16_t *w = &L->wall[k * 4]; const int x0 = (w[0] < w[2] ? w[0] : w[2]) - 4, x1 = (w[0] > w[2] ? w[0] : w[2]) + 4, y0 = (w[1] < w[3] ? w[1] : w[3]) - 4, y1 = (w[1] > w[3] ? w[1] : w[3]) + 4;
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { float nx, ny; if (seg_gap(w[0], w[1], w[2], w[3], (float)x + .5f, (float)y + .5f, &nx, &ny) < WALL_T) mp_set(g, x, y, MP_WALL); }
    }
    /* everything the marble can't get to is shaded. Floor spreads out from the start, through drops too */
    for (int y = 0; y < BH; ++y) for (int x = 0; x < BW; ++x) if (mp_(g, x, y) == MP_FLOOR) mp_set(g, x, y, MP_OUT);
    mp_set(g, L->sx, L->sy, MP_FLOOR);
    for (bool more = true; more; ) {
        more = false;
        for (int y = 0; y < BH; ++y) for (int x = 0; x < BW; ++x) if (mp_(g, x, y) == MP_OUT) { const int a = mp_(g, x - 1, y), b = mp_(g, x, y - 1); if (a == MP_FLOOR || a == MP_DROP || b == MP_FLOOR || b == MP_DROP) { mp_set(g, x, y, MP_FLOOR); more = true; } }
        for (int y = BH - 1; y >= 0; --y) for (int x = BW - 1; x >= 0; --x) if (mp_(g, x, y) == MP_OUT) { const int a = mp_(g, x + 1, y), b = mp_(g, x, y + 1); if (a == MP_FLOOR || a == MP_DROP || b == MP_FLOOR || b == MP_DROP) { mp_set(g, x, y, MP_FLOOR); more = true; } }
    }
}
static void load(ma_t *g, int n)
{
    const ma_level_t *L = &LEVEL[n]; g->level = (uint8_t)n; g->bw = L->w; g->bh = L->h; g->holes = g->gates = g->doors = g->safes = g->roofs = 0;
    g->start.x = L->sx; g->start.y = L->sy; g->end.x = L->ex; g->end.y = L->ey;
    for (int i = 0; i < L->things; ++i) {
        const int16_t *t = &L->thing[i * 8]; const int k = t[0];
        if ((k == TH_HOLE || k == TH_SLIDE || k == TH_ORBIT) && g->holes < MA_HOLES) {
            ma_hole_t *h = &g->hole[g->holes++]; (void)memset(h, 0, sizeof(*h)); h->r = HOLE; h->x = (float)t[1]; h->y = (float)t[2]; h->ax = t[1]; h->ay = t[2];
            if (k == TH_SLIDE) { h->how = 1; h->bx = t[3]; h->by = t[4]; h->period = (uint8_t)t[5]; h->phase = (uint8_t)t[6]; }
            if (k == TH_ORBIT) { h->how = 2; h->bx = t[3]; h->period = (uint8_t)t[4]; h->phase = (uint8_t)t[5]; h->way = (int8_t)t[6]; }
        }
        else if (k == TH_SAFE && g->safes < 10) { g->safe[g->safes].x = t[1]; g->safe[g->safes++].y = t[2]; }
        else if (k == TH_GATE && g->gates < 16) { ma_gate_t *p = &g->gate[g->gates++]; p->x = t[1]; p->y = t[2]; p->dx = t[3]; p->dy = t[4]; p->len = (uint8_t)t[5]; p->period = (uint8_t)t[6]; p->phase = (uint8_t)t[7]; p->shut = 55; p->at = 1; }
        else if (k == TH_DOOR && g->doors < 12) { ma_door_t *p = &g->door[g->doors++]; p->x = t[1]; p->y = t[2]; p->len = (uint8_t)t[3]; p->speed = (float)t[4] * .01745f; p->way = t[4] < 0 ? -1 : 1; p->a = (float)t[5] * .01745f; }
        else if (k == TH_ROOF && g->roofs < 10) { for (int j = 0; j < 4; ++j) g->roof[g->roofs][j] = t[1 + j]; g->roofs++; }
    }
    g->ways = L->ways > 96 ? 96 : L->ways; g->plen = 0;
    for (int i = 0; i < g->ways; ++i) { g->way[i].x = L->way[i * 2]; g->way[i].y = L->way[(i * 2) + 1]; if (i) { const float dx = (float)(g->way[i].x - g->way[i - 1].x), dy = (float)(g->way[i].y - g->way[i - 1].y); g->plen += sqrtf((dx * dx) + (dy * dy)); } g->wlen[i] = g->plen; }
    { const float c = g->clock; g->clock = 0; move_holes(g); g->clock = c; }
    if (g->map) build_map(g, L);
}
/* how far along the way through you are, for the lights. It only looks near where you were, so a lane next door doesn't count */
static void progress_(ma_t *g)
{
    float best = 1e9f, at = g->prog; const bool all = g->prog < 0;      /* less than 0: look everywhere */
    for (int i = 1; i < g->ways; ++i) {
        if (!all && (g->wlen[i] < g->prog - 90 || g->wlen[i - 1] > g->prog + 140)) continue;
        const float ax = g->way[i - 1].x, ay = g->way[i - 1].y, ux = (float)g->way[i].x - ax, uy = (float)g->way[i].y - ay, l = (ux * ux) + (uy * uy) + .01f, k = clampf((((g->x - ax) * ux) + ((g->y - ay) * uy)) / l, 0, 1), dx = g->x - (ax + (ux * k)), dy = g->y - (ay + (uy * k)), d = (dx * dx) + (dy * dy);
        if (d < best) { best = d; at = g->wlen[i - 1] + (k * sqrtf(l)); }
    }
    g->prog = at < 0 ? 0 : at;
}

/* ---------------------------------------------------------------- rolling */
enum { EV_HIT = 1, EV_FALL = 2, EV_SAVE = 4, EV_WIN = 8 };
static void roll_mat(float *m, float r, float dx, float dy)      /* turns the marks on a marble to match how far it rolled */
{
    const float d = sqrtf((dx * dx) + (dy * dy)); if (d < .001f) return;
    const float kx = -dy / d, ky = dx / d, a = d / r, c = cosf(a), s = sinf(a);      /* z is towards you */
    for (int i = 0; i < 3; ++i) { float *v = &m[i * 3]; const float q = ((kx * v[0]) + (ky * v[1])) * (1 - c), x = (v[0] * c) + (ky * v[2] * s) + (kx * q), y = (v[1] * c) - (kx * v[2] * s) + (ky * q), z = (v[2] * c) + (((kx * v[1]) - (ky * v[0])) * s); const float n = 1 / sqrtf((x * x) + (y * y) + (z * z)); v[0] = x * n; v[1] = y * n; v[2] = z * n; }
}
static void spin(ma_t *g, float dx, float dy) { roll_mat(g->m, g->r > 1 ? g->r : BALL, dx, dy); }
static ma_wall_t gate_bar(const ma_gate_t *p, float at) { ma_wall_t w; const float l = sqrtf((float)((p->dx * p->dx) + (p->dy * p->dy))) + .001f, n = at * (float)p->len; w.x0 = p->x; w.y0 = p->y; w.x1 = (float)p->x + ((float)p->dx / l * n); w.y1 = (float)p->y + ((float)p->dy / l * n); w.t = GATE_T; return w; }
static void door_ends(const ma_door_t *p, float a, ma_wall_t *w) { const float c = cosf(a) * p->len, s = sinf(a) * p->len; w->x0 = (float)p->x + .5f - c; w->y0 = (float)p->y + .5f - s; w->x1 = (float)p->x + .5f + c; w->y1 = (float)p->y + .5f + s; w->t = DOOR_T; }
static float wave_(const ma_t *g, int period, int phase) { return (g->clock / ((float)period * .1f)) + ((float)phase / 256.0f); }      /* in turns */
static void move_holes(ma_t *g)
{
    for (int i = 0; i < g->holes; ++i) {
        ma_hole_t *h = &g->hole[i]; if (!h->how) continue; const float q = wave_(g, h->period, h->phase) * TAU;
        if (h->how == 1) { const float k = .5f - (.5f * cosf(q)); h->x = (float)h->ax + ((float)(h->bx - h->ax) * k); h->y = (float)h->ay + ((float)(h->by - h->ay) * k); }
        else { h->x = (float)h->ax + ((float)h->bx * cosf(q * (float)h->way)); h->y = (float)h->ay + ((float)h->bx * sinf(q * (float)h->way)); }
    }
}
static void machines(ma_t *g, float dt)              /* gates, doors and holes that move, all on the same clock */
{
    for (int i = 0; i < g->gates; ++i) {
        ma_gate_t *p = &g->gate[i]; const float q = part_(wave_(g, p->period, p->phase)), want = q < (float)p->shut / 100 ? 1 : 0, at = p->at + clampf(want - p->at, -dt * 3.2f, dt * 3.2f); const ma_wall_t w = gate_bar(p, at);
        if (at < p->at || gap_(&w, g->x, g->y) > g->r) p->at = at;      /* it waits if you're in the way */
    }
    move_holes(g);
    for (int i = 0; i < g->doors; ++i) {              /* it gives way if you're wedged */
        ma_door_t *p = &g->door[i]; const float a = p->a + (p->speed * dt); ma_wall_t w0, w1; door_ends(p, p->a, &w0); door_ends(p, a, &w1);
        if (gap_(&w1, g->x, g->y) > g->r - 1.1f || gap_(&w0, g->x, g->y) < gap_(&w1, g->x, g->y)) { p->a = a; } if (p->a > TAU) p->a -= TAU; if (p->a < 0) p->a += TAU;
    }
}
/* the walls close enough to matter just now */
static int close_(ma_t *g, ma_wall_t *to, int most)
{
    int n = 0; const ma_level_t *L = &LEVEL[g->level];
    for (int i = 0; i < L->walls && n < most; ++i) {
        const int16_t *w = &L->wall[i * 4]; const float x0 = w[0] < w[2] ? w[0] : w[2], x1 = w[0] > w[2] ? w[0] : w[2], y0 = w[1] < w[3] ? w[1] : w[3], y1 = w[1] > w[3] ? w[1] : w[3];
        if (g->x > x0 - 24 && g->x < x1 + 24 && g->y > y0 - 24 && g->y < y1 + 24) { ma_wall_t *q = &to[n++]; q->x0 = w[0]; q->y0 = w[1]; q->x1 = w[2]; q->y1 = w[3]; q->t = WALL_T; }
    }
    for (int i = 0; i < g->gates && n < most; ++i) { const ma_wall_t w = gate_bar(&g->gate[i], g->gate[i].at); if (g->gate[i].at > .02f && gap_(&w, g->x, g->y) < 24) to[n++] = w; }
    return n;
}
static int mine(const ma_t *g);
static float wide_(const ma_t *g);
static bool roofed(const ma_t *g, float x, float y) { for (int i = 0; i < g->roofs; ++i) if (x >= g->roof[i][0] && x < g->roof[i][2] && y >= g->roof[i][1] && y < g->roof[i][3]) return true; return false; }
static int roll_(ma_t *g, const ma_wall_t *near, int nears, float dt)
{
    int ev = 0;
    const float most = g->most, late = g->lag > 0 ? 1 - expf(-dt / g->lag) : 1;
    g->ax += ((g->pull * sinf(g->tx * .01745f)) - g->ax) * late; g->ay += ((g->pull * sinf(g->ty * .01745f)) - g->ay) * late; g->vx += g->ax * dt; g->vy += g->ay * dt;
    const float v = sqrtf((g->vx * g->vx) + (g->vy * g->vy)), slow = ((v * g->drag) + (v > 1 ? 5 : 0)) * dt; if (v > 0) { const float q = fmaxf(0, (v - slow) / v) * (v > most ? most / v : 1); g->vx *= q; g->vy *= q; }
    /* tipping over the edge of a hole */
    g->near = 99;
    for (int i = 0; i < g->holes; ++i) {
        const float R = g->hole[i].r; if (R < 1) continue; const float dx = g->hole[i].x + .5f - g->x, dy = g->hole[i].y + .5f - g->y; if (fabsf(dx) > 34 || fabsf(dy) > 34) continue;
        const float d = sqrtf((dx * dx) + (dy * dy)) + .001f; if (d - R < g->near) { g->near = d - R; g->nx = dx / d; g->ny = dy / d; }
        if (d < R + .5f - g->hang) { g->hx = g->hole[i].x + .5f; g->hy = g->hole[i].y + .5f; return EV_FALL; }
        const float lean = (R + .5f + LIP - g->hang - d) / LIP; if (lean > 0) { const float q = lean * (120 + (190 * lean)) * dt / d; g->vx += dx * q; g->vy += dy * q; }      /* over the edge is in, and the rim tips you towards it */
    }
    if (mp_(g, (int)floorf(g->x), (int)floorf(g->y)) == MP_DROP) {      /* off the edge of a plank */
        { const float q = v > 1 ? 5 / v : 0; g->hx = g->x + (g->vx * q); g->hy = g->y + (g->vy * q); return EV_FALL; }
    } else for (int k = 0; k < 8; ++k) {     /* how close the edge is, for the lights */
        const float a = (float)k * .785f, ex = cosf(a), ey = sinf(a); for (int s = 3; s <= 12; s += 3) if (mp_(g, (int)floorf(g->x + (ex * (float)s)), (int)floorf(g->y + (ey * (float)s))) == MP_DROP) { if ((float)s - 3 < g->near) { g->near = (float)s - 3; g->nx = ex; g->ny = ey; } break; }
    }
    const float ox = g->x, oy = g->y; g->x += g->vx * dt; g->y += g->vy * dt;
    for (int i = 0; i < g->doors; ++i) {
        const ma_door_t *p = &g->door[i]; if (fabsf(g->x - (float)p->x) > 30 || fabsf(g->y - (float)p->y) > 30) continue; ma_wall_t w; door_ends(p, p->a, &w); float nx, ny; const float d = seg_gap(w.x0, w.y0, w.x1, w.y1, g->x, g->y, &nx, &ny) - DOOR_T; if (d >= g->r) continue;
        const float sx = -(g->y - ((float)p->y + .5f)) * p->speed, sy = (g->x - ((float)p->x + .5f)) * p->speed, n = ((g->vx - sx) * nx) + ((g->vy - sy) * ny); g->x += nx * (g->r - d); g->y += ny * (g->r - d);      /* it's moving, so it shoves */
        if (n < 0) { const float b = n < -14 ? g->bounce : 1; g->vx -= nx * n * b; g->vy -= ny * n * b; if (n < -26) { ev |= EV_HIT; g->hit = fmaxf(g->hit, -n); } }
    }
    for (int pass = 0; pass < 3; ++pass) for (int i = 0; i < nears; ++i) {
        const ma_wall_t *w = &near[i]; float nx, ny; const float d = seg_gap(w->x0, w->y0, w->x1, w->y1, g->x, g->y, &nx, &ny), want = g->r + w->t;
        if (d >= want) continue;
        g->x += nx * (want - d); g->y += ny * (want - d); const float n = (g->vx * nx) + (g->vy * ny);
        if (n < 0) { const float b = n < -14 ? g->bounce : 1; g->vx -= nx * n * b; g->vy -= ny * n * b; if (n < -26) { ev |= EV_HIT; g->hit = fmaxf(g->hit, -n); } }
    }
    spin(g, g->x - ox, g->y - oy); const float gone = sqrtf(((g->x - ox) * (g->x - ox)) + ((g->y - oy) * (g->y - oy))); g->rolled += gone; g->turned += (g->x - ox) / (TAU * (g->r > 1 ? g->r : BALL)); if (g->worn < 9000) g->worn += gone;
    { const float w = wide_(g); if (w < g->full) { g->full = w; if (g->r > w) g->r = w; } }
    if (g->r < g->full) { bool fits = true; for (int i = 0; i < nears; ++i) if (gap_(&near[i], g->x, g->y) < g->full) fits = false; if (fits) g->r = g->full; }
    for (int i = g->saved; i < g->safes; ++i) { const float dx = g->x - (float)g->safe[i].x, dy = g->y - (float)g->safe[i].y; if ((dx * dx) + (dy * dy) < 13 * 13) { g->saved = (uint8_t)(i + 1); ev |= EV_SAVE; } }      /* diamonds: you've only got to roll over one */
    g->hid = roofed(g, g->x, g->y);
    if (fabsf(g->x - (float)g->end.x) < 9 && fabsf(g->y - (float)g->end.y) < 9) ev |= EV_WIN;
    return ev;
}
