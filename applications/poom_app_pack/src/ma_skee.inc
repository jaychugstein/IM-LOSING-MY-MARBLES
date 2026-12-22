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
/* the bonus seen from just behind the marble, the way you'd stand at a real skee-ball lane. The rolling is still worked out flat, as
   before. This only draws it: the lane runs away from you, the ramp rises at the end, and the board of cups stands up behind it.
   The eye follows the marble up the lane, then rises to watch the board while it flies */
#define SK_F 64.0f            /* how fast things shrink as they get further away */
#define SK_BOARD_EYE 214.0f   /* where the eye stands to watch the board */
#define SK_LIP_Z 12.0f        /* how high the ramp lifts it */
#define SK_TOP (SK_SLOT + 10) /* where the board meets the gap */
static float sk_eye(float y) { return fminf(y + 62, SK_LONG + 44); }
static float sk_far(float y) { if (y >= SK_TOP) return y; return 100 - (30 * clampf((SK_TOP - y) / SK_TOP, 0, 1)); }      /* how far away a spot is */
static float sk_high(float y)      /* and how high it is */
{
    if (y >= SK_RAMP + SK_UP) return 0;
    if (y >= SK_RAMP - 8) return SK_LIP_Z * (SK_RAMP + SK_UP - y) / (SK_UP + 8);
    return y >= SK_TOP ? SK_LIP_Z : 2 + (100 * clampf((SK_TOP - y) / SK_TOP, 0, 1));
}
static void sk_go(ma_t *g, uint8_t s) { g->sk.part = s; g->sk.s = 0; }
static void sk_next(ma_t *g) { g->x = 64.5f; g->y = SK_LONG - 17.5f; g->vx = g->vy = 0; g->size = 1; g->power = P_NONE; feel(g); g->ax = g->ay = 0; g->r = g->full; g->sk.z = g->sk.vz = 0; g->sk.still = 0; }
static void skee(ma_t *g, int lost) { go(g, S_SKEE); g->lost = (uint8_t)(lost > 2 ? 2 : lost); g->sk.total = 0; g->sk.rolled = 0; g->sk.again = g->sk.free = false; g->sk.best_now = g->sk.won = false; sk_next(g); g->cy = SK_BOARD_EYE; g->sk.view = 1; g->sk.oy = 0; sk_go(g, K_SHOW); }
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
static bool sk_at(const ma_t *g, float x, float y, float up, float *X, float *Y, float *s)      /* where a spot on the lane lands on the screen */
{
    const float v = g->sk.view, d = g->cy - sk_far(y), fx = x, fy = y - g->sk.oy;      /* straight down from above, as the board is watched */
    if (d < 6) { if (v < .99f) return false; *X = fx; *Y = fy; *s = 1; return true; }
    const float k = SK_F / d, lx = 64 + ((x - 64) * k), ly = 8 + ((34 - sk_high(y) - up) * k);      /* from behind, as the lane is rolled */
    *X = lx + ((fx - lx) * v); *Y = ly + ((fy - ly) * v); *s = k + ((1 - k) * v); return true;
}
static void sk_line(ma_t *g, float x0, float y0, float x1, float y1, float up)      /* a line on the lane, cut into pieces so it bends with the ramp */
{
    float a, b, s, c, d, t; const int n = (int)(fabsf(y1 - y0) / 6) + 1;
    for (int i = 0; i < n; ++i) {
        const float p = (float)i / (float)n, q = (float)(i + 1) / (float)n;
        if (sk_at(g, x0 + ((x1 - x0) * p), y0 + ((y1 - y0) * p), up, &a, &b, &s) && sk_at(g, x0 + ((x1 - x0) * q), y0 + ((y1 - y0) * q), up, &c, &d, &t)) line(g->fb, a, b, c, d, .5f, false);
    }
}
static void sk_draw(ma_t *g)
{
    uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); char t[8]; float X, Y, s, X2, Y2, s2;
    if (g->sk.view < .05f) for (int y = 9; y < MA_H; ++y) {        /* beside the lane, the floor is dotted, like everywhere you can't go */
        const float d = 34 * SK_F / ((float)y - 8), w = g->cy - d; if (w < SK_RAMP + SK_UP || w > SK_LONG) continue;
        const float k = SK_F / d, l = 64 + ((40 - 64) * k), r = 64 + ((89 - 64) * k);
        for (int x = 0; x < MA_W; ++x) if ((x < l || x > r) && !(x & 3) && !(y & 3)) px(fb, x, y, false);
    }
    /* the board: a frame, the cups, and the slot along the bottom */
    for (int e = 0; e < 2; ++e) sk_line(g, e ? 125 : 4, 0, e ? 125 : 4, SK_TOP, 0);
    sk_line(g, 4, 0, 125, 0, 0); sk_line(g, 4, SK_TOP, 125, SK_TOP, 0);
    if (sk_at(g, 4, SK_SLOT, 0, &X, &Y, &s) && sk_at(g, 125, SK_TOP, 0, &X2, &Y2, &s2)) {
        box(fb, (int)X, (int)Y, (int)(X2 - X) + 1, (int)(Y2 - Y) + 1, false);
        if (s > .4f) for (int i = 0; i < 3; ++i) mid(fb, (int)(X + ((float)(24 + (i * 41) - 4) * s)), (int)Y + 1, "10", 1, true);
    }
    for (int i = 0; i < 7; ++i) {
        if (!sk_at(g, (float)CUP[i].x + .5f, (float)CUP[i].y + .5f, 0, &X, &Y, &s) || !sk_at(g, (float)CUP[i].x + .5f, (float)CUP[i].y + 1.5f, 0, &X2, &Y2, &s2)) continue;
        const float tall = fmaxf(Y2 - Y, .2f);       /* on the way in, the cups look squashed, as the board leans away */
        if (Y < -14 || Y > MA_H + 10) continue;
        arc(fb, X, Y, 10.5f * s, 10.5f * tall, 0, .5f, s > .8f ? 1 : .5f, false);
        oval(fb, X, Y, 6 * s, 6 * tall, false); if (s > .7f) { px(fb, (int)(X - (3 * s)), (int)(Y - (2 * tall)), true); }
        if (s > .38f) { (void)sprintf(t, "%d", CUP[i].worth); mid(fb, (int)X + 1, (int)(Y + (13 * tall)), t, 1, false); }
    }
    /* the lane: its two rails, posts along them, the ramp's lines bunching up, arrows sliding up it, and the line you start behind */
    for (int e = 0; e < 2; ++e) {
        const float x = e ? 89 : 40; sk_line(g, x, SK_RAMP - 8, x, SK_LONG, 0); sk_line(g, x, SK_RAMP - 8, x, SK_LONG, 8);
        for (int y = SK_RAMP + 12; y <= SK_LONG; y += 30) if (sk_at(g, x, (float)y, 0, &X, &Y, &s) && sk_at(g, x, (float)y, 8, &X2, &Y2, &s2)) line(fb, X, Y, X2, Y2, .5f, false);
    }
    { static const uint8_t AT[9] = {3, 5, 8, 12, 17, 23, 31, 41, 53}; for (int i = 0; i < 9; ++i) sk_line(g, 41, (float)(SK_RAMP - 8 + AT[i]), 88, (float)(SK_RAMP - 8 + AT[i]), 0); sk_line(g, 41, SK_RAMP - 8, 88, SK_RAMP - 8, 0); }
    { const float slide = fmodf(g->t * 20, 24); for (float y = SK_RAMP + SK_UP + 24 - slide; y < SK_LONG - 12; y += 24) { sk_line(g, 58, y + 6, 64, y, 0); sk_line(g, 64, y, 70, y + 6, 0); } }
    sk_line(g, 40, SK_LONG - 8, 89, SK_LONG - 8, 0);
    if (g->sk.part == K_LANE) for (int i = 1; i < 3 - g->lost; ++i) { oval(fb, 10.5f, (float)(i * 15) - .5f, 6.5f, 6.5f, true); ball_(fb, g->m, 10, (float)((i * 15) - 1), 5.5f, g->bag[g->lost + i] % KINDS); }      /* the ones still to come */
    if (g->size > .06f && sk_at(g, g->x, g->y, g->r * (1 - g->sk.view), &X, &Y, &s)) { const float z = g->sk.z, r = fmaxf(g->r * g->size * s * (1 + (z * .011f * g->sk.view)), 1.9f); Y -= z * (g->sk.view + ((1 - g->sk.view) * s));      /* in the air it's higher, and from above it looks bigger as it comes up at you */ oval(fb, floorf(X) + .5f, floorf(Y) + .5f, r + 1, r + 1, true); ball_(fb, g->m, X, Y, r, mine(g)); }
}
static void sk_tick(ma_t *g, float dt)
{
    uint8_t *fb = g->fb; char t[24]; ma_skee_t *k = &g->sk; k->s += dt; float want = k->part == K_LANE ? sk_eye(g->y) : SK_BOARD_EYE, view = k->part == K_LANE ? 0 : 1, oy = clampf(g->y - 34, 0, SK_TOP - 60); bool tick = false;
    if (k->part == K_SHOW) { want = k->s < 3.2f ? SK_BOARD_EYE : sk_eye(SK_LONG - 17.5f); view = k->s < 3.2f ? 1 : 0; oy = k->s < 1.6f ? 0 : SK_TOP - 60; if (k->s > 5.2f) { sk_go(g, K_LANE); play(g, T_GO); } }
    if (k->part == K_LANE && k->s < .9f && g->y > SK_LONG - 19) g->vx = g->vy = 0;
    else if (k->part >= K_LANE && k->part <= K_BOARD) { const float was = g->rolled; for (int i = 0; i < 8 && k->part >= K_LANE && k->part <= K_BOARD; ++i) sk_roll(g, dt / 8); tick = k->part != K_AIR && (int)(g->rolled / 9) != (int)(was / 9); if (g->rolled > 9000) g->rolled -= 9000; }
    { const float q = 1 - expf(-dt * (k->part == K_SHOW ? 2.2f : 4)); g->cy += (want - g->cy) * q; k->view += (view - k->view) * q; k->oy += (oy - k->oy) * (1 - expf(-dt * 7)); }
    if (k->part == K_SUNK) {
        const float q = 1 - expf(-dt * 14); g->x += (g->hx - g->x) * q; g->y += (g->hy - g->y) * q; g->size = 1 - clampf(k->s / .4f, 0, 1);
        if (k->s > 2) { if (k->free) { k->again = true; sk_next(g); g->cy = sk_eye(SK_LONG - 17.5f); k->view = 0; sk_go(g, K_LANE); } else if (g->lost >= 2) { k->won = k->total >= SK_GOAL && !g->clam; if (k->won) { g->clam = true; g->save_dirty = true; } k->best_now = k->total > k->best; if (k->best_now) { k->best = k->total; g->save_dirty = true; } sk_go(g, K_OVER); } else { g->lost++; k->again = false; sk_next(g); g->cy = sk_eye(SK_LONG - 17.5f); k->view = 0; sk_go(g, K_LANE); } }
    }
    if (k->part == K_OVER) {
        (void)sprintf(t, "%u", (unsigned)((float)k->total * ease(k->s / 1))); mid(fb, 64, 5, t, 4, true); if (k->s > 1.2f) { if (!g->clam && k->s > 2 && fmodf(k->s, 4) > 2) { (void)sprintf(t, "%d WINS A MARBLE", SK_GOAL); mid(fb, 64, 40, t, 1, true); } else if (k->best_now) { if (fmodf(k->s, 1) < .7f) mid(fb, 64, 40, "NEW BEST!", 1, true); } else { (void)sprintf(t, "BEST %u", (unsigned)k->best); mid(fb, 64, 40, t, 1, true); } }
        if (k->s > 2 && !k->won) mid(fb, 64, 53, "LEFT: AGAIN   A: NEXT", 1, true);
        if (k->s > (k->won ? 3 : 9)) sk_leave(g);
        return;
    }
    sk_draw(g);
    if (k->part == K_SHOW) { if (k->s < 1.3f) label(g, 28, "BONUS ROLL", 2); else if (k->s < 3.1f) { const int n = 3 - g->lost; (void)sprintf(t, n == 1 ? "1 ROLL" : "%d ROLLS", n); label(g, 28, t, 2); } else { if (g->clam) (void)sprintf(t, "BEST %u", (unsigned)k->best); else (void)sprintf(t, "%d WINS A MARBLE", SK_GOAL); label(g, 28, t, 1); } }
    else if (k->part == K_SUNK) { if (k->s > .35f) { if (k->free && k->s > 1.1f) (void)strcpy(t, "FREE ROLL"); else (void)sprintf(t, "%d", k->worth); float X, Y, sc; label(g, sk_at(g, g->hx, g->hy, 0, &X, &Y, &sc) && Y > 30 ? 8 : 40, t, k->worth >= 50 ? 2 : 1); } }
    else if (k->part == K_LANE && k->s < 2.5f && g->y > SK_LONG - 28) { if (!k->rolled) label(g, 6, "TIP IT AWAY", 1); else { (void)sprintf(t, "%u SO FAR", (unsigned)k->total); label(g, 6, t, 1); } }
    if (tick && !g->tune && !g->tick) { g->roll_now = true; }
}
