/* ---------------------------------------------------------------- the boards */
#define PITCH 36              /* one square of the board, wall to wall */
#define HALF 18
#define EDGE 3
#define LANE 15               /* from the middle of a lane to its wall */
#define BW ((g->cols * PITCH) + (EDGE * 2))
#define BH ((g->rows * PITCH) + (EDGE * 2))
#define BALL 5.5f             /* these match the drawing to the dot: 11 dots across, and 7 when it's shrunk */
#define SMALL 3.5f
#define HOLE 7.0f
#define PLANK ((int)g->plank)      /* half of a bridge. They start wide and get narrower */
#define LIP 3.0f              /* how far out from a hole you start to feel it */
#define DECK 11               /* half of a flyover, where one way goes over another */
/* way: the way through, one letter a square. what: what's in each square along it.
   . nothing  h H a hole on one side or the other  p P a hole that patrols up and down one side of the lane  B a bridge  T a tunnel  i ice  > < a belt with you or against you
   g a gate on the way in  m a gap only a small marble fits  w a hole that glides from side to side  z a hole on both sides, so you thread between them  n a doorway not much wider than a marble  C a place to come back to  s small  v float
   r a revolving door  k a floor that falls away behind you
   A way that crosses itself goes over and under. */
typedef struct { const char *name; uint8_t cols, rows, c, r; const char *way, *what; } ma_level_t;
#include "ma_levels.inc"
static uint32_t rnd(ma_t *g) { g->rnd ^= g->rnd << 13; g->rnd ^= g->rnd >> 17; g->rnd ^= g->rnd << 5; return g->rnd; }
static bool in_(const ma_t *g, int c, int r) { return c >= 0 && r >= 0 && c < g->cols && r < g->rows; }
static int ih(const ma_t *g, int c, int r) { return in_(g, c, r) ? g->idx[r][c] : -9; }                 /* going left and right */
static int iv(const ma_t *g, int c, int r) { return !in_(g, c, r) ? -9 : (g->under[r][c] >= 0 ? g->under[r][c] : g->idx[r][c]); }      /* going up and down */
static bool plain(const ma_t *g, int i) { const char k = g->step[i]; return k == '.' || k == 'h' || k == 'H'; }
static bool open_(const ma_t *g, int a, int b)
{
    if (a < 0 || b < 0) return false;
    const int d = a > b ? a - b : b - a, lo = a < b ? a : b; if (d == 1) return true;
    if (d != 3 || lo % 3 == 0) return false;
    for (int i = lo; i <= lo + 3; ++i) if (!plain(g, i) || g->under[(g->cell[i].y - EDGE) / PITCH][(g->cell[i].x - EDGE) / PITCH] >= 0) return false;
    return true;
}
/* empty space: a bridge's drop, or a square that's nothing but drop. No walls between them, so it's one big black hole to look at */
static bool drop(const ma_t *g, int c, int r) { return in_(g, c, r) && (g->kind[r][c] == 'B' || g->kind[r][c] == 'V'); }
static void wall_(ma_t *g, int x0, int y0, int x1, int y1) { if (g->walls < 150 && x1 > x0 && y1 > y0) { ma_wall_t *w = &g->wall[g->walls++]; w->x0 = (int16_t)x0; w->y0 = (int16_t)y0; w->x1 = (int16_t)x1; w->y1 = (int16_t)y1; } }
static void hole_(ma_t *g, int x, int y, int blink)
{
    for (int k = 0; k < g->holes; ++k) { const int dx = g->hole[k].x - x, dy = g->hole[k].y - y; if ((dx * dx) + (dy * dy) < 27 * 27) return; }
    if (g->holes < MA_CELLS) { ma_hole_t *h = &g->hole[g->holes++]; h->x = (int16_t)x; h->y = (int16_t)y; h->blink = (uint8_t)blink; h->r = HOLE; h->hx = h->x; h->hy = h->y; h->sx = h->sy = 0; }
}
static void load(ma_t *g, int n)
{
    const ma_level_t *L = &LEVEL[n]; int c = L->c, r = L->r; g->level = (uint8_t)n; g->plank = n < 8 ? 11 : 10; g->cols = L->cols; g->rows = L->rows; g->cells = g->walls = g->holes = g->gates = g->gifts = g->doors = 0;
    (void)memset(g->idx, -1, sizeof(g->idx)); (void)memset(g->under, -1, sizeof(g->under)); (void)memset(g->kind, '#', sizeof(g->kind)); (void)memset(g->join, 0, sizeof(g->join)); (void)snprintf(g->step, sizeof(g->step), "%s", L->what);
    for (int i = 0; i < MA_CELLS; ++i) {
        const char k = L->way[i];
        if (g->idx[r][c] < 0) { g->idx[r][c] = (int8_t)i; g->kind[r][c] = g->step[i]; }
        else { if (k == 'R' || k == 'L') { g->under[r][c] = g->idx[r][c]; g->idx[r][c] = (int8_t)i; } else g->under[r][c] = (int8_t)i; g->kind[r][c] = 'X'; }
        g->cell[i].x = (int16_t)(EDGE + (c * PITCH) + HALF); g->cell[i].y = (int16_t)(EDGE + (r * PITCH) + HALF); g->cells++;
        if (!k) break;
        const int d = k == 'R' ? 0 : (k == 'D' ? 1 : (k == 'L' ? 2 : 3)); g->join[r][c] |= (uint8_t)(1 << d); if (d == 0) c++; else if (d == 1) r++; else if (d == 2) c--; else r--; g->join[r][c] |= (uint8_t)(1 << ((d + 2) & 3));
    }
    if (strchr(L->what, 'B')) for (int q = 0; q < g->rows; ++q) for (int p = 0; p < g->cols; ++p) if (g->kind[q][p] == '#') g->kind[q][p] = 'V';
    /* walls: long ones wherever there are several in a row */
    wall_(g, 0, 0, BW, EDGE); wall_(g, 0, BH - EDGE, BW, BH); wall_(g, 0, EDGE, EDGE, BH - EDGE); wall_(g, BW - EDGE, EDGE, BW, BH - EDGE);
    for (int q = 1; q < g->cols; ++q) for (int a = -1, j = 0; j <= g->rows; ++j) { const bool w = j < g->rows && !open_(g, ih(g, q - 1, j), ih(g, q, j)) && !(drop(g, q - 1, j) && drop(g, q, j)); if (w && a < 0) a = j; if (!w && a >= 0) { const int x = EDGE + (q * PITCH); wall_(g, x - 3, EDGE + (a * PITCH) - (a ? 3 : 0), x + 3, EDGE + (j * PITCH) + (j < g->rows ? 3 : 0)); a = -1; } }
    for (int q = 1; q < g->rows; ++q) for (int a = -1, j = 0; j <= g->cols; ++j) { const bool w = j < g->cols && !open_(g, iv(g, j, q - 1), iv(g, j, q)) && !(drop(g, j, q - 1) && drop(g, j, q)); if (w && a < 0) a = j; if (!w && a >= 0) { const int y = EDGE + (q * PITCH); wall_(g, EDGE + (a * PITCH) - (a ? 3 : 0), y - 3, EDGE + (j * PITCH) + (j < g->cols ? 3 : 0), y + 3); a = -1; } }
    for (int q = 0; q < g->rows; ++q) for (int p = 0; p < g->cols; ++p) {
        const int x = EDGE + (p * PITCH), y = EDGE + (q * PITCH);
        if (g->kind[q][p] == '#') {                   /* squares nobody uses are one solid block, as big as it'll go */
            int w = 1, h = 1; while (p + w < g->cols && g->kind[q][p + w] == '#') w++;
            for (bool all = true; all && q + h < g->rows; ) { for (int a = 0; a < w; ++a) all = all && g->kind[q + h][p + a] == '#'; if (all) h++; }
            for (int b = 0; b < h; ++b) for (int a = 0; a < w; ++a) g->kind[q + b][p + a] = '=';
            wall_(g, x - 3, y - 3, x + (w * PITCH) + 3, y + (h * PITCH) + 3);
        }
        if (g->kind[q][p] == 'X') for (int e = 0; e < 2; ++e) { const int X = x + (e * PITCH); wall_(g, X - 3, y, X + 3, y + HALF - DECK); wall_(g, X - 3, y + HALF + DECK, X + 3, y + PITCH); }
        /* a hole in the middle of every little square room */
        if (p && q) { const int a = ih(g, p - 1, q - 1), b = ih(g, p, q - 1), d = ih(g, p, q), e = ih(g, p - 1, q); if (open_(g, a, b) && open_(g, b, d) && open_(g, d, e) && open_(g, e, a) && plain(g, a) && plain(g, b) && plain(g, d) && plain(g, e)) hole_(g, x, y, 0); }
    }
    for (int i = 1; i < g->cells; ++i) {
        const ma_spot_t a = g->cell[i - 1], b = g->cell[i], d = g->cell[i + 1 < g->cells ? i + 1 : i]; const int ux = (b.x - a.x) / PITCH, uy = (b.y - a.y) / PITCH, vx = (d.x - b.x) / PITCH, vy = (d.y - b.y) / PITCH; const bool ahead = ux == vx && uy == vy; const char k = g->step[i]; const int side = k == 'H' ? 1 : -1, ex = b.x - (ux * HALF), ey = b.y - (uy * HALF);
        if (k == 'h' || k == 'H') hole_(g, ahead ? b.x + (uy * 8 * side) : b.x + ((ux - vx) * 8), ahead ? b.y + (ux * 8 * side) : b.y + ((uy - vy) * 8), 0);
        else if (k == 'p' || k == 'P') { const int e = k == 'P' ? 1 : -1; if (g->holes < MA_CELLS) { ma_hole_t *p = &g->hole[g->holes++]; (void)memset(p, 0, sizeof(*p)); p->x = p->hx = (int16_t)(b.x + (uy * 8 * e)); p->y = p->hy = (int16_t)(b.y + (ux * 8 * e)); p->r = HOLE; p->blink = (uint8_t)(20 + (i % 5)); p->sx = (int8_t)(ux ? 1 : 0); p->sy = (int8_t)(ux ? 0 : 1); } }
        else if (k == 'w') { const int was = g->holes; hole_(g, b.x, b.y, 0); if (g->holes > was) { ma_hole_t *p = &g->hole[was]; p->blink = (uint8_t)(10 + (i % 4)); p->sx = (int8_t)(uy ? 1 : 0); p->sy = (int8_t)(uy ? 0 : 1); } }
        else if (k == 'g' && g->gates < 10) { ma_gate_t *p = &g->gate[g->gates++]; p->x = (int16_t)ex; p->y = (int16_t)ey; p->tall = ux != 0; p->phase = (float)(i % 4) * .7f; p->at = 1; }
        else if (k == 'r' && g->doors < 10) { ma_door_t *p = &g->door[g->doors++]; p->x = b.x; p->y = b.y; p->way = i & 1 ? 1 : -1; p->a = (float)(i % 7) * .45f; }
        else if (k == 'z') { for (int e = -1; e <= 1; e += 2) if (g->holes < MA_CELLS) { ma_hole_t *p = &g->hole[g->holes++]; (void)memset(p, 0, sizeof(*p)); p->x = (int16_t)(b.x + (uy ? e * 15 : 0)); p->y = (int16_t)(b.y + (uy ? 0 : e * 15)); p->hx = p->x; p->hy = p->y; p->r = HOLE; } }
        else if (k == 'n') { if (ux) { wall_(g, ex - 3, ey - HALF, ex + 3, ey - 7); wall_(g, ex - 3, ey + 8, ex + 3, ey + HALF); } else { wall_(g, ex - HALF, ey - 3, ex - 7, ey + 3); wall_(g, ex + 8, ey - 3, ex + HALF, ey + 3); } }
        else if (k == 'm') { if (ux) { wall_(g, ex - 3, ey - HALF, ex + 3, ey - 5); wall_(g, ex - 3, ey + 5, ex + 3, ey + HALF); } else { wall_(g, ex - HALF, ey - 3, ex - 5, ey + 3); wall_(g, ex + 5, ey - 3, ex + HALF, ey + 3); } }
        else if ((k == 's' || k == 'v') && g->gifts < 12) { ma_gift_t *p = &g->gift[g->gifts++]; p->x = b.x; p->y = b.y; p->kind = k == 's' ? P_SMALL : P_FLOAT; p->gone = 0; }
    }
}

/* ---------------------------------------------------------------- rolling */
enum { EV_HIT = 1, EV_FALL = 2, EV_SAVE = 4, EV_WIN = 8, EV_GIFT = 16, EV_OVER = 32 };
#define BAR 13.0f             /* half as long as a revolving door */
static float bar_gap(const ma_door_t *p, float a, float x, float y, float *nx, float *ny)      /* how far from the bar, and which way is off it */
{
    const float c = cosf(a), s = sinf(a), dx = x - ((float)p->x + .5f), dy = y - ((float)p->y + .5f), u = clampf((dx * c) + (dy * s), -BAR, BAR), ox = dx - (u * c), oy = dy - (u * s), d = sqrtf((ox * ox) + (oy * oy)) + .0001f; *nx = ox / d; *ny = oy / d; return d - 1.5f;
}
/* which way along the lane a square is crossed */
static void along(const ma_t *g, int i, int *ux, int *uy) { const ma_spot_t a = g->cell[i ? i - 1 : 0], b = g->cell[i ? i : 1]; *ux = (b.x - a.x) / PITCH; *uy = (b.y - a.y) / PITCH; }
/* a crumbling floor goes in three strips, nearest the way you came in first */
static bool fallen(const ma_t *g, int c, int r, int strip) { return g->crumb[r][c] > .66f + ((float)strip * .4f); }
static void roll_mat(float *m, float r, float dx, float dy)      /* turns the marks on a marble to match how far it rolled */
{
    const float d = sqrtf((dx * dx) + (dy * dy)); if (d < .001f) return;
    const float kx = -dy / d, ky = dx / d, a = d / r, c = cosf(a), s = sinf(a);      /* z is towards you */
    for (int i = 0; i < 3; ++i) { float *v = &m[i * 3]; const float q = ((kx * v[0]) + (ky * v[1])) * (1 - c), x = (v[0] * c) + (ky * v[2] * s) + (kx * q), y = (v[1] * c) - (kx * v[2] * s) + (ky * q), z = (v[2] * c) + (((kx * v[1]) - (ky * v[0])) * s); const float n = 1 / sqrtf((x * x) + (y * y) + (z * z)); v[0] = x * n; v[1] = y * n; v[2] = z * n; }
}
static void spin(ma_t *g, float dx, float dy) { roll_mat(g->m, g->r > 1 ? g->r : BALL, dx, dy); }
static ma_wall_t gate_box(const ma_gate_t *p, float at) { const int n = (int)(at * (LANE * 2)); ma_wall_t w = {p->x, p->y, p->x, p->y}; if (p->tall) { w.x0 -= 3; w.x1 += 3; w.y0 -= LANE; w.y1 = (int16_t)(w.y0 + n); } else { w.y0 -= 3; w.y1 += 3; w.x0 -= LANE; w.x1 = (int16_t)(w.x0 + n); } return w; }
static float gap_(const ma_wall_t *w, float x, float y) { const float dx = x - clampf(x, w->x0, w->x1), dy = y - clampf(y, w->y0, w->y1); return sqrtf((dx * dx) + (dy * dy)); }
static void machines(ma_t *g, float dt)              /* gates and holes that open and shut, all on the same clock */
{
    for (int i = 0; i < g->gates; ++i) { ma_gate_t *p = &g->gate[i]; const float q = fmodf(g->clock + p->phase, 3.4f), want = q < 1.9f ? 0 : 1, at = p->at + clampf(want - p->at, -dt * 4, dt * 4); const ma_wall_t w = gate_box(p, at); if (at < p->at || gap_(&w, g->x, g->y) > g->r) p->at = at; }      /* it waits if you're in the way */
    for (int i = 0; i < g->holes; ++i) if (g->hole[i].sx || g->hole[i].sy) { ma_hole_t *h = &g->hole[i]; const float o = h->blink >= 20 ? 24 * sinf((g->clock * .62f) + ((float)h->blink * 1.3f)) : 8 * clampf(2.2f * sinf((g->clock * 1.1f) + ((float)h->blink * 1.9f)), -1, 1); h->x = (int16_t)lroundf((float)h->hx + (o * h->sx)); h->y = (int16_t)lroundf((float)h->hy + (o * h->sy)); }
    for (int i = 0; i < g->doors; ++i) { ma_door_t *p = &g->door[i]; const float a = p->a + ((float)p->way * dt * 1.05f); float nx, ny; if (bar_gap(p, a, g->x, g->y, &nx, &ny) > g->r - 1.1f || bar_gap(p, p->a, g->x, g->y, &nx, &ny) < bar_gap(p, a, g->x, g->y, &nx, &ny)) p->a = a; if (p->a > TAU) p->a -= TAU; if (p->a < 0) p->a += TAU; }      /* it gives way if you're wedged */
    for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) if (g->crumb[r][c] > 0 && g->crumb[r][c] < 9) g->crumb[r][c] += dt;
    for (int i = 0; i < g->gifts; ++i) if (g->gift[i].gone > 0 && !(g->power == g->gift[i].kind)) g->gift[i].gone = fmaxf(0, g->gift[i].gone - dt);      /* they come back */
}
/* the walls close enough to matter just now */
static int close_(ma_t *g, ma_wall_t *to, int most)
{
    int n = 0; const int c = ((int)g->x - EDGE) / PITCH, r = ((int)g->y - EDGE) / PITCH;
    for (int i = 0; i < g->walls && n < most; ++i) { const ma_wall_t *w = &g->wall[i]; if (g->x > (float)w->x0 - 20 && g->x < (float)w->x1 + 20 && g->y > (float)w->y0 - 20 && g->y < (float)w->y1 + 20) to[n++] = *w; }
    for (int i = 0; i < g->gates && n < most; ++i) { const ma_wall_t w = gate_box(&g->gate[i], g->gate[i].at); if (w.x1 > w.x0 && w.y1 > w.y0 && gap_(&w, g->x, g->y) < 20) to[n++] = w; }
    for (int q = r - 1; q <= r + 1; ++q) for (int p = c - 1; p <= c + 1; ++p) if (in_(g, p, q) && g->kind[q][p] == 'X' && (p == c || q == r) && n + 2 <= most) {      /* a flyover has different sides going over and under */
        const bool below = p == c && q == r ? g->below : p == c; const int x = EDGE + (p * PITCH), y = EDGE + (q * PITCH);
        for (int e = 0; e < 2; ++e) { ma_wall_t w; if (below) { w.x0 = (int16_t)(x - 3 + (e * PITCH)); w.x1 = (int16_t)(w.x0 + 6); w.y0 = (int16_t)y; w.y1 = (int16_t)(y + PITCH); } else { w.x0 = (int16_t)(x - 3); w.x1 = (int16_t)(x + PITCH + 3); w.y0 = (int16_t)(e ? y + HALF + DECK : y); w.y1 = (int16_t)(e ? y + PITCH : y + HALF - DECK); } to[n++] = w; }
    }
    return n;
}
static int mine(const ma_t *g);
static float wide_(const ma_t *g);
static int here(const ma_t *g, int c, int r) { return !in_(g, c, r) ? -1 : (g->kind[r][c] == 'X' && g->below ? g->under[r][c] : g->idx[r][c]); }
static int roll_(ma_t *g, const ma_wall_t *near, int nears, float dt)
{
    int ev = 0; const int C = ((int)g->x - EDGE) / PITCH, Q = ((int)g->y - EDGE) / PITCH; const char k = in_(g, C, Q) ? g->kind[Q][C] : '.'; const bool up = g->power == P_FLOAT;
    const float most = g->most, late = g->lag > 0 ? 1 - expf(-dt / g->lag) : 1;
    g->ax += ((g->pull * sinf(g->tx * .01745f)) - g->ax) * late; g->ay += ((g->pull * sinf(g->ty * .01745f)) - g->ay) * late; g->vx += g->ax * dt; g->vy += g->ay * dt;
    if ((k == '>' || k == '<') && !up) { const ma_spot_t a = g->cell[g->idx[Q][C]], b = g->cell[g->idx[Q][C] + 1]; const float s = (k == '>' ? 150.0f : -95.0f) * g->shove * dt / PITCH; g->vx += (float)(b.x - a.x) * s; g->vy += (float)(b.y - a.y) * s; }
    const float v = sqrtf((g->vx * g->vx) + (g->vy * g->vy)), slow = (k == 'i' ? v * g->bite : ((v * g->drag) + (v > 1 ? 5 : 0))) * dt; if (v > 0) { const float q = fmaxf(0, (v - slow) / v) * (v > most ? most / v : 1); g->vx *= q; g->vy *= q; }
    /* tipping over the edge of a hole */
    g->near = 99;
    if (!g->below || k != 'X') for (int i = 0; i < g->holes; ++i) {
        const float R = g->hole[i].r; if (R < 1) continue; const float dx = (float)g->hole[i].x + .5f - g->x, dy = (float)g->hole[i].y + .5f - g->y; if (fabsf(dx) > 30 || fabsf(dy) > 30) continue;
        const float d = sqrtf((dx * dx) + (dy * dy)) + .001f; if (d - R < g->near) { g->near = d - R; g->nx = dx / d; g->ny = dy / d; }
        if (up) continue;
        if (d < R + .5f - g->hang) { g->hx = (float)g->hole[i].x + .5f; g->hy = (float)g->hole[i].y + .5f; return EV_FALL; }
        const float lean = (R + .5f + LIP - g->hang - d) / LIP; if (lean > 0) { const float q = lean * (120 + (190 * lean)) * dt / d; g->vx += dx * q; g->vy += dy * q; }      /* over the edge is in, and the rim tips you towards it */
    }
    if (k == 'V' && !up) { g->hx = g->x + (g->vx * .05f); g->hy = g->y + (g->vy * .05f); return EV_FALL; }
    if (k == 'B' && !up) {                            /* the edge of a bridge */
        const float dx = g->x - (float)(EDGE + (C * PITCH) + HALF), dy = g->y - (float)(EDGE + (Q * PITCH) + HALF); const uint8_t j = g->join[Q][C]; float e = -99;
        if (fabsf(dx) <= PLANK && fabsf(dy) <= PLANK) e = PLANK - fminf(fabsf(dx), fabsf(dy));
        if (((j & 1) && dx > -PLANK) || ((j & 4) && dx < PLANK)) if (((j & 1) && dx >= 0) || ((j & 4) && dx <= 0) || fabsf(dx) <= PLANK) e = fmaxf(e, PLANK - fabsf(dy));
        if (((j & 2) && dy > -PLANK) || ((j & 8) && dy < PLANK)) if (((j & 2) && dy >= 0) || ((j & 8) && dy <= 0) || fabsf(dy) <= PLANK) e = fmaxf(e, PLANK - fabsf(dx));
        if (e < 0) { const float q = v > 1 ? 4 / v : 0; const float mx = (float)(EDGE + (C * PITCH) + HALF), my = (float)(EDGE + (Q * PITCH) + HALF); g->hx = clampf(g->x + (g->vx * q), mx - 9, mx + 9); g->hy = clampf(g->y + (g->vy * q), my - 9, my + 9); return EV_FALL; }
        g->near = fminf(g->near, e);
    }
    if (k == 'k') {                                   /* the floor goes from under you */
        if (g->crumb[Q][C] <= 0) g->crumb[Q][C] = .001f;
        int ux, uy; along(g, g->idx[Q][C], &ux, &uy); const float q = ((g->x - (float)(EDGE + (C * PITCH) + HALF)) * (float)ux) + ((g->y - (float)(EDGE + (Q * PITCH) + HALF)) * (float)uy); const int strip = (int)clampf((q + HALF) / 12, 0, 2);
        if (!up && fallen(g, C, Q, strip)) { g->hx = g->x; g->hy = g->y; return EV_FALL; }
        if (!up && g->crumb[Q][C] > .38f + ((float)strip * .4f)) g->near = 1;
    }
    const float ox = g->x, oy = g->y; g->x += g->vx * dt; g->y += g->vy * dt;
    for (int i = 0; i < g->doors; ++i) {
        const ma_door_t *p = &g->door[i]; if (fabsf(g->x - (float)p->x) > 24 || fabsf(g->y - (float)p->y) > 24) continue; float nx, ny; const float d = bar_gap(p, p->a, g->x, g->y, &nx, &ny); if (d >= g->r) continue;
        const float sx = -(g->y - ((float)p->y + .5f)) * 1.05f * (float)p->way, sy = (g->x - ((float)p->x + .5f)) * 1.05f * (float)p->way, n = ((g->vx - sx) * nx) + ((g->vy - sy) * ny); g->x += nx * (g->r - d); g->y += ny * (g->r - d);      /* it's moving, so it shoves */
        if (n < 0) { const float b = n < -14 ? g->bounce : 1; g->vx -= nx * n * b; g->vy -= ny * n * b; if (n < -26) { ev |= EV_HIT; g->hit = fmaxf(g->hit, -n); } }
    }
    for (int pass = 0; pass < 3; ++pass) for (int i = 0; i < nears; ++i) {
        const ma_wall_t *w = &near[i]; const float nx = clampf(g->x, w->x0, w->x1), ny = clampf(g->y, w->y0, w->y1); float dx = g->x - nx, dy = g->y - ny, d = (dx * dx) + (dy * dy);
        if (d >= g->r * g->r) continue;
        d = sqrtf(d); if (d < .01f) { g->x = ox; g->y = oy; g->vx = g->vy = 0; continue; }
        dx /= d; dy /= d; g->x = nx + (dx * g->r); g->y = ny + (dy * g->r); const float n = (g->vx * dx) + (g->vy * dy);
        if (n < 0) { const float b = n < -14 ? g->bounce : 1; g->vx -= dx * n * b; g->vy -= dy * n * b; if (n < -26) { ev |= EV_HIT; g->hit = fmaxf(g->hit, -n); } }
    }
    spin(g, g->x - ox, g->y - oy); const float gone = sqrtf(((g->x - ox) * (g->x - ox)) + ((g->y - oy) * (g->y - oy))); g->rolled += gone; if (g->worn < 9000) g->worn += gone;
    { const float w = wide_(g); if (w < g->full) { g->full = w; if (g->r > w) g->r = w; } }
    const int c = ((int)g->x - EDGE) / PITCH, r = ((int)g->y - EDGE) / PITCH; if (c != g->pc || r != g->pr) { if (in_(g, c, r) && g->kind[r][c] == 'X') g->below = r != g->pr; g->pc = (int8_t)c; g->pr = (int8_t)r; }
    for (int i = 0; i < g->gifts; ++i) if (g->gift[i].gone <= 0) { const float dx = g->x - (float)g->gift[i].x, dy = g->y - (float)g->gift[i].y; if ((dx * dx) + (dy * dy) < 100) { g->power = g->gift[i].kind; g->power_s = 9; g->gift[i].gone = 1.5f; ev |= EV_GIFT; } }
    if (g->power) {
        g->power_s -= dt; if (g->power == P_SMALL) g->r = SMALL; 
        if (g->power_s <= 0) { g->power_s = 0; bool fits = true; if (g->power == P_SMALL) for (int i = 0; i < nears; ++i) if (gap_(&near[i], g->x, g->y) < g->full) fits = false; if (fits) { g->power = P_NONE; ev |= EV_OVER; } }      /* it stays small until there's room to grow */
    }
    if (g->power != P_SMALL && g->r < g->full) { bool fits = true; for (int i = 0; i < nears; ++i) if (gap_(&near[i], g->x, g->y) < g->full) fits = false; if (fits) g->r = g->full; }
    const int i = here(g, c, r);
    if (i > g->at && i <= g->at + 3) { for (int q = g->at + 1; q <= i; ++q) if (g->step[q] == 'C') { g->saved = (uint8_t)q; ev |= EV_SAVE; } g->at = (uint8_t)i; }
    g->hid = in_(g, c, r) && (g->kind[r][c] == 'T' || (g->kind[r][c] == 'X' && g->below));
    const ma_spot_t e = g->cell[g->cells - 1]; if (fabsf(g->x - e.x) < 9 && fabsf(g->y - e.y) < 9 && g->at >= g->cells - 3) ev |= EV_WIN;
    return ev;
}
