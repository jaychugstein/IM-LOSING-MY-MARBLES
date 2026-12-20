/* ---------------------------------------------------------------- the view */
static float zoom_(const ma_t *g) { return fminf(125.0f / (float)BW, 62.0f / (float)BH); }
static void gift_(uint8_t *fb, int X, int Y, int kind, float t)      /* small and float. They're square, because round means a hole */
{
    const int y = Y + (sinf(t * 4) > 0 ? 0 : -1); box(fb, X - 7, y - 7, 15, 15, true); box(fb, X - 6, y - 6, 13, 13, false); px(fb, X - 6, y - 6, true); px(fb, X + 6, y - 6, true); px(fb, X - 6, y + 6, true); px(fb, X + 6, y + 6, true);
    if (kind == P_SMALL) { for (int i = 0; i < 3; ++i) for (int s = -1; s <= 1; s += 2) box(fb, X + (s * (2 + i)), y - i, 1, (i * 2) + 1, true); px(fb, X, y, true); }      /* two arrows squeezing a dot */
    else { for (int i = 0; i < 4; ++i) box(fb, X - i, y - 4 + i, (i * 2) + 1, 1, true); box(fb, X - 1, y, 3, 2, true); box(fb, X - 3, y + 3, 7, 1, true); }      /* up, off the floor */
}
/* a dark archway. d: which side of x y w h it opens on. 0 right, 1 down, 2 left, 3 up */
static void arch_(uint8_t *fb, int x, int y, int w, int h, int d)
{
    box(fb, x, y, w, h, false); const int X = d == 0 ? x : x + w - 1, Y = d == 1 ? y : y + h - 1, a = d == 0 ? 1 : -1, b = d == 1 ? 1 : -1;
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3 - i; ++j) { if (i + j > 1) continue; if (d & 1) { px(fb, x + i, Y + (j * b), true); px(fb, x + w - 1 - i, Y + (j * b), true); } else { px(fb, X + (i * a), y + j, true); px(fb, X + (i * a), y + h - 1 - j, true); } }
}
/* is this side of a tunnel or an underpass a way in? Not if it carries on into another one */
static bool mouth_(const ma_t *g, int c, int r, int d)
{
    const int C = c + (d == 0) - (d == 2), Q = r + (d == 1) - (d == 3); if (!(g->join[r][c] & (1 << d)) || !in_(g, C, Q)) return false;
    const char k = g->kind[Q][C]; return k != 'T' && !(k == 'X' && (d & 1));
}
/* does something go over the top of this spot, the way the marble's going? */
static bool covered(const ma_t *g, int x, int y)
{
    if (x < EDGE || y < EDGE) return false;
    const int c = (x - EDGE) / PITCH, r = (y - EDGE) / PITCH; if (!in_(g, c, r)) return false;
    return g->kind[r][c] == 'T' || (g->kind[r][c] == 'X' && c == g->pc && (r != g->pr || g->below));
}
/* s is the zoom: 1 is playing, zoom_ shows the whole board */
static void board(ma_t *g, float ox, float oy, float s, bool marble)
{
    uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); const bool big = s > .6f;
#define SX(v) (int)floorf((((float)(v) - ox) * s) + .5f)
#define SY(v) (int)floorf((((float)(v) - oy) * s) + .5f)
#define BOX(a, b, c, d, on) do { const int a_ = SX(a), b_ = SY(b); box(fb, a_, b_, SX(c) - a_, SY(d) - b_, on); } while (0)
#define OFF(X, Y, m) ((X) < -(m) || (Y) < -(m) || (X) > 127 + (m) || (Y) > 63 + (m))
    const int slide = (int)(g->t * 14) % 12; g->bx = (g->x - ox) * s; g->by = (g->y - oy) * s;
    for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) {      /* the floor */
        const int x = EDGE + (c * PITCH), y = EDGE + (r * PITCH), mx = x + HALF, my = y + HALF, X = SX(mx), Y = SY(my); if (OFF(X, Y, 24)) continue; const char k = g->kind[r][c]; const uint8_t j = g->join[r][c];
        if (k == 'V') { BOX(x, y, x + PITCH, y + PITCH, false); continue; }
        if (k == 'B') {                               /* planks over nothing */
            BOX(x, y, x + PITCH, y + PITCH, false);
            BOX(mx - PLANK, my - PLANK, mx + PLANK, my + PLANK, true);
            if (j & 1) BOX(mx, my - PLANK, x + PITCH, my + PLANK, true);
            if (j & 4) BOX(x, my - PLANK, mx, my + PLANK, true);
            if (j & 2) BOX(mx - PLANK, my, mx + PLANK, y + PITCH, true);
            if (j & 8) BOX(mx - PLANK, y, mx + PLANK, my, true);
            if (big) for (int i = 2; i < PITCH; i += 6) { const int d = i - HALF; if (d < -PLANK ? (j & 4) : (d > PLANK ? (j & 1) : !(j & 10) || (j & 5) == 5)) box(fb, X + d, Y - PLANK + 2, 1, (PLANK * 2) - 4, false); if (d < -PLANK ? (j & 8) : (d > PLANK ? (j & 2) : (j & 5) == 0)) box(fb, X - PLANK + 2, Y + d, (PLANK * 2) - 4, 1, false); }
        } else if (k == 'i' && big) for (int i = 0; i < 4; ++i) { const int a = X - 11 + ((i * 7) % 20), b = Y - 9 + (i * 6), n = 3 + (i & 1) * 2; for (int q = 0; q < n; ++q) px(fb, a + q, b - q, false); }      /* ice */
        else if (k == 'k') {                        /* three strips of floor. Each one shrinks, then it's gone */
            int ux, uy; along(g, g->idx[r][c], &ux, &uy); BOX(x, y, x + PITCH, y + PITCH, false);
            for (int i = 0; i < 3; ++i) {
                if (fallen(g, c, r, i)) continue;
                const float go_ = .66f + ((float)i * .4f); const int in = !big ? 0 : 1 + (g->crumb[r][c] > go_ - .3f ? 1 : 0) + (g->crumb[r][c] > go_ - .14f ? 2 : 0), a = (ux + uy > 0 ? i : 2 - i) * 12;
                for (int j = 0; j < (big ? 3 : 1); ++j) { const int b = j * 12, w = big ? 12 : 36; if (ux) BOX(x + a + in, y + b + in, x + a + 12 - in, y + b + w - in, true); else BOX(x + b + in, y + a + in, x + b + w - in, y + a + 12 - in, true); }
            }
        } else if ((k == '>' || k == '<') && big) {
            const ma_spot_t a = g->cell[g->idx[r][c]], b = g->cell[g->idx[r][c] + 1]; const int f = k == '>' ? 1 : -1, ux = (b.x - a.x) / PITCH * f, uy = (b.y - a.y) / PITCH * f;
            for (int i = 0; i < 3; ++i) { const int d = -18 + (((i * 12) + slide) % 36); for (int q = -5; q <= 5; ++q) { const int w = d - (q < 0 ? -q : q); if (w < -15 || w > 15) continue; for (int e = 0; e < 2; ++e) px(fb, X + (ux * (w - e)) + (uy * q), Y + (uy * (w - e)) + (ux * q), false); } }
        }
    }
    for (int i = 1; i < g->cells - 1; ++i) if (g->step[i] == 'C') {      /* a diamond set into the floor. It fills in when you've made it there */
        const int X = SX(g->cell[i].x), Y = SY(g->cell[i].y), n = big ? 6 : 2; if (OFF(X, Y, 9)) continue; const bool got = g->saved >= i;
        for (int j = -n; j <= n; ++j) for (int k = -n; k <= n; ++k) { const int d = (j < 0 ? -j : j) + (k < 0 ? -k : k); if (d == n || (d < n - 1 && got)) px(fb, X + k, Y + j, false); }
    }
    { const ma_spot_t e = g->cell[g->cells - 1]; const int X = SX(e.x), Y = SY(e.y), n = big ? 12 : (s < .19f ? 2 : 4), q = big ? 4 : (s < .19f ? 1 : 2); for (int j = -n; j < n; ++j) for (int k = -n; k < n; ++k) if ((((j + n) / q) + ((k + n) / q)) & 1) px(fb, X + k, Y + j, false); }
    for (int i = 0; i < g->holes; ++i) {
        const ma_hole_t *h = &g->hole[i]; const int X = SX(h->x), Y = SY(h->y); if (OFF(X, Y, 10)) continue;
        oval(fb, (float)X + .5f, (float)Y + .5f, (h->r + .5f) * s, (h->r + .5f) * s, false); if (!big || h->r < 6) continue;
        /* the inside edge catches the light, and slides round as you tip it */
        const float lx = -1.2f - (g->tx * .13f), ly = -1.2f - (g->ty * .13f), l = sqrtf((lx * lx) + (ly * ly)) * 3.6f;
        for (int j = -6; j <= 6; ++j) for (int k = -6; k <= 6; ++k) { const int d = (j * j) + (k * k); if (d < 18 || d > 30) continue; if (((float)k * lx) + ((float)j * ly) > l) px(fb, X + k, Y + j, true); }
    }
    if (big) for (int i = 0; i < g->gifts; ++i) { const int X = SX(g->gift[i].x), Y = SY(g->gift[i].y); if (g->gift[i].gone <= 0 && !OFF(X, Y, 9)) gift_(fb, X, Y, g->gift[i].kind, g->t); }
    const bool under = g->hid || covered(g, (int)(g->x - g->r), (int)g->y) || covered(g, (int)(g->x + g->r), (int)g->y) || covered(g, (int)g->x, (int)(g->y - g->r)) || covered(g, (int)g->x, (int)(g->y + g->r));
    for (int pass = 0; pass < 2; ++pass) {           /* things with a top go over the marble when it's under them */
        if (marble && g->size > .05f && pass == (under ? 0 : 1)) {
            const bool up = g->pc >= 0 && g->pr >= 0 && in_(g, g->pc, g->pr) && g->kind[g->pr][g->pc] == 'X' && !g->below; const float lift = up ? ease((HALF - fabsf(g->x - (float)(EDGE + (g->pc * PITCH) + HALF))) / 12) : 0;      /* bigger as it climbs towards you */
            const float x = (g->x - ox) * s, y = ((g->y - oy) * s) - (lift * 2), R = g->r * s * g->size * (1 + (lift * .2f)); if (big && g->scene != S_FALL) oval(fb, floorf(x) + .5f, floorf(y) + .5f, R + 1, R + 1, true);
            int kind = g->scene == S_FALL ? g->bag[g->lost ? g->lost - 1 : 0] % KINDS : mine(g); float look[9]; const float *m = g->m; if (kind == EYE) { kind = stare(g, look); if (g->scene == S_FALL) kind = SCARED; m = look; }
            ball_(fb, m, x, y, fmaxf(R, 1.9f), kind); if (g->power == P_FLOAT && big && (g->power_s > 2 || fmodf(g->power_s, .3f) < .15f)) for (int i = 0; i < 12; ++i) { const float a = ((float)i / 12 * TAU) + (g->t * 2); px(fb, (int)floorf(x + .5f + (cosf(a) * 9)), (int)floorf(y + .5f + (sinf(a) * 9)), (i & 1) != 0); }
        }
        if (pass) break;
        for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) {
            const char k = g->kind[r][c]; if (k != 'T' && k != 'X') continue; const int x = EDGE + (c * PITCH), y = EDGE + (r * PITCH); if (OFF(SX(x + HALF), SY(y + HALF), 24)) continue;
            if (k == 'X') { const int x0 = SX(x), x1 = SX(x + PITCH), y0 = SY(y + HALF - DECK), y1 = SY(y + HALF + DECK); box(fb, x0, y0, x1 - x0, y1 - y0, true); if (!big) { box(fb, x0, y0, x1 - x0, 1, false); box(fb, x0, y1, x1 - x0, 1, false); } continue; }      /* one way goes straight over the other */
            if (big) continue;
            const int x0 = SX(x), y0 = SY(y), x1 = SX(x + PITCH), y1 = SY(y + PITCH), X = SX(x + HALF), Y = SY(y + HALF); box(fb, x0, y0, x1 - x0, y1 - y0, true);      /* from far away a tunnel is a line with a bar at each end */
            for (int d = 0; d < 4; ++d) if (g->join[r][c] & (1 << d)) {
                if (d == 0) box(fb, X, Y, x1 - X, 1, false); else if (d == 2) box(fb, x0, Y, X - x0 + 1, 1, false); else if (d == 1) box(fb, X, Y, 1, y1 - Y, false); else box(fb, X, y0, 1, Y - y0 + 1, false);
                const int C = c + (d == 0) - (d == 2), Q = r + (d == 1) - (d == 3); if (in_(g, C, Q) && g->kind[Q][C] == 'T') continue;
                if (d == 0) box(fb, x1 - 1, y0, 1, y1 - y0, false); else if (d == 2) box(fb, x0, y0, 1, y1 - y0, false); else if (d == 1) box(fb, x0, y1 - 1, x1 - x0, 1, false); else box(fb, x0, y0, x1 - x0, 1, false);
            }
        }
    }
    /* the walls. What's drawn is exactly what the marble bumps into */
    for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < g->walls; ++i) {
        const ma_wall_t *w = &g->wall[i]; const int x0 = SX(w->x0), y0 = SY(w->y0); int x1 = SX(w->x1), y1 = SY(w->y1); if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1; if (x1 < 0 || y1 < 0 || x0 > 127 || y0 > 63) continue;
        if (!pass) box(fb, x0, y0, x1 - x0, y1 - y0, false); else if (big) box(fb, x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, true); else if (w->x1 - w->x0 > 30 && w->y1 - w->y0 > 30) box(fb, x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, true);
    }
    if (!big && pass) for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) if (g->kind[r][c] == '=') { const int n = s > .24f ? 3 : 1; box(fb, SX(EDGE + (c * PITCH) + HALF) - (n / 2), SY(EDGE + (r * PITCH) + HALF) - (n / 2), n, n, false); }
    if (big) for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) {      /* a tunnel is a solid block with a way in at each end. A crossing has a wall down both sides, with a way under */
        const char k = g->kind[r][c]; if (k != 'T' && k != 'X') continue; const int x = SX(EDGE + (c * PITCH)), y = SY(EDGE + (r * PITCH)); if (OFF(x + HALF, y + HALF, 26)) continue; 
        if (k == 'X') { for (int e = 0; e < 2; ++e) box(fb, x - 3 + pass, y + (e ? HALF + DECK : 0) + pass, PITCH + 6 - (pass * 2), HALF - DECK - (pass * 2), pass); continue; }
        bool near_[4]; for (int d = 0; d < 4; ++d) near_[d] = mouth_(g, c, r, d);
        const int x0 = x - (near_[2] ? 0 : 3) + pass, x1 = x + PITCH + (near_[0] ? 0 : 3) - pass, y0 = y - (near_[3] ? 0 : 3) + pass, y1 = y + PITCH + (near_[1] ? 0 : 3) - pass; box(fb, x0, y0, x1 - x0, y1 - y0, pass);
    }
    }
    if (big) for (int r = 0; r < g->rows; ++r) for (int c = 0; c < g->cols; ++c) {
        const char k = g->kind[r][c]; if (k != 'T' && k != 'X' && k != '=') continue; const int x = SX(EDGE + (c * PITCH)), y = SY(EDGE + (r * PITCH)); if (OFF(x + HALF, y + HALF, 26)) continue;
        if (k == 'X') { if (mouth_(g, c, r, 3)) arch_(fb, x + 6, y, 24, 5, 3); if (mouth_(g, c, r, 1)) arch_(fb, x + 6, y + PITCH - 5, 24, 5, 1); continue; }
        box(fb, x + 9, y + 9, 18, 18, false); box(fb, x + 10, y + 10, 16, 16, true); if (k == '=') continue;      /* a square on top means it's solid. A tunnel's the same, with a way in */
        for (int d = 0; d < 4; ++d) { if (!mouth_(g, c, r, d)) continue; if (d == 0) arch_(fb, x + PITCH - 6, y + 6, 6, 24, 0); else if (d == 2) arch_(fb, x, y + 6, 6, 24, 2); else if (d == 1) arch_(fb, x + 6, y + PITCH - 6, 24, 6, 1); else arch_(fb, x + 6, y, 24, 6, 3); }
    }
    if (marble && under && big && g->size > .95f) {      /* its outline shows through, so you never lose it */
        const int X = (int)floorf(g->x - ox), Y = (int)floorf(g->y - oy), in = (int)((g->r - 1) * (g->r - 1)), out = (int)(g->r * g->r);
        for (int j = -7; j <= 7; ++j) for (int i = -7; i <= 7; ++i) { const int d = (i * i) + (j * j), u = X + i, v = Y + j; if (d <= out && d > in && u >= 0 && v >= 0 && u < MA_W && v < MA_H && covered(g, u + (int)ox, v + (int)oy)) px(fb, u, v, !((fb[((v >> 3) * MA_W) + u] >> (v & 7)) & 1)); }
    }
    for (int i = 0; i < g->doors; ++i) {              /* revolving doors */
        const ma_door_t *p = &g->door[i]; const int X = SX(p->x), Y = SY(p->y); if (OFF(X, Y, 18)) continue; const float L = BAR * s, c_ = cosf(p->a) * L, s_ = sinf(p->a) * L; line(fb, (float)X + .5f - c_, (float)Y + .5f - s_, (float)X + .5f + c_, (float)Y + .5f + s_, big ? 1.6f : .5f, false); if (big) oval(fb, (float)X + .5f, (float)Y + .5f, 1, 1, true);
    }
    for (int i = 0; i < g->gates; ++i) {              /* a dark bar that slides along a slot in the floor */
        const ma_wall_t w = gate_box(&g->gate[i], g->gate[i].at), f = gate_box(&g->gate[i], 1); if (!big) { BOX(f.x0, f.y0, f.x1, f.y1, true); continue; }
        if (g->gate[i].tall) BOX(f.x0 + 2, f.y0, f.x0 + 3, f.y1, false); else BOX(f.x0, f.y0 + 2, f.x1, f.y0 + 3, false);
        BOX(w.x0, w.y0, w.x1, w.y1, false);
    }
#undef SX
#undef SY
#undef BOX
#undef OFF
}
static void aim(ma_t *g, float dt, bool snap)        /* the view runs a little ahead of the marble */
{
    const float wx = BW < 128 ? (float)(BW - 128) / 2 : clampf(g->x + (g->vx * .22f) - 64, -3, (float)BW - 125), wy = clampf(g->y + (g->vy * .12f) - 31, -3, (float)BH - 61), k = snap ? 1 : 1 - expf(-dt * 5); g->cx += (wx - g->cx) * k; g->cy += (wy - g->cy) * k;
}
#define DARK (MA_LEVELS - 1)   /* the last board is played with the lights out */
#define GLOW 27.0f
static void dark(ma_t *g, float r)                   /* only what's near the marble can be seen */
{
    const int X = (int)floorf(g->bx), Y = (int)floorf(g->by), in = (int)(r * r);
    for (int y = 0; y < MA_H; ++y) for (int x = 0; x < MA_W; ++x) { const int d = ((x - X) * (x - X)) + ((y - Y) * (y - Y)); if (d > in) px(g->fb, x, y, false); }
}
static void play_view(ma_t *g) { board(g, floorf(g->cx + .5f), floorf(g->cy + .5f), 1, true); if (g->level == DARK) { if (g->scene != S_WIN) dark(g, GLOW + (g->flash * 30) + sinf(g->t * 5) * .7f); else if (g->st < .8f) dark(g, GLOW + (g->st * 160)); } }
static void map_view(ma_t *g, float k)               /* k: 0 the whole board, 1 right up close */
{
    const float F = zoom_(g), q = ease(k), s = F * powf(1 / F, q), fx = ((float)BW - (128 / F)) / 2, fy = ((float)BH - (64 / F)) / 2, u = F > .95f ? q : (1 / s - 1 / F) / (1 - 1 / F); board(g, fx + ((g->cx - fx) * u), fy + ((g->cy - fy) * u), s, k > .25f || fmodf(g->t, .5f) < .33f);
}

/* ---------------------------------------------------------------- what happens */
static const uint16_t T_FLAT[] = {392, 5, 523, 5, 494, 12, 0, 0}, T_ONE[] = {330, 7, 0, 0}, T_GO[] = {494, 5, 659, 16, 0, 0}, T_SAVE[] = {698, 4, 1, 2, 932, 8, 0, 0},
    T_FALL[] = {1500, 3, 1320, 3, 1160, 3, 1010, 3, 880, 3, 760, 3, 650, 4, 1, 12, 170, 3, 1, 9, 150, 3, 1, 6, 160, 3, 1, 4, 140, 3, 1, 3, 150, 2, 1, 2, 130, 2, 0, 0},      /* down the hole, then rattling round inside the box */
    T_WIN[] = {523, 6, 494, 6, 523, 6, 698, 12, 1, 4, 659, 6, 698, 6, 1047, 10, 1, 3, 1047, 22, 0, 0}, T_LOOK[] = {587, 3, 440, 4, 0, 0}, T_WHEE[] = {392, 2, 440, 2, 494, 2, 554, 2, 622, 2, 698, 2, 784, 3, 880, 4, 0, 0}, T_DROP[] = {880, 3, 740, 3, 622, 3, 523, 4, 1, 8, 196, 3, 1, 5, 185, 3, 0, 0}, T_QUACK[] = {415, 4, 330, 5, 1, 4, 440, 4, 349, 8, 0, 0}, T_FOUND[] = {587, 7, 740, 7, 659, 7, 880, 12, 1, 5, 831, 7, 988, 22, 0, 0}, T_PICK[] = {1245, 3, 1, 2, 1661, 4, 0, 0}, T_OUT[] = {440, 10, 415, 10, 392, 10, 370, 14, 1, 6, 294, 8, 1, 3, 277, 8, 1, 3, 262, 30, 0, 0}, T_SMALL[] = {740, 4, 988, 4, 1319, 4, 1760, 6, 0, 0}, T_FLOAT[] = {440, 6, 466, 6, 494, 6, 523, 6, 554, 10, 0, 0}, T_OVER[] = {523, 4, 392, 7, 0, 0},
    T_ALL[] = {392, 8, 440, 8, 494, 8, 587, 14, 1, 4, 554, 6, 587, 6, 659, 6, 740, 14, 1, 4, 880, 8, 740, 8, 1175, 34, 0, 0};
static void play(ma_t *g, const uint16_t *t) { g->tune = t; g->tune_i = 0; g->tune_s = 0; }
static void go(ma_t *g, uint8_t s) { g->scene = s; g->st = 0; g->ready_s = 0; g->beats = 0; }
static void note(ma_t *g, const char *s) { (void)snprintf(g->note, sizeof(g->note), "%s", s); g->note_ms = g->now + 1400; }
static void place(ma_t *g, int i)
{
    g->x = (float)g->cell[i].x + .5f; g->y = (float)g->cell[i].y + .5f; g->vx = g->vy = 0; g->size = 1; g->near = 99; feel(g); g->ax = g->ay = 0; g->r = g->full; g->power = P_NONE; g->power_s = 0; g->below = g->hid = false; g->pc = (int8_t)(((int)g->x - EDGE) / PITCH); g->pr = (int8_t)(((int)g->y - EDGE) / PITCH); (void)memset(g->crumb, 0, sizeof(g->crumb));
    for (int k = 0; k < g->gifts; ++k) g->gift[k].gone = 0;
}
static void fresh(ma_t *g, int level) { load(g, level); g->at = g->saved = g->lost = 0; g->worn = 0; g->onward = false; g->clock = 0; g->record = false; place(g, 0); aim(g, 0, true); go(g, S_MAP); }
static void clock_(char *t, uint32_t ms) { const unsigned s = (unsigned)(ms / 1000); if (s < 60) (void)sprintf(t, "%u.%u", s, (unsigned)(ms / 100 % 10)); else (void)sprintf(t, "%u:%02u.%u", s / 60 > 99 ? 99 : s / 60, s % 60, (unsigned)(ms / 100 % 10)); }
static void led(ma_t *g, int i, float r, float gr, float b) { g->leds[i][0] = (uint8_t)clampf(r, 0, 255); g->leds[i][1] = (uint8_t)clampf(gr, 0, 255); g->leds[i][2] = (uint8_t)clampf(b, 0, 255); }
static const uint8_t ORD[MA_LEDS] = {2, 3, 4, 5, 1, 0, 8, 7, 6};      /* each light's place going round */
static void glow(ma_t *g, int kind, float k);
static void title_lights(ma_t *g);
#define REST_FOR 3.6f         /* how long it has to lie still to find level */
/* the marble's own colours fill up as you get further, and flicker orange near a hole. Blue is small, purple is floating, and they run down like a clock.
   Red is a lost marble. Confetti is a win */
static void lights(ma_t *g, float dt)
{
    static const float HUE[3][3] = {{0, 0, 0}, {0, 70, 255}, {170, 0, 255}}; const float far = (float)g->at / (float)(g->cells > 1 ? g->cells - 1 : 1) * MA_LEDS, fear = clampf((13 - g->near) / 10, 0, 1), full = clampf(g->rest / REST_FOR, 0, 1);
    const bool party = g->scene == S_WIN || g->scene == S_DONE || g->scene == S_FOUND || (g->scene == S_SCORE && g->st < 4) || (g->scene == S_SKEE && ((g->sk.part == K_SUNK && g->sk.worth >= 40) || g->sk.part == K_OVER));
    if (party) { g->pop_s += dt; while (g->pop_s > .045f) { g->pop_s -= .045f; const int i = (int)(rnd(g) % MA_LEDS), h = (int)(rnd(g) % 6); static const uint8_t C[6][3] = {{255, 0, 40}, {255, 150, 0}, {60, 255, 0}, {0, 190, 255}, {60, 40, 255}, {255, 0, 200}}; for (int j = 0; j < 3; ++j) g->pop[i][j] = C[h][j]; } }
    if (g->scene == S_TITLE) { title_lights(g); return; }
    if (g->scene == S_SKEE && !party) {                /* on the lane the lights are a speed meter */
        const ma_kind_t *K = &KIND[mine(g)]; const float n = g->sk.part == K_LANE ? clampf(-g->vy / 190, 0, 1) * MA_LEDS : (g->sk.part == K_AIR ? MA_LEDS : 0);
        if (g->sk.part == K_LANE || g->sk.part == K_AIR) for (int i = 0; i < MA_LEDS; ++i) { const float k = clampf(n - ORD[i], .04f, .75f); led(g, i, K->main[0] * k, K->main[1] * k, K->main[2] * k); }
        else glow(g, mine(g), .5f);
        return;
    }
    if (g->scene == S_LEVELS) { glow(g, mine(g), .35f); return; }
    if (g->scene == S_HELP || g->scene == S_MENU) { glow(g, g->bag[0] < KINDS ? g->bag[0] : 0, .35f); return; }
    if (g->scene == S_PICK) { glow(g, g->look, !got(g, g->look) ? .05f : .62f); return; }
    if (g->scene == S_BAG && g->rest <= 0) { glow(g, g->bag[(int)(g->st / 1.4f) % 3], .5f); return; }
    if (g->scene == S_DROP) { glow(g, mine(g), .6f); return; }      /* the new one's colours */
    if (g->scene == S_OVER) { for (int i = 0; i < MA_LEDS; ++i) led(g, i, 130 * clampf(1 - (g->st * .3f) - (ORD[i] * .05f), .06f, 1), 0, 0); return; }
    for (int i = 0; i < MA_LEDS; ++i) {
        const float p = ORD[i], a = p / MA_LEDS; float c[3] = {255, 120, 20}, k = .12f + (.1f * sinf((g->t * 2) - (a * TAU))); for (int j = 0; j < 3; ++j) g->pop[i][j] *= expf(-dt * 5);
        if (party) { led(g, i, g->pop[i][0], g->pop[i][1], g->pop[i][2]); continue; }
        if (g->scene <= S_REST && full > 0) { const float turn = part_(g->orbit), tail = part_(turn - a); c[0] = 255 * (1 - full) * (1 - full); c[1] = 140 + (115 * full); c[2] = 45 * full; k = (full * .3f) + (.7f * expf(-tail * 5)); if (full >= 1) { c[0] = 0; c[1] = 255; c[2] = 60; k = .95f - (.35f * clampf(g->st, 0, 1)); } }      /* they chase the marble round the funnel, turning green */
        else if (g->scene == S_MAP) { c[0] = 0; c[1] = 220; c[2] = 60; k = .12f + (.12f * sinf((g->t * 3) - (a * TAU))); }
        else if (g->scene == S_COUNT) { c[0] = 255; c[1] = 160; c[2] = 0; k = .55f * (1 - fmodf(g->st, 1)); }
        else if (g->scene == S_FALL) { c[0] = 255; c[1] = c[2] = 0; k = clampf(1 - (g->st * 1.1f), 0, 1) * (.5f + (.5f * cosf((g->st * 14) + (a * TAU)))); }      /* round and down */
        else if (g->scene >= S_ROLL && g->scene <= S_LOOK) {
            const float *h = HUE[g->power], n = g->power ? g->power_s : far; for (int j = 0; j < 3; ++j) c[j] = g->power ? h[j] : ((int)p % 3 == 2 && mine(g) != 1 ? KIND[mine(g)].other[j] : KIND[mine(g)].main[j]); k = p < n ? .5f : clampf(n - p + 1, 0, 1) * .5f; if (!g->power && p < 1) k = fmaxf(k, .4f);
            if (g->power) k *= .72f + (.28f * sinf((g->t * 11) - (a * TAU)));      /* power-ups shimmer */
            if (g->power && g->power_s < 2 && fmodf(g->power_s, .3f) < .15f) k = .5f;
            if (g->hid) k *= .25f;                    /* dark in a tunnel */
            if (!g->power && fear > 0) { c[0] = (c[0] * (1 - fear)) + (255 * fear); c[1] = (c[1] * (1 - fear)) + (95 * fear); c[2] *= 1 - fear; k = fmaxf(k, fear * .4f) * (.45f + (.55f * (fmodf(g->t, .24f) < .12f))); }      /* and flicker */
        }
        const float f = g->flash; led(g, i, (c[0] * k) + (f * 160), (c[1] * k) + (f * 160), (c[2] * k) + (f * 160));
    }
}
static void label(ma_t *g, int y, const char *s, int k) { const int w = text_w(s, k); box(g->fb, 64 - (w / 2) - 5, y - 4, w + 10, (7 * k) + 8, true); box(g->fb, 64 - (w / 2) - 4, y - 3, w + 8, (7 * k) + 6, false); mid(g->fb, 64, y, s, k, true); }
#include "ma_title.inc"
/* Finding level. Your marble goes round a funnel, faster and faster, and drops down the middle when it's done. Lift it and the marble climbs back out */
#define FUN_X 94.5f
#define FUN_Y 31.5f
static void rest_screen(ma_t *g, float dt)
{
    uint8_t *fb = g->fb; const float f = clampf(g->rest / REST_FOR, 0, 1); const bool done = f >= 1; static const float RING[4] = {30, 23.5f, 17.5f, 12};
    (void)memset(fb, 0xFF, sizeof(g->fb)); for (int i = 0; i < 4; ++i) { oval(fb, FUN_X, FUN_Y, RING[i], RING[i], false); oval(fb, FUN_X, FUN_Y, RING[i] - (i ? 1 : 2), RING[i] - (i ? 1 : 2), true); }
    oval(fb, FUN_X, FUN_Y, 7.5f, 7.5f, false);
    const float b4 = g->orbit; g->orbit += dt * (.32f + (f * f * 2.4f)); if (!done && (int)(g->orbit * 2) != (int)(b4 * 2) && f > .03f) { g->tone = (uint16_t)(300 + (f * 620)); g->tick = 1; }      /* a tick each half turn, climbing as it goes */
    const float rad = 23 - (19 * f * f), a = g->orbit * TAU, x = FUN_X + (cosf(a) * rad), y = FUN_Y + (sinf(a) * rad), gone = done ? clampf(g->st / .3f, 0, 1) : 0, r = g->full * (1 - (f * .22f)) * (1 - gone);
    spin(g, clampf(x - g->fx, -9, 9), clampf(y - g->fy, -9, 9)); g->fx = x; g->fy = y;
    if (r > 1) { const float X = done ? FUN_X : x, Y = done ? FUN_Y : y; oval(fb, floorf(X) + .5f, floorf(Y) + .5f, r + 1, r + 1, true); ball_(fb, g->m, X, Y, r, mine(g)); }
    if (done) { const float w = g->st * 70; for (int i = 0; i < 2; ++i) { const float q = w - ((float)i * 9); if (q > 8 && q < 30) { oval(fb, FUN_X, FUN_Y, q, q, false); oval(fb, FUN_X, FUN_Y, q - 2, q - 2, true); oval(fb, FUN_X, FUN_Y, 7.5f, 7.5f, false); } } mid(fb, 32, 17, "LEVEL TO", 1, false); (void)sprintf(g->tmp, "%d.%02d^", (int)g->sure, (int)(fmaxf(g->sure, .01f) * 100) % 100); mid(fb, 32, 29, g->tmp, 2, false); }
    else if (f > .02f) { 
        /* the number is real: how far the last few readings are from the average so far */
        const float n = g->sum_n ? (float)g->sum_n : 1, ax = (g->aa[0] - (g->sum[0] / n)) * .0573f, ay = (g->aa[1] - (g->sum[1] / n)) * .0573f, now = fminf(sqrtf((ax * ax) + (ay * ay)), 9.99f); g->seen += (now - g->seen) * (1 - expf(-dt * 5));
        mid(fb, 32, 13, "FINDING", 1, false); mid(fb, 32, 24, "LEVEL", 1, false); (void)sprintf(g->tmp, "%d.%02d^", (int)g->seen, (int)(g->seen * 100) % 100); mid(fb, 32, 40, g->tmp, 1, false); }
    else { mid(fb, 32, 16, "REST ME", 1, false); mid(fb, 32, 27, "ON A", 1, false); mid(fb, 32, 38, "TABLE", 1, false); }
}
static void medal(uint8_t *fb, int x, int y) { static const float F[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; ball_(fb, F, (float)x, (float)y, 5.5f, 0); }
static void arrow_(uint8_t *fb, int x, int y, int way, bool on) { for (int i = 0; i < 4; ++i) box(fb, x + (way * i), y - 3 + i, 1, 7 - (i * 2), on); }
static int last_(const ma_t *g) { return g->champ ? MA_LEVELS : g->reached; }      /* the bonus is the one after the last level */
static void map_card(ma_t *g, const char *name)      /* the level, your best time, and a marble if you've done it without losing one */
{
    uint8_t *fb = g->fb; const uint32_t b = g->best[g->level]; const bool p = (g->perfect >> g->level) & 1; char t[24] = "BEST ", n[16]; clock_(n, b); (void)strcat(t, n); const int a = text_w(name, 1), c = text_w(t, 1), e = p ? text_w("PERFECT", 1) + 21 : 0, l = c + e, w = (a > l && b ? a : (b ? l : a)) + 8, h = b ? 31 : 15, y = 32 - (h / 2);
    box(fb, 64 - (w / 2) - 1, y - 1, w + 2, h + 2, true); box(fb, 64 - (w / 2), y, w, h, false); mid(fb, 64, y + 4, name, 1, true); { const int k = (int)(g->t * 2.5f) & 1, l = 55 - (w / 2), r = 73 + (w / 2); if (g->level > 0 && l > 4) { box(fb, l - 5, y + 2, 8, 11, true); arrow_(fb, l - k, y + 7, -1, false); } if (g->level < last_(g) && r < 123) { box(fb, r - 2, y + 2, 8, 11, true); arrow_(fb, r + k, y + 7, 1, false); } } if (!b) return;
    int x = 64 - (l / 2); text(fb, x, y + 18, t, 1, true); if (p) { x += c + 13; oval(fb, (float)x + .5f, (float)y + 21.5f, 6.5f, 6.5f, true); medal(fb, x, y + 21); text(fb, x + 9, y + 18, "PERFECT", 1, true); }
}
/* choosing a level: the whole board in the middle, your best time, and no rush. Nothing starts until you press A */
static void browse(ma_t *g, int n) { g->lost = 0; g->worn = 0; if (n < MA_LEVELS) { load(g, n); g->at = g->saved = 0; place(g, 0); } else g->level = (uint8_t)n; go(g, S_LEVELS); }
static void levels_screen(ma_t *g)
{
    uint8_t *fb = g->fb; char t[32], n[16]; const bool bonus = g->level >= MA_LEVELS; (void)memset(fb, 0xFF, sizeof(g->fb));
    if (!bonus) { const float s = fminf(34.0f / (float)BH, 104.0f / (float)BW); board(g, ((float)BW / 2) - (64 / s), ((float)BH / 2) - (28 / s), s, fmodf(g->t, .8f) < .55f); (void)snprintf(t, sizeof(t), "%d. %s", g->level + 1, LEVEL[g->level].name); }
    else { (void)strcpy(t, "BONUS ROLL"); static const uint8_t P[6][2] = {{40, 22}, {88, 22}, {64, 25}, {64, 38}, {46, 38}, {82, 38}}; for (int i = 0; i < 6; ++i) { oval(fb, (float)P[i][0] + .5f, (float)P[i][1] + .5f, 4.5f, 4.5f, false); } }
    mid(fb, 64, 2, t, 1, false); const int k = (int)(g->t * 2.5f) & 1; if (g->level > 0) arrow_(fb, 8 - k, 28, -1, false); if (g->level < last_(g)) arrow_(fb, 119 + k, 28, 1, false);
    if (bonus) { const int q = g->sk.kept ? g->sk.kept : 1; (void)snprintf(t, sizeof(t), q == 1 ? "1 ROLL" : "%d ROLLS", q); if (g->sk.best) { (void)snprintf(n, sizeof(n), "BEST %u", (unsigned)g->sk.best); text(fb, 4, 47, n, 1, false); text(fb, 124 - text_w(t, 1), 47, t, 1, false); } else mid(fb, 64, 47, t, 1, false); }
    else if (g->best[g->level]) { clock_(n, g->best[g->level]); (void)snprintf(t, sizeof(t), "BEST %s", n); if ((g->perfect >> g->level) & 1) { text(fb, 4, 47, t, 1, false); const int w = text_w("PERFECT", 1); text(fb, 124 - w, 47, "PERFECT", 1, false); } else mid(fb, 64, 47, t, 1, false); }
    else mid(fb, 64, 47, "NOT BEATEN YET", 1, false);
    box(fb, 0, 55, 128, 9, false); mid(fb, 64, 56, "A: PLAY   B: MENU", 1, true);
}
static bool has_bag(const ma_t *g) { for (int i = 0; i < 3; ++i) if (g->bag[i] >= KINDS || !got(g, g->bag[i])) return false; return true; }
static void empty(ma_t *g) { if (has_bag(g)) (void)memcpy(g->had, g->bag, 3); (void)memset(g->bag, 0xFF, 3); }      /* remembers the old three, in case you change your mind */
static int where_(const ma_t *g, int kind) { for (int i = 0; i < g->picked; ++i) if (g->bag[i] == kind) return i; return -1; }
static void glow(ma_t *g, int kind, float k)         /* the lights take the marble's own two colours */
{
    const ma_kind_t *K = &KIND[kind % KINDS];
    for (int i = 0; i < MA_LEDS; ++i) {
        float u = part_(((float)ORD[i] / MA_LEDS * (kind == 5 || kind == 6 ? 3 : (kind == 1 ? 2 : 1))) - (g->t * .35f)), w = u < .34f ? 1 : 0; if (kind == 3) w = part_((g->t * .9f) + ((float)((i * 5) % 9) / 9)) < .13f ? 1 : 0;      /* stars twinkle */
        led(g, i, ((K->main[0] * (1 - w)) + (K->other[0] * w)) * k, ((K->main[1] * (1 - w)) + (K->other[1] * w)) * k, ((K->main[2] * (1 - w)) + (K->other[2] * w)) * k);
    }
}
static void slots(ma_t *g, int cx, int y, int full, int from)      /* three places for marbles. Empty ones are just a ring */
{
    for (int i = 0; i < 3; ++i) { const float x = (float)(cx + ((i - 1) * 15)); if (i >= from && i < full) ball_(g->fb, g->m, x, (float)y, 5.5f, g->bag[i]); else { oval(g->fb, x + .5f, (float)y + .5f, 5.5f, 5.5f, false); oval(g->fb, x + .5f, (float)y + .5f, 4.5f, 4.5f, true); } }
}
#define SK_GOAL 200           /* this much on the bonus wins a marble */
static int listed(const ma_t *g) { return got(g, JAW) ? KINDS : KINDS - 1; }      /* the secret one isn't on the list until you have it */
static void big_marble(ma_t *g, int kind, float y)
{
    if (got(g, kind)) { ball_(g->fb, g->m, 25, y, 13.5f + ((float)KIND[kind].stat[1] * 1.6f), kind); return; }
    oval(g->fb, 25.5f, y + .5f, 17.5f, 17.5f, false); mid(g->fb, 26, (int)floorf(y) - 10, "?", 3, true);
}
/* one marble at a time, as big as it'll go. The next one rolls in as the last one rolls out */
static void pick_screen(ma_t *g, float dt)
{
    static const char *const N[4] = {"WEIGHT", "SIZE", "SPEED", "GRIP"}; uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); const bool shut = !got(g, g->look), mine_ = where_(g, g->look) >= 0;
    g->slide *= expf(-dt * 9); if (fabsf(g->slide) < .012f) g->slide = 0;
    for (int i = 0; i < 9; ++i) g->m[i] = i % 4 == 0 ? 1 : 0;
    if (g->slide != 0) { roll_mat(g->m, 18, 0, g->slide * 52); big_marble(g, g->was, 39 + ((g->slide - (g->slide > 0 ? 1 : -1)) * 52)); }      /* it turns exactly as far as it travels, so it lands facing you */
    else { const float q = ease((g->t - g->since - .25f) / .9f); spin(g, sinf(g->t * 1.5f) * 4.2f * q, sinf(g->t * 1.05f) * 2.2f * q); }      /* then rocks gently to show itself off */
    big_marble(g, g->look, 39 + (g->slide * 52));
    box(fb, 0, 0, MA_W, 14, false); text(fb, 4, 4, shut ? "???" : KIND[g->look].name, 1, true);
    for (int i = 0; i < 3; ++i) { const float x = (float)(92 + (i * 14)); oval(fb, x + .5f, 6.5f, i < g->picked ? 6.5f : 5.5f, i < g->picked ? 6.5f : 5.5f, true); if (i < g->picked) { static const float F[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; ball_(fb, F, x, 6, 5.5f, g->bag[i]); } else oval(fb, x + .5f, 6.5f, 4.5f, 4.5f, false); }
    if (shut) {
        char t[16]; const char *a = "BEAT ALL 15", *b = "LEVELS"; if (g->look == CLAM) { (void)snprintf(t, sizeof(t), "SCORE %d", SK_GOAL); a = t; b = "ON THE BONUS"; } else if (g->look == EYE) { int n = 0; for (int i = 0; i < MA_LEVELS; ++i) n += (g->perfect >> i) & 1; a = "PERFECT ON"; (void)snprintf(t, sizeof(t), "%d OF %d", n, MA_LEVELS); b = t; }
        mid(fb, 89, 19, "TO WIN IT", 1, false); box(fb, 66, 28, 46, 1, false); mid(fb, 89, 32, a, 1, false); mid(fb, 89, 42, b, 1, false);
    } else for (int i = 0; i < 4; ++i) { const int y = 17 + (i * 9); text(fb, 55, y, N[i], 1, false); for (int k = 0; k < 5; ++k) { const bool on = k < KIND[g->look].stat[i] && (float)k < (g->t - g->since) * 22; if (on) box(fb, 95 + (k * 6), y + 1, 5, 5, false); else box(fb, 97 + (k * 6), y + 3, 1, 1, false); } }      /* the bars grow in as it lands */
    const char *s = g->picked >= 3 ? "ALL SET!" : (shut ? "LOCKED" : (mine_ ? "A: PUT BACK" : "A: PICK")); mid(fb, 89, 55, s, 1, false); if (g->picked < 3) { const int k = (int)(g->t * 2.5f) & 1; arrow_(fb, 57 - k, 58, -1, false); arrow_(fb, 120 + k, 58, 1, false); }
}
/* how to play: the buttons, what things look like, and how you lose */
#define PAGES 2
static void help_screen(ma_t *g)
{
    static const char *const H[PAGES] = {"TILT TO ROLL IT", "THE RULES"}, *const R[4] = {"3 MARBLES A LEVEL", "DIAMONDS SAVE YOU", "LOSE ALL 3: START OVER", "LOSE NONE: PERFECT"}, *const T[6] = {"HOLE", "SAFE", "FINISH", "TINY", "TUNNEL", "FLOAT"};
    uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); box(fb, 0, 0, MA_W, 11, false); mid(fb, 64, 2, H[g->page], 1, true); const int k = (int)(g->t * 2.5f) & 1; if (g->page) arrow_(fb, 8 - k, 5, -1, true); arrow_(fb, 119 + k, 5, 1, true);
    if (g->page == 0) for (int i = 0; i < 6; ++i) {
        const int X = 13 + ((i & 1) * 64), Y = 21 + ((i / 2) * 17); text(fb, X + 13, Y - 3, T[i], 1, false);
        if (i == 0) { oval(fb, (float)X + .5f, (float)Y + .5f, 7.5f, 7.5f, false); for (int j = -6; j <= 6; ++j) for (int q = -6; q <= 6; ++q) { const int d = (j * j) + (q * q); if (d >= 18 && d <= 30 && j + q < -5) px(fb, X + q, Y + j, true); } }
        else if (i == 1) { for (int j = -6; j <= 6; ++j) for (int q = -6; q <= 6; ++q) if ((j < 0 ? -j : j) + (q < 0 ? -q : q) == 6) px(fb, X + q, Y + j, false); }
        else if (i == 2) { for (int j = 0; j < 16; ++j) for (int q = 0; q < 16; ++q) if (((j / 4) + (q / 4)) & 1) px(fb, X - 8 + q, Y - 8 + j, false); }
        else if (i == 4) { box(fb, X - 9, Y - 7, 18, 14, false); box(fb, X - 8, Y - 6, 16, 12, true); arch_(fb, X - 6, Y + 1, 12, 6, 1); }
        else gift_(fb, X, Y, i == 3 ? P_SMALL : P_FLOAT, g->t);
    }
    else for (int i = 0; i < 4; ++i) mid(fb, 64, 15 + (i * 12), R[i], 1, false);
}
/* B opens this from anywhere. Everything you can do is written down, so there's nothing to remember */
enum { M_GO = 0, M_MAP, M_LEVELS, M_MARBLES, M_SOUND, M_LIGHTS, M_HELP, M_OUT };
static int rows_(const ma_t *g, uint8_t *m)
{
    int n = 0; const uint8_t f = g->from; m[n++] = M_GO; if (f == S_ROLL) m[n++] = M_MAP; if (f != S_LEVELS && (has_bag(g) || g->had[0] < KINDS)) m[n++] = M_LEVELS; if (f != S_PICK) m[n++] = M_MARBLES;
    m[n++] = M_SOUND; m[n++] = M_LIGHTS; m[n++] = M_HELP; m[n++] = M_OUT; return n;
}
/* is there a run going that you'd lose by leaving? */
static bool busy_(const ma_t *g) { const uint8_t f = g->from; return f == S_ROLL || f == S_FALL || f == S_DROP || f == S_LOOK || (f == S_SKEE && g->sk.part != K_OVER); }
static void menu_open(ma_t *g) { g->ask = 0; g->from = g->scene; g->from_st = g->st; g->from_ready = g->ready_s; g->from_beats = g->beats; g->row = 0; g->slide = 0; g->adding = false; g->rest = g->still_s = 0; go(g, S_MENU); }
static void menu_shut(ma_t *g)                       /* right back to where you were. A rolling marble waits for you to hold it level first */
{
    g->slide = 0; if (g->from == S_ROLL) { go(g, S_DROP); return; } go(g, g->from); g->st = g->from_st; g->ready_s = g->from_ready; g->beats = g->from_beats;
}
static void menu_screen(ma_t *g, float dt)
{
    if (g->ask) {                                     /* leaving throws this run away, so it checks first */
        const bool sk = g->from == S_SKEE; (void)memset(g->fb, 0xFF, sizeof(g->fb)); mid(g->fb, 64, 9, sk ? "LEAVE BONUS ROLL?" : g->ask == M_MARBLES + 1 ? "START LEVEL OVER?" : "LEAVE THIS LEVEL?", 1, false);
        mid(g->fb, 64, 25, sk ? "THIS SCORE WON'T COUNT" : "YOU'LL LOSE YOUR SPOT", 1, false); box(g->fb, 0, 43, MA_W, 13, false); mid(g->fb, 64, 46, "A: YES     B: NO", 1, true); return;
    }
    uint8_t *fb = g->fb, m[8]; const int n = rows_(g, m), top = n > 7 ? 1 : (65 - (n * 9)) / 2; (void)memset(fb, 0xFF, sizeof(g->fb)); if (g->row >= n) g->row = 0;
    const float was = g->slide; g->slide += ((float)g->row - g->slide) * (1 - expf(-dt * 16)); roll_mat(g->m, 5.5f, 0, (g->slide - was) * 9);      /* your marble's the pointer, and it rolls up and down the list */
    const float by = n > 7 ? clampf(g->slide - (float)(n - 2), 0, 1) * 9 : 0; const int up = (int)(by + .5f);      /* one too many to fit, so the list slides up for the last one */
    if (n > 7 && up < 4) for (int i = 0; i < 4; ++i) for (int j = -3 + i; j <= 3 - i; ++j) px(fb, 14 + j, 57 + i, false);      /* there's more below */
    ball_(fb, g->m, 14, clampf((float)top + 4 - by + (g->slide * 9), 7, 56), 5.5f, g->bag[0] < KINDS ? g->bag[0] : 0);
    for (int i = 0; i < n; ++i) {
        const char *t = m[i] == M_GO ? (g->from == S_TITLE ? "PLAY" : "KEEP GOING") : m[i] == M_MAP ? "SEE THE MAP" : m[i] == M_LEVELS ? "LEVELS" : m[i] == M_MARBLES ? "CHANGE MARBLES" : m[i] == M_SOUND ? (g->mute ? "SOUND: OFF" : "SOUND: ON") : m[i] == M_LIGHTS ? (g->unlit ? "LIGHTS: OFF" : "LIGHTS: ON") : m[i] == M_HELP ? "HOW TO PLAY" : (g->from == S_TITLE ? "POOM MENU" : "TITLE SCREEN");
        const int y = top + (i * 9) - up; if (i == g->row) box(fb, 25, y, 99, 9, false); text(fb, 29, y + 1, t, 1, i == g->row);
    }
}
static void bag_screen(ma_t *g, float dt)
{
    uint8_t *fb = g->fb; (void)memset(fb, 0xFF, sizeof(g->fb)); spin(g, dt * 6, dt * 2); mid(fb, 64, 3, "YOUR MARBLES", 1, false);
    for (int i = 0; i < 3; ++i) { const float q = ease((g->st - ((float)i * .15f)) / .5f); ball_(fb, g->m, 24 + ((float)i * 40), 26 - ((1 - q) * 50), 12.5f, g->bag[i]); }
    mid(fb, 64, 43, "REST ME ON A TABLE", 1, false); mid(fb, 64, 54, "OR A TO PICK NEW ONES", 1, false);
}
static void lost_panel(ma_t *g)                      /* which one's gone, and what's left */
{
    uint8_t *fb = g->fb; char t[24]; (void)snprintf(t, sizeof(t), "%s LOST", KIND[g->bag[g->lost - 1] % KINDS].name); const int w = text_w(t, 1) + 10; box(fb, 64 - (w / 2) - 1, 14, w + 2, 37, false); box(fb, 64 - (w / 2), 15, w, 35, true); mid(fb, 64, 19, t, 1, false); slots(g, 64, 38, 3, g->lost);
}
void ma_init(ma_t *g, uint32_t seed, uint32_t now)
{
    uint32_t best[MA_LEVELS]; (void)memcpy(best, g->best, sizeof(best)); uint8_t bag[3]; (void)memcpy(bag, g->bag, 3); const uint8_t up = g->up, far = g->reached; const bool clam = g->clam; const uint8_t kept = g->sk.kept; const uint16_t sb = g->sk.best, perf = g->perfect; const uint8_t outs = g->outs; const bool m = g->mute, unlit = g->unlit, champ = g->champ; (void)memset(g, 0, sizeof(*g)); (void)memset(g->had, 0xFF, 3); (void)memcpy(g->best, best, sizeof(best)); g->reached = far < MA_LEVELS ? far : 0; g->champ = champ; g->sk.best = sb; g->sk.kept = kept > 3 ? 3 : kept; g->clam = clam; g->perfect = perf & ALL_PERFECT; g->outs = outs; (void)memcpy(g->bag, bag, 3); if (!has_bag(g)) empty(g); g->up = up; g->mute = m; g->unlit = unlit; g->rnd = seed | 1U; g->now = now; g->m[0] = g->m[4] = g->m[8] = 1; g->r = BALL; spin(g, 3, 2); fresh(g, g->reached); go(g, S_TITLE);
}
static void found(ma_t *g, int kind) { g->found = (uint8_t)kind; g->rest = 0; g->save_dirty = true; play(g, T_FOUND); go(g, S_FOUND); }
#include "ma_skee.inc"
static bool seated(const ma_t *g) { return (g->scene == S_SCORE && !g->onward && g->level + 1 < MA_LEVELS) || g->scene == S_DONE; }      /* put it down here and it finds level again */
static void to_pick(ma_t *g, int kind) { g->picked = 0; empty(g); g->look = g->was = (uint8_t)kind; g->slide = 0; g->since = g->t; g->rest = 0; go(g, S_PICK); }
static void prize(ma_t *g) { g->level = 0; g->choose = true; to_pick(g, PRIZE); }      /* you've been everywhere, so you choose where to go next */
static void after_score(ma_t *g)                     /* what comes after a win */
{
    if (g->onward) { g->onward = false; found(g, EYE); } else if (g->level + 1 >= MA_LEVELS) skee(g, g->lost); else fresh(g, g->level + 1);
}
static void lost_next(ma_t *g) { if (g->outs == JAW_AFTER) { g->outs++; g->choose = true; found(g, JAW); } else browse(g, g->level); }
static void found_next(ma_t *g) { if (g->found == CLAM) { go(g, S_DONE); play(g, T_ALL); return; } if (g->found == EYE && g->level + 1 >= MA_LEVELS) { skee(g, 0); return; } if (g->found == EYE) g->level++; to_pick(g, g->found); }
void ma_press(ma_t *g, uint8_t b, uint32_t now)
{
    g->now = now;
    if (b == MA_B && (g->scene == S_OVER || g->scene == S_FOUND || g->scene == S_WIN || g->scene == S_SCORE || g->scene == S_DONE)) b = MA_A;      /* these just carry on */
    if (g->scene == S_MENU) {
        uint8_t m[8]; const int n = rows_(g, m); if (b == MA_B && g->ask) { g->ask = 0; play(g, T_PICK); return; } if (b == MA_B) { menu_shut(g); return; } if (g->ask && b != MA_A) return;
        if (b == MA_UP || b == MA_DOWN) { g->row = (uint8_t)((g->row + (b == MA_DOWN ? 1 : n - 1)) % n); if (!g->tune) { g->tone = (uint16_t)(620 - (g->row * 40)); g->tick = 2; } return; }
        if (b != MA_A) return;
        const uint8_t what = m[g->row]; if (what == M_GO) { if (g->from == S_TITLE) { g->slide = 0; go(g, has_bag(g) ? S_BAG : S_PICK); } else menu_shut(g); return; }
        if (what == M_SOUND) { g->mute = !g->mute; g->save_dirty = true; play(g, T_PICK); return; } if (what == M_LIGHTS) { g->unlit = !g->unlit; g->save_dirty = true; play(g, T_PICK); return; } if (what == M_HELP) { g->page = 0; go(g, S_HELP); play(g, T_LOOK); return; }
        if (what == M_MAP) { g->slide = 0; go(g, S_LOOK); play(g, T_LOOK); return; }
        if (what == M_OUT && g->from == S_TITLE) { g->quit = true; return; }
        if (busy_(g) && !g->ask) { g->ask = (uint8_t)(what + 1); play(g, T_LOOK); return; }
        g->ask = 0; g->slide = 0; if (!has_bag(g)) (void)memcpy(g->bag, g->had, 3); if (g->level >= MA_LEVELS) g->level = MA_LEVELS - 1; g->lost = g->picked = 0; play(g, T_LOOK);
        if (what == M_LEVELS) browse(g, g->level); else if (what == M_MARBLES) { if (g->from == S_LEVELS) g->choose = true; to_pick(g, 0); } else { g->laid = false; go(g, S_TITLE); }
        return;
    }
    if (g->scene == S_HELP) {                         /* past the last page, it's back to the menu */
        if (b == MA_LEFT) { if (g->page) g->page--; } else if (b == MA_UP || b == MA_DOWN) return; else if (b == MA_B || ++g->page >= PAGES) { g->page = 0; go(g, S_MENU); return; }
        if (!g->tune) { g->tone = (uint16_t)(520 + (g->page * 130)); g->tick = 2; } return;
    }
    if (b == MA_B) { menu_open(g); play(g, T_PICK); return; }
    if (g->scene == S_PICK) {
        if (g->picked >= 3) return;
        if (b != MA_A) { const bool on = b == MA_DOWN || b == MA_RIGHT; g->was = g->look; g->look = (uint8_t)((g->look + (on ? 1 : listed(g) - 1)) % listed(g)); g->slide = on ? 1 : -1; g->since = g->t + .2f; if (!g->tune) { g->tone = KIND[g->look].clink; g->tick = 2; } return; }
        if (!got(g, g->look)) { play(g, T_OVER); return; }
        const int at = where_(g, g->look); if (at >= 0) { for (int i = at; i < 2; ++i) g->bag[i] = g->bag[i + 1]; g->bag[2] = 0xFF; g->picked--; play(g, T_OVER); return; }      /* put it back */
        g->bag[g->picked++] = g->look; play(g, g->look == 9 ? T_QUACK : (g->picked == 3 ? T_SAVE : T_PICK)); g->flash = .5f; if (g->picked == 3) { g->st = 0; g->save_dirty = true; }
        return;
    }
    if (g->scene == S_TITLE && b != MA_A) return;
    if (g->scene == S_TITLE) { go(g, has_bag(g) ? S_BAG : S_PICK); return; }
    if ((g->scene == S_BAG && b == MA_A) || (g->scene == S_REST && b == MA_A && g->rest < REST_FOR)) { g->picked = 0; empty(g); g->rest = 0; go(g, S_PICK); return; }
    if (g->scene == S_OVER) { if (g->st > 1.5f) lost_next(g); return; }
    if (g->scene == S_MAP && (b == MA_LEFT || b == MA_RIGHT)) { const int n = (int)g->level + (b == MA_RIGHT ? 1 : -1); browse(g, n >= 0 && n <= last_(g) ? n : (int)g->level); play(g, T_LOOK); return; }
    if (g->scene == S_LEVELS) {
        const int n = (int)g->level + (b == MA_RIGHT ? 1 : -1);
        if (b == MA_LEFT || b == MA_RIGHT) { if (n >= 0 && n <= last_(g)) { browse(g, n); if (!g->tune) { g->tone = (uint16_t)(440 + (n * 30)); g->tick = 2; } } else play(g, T_OVER); return; }
        if (b != MA_A) return;
        const bool bonus = g->level >= MA_LEVELS; if (bonus) g->level = MA_LEVELS - 1;
        if (!g->level_known || (lying(g) && !bonus)) { g->rest = 0; g->adding = false; g->still_s = 0; go(g, S_REST); } else if (bonus) sk_again(g); else fresh(g, g->level);      /* still on the table? Then it can find level while it's there */
        return;
    }
    if (g->scene == S_SKEE) {
        if (g->sk.part == K_SHOW && b == MA_LEFT && g->sk.s > .4f) browse(g, MA_LEVELS - 1);
        else if (g->sk.part == K_OVER && g->sk.s > .8f) { if (b == MA_A || g->sk.won) sk_leave(g); else if (b == MA_LEFT) sk_again(g); }
        return;
    }
    if (g->scene == S_LOOK) { if (b == MA_A) go(g, S_DROP); return; }
    if (g->scene == S_SCORE && g->st > .8f) { if (b == MA_LEFT) fresh(g, g->level); else if (b == MA_A) g->st = 99; return; }
    if (g->scene == S_FOUND && g->st > 1.5f) { found_next(g); return; }
    if (g->scene == S_DONE && g->st > 2) prize(g);
}
void ma_tick(ma_t *g, float dt, uint32_t now)
{
    uint8_t *fb = g->fb; char t[40], n[16]; dt = clampf(dt, 0, .1f); g->now = now; g->t += dt; if (g->t > 3600) { g->t -= 3600; g->since -= 3600; } g->st += dt; g->flash = fmaxf(0, g->flash - (dt * 5)); (void)memset(fb, 0, sizeof(g->fb));
    if (lying(g)) g->still_s += dt; else g->still_s = 0;
    for (int i = 0; i < 2; ++i) if (((g->scene <= S_REST && g->scene != S_TITLE) || seated(g)) && fabsf(g->grav[i]) > 550 && fabsf(g->grav[i]) > 1.6f * fabsf(g->grav[1 - i]) && g->shake < 4) { const uint8_t u = (uint8_t)((i * 2) + (g->grav[i] < 0)); if (u != g->up && (g->turn_s += dt) > .8f) { g->up = u; g->turn_s = 0; g->save_dirty = true; } }
    tilt_(g); if (g->scene <= S_REST || (g->scene >= S_LOOK && g->scene != S_SKEE)) g->tx = g->ty = 0;
    if (g->scene == S_LOOK) g->near = 99;
    const float tip = sqrtf((g->tx * g->tx) + (g->ty * g->ty)); bool rolling = false;
    if (g->no_chip) { mid(fb, 64, 20, "I CAN'T FEEL THE TILT", 1, true); mid(fb, 64, 34, "MOTION CHIP ERROR", 1, true); lights(g, dt); g->tone = 0; g->loud = 0; return; }
    /* finding level: just lie still. A knock drains it, and it starts again */
    if (((g->scene <= S_REST && g->scene != S_PICK) || seated(g)) && g->rest < REST_FOR) {
        if (g->still_s > (seated(g) ? 1.2f : .25f) && !(seated(g) && g->st < 4)) { if (!g->adding) { measure(g); g->rest = 0; } else g->took += dt; g->rest += dt; if (g->scene == S_BAG && g->st > 1.8f) go(g, S_REST); if (seated(g)) { if (g->scene == S_SCORE) g->level = g->reached; else if (g->scene == S_DONE) g->choose = true; go(g, S_REST); } }
        else { g->adding = false; g->rest = fmaxf(0, g->rest - (dt * 3)); }
        if (g->rest >= REST_FOR) {                    /* half a second at a time, over and over, until the answers agree to a tenth of a degree */
            if (g->parts >= 6 && (doubt(g) < .1f || (g->took > 8 && doubt(g) < .4f))) { settle_level(g); if (g->scene == S_REST) { play(g, T_FLAT); g->st = 0; } }
            else if (g->took > 8 && g->tries++ < 1) { g->adding = false; g->rest = 0; }
            else if (g->took > 8) { g->tries = 0; settle_level(g); if (g->scene == S_REST) { play(g, T_FLAT); g->st = 0; } }      /* a table that won't keep still. Near enough */
            else g->rest = REST_FOR - .01f;
        }
    }
    switch (g->scene) {
    case S_TITLE: title(g, dt); if (g->st > 9.5f && has_bag(g) && g->rest > .6f) go(g, S_BAG);      /* left on a table, it gets on with it */
        break;
    case S_BAG: bag_screen(g, dt); if (g->st > 1.8f && g->rest >= REST_FOR) { go(g, S_REST); play(g, T_FLAT); }
        break;
    case S_PICK: pick_screen(g, dt); if (g->picked >= 3 && g->st > 1.1f) { g->rest = 0; g->adding = false; g->still_s = 0; go(g, S_REST); }
        break;
    case S_REST: rest_screen(g, dt); if (g->rest >= REST_FOR && g->st > 1.5f) { g->rest = 0; if (g->choose) { g->choose = false; browse(g, g->level); } else fresh(g, g->level); } break;
    case S_MAP: {                                     /* the whole board, until you pick it up and hold it level */
        map_view(g, 0); (void)snprintf(t, sizeof(t), "%d. %s", g->level + 1, LEVEL[g->level].name); const float look = g->level == DARK ? 8 : 3.6f; if (g->st < 2.3f) map_card(g, t); else if (g->level == DARK && g->st < 3.8f) label(g, 29, "REMEMBER THE WAY", 1);
        const bool held = g->shake > .24f && g->still_s <= 0; if (g->st > look && !(held && tip < 12)) label(g, 29, held ? "HOLD ME FLAT" : "NOW PICK ME UP", 1);
        if (held && tip < 12 + (g->st > 8 ? 8 : 0)) g->ready_s += dt; else g->ready_s = fmaxf(0, g->ready_s - dt);
        if (g->st > look && g->ready_s > .7f) go(g, S_COUNT);
        else if (g->grav[2] * g->flat[2] < 0 && g->st > 3) go(g, S_REST);
        break; }
    case S_COUNT: {
        static const char *const N[3] = {"3", "2", "1"}; const int k = (int)g->st; if (k < 3) { if (g->beats <= k) { g->beats = (uint8_t)(k + 1); play(g, T_ONE); } map_view(g, g->st / 2.4f); if (g->level == DARK) dark(g, GLOW + ((1 - ease((g->st - .6f) / 2)) * 125)); label(g, 21, N[k], 3); } else { play_view(g); go(g, S_ROLL); play(g, T_GO); if (g->told) { note(g, "GO!"); g->note_ms = now + 600; } else { g->told = true; note(g, "B: MENU"); } }
        break; }
    case S_ROLL: {
        static ma_wall_t W[24]; int ev = 0; const int steps = (int)clampf(ceilf(dt * 240), 1, 24); const float tx = g->tx, ty = g->ty; g->hit = 0; const float b4 = g->rolled; machines(g, dt); const int nw = close_(g, W, 24); int C = g->pc, R = g->pr, m = nw;
        for (int i = 0; i < steps && !(ev & (EV_FALL | EV_WIN)); ++i) { const float u = ((float)i + .5f) / (float)steps; g->tx = g->was_tx + ((tx - g->was_tx) * u); g->ty = g->was_ty + ((ty - g->was_ty) * u); ev |= roll_(g, W, m, dt / (float)steps); if (g->pc != C || g->pr != R || i == steps / 2) { m = close_(g, W, 24); C = g->pc; R = g->pr; } }
        g->tx = tx; g->ty = ty; g->clock += dt; rolling = (int)(g->rolled / 9) != (int)(b4 / 9); if (g->rolled > 9000) g->rolled -= 9000; aim(g, dt, false); play_view(g);
        if (ev & EV_HIT && !g->tune) { g->tone = (uint16_t)(KIND[mine(g)].knock + (g->hit * 1.4f)); g->tick = 1; g->flash = clampf(g->hit / 300, 0, .4f); }
        if (ev & EV_OVER) play(g, T_OVER);
        if (ev & EV_GIFT) { play(g, g->power == P_SMALL ? T_SMALL : T_FLOAT); note(g, g->power == P_SMALL ? "TINY!" : "FLOATING!"); g->note_ms = now + 700; }
        if (ev & EV_SAVE) { play(g, T_SAVE); g->flash = .8f; }
        if (ev & EV_FALL) { g->lost = g->lost < 250 ? g->lost + 1 : 250; play(g, T_FALL); go(g, S_FALL); }
        else if (ev & EV_WIN) { g->time = (uint32_t)(g->clock * 1000); uint32_t *b = &g->best[g->level]; g->record = !*b || g->time < *b; if (g->record) *b = g->time; if (g->level + 1 < MA_LEVELS && g->reached <= g->level) g->reached = (uint8_t)(g->level + 1); if (g->level == MA_LEVELS - 1) { g->fresh_prize = !g->champ; g->champ = true; if (3 - g->lost > g->sk.kept) g->sk.kept = (uint8_t)(3 - g->lost); }
            if (!g->lost) { const bool had = g->perfect == ALL_PERFECT; g->perfect |= (uint16_t)(1U << g->level); g->onward = !had && g->perfect == ALL_PERFECT; }
             g->save_dirty = true; g->at = (uint8_t)(g->cells - 1); g->power = P_NONE; play(g, T_WIN); go(g, S_WIN); }
        break; }
    case S_FALL: {
        const float q = clampf(g->st / .45f, 0, 1), k = 1 - expf(-dt * 14); g->x += (g->hx - g->x) * k; g->y += (g->hy - g->y) * k; spin(g, g->vx * dt, g->vy * dt); g->size = 1 - (q * q); g->clock += dt; play_view(g);
        if (g->st > .7f) lost_panel(g);
        if (g->st > 2 && g->lost >= 3) { play(g, T_OUT); g->rest = 0; if (g->outs < 250) g->outs++; g->save_dirty = true; go(g, S_OVER); }
        else if (g->st > 2) { g->at = g->saved; g->worn = 0; place(g, g->saved); go(g, S_DROP); }
        break; }
    case S_DROP: {                                    /* a new one drops in, and waits until you're nearly level */
        g->size = 1 + ((1 - ease(g->st / .5f)) * .9f); g->clock += dt; machines(g, dt); aim(g, dt * 1.6f, false); play_view(g); if (g->st > .9f) label(g, 8, "HOLD LEVEL", 1);
        if (g->st > .6f && (tip < 7 || g->st > 3.5f)) { g->size = 1; go(g, S_ROLL); } break; }
    case S_LOOK: map_view(g, 0); if (g->level == DARK) { g->clock += dt; if (g->st > 2) go(g, S_DROP); break; }      /* just a peek, and the clock keeps going */
        if (fmodf(g->st, 3.4f) > 1.4f) label(g, 29, "PRESS A TO GO ON", 1);
        break;
    case S_WIN: {
        const ma_spot_t e = g->cell[g->cells - 1]; const float k = 1 - expf(-dt * 8); g->x += (e.x - g->x) * k; g->y += (e.y - g->y) * k; spin(g, 4, 1); aim(g, dt, false); play_view(g);
        for (int i = 0; i < 26; ++i) { const int X = ((i * 53) + (int)(sinf((g->t * 3) + (float)i) * 4)) & 127, Y = (int)((g->st * (float)(38 + (i * 7 % 31))) - (float)(i * 11 % 50)); box(fb, X - 1, Y - 1, 4, 4, true); box(fb, X, Y, 2, 2, false); }
        if (g->st > .4f) label(g, g->y - g->cy > 30 ? 8 : 49, "YOU MADE IT", 1);
        if (g->st > 2.8f) { go(g, S_SCORE); g->rest = 0; }
        break; }
    case S_SCORE: {                                   /* then straight on to the next one */
        clock_(n, (uint32_t)((float)g->time * ease(g->st / 1.2f))); mid(fb, 64, 4, n, 3, true);
        if (g->st > 1.3f) { if (g->lost) (void)sprintf(t, g->lost == 1 ? "1 MARBLE LOST" : "%d MARBLES LOST", g->lost); else (void)sprintf(t, "PERFECT!"); mid(fb, g->lost ? 64 : 72, 32, t, 1, true); if (!g->lost) { oval(fb, 41.5f, 35.5f, 6.5f, 6.5f, true); medal(fb, 41, 35); } }
        if (g->st > 1.9f) { if (g->record) { if (fmodf(g->st, 1) < .7f) mid(fb, 64, 43, "NEW BEST TIME!", 1, true); } else { (void)strcpy(t, "BEST "); clock_(n, g->best[g->level]); (void)strcat(t, n); mid(fb, 64, 43, t, 1, true); } }
        if (g->st > 2.6f) mid(fb, 64, 54, "LEFT: AGAIN   A: NEXT", 1, true);
        if (g->st > 7) after_score(g);
        break; }
    case S_SKEE: sk_tick(g, dt); rolling = g->roll_now; g->roll_now = false; break;
    case S_LEVELS: levels_screen(g); break;
    case S_HELP: help_screen(g); break;
    case S_MENU: menu_screen(g, dt); break;
    case S_OVER: {                                    /* all three gone */
        mid(fb, 64, 5, "YOU'VE LOST", 1, true); mid(fb, 64, 17, "YOUR", 1, true); mid(fb, 64, 29, "MARBLES", 2, true); if (g->st > 2) mid(fb, 64, 53, "A: PICK A LEVEL", 1, true);
        if (g->st > 8) lost_next(g);
        break; }
    case S_FOUND: {                                   /* a marble you didn't know about */
        (void)memset(fb, 0xFF, sizeof(g->fb)); const float q = ease(g->st / .8f); float m[9]; int kind = g->found;
        if (kind == EYE) { g->eyex = sinf(g->t * 1.7f) * .55f; g->eyey = cosf(g->t * 1.1f) * .25f; g->near = 99; kind = stare(g, m); } else { spin(g, dt * 9, dt * 4); (void)memcpy(m, g->m, sizeof(m)); }
        ball_(fb, m, 27, 32 - ((1 - q) * 60), 19.5f, kind); const bool eye = g->found == EYE; if (g->found == CLAM) { (void)sprintf(t, "%u POINTS!", (unsigned)g->sk.total); mid(fb, 88, 8, t, 1, false); mid(fb, 88, 21, "CLAM", 2, false); mid(fb, 88, 37, "BROTH", 2, false); mid(fb, 88, 56, "YOURS NOW", 1, false); }
        else { mid(fb, 88, 8, eye ? "ALL PERFECT!" : "LOST 30?", 1, false); mid(fb, 88, 21, eye ? "GLASS" : "JAW", 2, false); mid(fb, 88, 37, eye ? "EYE" : "BREAKER", eye ? 2 : 1, false); mid(fb, 88, 54, eye ? "IT SEES HOLES" : "HERE. SORRY.", 1, false); }
        if (g->st > 9) found_next(g);
        break; }
    default: {                                        /* all ten. Every marble comes home */
        (void)memset(fb, 0xFF, sizeof(g->fb)); uint32_t all = 0; for (int i = 0; i < MA_LEVELS; ++i) all += g->best[i];
        if (g->fresh_prize && g->st > 4) {            /* the best marble of all */
            const float q = ease((g->st - 4) / .8f); for (int i = 0; i < 9; ++i) g->m[i] = i % 4 == 0 ? 1 : 0;
            spin(g, sinf(g->t * 1.5f) * 4.2f, sinf(g->t) * 2.2f); ball_(fb, g->m, 30, 33 - ((1 - q) * 60), 19.5f, PRIZE); text(fb, 60, 14, "YOU WON", 1, false); text(fb, 60, 25, "LUTZ", 2, false); text(fb, 60, 45, "THE BEST", 1, false); break;
        }
        for (int i = 0; i < 10; ++i) { const float u = clampf(g->st - ((float)i * .16f), 0, 9), h = 57 - fabsf(cosf(u * 4) * 34 * expf(-u * .9f)); if (u > 0) { spin(g, .1f, 0); ball_(fb, g->m, 9 + ((float)i * 12.2f), h, 5.5f, i); } }
        mid(fb, 64, 4, "ALL FOUND!", 2, false); bool timed = true; for (int i = 0; i < MA_LEVELS; ++i) timed = timed && g->best[i]; if (timed && g->st > 2) { clock_(n, all); (void)strcpy(t, "ALL 15 IN "); (void)strcat(t, n); mid(fb, 64, 26, t, 1, false); }
        if (g->st > (g->fresh_prize ? 9 : 25)) prize(g);
        break; }
    }
    if (g->note[0] && (int32_t)(g->note_ms - now) > 0) label(g, g->scene == S_ROLL ? 8 : 28, g->note, 1);
    { const bool see = g->near < 26 && g->scene == S_ROLL; const float v = sqrtf((g->vx * g->vx) + (g->vy * g->vy)) + 30, ex = see ? g->nx * .7f : g->vx / v * .5f, ey = see ? g->ny * .7f : g->vy / v * .5f, k = 1 - expf(-dt * 9); if (g->scene != S_FOUND) { g->eyex += (ex - g->eyex) * k; g->eyey += (ey - g->eyey) * k; } }
    lights(g, dt); if (g->unlit) (void)memset(g->leds, 0, sizeof(g->leds)); g->was_tx = g->tx; g->was_ty = g->ty;
    /* the buzzer. Rolling is a soft tick that comes faster as it speeds up */
    if (!g->tick) { g->tone = 0; g->loud = 0; } else { g->loud = 30; g->tick--; }
    if (rolling && !g->tune && !g->loud) { g->tone = (uint16_t)(KIND[mine(g)].roll * (g->power == P_SMALL ? 2 : 1) + (rnd(g) & 31)); g->loud = 13; }
    if (g->tune) { const uint16_t *q = &g->tune[g->tune_i * 2]; if (!q[1]) g->tune = NULL; else { g->tone = 0; g->loud = 0; if (q[0] > 99) { g->tone = q[0]; g->loud = 32; } if ((g->tune_s += dt) >= (float)q[1] * .01f) { g->tune_s -= (float)q[1] * .01f; g->tune_i++; } } }
    if (g->mute) { g->tone = 0; g->loud = 0; }
}
