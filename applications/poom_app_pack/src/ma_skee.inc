/* ---------------------------------------------------------------- the bonus: one roll for each marble you still have */
/* Tip it away from you to run up the lane. How fast you hit the ramp is how far it flies. Then it rolls back down until something catches it */
#define SK_LONG 408           /* top to bottom */
#define SK_RAMP 136
#define SK_UP 52              /* how long the slope is */
#define SK_SLOT 115
#define SK_IN 9.0f            /* each cup is a half ring under its hole */
#define SK_OUT 11.0f
typedef struct { uint8_t x, y, worth; } ma_cup_t;
static const ma_cup_t CUP[7] = {{30, 18, 100}, {98, 18, 100}, {64, 32, 50}, {64, 63, 40}, {64, 93, 30}, {29, 84, 20}, {99, 84, 20}};      /* there's always room for the fattest marble to get between them */
static void sk_go(ma_t *g, uint8_t s) { g->sk.part = s; g->sk.s = 0; }
static void sk_next(ma_t *g) { g->x = 64.5f; g->y = SK_LONG - 17.5f; g->vx = g->vy = 0; g->size = 1; g->power = P_NONE; feel(g); g->ax = g->ay = 0; g->r = g->full; g->sk.z = g->sk.vz = 0; g->sk.still = 0; }
static void skee(ma_t *g, int lost) { go(g, S_SKEE); g->lost = (uint8_t)(lost > 2 ? 2 : lost); g->sk.total = 0; g->sk.rolled = 0; g->sk.again = g->sk.free = false; g->sk.best_now = g->sk.won = false; sk_next(g); g->cy = 0; sk_go(g, K_SHOW); }
static void sk_again(ma_t *g) { skee(g, 3 - (g->sk.kept ? g->sk.kept : 1)); }      /* from the map, it's as many as your best finish */
static void sk_leave(ma_t *g) { if (g->sk.won) { g->sk.won = false; found(g, CLAM); } else { go(g, S_DONE); play(g, T_ALL); } }
static void sk_sunk(ma_t *g, int worth, float x, float y)
{
    g->sk.worth = (uint8_t)worth; g->sk.total = (uint16_t)(g->sk.total + worth); g->sk.rolled++; g->sk.free = worth >= 100 && !g->sk.again;      /* one free roll each */ g->hx = x; g->hy = y; play(g, worth >= 100 ? T_ALL : (worth >= 40 ? T_WIN : (worth > 10 ? T_SAVE : T_DROP))); sk_go(g, K_SUNK);
}
static void sk_roll(ma_t *g, float dt)
{
    const bool lane = g->sk.part == K_LANE, air = g->sk.part == K_AIR; const float hold = lane ? .58f : .3f, pull = lane ? fmaxf(g->pull, 690) : g->pull, late = g->lag > 0 ? 1 - expf(-dt / g->lag) : 1;
    if (!air) { g->ax += ((pull * hold * sinf(g->tx * .01745f)) - g->ax) * late; g->ay += ((pull * hold * sinf(g->ty * .01745f)) - g->ay) * late; g->vx += g->ax * dt; g->vy += (g->ay + (lane ? (g->y < SK_RAMP + SK_UP ? 45 : 0) : 105 + (g->sk.s * 6))) * dt; const float q = 1 - (g->drag * (lane ? .6f : 1.3f) * dt); g->vx *= q; g->vy *= q; }
    else g->vx += g->pull * 1.0f * sinf(g->tx * .01745f) * dt;      /* you can lean it while it flies. That's how you reach the corners */
    const float most = lane ? 215 : 230, v = sqrtf((g->vx * g->vx) + (g->vy * g->vy)); if (v > most) { g->vx *= most / v; g->vy *= most / v; }
    const float ox = g->x, oy = g->y, r = g->r, b = g->bounce - 1; g->x += g->vx * dt; g->y += g->vy * dt; float bump = 0;
    const float L = lane ? 42 : 4, R = lane ? 87 : 125;
    if (g->x < L + r) { g->x = L + r; bump = -g->vx; g->vx = fabsf(g->vx) * b; } if (g->x > R - r) { g->x = R - r; bump = g->vx; g->vx = -fabsf(g->vx) * b; }
    if (g->y < 5 + r) { g->y = 5 + r; bump = -g->vy; g->vy = fabsf(g->vy) * (air ? .6f : .35f); } if (lane && g->y > SK_LONG - 9 - r) { g->y = SK_LONG - 9 - r; g->vy = -fabsf(g->vy) * b; }
    if (air) {
        g->sk.vz -= 250 * dt; g->sk.z += g->sk.vz * dt; spin(g, (g->x - ox) * .5f, (g->y - oy) * .5f); if (g->sk.z > 0) return;
        g->sk.z = 0; g->vx *= .45f; g->vy *= .22f; sk_go(g, K_BOARD); g->tone = KIND[mine(g)].knock; g->tick = 2; g->flash = .4f;
    }
    if (lane) {
        if (g->y < SK_RAMP && g->vy < 0) { if (g->vy > -95) { g->y = SK_RAMP; g->vy = 34; note(g, "FASTER!"); } else { g->sk.vz = -g->vy * .53f; play(g, T_WHEE); sk_go(g, K_AIR); } }
    } else if (g->sk.part == K_BOARD) {
        for (int i = 0; i < 7; ++i) {
            const float dx = g->x - ((float)CUP[i].x + .5f), dy = g->y - ((float)CUP[i].y + .5f); if (fabsf(dx) > 20 || fabsf(dy) > 20) continue; const float d = sqrtf((dx * dx) + (dy * dy)) + .001f;
            if (d < 4.6f) { sk_sunk(g, CUP[i].worth, (float)CUP[i].x + .5f, (float)CUP[i].y + .5f); return; }
            if (dy < 0) {                             /* the two tips of the ring */
                for (int s = -1; s <= 1; s += 2) { const float tx = dx - ((float)s * 10), e = sqrtf((tx * tx) + (dy * dy)) + .001f; if (e < r + 1) { const float nx = tx / e, ny = dy / e, n = (g->vx * nx) + (g->vy * ny); g->x += nx * (r + 1 - e); g->y += ny * (r + 1 - e); if (n < 0) { g->vx -= nx * n * g->bounce; g->vy -= ny * n * g->bounce; bump = fmaxf(bump, -n); } } }
            } else if (d < 10 ? d > SK_IN - r : d < SK_OUT + r) { const float want = d < 10 ? SK_IN - r : SK_OUT + r, nx = dx / d * (d < 10 ? -1 : 1), ny = dy / d * (d < 10 ? -1 : 1), n = (g->vx * nx) + (g->vy * ny); g->x += dx / d * (want - d); g->y += dy / d * (want - d); if (n < 0) { g->vx -= nx * n * g->bounce; g->vy -= ny * n * g->bounce; bump = fmaxf(bump, -n); } }
        }
        if (g->y > SK_SLOT + 4) { sk_sunk(g, 10, clampf(g->x, 14, 115), SK_SLOT + 5); return; }
        if (fabsf(g->x - ox) + fabsf(g->y - oy) < 6 * dt) { if ((g->sk.still += dt) > .6f) { g->sk.still = 0; g->vx += rnd(g) & 1 ? 34 : -34; g->vy -= 12; } } else g->sk.still = 0;      /* never stuck */
    }
    if (bump > 30 && !g->tune) { g->tone = (uint16_t)(KIND[mine(g)].knock + bump); g->tick = 1; }
    spin(g, g->x - ox, g->y - oy); g->rolled += sqrtf(((g->x - ox) * (g->x - ox)) + ((g->y - oy) * (g->y - oy)));
}
static void sk_draw(ma_t *g)
{
    uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); const int o = (int)floorf(g->cy + .5f); char t[8];
    box(fb, 0, 0 - o, 128, 5, false); box(fb, 1, 1 - o, 126, 2, true);
    for (int s = 0; s < 2; ++s) { const int x = s ? 125 : 0; box(fb, x, 0 - o, 3, SK_RAMP, false); box(fb, x + 1, 1 - o, 1, SK_RAMP - 2, true); }
    for (int i = 0; i < 7; ++i) {
        const int X = CUP[i].x, Y = CUP[i].y - o; if (Y < -14 || Y > 90) continue;
        for (int j = 0; j <= 11; ++j) for (int k = -11; k <= 11; ++k) { const int d = (k * k) + (j * j); if (d <= 122 && d >= 78) px(fb, X + k, Y + j, false); }
        oval(fb, (float)X + .5f, (float)Y + .5f, 6, 6, false); px(fb, X - 3, Y - 1, true); px(fb, X - 3, Y - 2, true); px(fb, X - 2, Y - 3, true);
        (void)sprintf(t, "%d", CUP[i].worth); mid(fb, X + 1, Y + 14, t, 1, false);
    }
    box(fb, 3, SK_SLOT - o, 122, 10, false); for (int i = 0; i < 3; ++i) mid(fb, 24 + (i * 41), SK_SLOT + 2 - o, "10", 1, true);
    box(fb, 0, SK_RAMP - 8 - o, 40, SK_LONG, false); box(fb, 89, SK_RAMP - 8 - o, 40, SK_LONG, false); box(fb, 39, SK_RAMP - 7 - o, 1, SK_LONG, true); box(fb, 89, SK_RAMP - 7 - o, 1, SK_LONG, true);
    { static const uint8_t AT[9] = {3, 5, 8, 12, 17, 23, 31, 41, 53}; for (int i = 0; i < 9; ++i) box(fb, 41, SK_RAMP - 8 + AT[i] - o, 47, 1, false); box(fb, 41, SK_RAMP - 9 - o, 47, 3, false); }      /* the ramp: lines that bunch up, and a lip to leave from */
    const int slide = (int)(g->t * 20) % 24; for (int y = SK_RAMP + SK_UP; y < SK_LONG - 6; ++y) { const int m = (y + slide) % 24; if (m < 6) { px(fb, 64 - m, y - o, false); px(fb, 64 + m, y - o, false); px(fb, 64 - m, y + 1 - o, false); px(fb, 64 + m, y + 1 - o, false); } }
    box(fb, 40, SK_LONG - 8 - o, 49, 9, false);
    if (g->sk.part == K_LANE) for (int i = 1; i < 3 - g->lost; ++i) { oval(fb, 20.5f, (float)(i * 15) - .5f, 6.5f, 6.5f, true); ball_(fb, g->m, 20, (float)((i * 15) - 1), 5.5f, g->bag[g->lost + i] % KINDS); }      /* the ones still to come */
    if (g->size > .06f) { const float y = g->y - (float)o - g->sk.z, r = g->r * g->size * (1 + (g->sk.z * .011f)); oval(fb, floorf(g->x) + .5f, floorf(y) + .5f, r + 1, r + 1, true); ball_(fb, g->m, g->x, y, r, mine(g)); }
}
static void sk_tick(ma_t *g, float dt)
{
    uint8_t *fb = g->fb; char t[24]; ma_skee_t *k = &g->sk; k->s += dt; float want = clampf(g->y - (k->part == K_LANE ? 46 : 34), 0, SK_LONG - 64); bool tick = false;
    if (k->part == K_SHOW) { want = k->s < 3.2f ? 0 : SK_LONG - 64; if (k->s > 5.2f) { sk_go(g, K_LANE); play(g, T_GO); } }
    if (k->part == K_LANE && k->s < .9f && g->y > SK_LONG - 19) g->vx = g->vy = 0;
    else if (k->part >= K_LANE && k->part <= K_BOARD) { const float was = g->rolled; for (int i = 0; i < 8 && k->part >= K_LANE && k->part <= K_BOARD; ++i) sk_roll(g, dt / 8); tick = k->part != K_AIR && (int)(g->rolled / 9) != (int)(was / 9); if (g->rolled > 9000) g->rolled -= 9000; }
    g->cy += (want - g->cy) * (1 - expf(-dt * (k->part == K_SHOW ? 3.2f : 7)));
    if (k->part == K_SUNK) {
        const float q = 1 - expf(-dt * 14); g->x += (g->hx - g->x) * q; g->y += (g->hy - g->y) * q; g->size = 1 - clampf(k->s / .4f, 0, 1);
        if (k->s > 2) { if (k->free) { k->again = true; sk_next(g); g->cy = SK_LONG - 64; sk_go(g, K_LANE); } else if (g->lost >= 2) { k->won = k->total >= SK_GOAL && !g->clam; if (k->won) { g->clam = true; g->save_dirty = true; } k->best_now = k->total > k->best; if (k->best_now) { k->best = k->total; g->save_dirty = true; } sk_go(g, K_OVER); } else { g->lost++; k->again = false; sk_next(g); g->cy = SK_LONG - 64; sk_go(g, K_LANE); } }
    }
    if (k->part == K_OVER) {
        (void)sprintf(t, "%u", (unsigned)((float)k->total * ease(k->s / 1))); mid(fb, 64, 5, t, 4, true); if (k->s > 1.2f) { if (!g->clam && k->s > 2 && fmodf(k->s, 4) > 2) { (void)sprintf(t, "%d WINS A MARBLE", SK_GOAL); mid(fb, 64, 40, t, 1, true); } else if (k->best_now) { if (fmodf(k->s, 1) < .7f) mid(fb, 64, 40, "NEW BEST!", 1, true); } else { (void)sprintf(t, "BEST %u", (unsigned)k->best); mid(fb, 64, 40, t, 1, true); } }
        if (k->s > 2 && !k->won) mid(fb, 64, 53, "LEFT: AGAIN   A: NEXT", 1, true);
        if (k->s > (k->won ? 3 : 9)) sk_leave(g);
        return;
    }
    sk_draw(g);
    if (k->part == K_SHOW) { if (k->s < 1.3f) label(g, 28, "BONUS ROLL", 2); else if (k->s < 3.1f) { const int n = 3 - g->lost; (void)sprintf(t, n == 1 ? "1 ROLL" : "%d ROLLS", n); label(g, 28, t, 2); } else { if (g->clam) (void)sprintf(t, "BEST %u", (unsigned)k->best); else (void)sprintf(t, "%d WINS A MARBLE", SK_GOAL); label(g, 28, t, 1); } }
    else if (k->part == K_SUNK) { if (k->s > .35f) { if (k->free && k->s > 1.1f) (void)strcpy(t, "FREE ROLL"); else (void)sprintf(t, "%d", k->worth); label(g, g->hy - g->cy > 30 ? 8 : 40, t, k->worth >= 50 ? 2 : 1); } }
    else if (k->part == K_LANE && k->s < 2.5f && g->y > SK_LONG - 28) { if (!k->rolled) label(g, 6, "TIP IT AWAY", 1); else { (void)sprintf(t, "%u SO FAR", (unsigned)k->total); label(g, 6, t, 1); } }
    if (tick && !g->tune && !g->tick) { g->roll_now = true; }
}
