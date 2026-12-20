/* ---------------------------------------------------------------- the title */
/* Seven letters, seven marbles. Each falls straight down as its letter lands, and they line up evenly along the bottom */
static uint32_t s_word[MA_W]; static uint8_t s_which[MA_W]; static bool s_made;
static void stroke_(uint8_t *fb, float x, float y, float w, float h, const float *p, int n) { for (int i = 0; i + 1 < n; ++i) line(fb, x + (p[i * 2] * w), y + (p[(i * 2) + 1] * h), x + (p[(i * 2) + 2] * w), y + (p[(i * 2) + 3] * h), 2.15f, true); }
static void make_word(ma_t *g)                       /* big round lettering, drawn once and kept */
{
    uint8_t *fb = g->fb; (void)memset(fb, 0, sizeof(g->fb)); (void)memset(s_which, 0xFF, sizeof(s_which)); const float y = 4, h = 14.5f; float x = 5.5f;
    static const float M[] = {0, 1, 0, 0, .5f, .62f, 1, 0, 1, 1}, A[] = {0, 1, .5f, 0, 1, 1}, Ab[] = {.24f, .68f, .76f, .68f}, St[] = {0, 0, 0, 1}, L[] = {0, 0, 0, 1, 1, 1}, E[] = {1, 0, 0, 0, 0, 1, 1, 1}, Em[] = {0, .5f, .8f, .5f}; static const float WD[7] = {15, 14, 10.5f, 10.5f, 8.5f, 9, 10.5f};
    for (int i = 0; i < 7; ++i) {
        const float w = WD[i]; const int a = (int)(x - 3), b = (int)(x + w + 3); for (int k = a; k <= b && k < MA_W; ++k) if (k >= 0) s_which[k] = (uint8_t)i;
        switch (i) {
        case 0: stroke_(fb, x, y, w, h, M, 5); break;
        case 1: stroke_(fb, x, y, w, h, A, 3); stroke_(fb, x, y, w, h, Ab, 2); break;
        case 2: stroke_(fb, x, y, w, h, St, 2); line(fb, x, y, x + (w * .55f), y, 2.15f, true); line(fb, x, y + (h * .54f), x + (w * .55f), y + (h * .54f), 2.15f, true); arc(fb, x + (w * .55f), y + (h * .27f), w * .42f, h * .27f, -.25f, .25f, 2.15f, true); line(fb, x + (w * .5f), y + (h * .54f), x + w, y + h, 2.15f, true); break;
        case 3: stroke_(fb, x, y, w, h, St, 2); for (int k = 0; k < 3; ++k) line(fb, x, y + (h * .5f * (float)k), x + (w * .55f), y + (h * .5f * (float)k), 2.15f, true); arc(fb, x + (w * .55f), y + (h * .25f), w * .38f, h * .25f, -.25f, .25f, 2.15f, true); arc(fb, x + (w * .55f), y + (h * .75f), w * .45f, h * .25f, -.25f, .25f, 2.15f, true); break;
        case 4: stroke_(fb, x, y, w, h, L, 3); break;
        case 5: stroke_(fb, x, y, w, h, E, 4); stroke_(fb, x, y, w, h, Em, 2); break;
        default: arc(fb, x + (w * .5f), y + (h * .26f), w * .5f, h * .26f, -.06f, -.5f, 2.15f, true); arc(fb, x + (w * .5f), y + (h * .26f), w * .5f, h * .26f, -.5f, -.75f, 2.15f, true); arc(fb, x + (w * .5f), y + (h * .75f), w * .5f, h * .25f, -.25f, .25f, 2.15f, true); arc(fb, x + (w * .5f), y + (h * .75f), w * .5f, h * .25f, .25f, .46f, 2.15f, true); break;
        }
        x += w + 6.3f;
    }
    for (int X = 0; X < MA_W; ++X) { s_word[X] = 0; for (int Y = 0; Y < 24; ++Y) if ((fb[((Y >> 3) * MA_W) + X] >> (Y & 7)) & 1) s_word[X] |= 1U << Y; }
    s_made = true; (void)memset(fb, 0, sizeof(g->fb));
}
/* I'M. LOSING. MY. One at a time, a note for each. Then MARBLES, and the whole lot comes down */
static const float LAND[4] = {.55f, 1.1f, 1.7f, 2.35f};
#define EACH .12f             /* from one letter of MARBLES to the next */
static bool out_(const ma_t *g, int i) { return g->st >= LAND[3] + ((float)i * EACH); }      /* seven letters, seven marbles. Each falls as its letter lands */
static void tray_new(ma_t *g)                        /* seven different marbles, in rainbow order */
{
    static const uint8_t HUE_[KINDS] = {5, 3, 0, 7, 1, 10, 6, 2, 12, 8, 4, 11, 9}; bool used[KINDS] = {false}; int n = 0;      /* red, orange, yellow, green, aqua, blue, purple, pink, then the pale ones */
    while (n < MA_TRAY) { const int kind = (int)(rnd(g) % KINDS); if (used[kind] || !got(g, kind) || (kind == 8 && rnd(g) % 4)) continue; used[kind] = true; n++; }
    n = 0; for (int h = 0; h < KINDS; ++h) for (int q = 0; q < KINDS; ++q) if (HUE_[q] == h && used[q] && n < MA_TRAY) { g->tray[n].kind = (uint8_t)q; g->tray[n++].lit = 0; }
}
/* while it waits, the light is passed along the row and back, and each marble hops on its turn. 0 to 1, or less than 0 if it isn't its turn */
static float turn_of(const ma_t *g, int i)
{
    const float t = g->st - (LAND[3] + (MA_TRAY * EACH) + 1.3f); if (t < 0) return -1;
    const int lap = (int)(t / 3.4f), at = lap & 1 ? MA_TRAY - 1 - i : i; const float q = (t - ((float)lap * 3.4f) - ((float)at * .27f)) / .95f; return q >= 0 && q <= 1 ? q : -1;
}
/* the light show. I'M is a splash of pink. LOSING runs cyan to violet, and loses its lights one by one. MY sweeps round in gold. Then dark, for the pause.
   Every letter brings in its marble's colour, and the marbles are sorted, so the ring ends up a rainbow. After that each marble sends its own colour
   rippling out round the ring on its turn, and between laps the whole rainbow takes a spin */
static void mix_(float *c, const float *a, const float *b, float k) { for (int j = 0; j < 3; ++j) c[j] = a[j] + ((b[j] - a[j]) * k); }
static void title_lights(ma_t *g)
{
    const float t = g->st, whole = LAND[3] + ((MA_TRAY - 1) * EACH), idle = t - (LAND[3] + (MA_TRAY * EACH) + 1.3f), lap = fmodf(idle, 3.4f);
    static const float PINK[3] = {255, 0, 110}, CYAN[3] = {0, 210, 255}, VIOLET[3] = {130, 0, 255}, GOLD[3] = {255, 160, 0}, FIRE[3] = {255, 50, 0};
    for (int i = 0; i < MA_LEDS; ++i) {
        const float p = ORD[i]; float c[3] = {0, 0, 0}, k = 0;
        if (t < LAND[0]) k = 0;
        else if (t < LAND[1] - .03f) { const float u = t - LAND[0], d = fminf(p, MA_LEDS - p); mix_(c, PINK, VIOLET, clampf(u * 2, 0, 1) * .4f); k = clampf((u * 26) - d + 1, 0, 1) * (.28f + (.72f * expf(-u * 5))); }                                /* splash */
        else if (t < LAND[2] - .03f) { const float u = t - LAND[1]; mix_(c, CYAN, VIOLET, p / (MA_LEDS - 1)); k = u < .14f ? clampf((u * 70) - p + 1, 0, 1) : (p < (float)MA_LEDS - ((u - .14f) * 21) ? .8f : 0); }      /* and they go, one by one */
        else if (t < LAND[3]) { const float u = t - LAND[2]; mix_(c, GOLD, FIRE, p / (MA_LEDS - 1)); k = clampf((u * 75) - p + 1, 0, 1) * clampf(1 - ((u - .26f) * 9), 0, 1); }
        else {
            /* where this light is along the row of marbles, and the colour there, blended from its neighbours */
            const float turn = idle > 0 && lap > 2.75f ? ease((lap - 2.75f) / .65f) * MA_TRAY : 0, at = fmodf((p * MA_TRAY / MA_LEDS) + turn, MA_TRAY); const int a = (int)at % MA_TRAY, b = (a + 1) % MA_TRAY; const uint8_t *A = KIND[g->tray[a].kind % KINDS].main, *B = KIND[g->tray[b].kind % KINDS].main; float fa[3], fb[3]; for (int j = 0; j < 3; ++j) { fa[j] = A[j]; fb[j] = B[j]; }
            if (!out_(g, a)) { led(g, i, 0, 0, 0); continue; }
            mix_(c, fa, fb, t > whole + .3f ? clampf(((at - (float)a) - .55f) * 2.2f, 0, 1) : 0);
            k = .56f + (.12f * sinf((t * 2.4f) - (p * TAU / MA_LEDS))) + (g->tray[a].lit * .6f) + (turn > 0 ? .35f : 0); if (t > whole && t < whole + .7f) k += (1 - ((t - whole) / .7f)) * .55f;
            for (int m = 0; m < MA_TRAY; ++m) {      /* the ripple */
                const float q = turn_of(g, m); if (q < 0) continue; float d = fabsf(p - (((float)m + .3f) * MA_LEDS / MA_TRAY)); d = fminf(d, MA_LEDS - d); const float in = clampf(1.3f - fabsf(d - (q * 4.2f)), 0, 1) * (1 - (q * .75f)); if (in <= 0) continue;
                const uint8_t *M = KIND[g->tray[m].kind % KINDS].main; const float fm[3] = {M[0], M[1], M[2]}; mix_(c, c, fm, in); k += in * .55f;
            }
        }
        k = clampf(k, 0, 1); led(g, i, c[0] * k, c[1] * k, c[2] * k);
    }
}
static float fall_(float t)                          /* down from behind the letters, and two small bounces */
{
    if (t < .4f) return 20 + (34.5f * (t / .4f) * (t / .4f));
    if (t < .64f) return 54.5f - (5 * sinf((t - .4f) / .24f * 3.1416f));
    return t < .78f ? 54.5f - (1.5f * sinf((t - .64f) / .14f * 3.1416f)) : 54.5f;
}
static float drop_(float t, float from, float hop) { return t <= 0 ? -99 : (t < .2f ? -from * (1 - ((t / .2f) * (t / .2f))) : (t < .36f ? -hop * sinf((t - .2f) / .16f * 3.1416f) : 0)); }
static void title(ma_t *g, float dt)
{
    static const uint16_t N0[] = {294, 13, 0, 0}, N1[] = {349, 9, 330, 15, 0, 0}, N2[] = {415, 17, 0, 0}; static const uint16_t *const N[3] = {N0, N1, N2};
    if (g->beats < 4 && g->st >= LAND[g->beats]) { if (g->beats < 3) { play(g, N[g->beats]); g->flash = .5f; } else { g->tune = NULL; g->flash = .6f; } g->beats++; }
    for (int i = 0; i < MA_TRAY; ++i) if (out_(g, i) && g->st - dt < LAND[3] + ((float)i * EACH)) { g->tray[i].lit = 1; g->tone = (uint16_t)(KIND[g->tray[i].kind].knock * 2); g->tick = 3; g->flash = fmaxf(g->flash, .25f); }
    uint8_t *fb = g->fb; if (!s_made) make_word(g); if (!g->laid) { g->laid = true; tray_new(g); }
    static const float FRONT[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; const float r = 7.5f;
    for (int i = 0; i < MA_TRAY; ++i) {
        g->tray[i].lit = fmaxf(0, g->tray[i].lit - (dt * 3)); if (!out_(g, i)) continue; const float X = 10.5f + ((float)i * 18), q = turn_of(g, i), hop = q >= 0 && q < .42f ? 4 * sinf(q / .42f * 3.1416f) : 0, Y = floorf(fall_(g->st - LAND[3] - ((float)i * EACH)) - hop) + .5f;
        oval(fb, X, Y, r + 1, r + 1, false); oval(fb, X, Y, r, r, true); glass_(fb, FRONT, X, Y, r, g->tray[i].kind);
    }
    /* the name */
    for (int x = 0; x < MA_W; ++x) {
        const int w = s_which[x]; if (w > 6) continue; const int o = 11 + (int)floorf(drop_(g->st - LAND[3] + .2f - ((float)w * EACH), 36, 4) + .5f); if (o < -24) continue;
        for (int y = -2; y < 22; ++y) { const bool in = y >= 0 && ((s_word[x] >> y) & 1), by = in || (y > 0 && ((s_word[x] >> (y - 1)) & 1)) || (y + 1 < 22 && y > -2 && ((s_word[x] >> (y + 1)) & 1)) || (x > 0 && y >= 0 && ((s_word[x - 1] >> y) & 1)) || (x < MA_W - 1 && y >= 0 && ((s_word[x + 1] >> y) & 1)); if (!by) continue; px(fb, x, y + o, in); }
    }
    static const char *const W[3] = {"I'M", "LOSING", "MY"}; const int w = text_w("I'M LOSING MY", 1); int x = 64 - (w / 2); box(fb, x - 4, 0, w + 8, 10, false);
    for (int i = 0; i < 3; ++i) { 
        const float on = g->st - LAND[i] + .2f, off = g->st - LAND[i + 1] + .2f;      /* each lands big in the middle, then hops up into its place as the next one comes down */
        if (off > 0) text(fb, x, 2 + (int)((1 - fminf(off / .16f, 1)) * 12), W[i], 1, true);
        else if (on > 0) mid(fb, 64, 22 + (int)floorf(drop_(on, 46, 7) + .5f), W[i], 3, true);
        x += text_w(W[i], 1) + 4; }
    const int l = (int)(ease((g->st - LAND[3] - 1.1f) / .6f) * (float)((118 - w) / 2 - 5)); if (l > 0) { box(fb, 64 - (w / 2) - 6 - l, 5, l, 1, true); box(fb, 64 + (w / 2) + 7, 5, l, 1, true); }
    if (g->st > 5.4f) { const float q = fmodf(g->st - 5.4f, 4.4f); if (q < 1.6f) mid(fb, 64, 35, "A: START", 1, true); else if (q > 2.2f && q < 3.8f) mid(fb, 64, 35, "B: MENU", 1, true); }
}
