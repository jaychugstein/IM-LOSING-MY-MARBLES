/* ---------------------------------------------------------------- feeling the tilt */
/* 'shake' puts turning and movement together. 1 is about what an ordinary steady hand does: 2 degrees a second of wobble and
   a hundredth of the pull of gravity. Only wobbles between 0.7 and 20 a second count, so breathing and chip noise don't */
#define USUAL_TURN 2.0f
#define USUAL_MOVE 10.0f
#define FAST_K .453f
#define SLOW_K .0209f
#define PART 104              /* half a second of readings */
#define WOB_K .0155f          /* looks at the last third of a second or so */
static void axes(const ma_t *g, const float *v, float *x, float *y)      /* chip to screen: x is right, y is down */
{
    const float u = (g->up & 1) ? -v[g->up >> 1] : v[g->up >> 1], o = g->grav[2] < 0 ? -1.0f : 1.0f; const int other = 1 - (g->up >> 1);
    const float sg = ((g->up >> 1) ? 1.0f : -1.0f) * ((g->up & 1) ? -1.0f : 1.0f) * o; *x = v[other] * sg; *y = -u;
}
void ma_motion(ma_t *g, const float a[3], const float d[3])
{
    if (!g->primed) { for (int i = 0; i < 3; ++i) { g->ga[i] = g->gs[i] = d[i]; g->aa[i] = g->as[i] = g->grav[i] = a[i]; } g->primed = true; g->egf = g->eaf = 1e6f; if (g->rate < 1) { g->rate = MA_RATE; g->one = 1000; } }
    float eg = 0, ea = 0;
    for (int i = 0; i < 3; ++i) {
        g->ga[i] += (d[i] - g->ga[i]) * FAST_K; g->gs[i] += (g->ga[i] - g->gs[i]) * SLOW_K; g->aa[i] += (a[i] - g->aa[i]) * FAST_K; g->as[i] += (g->aa[i] - g->as[i]) * SLOW_K;
        const float u = g->ga[i] - g->gs[i], v = g->aa[i] - g->as[i]; eg += u * u; ea += v * v; g->grav[i] += (a[i] - g->grav[i]) * .04f;
    }
    const bool beep = g->hush_n > 0;
    if (beep) g->hush_n--; else { g->eg += (eg - g->eg) * WOB_K; g->ea += (ea - g->ea) * WOB_K; }      /* its own buzzer shakes the chip, so a beep isn't a hand */
    g->egf = fminf(g->eg, fmaxf(g->egf, .01f) * 1.00067f); g->eaf = fminf(g->ea, fmaxf(g->eaf, 1) * 1.00067f);      /* the quietest lately. It creeps back up, doubling in about 5 seconds */
    {   /* lying on a table: hardly turning (a hand always turns a little), not jostled, and not tipped more than 20 degrees. Turning and
           jostling are added up, so a hand that's steady one way still gives itself away the other. A chip that's a little noisy by nature
           is allowed for, up to a point. Once it's down, a little bump doesn't lift it */
        const float gl = clampf(g->egf * 3, .64f, 1.0f), al = clampf(g->eaf * 3, 100, 400), k = g->lie ? 1.4f : 1, z = fabsf(g->grav[2]), xy = (g->grav[0] * g->grav[0]) + (g->grav[1] * g->grav[1]), m = xy + (z * z);
        const bool flat = m > 850 * 850 && m < 1150 * 1150 && xy < .1325f * z * z, calm = (g->eg / gl) + (g->ea / al) < k;
        g->why = !flat ? 1 : (!calm ? 2 : 0);
        if (flat && calm) { g->lie = true; g->wild_n = 0; } else if (++g->wild_n > 40) { g->lie = false; g->wild_n = 0; }      /* 0.2 seconds of grace */
        g->gl = gl * k; g->al = al * k; g->reads++;
    }
    g->shake = sqrtf(((g->eg / (USUAL_TURN * USUAL_TURN)) + (g->ea / (USUAL_MOVE * USUAL_MOVE))) * .5f);
    if (g->adding && beep) g->skip_n++;
    if (g->adding && !beep) {      /* readings taken while it beeps are left out of the measuring too */
        for (int i = 0; i < 3; ++i) { g->sum[i] += a[i]; g->sum[i + 3] += d[i]; g->part[i] += a[i]; } g->sum_n++;
        if (++g->part_n == PART) {                    /* the same thing measured over and over: if the answers agree, it can be trusted */
            for (int i = 0; i < 2; ++i) { const float v = g->part[i] / PART; if (!g->parts) g->lo[i] = g->hi[i] = v; g->lo[i] = fminf(g->lo[i], v); g->hi[i] = fmaxf(g->hi[i], v); }
            g->parts++; (void)memset(g->part, 0, sizeof(g->part)); g->part_n = 0;
        }
    }
    /* how far from flat, in degrees. The turning sensor does the quick part, and gravity keeps it honest. Gravity is only trusted
       when the hand isn't shoving it about, and whatever the turning sensor still gets wrong is learned as you play */
    const float z = fabsf(a[2]) + 1, fz = fabsf(g->flat[2]) + 1; float x, y, fx, fy, gx, gy; const float w[3] = {d[0] - g->bias[0], d[1] - g->bias[1], 0};
    axes(g, a, &x, &y); axes(g, g->flat, &fx, &fy); axes(g, w, &gx, &gy);
    const float ex = ((atan2f(x, z) - atan2f(fx, fz)) * 57.2958f) - g->ang[0], ey = ((atan2f(y, z) - atan2f(fy, fz)) * 57.2958f) - g->ang[1], size = sqrtf((a[0] * a[0]) + (a[1] * a[1]) + (a[2] * a[2])), off = fabsf(size - g->one) / 60, trust = .0075f / (1 + (off * off)), dt = 1 / g->rate;
    if (g->level_known) { g->fix[0] = clampf(g->fix[0] + (ex * trust * .0016f * g->rate * .5f), -1.5f, 1.5f); g->fix[1] = clampf(g->fix[1] + (ey * trust * .0016f * g->rate * .5f), -1.5f, 1.5f); }
    g->ang[0] += ((gy + g->fix[0]) * dt) + (ex * trust); g->ang[1] += ((-gx + g->fix[1]) * dt) + (ey * trust);
    if (fabsf(g->ang[0]) > 400 || fabsf(g->ang[1]) > 400) g->ang[0] = g->ang[1] = 0;
    g->tilt = g->grav[2] * g->flat[2] < 0 && g->level_known ? 90 : sqrtf((g->ang[0] * g->ang[0]) + (g->ang[1] * g->ang[1]));      /* upside down is not flat */
}
/* starts measuring again from nothing */
static void measure(ma_t *g) { (void)memset(g->sum, 0, sizeof(g->sum)); (void)memset(g->part, 0, sizeof(g->part)); g->sum_n = 0; g->skip_n = 0; g->part_n = 0; g->parts = 0; g->took = 0; g->adding = true; }
/* how far apart the repeated answers were, in degrees */
static float doubt(const ma_t *g) { return g->parts < 2 ? 9 : fmaxf(g->hi[0] - g->lo[0], g->hi[1] - g->lo[1]) * .0573f; }
static void settle_level(ma_t *g)
{
    for (int i = 0; i < 3; ++i) { g->flat[i] = g->sum[i] / (float)g->sum_n; g->bias[i] = g->sum[i + 3] / (float)g->sum_n; }
    g->one = sqrtf((g->flat[0] * g->flat[0]) + (g->flat[1] * g->flat[1]) + (g->flat[2] * g->flat[2])); if (g->took > 2) g->rate = clampf((float)(g->sum_n + g->skip_n) / g->took, MA_RATE * .9f, MA_RATE * 1.1f);      /* no two chips tick at quite the same speed, so it's timed */
    g->sure = doubt(g); g->adding = false; g->force = false; g->level_known = true; g->ang[0] = g->ang[1] = g->off[0] = g->off[1] = g->fix[0] = g->fix[1] = 0;
}
static bool lying(const ma_t *g) { return g->primed && g->lie; }
/* the marble rolls towards whichever side is lowest, so it goes the opposite way to a bubble */
static void tilt_(ma_t *g) { g->tx = clampf(g->off[0] - g->ang[0], -24, 24); g->ty = clampf(g->off[1] - g->ang[1], -24, 24); }
