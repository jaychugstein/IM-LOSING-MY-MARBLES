/* ---------------------------------------------------------------- the marbles */
/* ten real kinds, and one to win. Each pattern is worked out on the ball itself, so it turns properly as it rolls.
   The four numbers are weight, size, speed and grip, out of 5. They add up to 12 for everyone but the prize, so nothing's simply better */
#define KINDS 14
#define PRIZE 10              /* for beating the game */
#define EYE 11                /* for beating every level without losing a marble */
#define CLAM 12               /* for a big score on the bonus */
#define JAW 13                /* a secret. It's for people who lose a lot */
#define SCARED 14             /* how the eye looks near a hole, and when it blinks */
#define BLINK 15
#define ALL_PERFECT ((1U << MA_LEVELS) - 1)
#define JAW_AFTER 10          /* this many bags of marbles */
typedef struct { const char *name; uint8_t main[3], other[3]; uint16_t clink, knock, roll; uint8_t stat[4]; } ma_kind_t;
static const ma_kind_t KIND[KINDS] = {
    {"CAT'S EYE", {0, 255, 40}, {190, 255, 0}, 1047, 220, 125, {3, 3, 3, 3}}, {"BUMBLEBEE", {255, 190, 0}, {0, 0, 0}, 880, 330, 205, {2, 1, 5, 4}}, {"OXBLOOD", {190, 0, 0}, {255, 70, 40}, 587, 185, 112, {4, 3, 4, 1}}, {"GALAXY", {10, 0, 255}, {170, 190, 255}, 1319, 300, 170, {1, 3, 4, 4}},
    {"CORKSCREW", {255, 0, 20}, {0, 40, 255}, 988, 262, 145, {2, 3, 5, 2}}, {"ONIONSKIN", {255, 0, 110}, {255, 110, 0}, 784, 247, 120, {2, 4, 2, 4}}, {"LATTICINIO", {0, 220, 200}, {200, 255, 230}, 1175, 277, 160, {2, 2, 4, 4}}, {"AGGIE", {255, 85, 0}, {120, 35, 0}, 659, 165, 104, {4, 3, 1, 4}},
    {"STEELY", {190, 215, 255}, {50, 65, 95}, 1568, 830, 260, {5, 2, 3, 2}}, {"SULPHIDE", {140, 50, 255}, {215, 170, 255}, 1397, 175, 101, {4, 5, 2, 1}}, {"LUTZ", {255, 150, 0}, {255, 235, 150}, 1760, 415, 185, {3, 3, 5, 5}},
    {"GLASS EYE", {190, 235, 255}, {0, 90, 255}, 1109, 208, 135, {3, 3, 4, 4}}, {"CLAMBROTH", {255, 215, 170}, {255, 0, 70}, 1245, 233, 155, {3, 2, 4, 5}}, {"JAWBREAKER", {255, 60, 150}, {60, 255, 200}, 698, 350, 215, {4, 5, 3, 3}},
};
static float turn_(float y, float x)                 /* a quick angle, in turns */
{
    const float ax = fabsf(x), ay = fabsf(y), hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax, a = lo / (hi + 1e-6f), s = a * a; float r = ((((-.0464965f * s) + .1593142f) * s - .3276228f) * s * a) + a;
    if (ay > ax) r = 1.5707963f - r;
    if (x < 0) r = 3.1415927f - r;
    return (y < 0 ? -r : r) * .1591549f;
}
static float part_(float v) { return v - floorf(v); }
static bool ink(int kind, float p, float q, float w, float a, float b, bool big)      /* is this spot dark? p q w is the place on the ball, a b on the screen */
{
    switch (kind) {
    case 0: { const float e = .46f * (1 - (q * q * 1.25f)), d = fabsf(p); return d < e && !(big && d < .07f); }                             /* one vane, like an eye */
    case 1: { const float d = fabsf(p); return d > .2f && d < .58f; }                                                                        /* two black stripes */
    case 2: { const float e = (q * .9f) + (.2f * sinf((p * 6) + 1)); return (w > -.1f && e > -.28f && e < .42f) || (big && w < 0 && fabsf(e - .1f) < .07f); }      /* a streaky patch */
    case 3: { static const float S[9][3] = {{0, 0, 1}, {.7f, .3f, .65f}, {-.6f, .6f, .53f}, {-.5f, -.7f, .51f}, {.4f, -.8f, -.45f}, {.8f, -.2f, -.56f}, {-.8f, .1f, -.59f}, {.1f, .7f, -.71f}, {-.1f, -.2f, -.97f}}; const float m = big ? .984f : .955f; for (int i = 0; i < 9; ++i) if ((p * S[i][0]) + (q * S[i][1]) + (w * S[i][2]) > (i & 1 && big ? .993f : m)) return false; return true; }      /* a sky of stars */
    case 4: return part_(turn_(p, w) + (q * .85f)) < .42f;                                                                                    /* one ribbon, round and round */
    case 5: return part_((turn_(p, w) * (big ? 11 : 5)) + (.35f * sinf(q * 5))) < .45f;                                                        /* packed with fine streaks */
    case 6: { const float t = turn_(p, w) * (big ? 7 : 4), k = q * (big ? 2.6f : 1.5f), n = big ? .2f : .27f; return part_(t + k) < n || part_(t - k) < n; }      /* a net */
    case 7: { const float d = sqrtf(fmaxf(0, 1 - w)) * (big ? 4.2f : 2.3f); return part_(d + (big ? .16f * sinf(p * 6) : 0)) < .42f; }         /* bands of stone */
    case 8: return ((fabsf(p) < .085f || fabsf(q) < .085f) && fabsf(w) > .6f) || (b > .34f - (a * .12f) && b < .62f - (a * .12f));           /* folded steel, with the cross where the corners meet */
    case PRIZE: { const float d = fabsf(p + (.25f * q)), e = fabsf(d - .42f); return (e > .13f && e < (big ? .19f : .24f)) || (big && e < .13f && part_((q * 5.3f) + (w * 3.7f) + (p * 7.1f)) < .22f); }      /* two bands of gold flakes, edged in white */
    case EYE: case SCARED: { const float a1 = big ? (kind == EYE ? .90f : .80f) : (kind == EYE ? .88f : .78f); if (w > a1) return !(big && a < -.02f && b < -.02f && w < .97f && w > .93f); return big && w > .70f && (w < .735f || part_(turn_(p, q) * 16) < .34f); }      /* an iris and a pupil */
    case BLINK: return fabsf(b - .1f) < (big ? .06f : .14f);
    case CLAM: return part_((turn_(p, w) * (big ? 12 : 7)) + (q * .5f)) < (big ? .2f : .25f);                                                /* milky, with thin even lines */
    case JAW: { static const float S[10][3] = {{.1f, .1f, .99f}, {.7f, .3f, .65f}, {-.6f, .6f, .53f}, {-.5f, -.7f, .51f}, {.5f, -.7f, .51f}, {.8f, -.2f, -.56f}, {-.8f, .1f, -.59f}, {.1f, .7f, -.71f}, {-.1f, -.6f, -.79f}, {0, .95f, .3f}}; for (int i = 0; i < 10; ++i) if ((p * S[i][0]) + (q * S[i][1]) + (w * S[i][2]) > (big ? (i & 1 ? .965f : .94f) : .93f)) return true; return false; }      /* speckles */
    default: { static const uint16_t D[11] = {0x060, 0x0F0, 0x1B0, 0x0F0, 0x060, 0x063, 0x0FF, 0x1FE, 0x1FE, 0x0FC, 0x000}; const int X = (int)floorf((p * 9) + 5.5f), Y = (int)floorf((q * 9) + 5.5f); if (!big) return (p * p) + (q * q * 1.4f) < .16f; return X >= 0 && X < 11 && Y >= 0 && Y < 11 && ((D[Y] >> X) & 1); }      /* clear, with a little duck inside */
    }
}
static void ball_(uint8_t *fb, const float *m, float x, float y, float r, int kind)
{
    const float h = r - floorf(r) < .25f ? .5f : 0; const int X = (int)floorf(x + h), Y = (int)floorf(y + h), n = (int)(r + .5f); const float R = r * r, in = (r - 1.1f) * (r - 1.1f), k = 1 / r; const bool big = r > 7;      /* h: some are an even number of dots across */
    for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) {
        const float I = (float)i + h, J = (float)j + h, d = (I * I) + (J * J); if (d > R) continue; if (d > in) { px(fb, X + i, Y + j, false); continue; } if (X + i < 0 || X + i >= MA_W || Y + j < 0 || Y + j >= MA_H) continue;
        const float a = I * k, b = J * k, z = sqrtf(fmaxf(0, 1 - (a * a) - (b * b)));
        px(fb, X + i, Y + j, !ink(kind, (m[0] * a) + (m[1] * b) + (m[2] * z), (m[3] * a) + (m[4] * b) + (m[5] * z), (m[6] * a) + (m[7] * b) + (m[8] * z), a, b, big));
    }
    if (big) { arc(fb, (float)X + .5f, (float)Y + .5f, r * .72f, r * .72f, .56f, .70f, r > 12 ? 1.1f : .6f, true); }      /* a glint, always on the same side */
    else if (r > 4 && (kind < EYE || kind == CLAM)) { px(fb, X - 2, Y - 2, true); px(fb, X - 1, Y - 3, true); px(fb, X - 2, Y - 3, true); }
}
static void glass_(uint8_t *fb, const float *m, float x, float y, float r, int kind)      /* the same on a dark floor: only the marks inside its bright rim */
{
    const float h = r - floorf(r) < .25f ? .5f : 0, in = (r - 1.05f) * (r - 1.05f), k = 1 / r; const int X = (int)floorf(x + h), Y = (int)floorf(y + h), n = (int)(r + .5f);
    for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) { const float I = (float)i + h, J = (float)j + h; if ((I * I) + (J * J) > in) continue; const float a = I * k, b = J * k, z = sqrtf(fmaxf(0, 1 - (a * a) - (b * b))); if (ink(kind, (m[0] * a) + (m[1] * b) + (m[2] * z), (m[3] * a) + (m[4] * b) + (m[5] * z), (m[6] * a) + (m[7] * b) + (m[8] * z), a, b, r > 7)) px(fb, X + i, Y + j, false); }
    px(fb, X - 2, Y - 3, true); px(fb, X - 3, Y - 2, true); px(fb, X - 1, Y - 4, true); px(fb, X - 3, Y - 3, true); px(fb, X - 2, Y - 4, true);
}
/* ---- what the numbers do */
static const float WIDE[5] = {4.5f, 5.15f, 5.5f, 6.1f, 6.5f};      /* half as wide: 9, 10, 11, 12 and 13 dots across. Only the smallest fits a small gap without help */
static int mine(const ma_t *g) { return g->bag[g->lost > 2 ? 2 : g->lost] % KINDS; }      /* the one that's rolling now */
static bool got(const ma_t *g, int kind) { return kind < PRIZE || (kind == PRIZE && g->champ) || (kind == EYE && g->perfect == ALL_PERFECT) || (kind == CLAM && g->clam) || (kind == JAW && g->outs >= JAW_AFTER); }
static float wide_(const ma_t *g) { if (mine(g) != JAW) return WIDE[KIND[mine(g)].stat[1] - 1]; const int n = (int)(g->worn / 420); return WIDE[n > 4 ? 0 : 4 - n]; }      /* a jawbreaker gets smaller the further it rolls */
/* the eye doesn't roll about like the others. It looks at the nearest hole, or wherever it's going, and it blinks */
static int stare(const ma_t *g, float *m)
{
    const float l = sqrtf((g->eyex * g->eyex) + (g->eyey * g->eyey)), k = l > .5f ? .5f / l : 1, x = g->eyex * k, y = g->eyey * k, z = sqrtf(fmaxf(.05f, 1 - (x * x) - (y * y))), n = 1 / sqrtf((z * z) + (x * x));
    m[6] = x; m[7] = y; m[8] = z; m[0] = z * n; m[1] = 0; m[2] = -x * n; m[3] = -x * y * n; m[4] = ((z * z) + (x * x)) * n; m[5] = -y * z * n;
    return fmodf(g->t, 3.3f) < .13f ? BLINK : (g->near < 9 ? SCARED : EYE);
}
static void feel(ma_t *g)
{
    const uint8_t *q = KIND[mine(g)].stat; const float W = q[0], S = q[2], G = q[3];
    g->full = wide_(g); g->pull = 760 * (.70f + (.10f * S)) * (1.18f - (.06f * W)); g->most = 190 * (.7f + (.1f * S));      /* speed */
    g->lag = W > 1 ? (W - 1) * .025f : 0; g->bounce = 1.6f - (.085f * W); g->shove = 1.45f - (.15f * W);      /* heavy ones are slow to change their minds, hardly bounce, and belts can't push them much */
    g->drag = .75f * (.52f + (.16f * G)); g->bite = (G - 1) * .1f; g->hang = (g->full - BALL) * .5f;      /* grip slows it down, even on ice. Wide ones hang over a hole a little further */
    if (mine(g) == PRIZE) { g->lag = 0; g->drag *= 1.25f; g->hang += .6f; }      /* the prize does exactly what you tell it, straight away */
}
