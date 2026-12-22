/* ---------------------------------------------------------------- drawing */
#define TAU 6.2831853f
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float part_(float v) { return v - floorf(v); }
static float ease(float x) { x = clampf(x, 0, 1); return x * x * (3 - (2 * x)); }
static void px(uint8_t *fb, int x, int y, bool on) { if (x < 0 || y < 0 || x >= MA_W || y >= MA_H) return; uint8_t *q = &fb[((y >> 3) * MA_W) + x]; const uint8_t m = (uint8_t)(1U << (y & 7)); *q = on ? (uint8_t)(*q | m) : (uint8_t)(*q & ~m); }
static void span(uint8_t *fb, int y, int a, int b, bool on) { if (a < 0) a = 0; if (b > MA_W - 1) b = MA_W - 1; for (; a <= b; ++a) px(fb, a, y, on); }
static void box(uint8_t *fb, int x, int y, int w, int h, bool on) { const int e = y + h > MA_H ? MA_H : y + h; for (int j = y < 0 ? 0 : y; j < e; ++j) span(fb, j, x, x + w - 1, on); }
static void oval(uint8_t *fb, float cx, float cy, float rx, float ry, bool on)
{
    if (rx < .4f || ry < .4f) return;
    for (int y = (int)floorf(cy - ry); y <= (int)ceilf(cy + ry); ++y) { const float d = ((float)y + .5f - cy) / ry, h = 1 - (d * d); if (y < 0 || y >= MA_H || h <= 0) continue; const float w = rx * sqrtf(h); span(fb, y, (int)ceilf(cx - w - .5f), (int)ceilf(cx + w - .5f) - 1, on); }
}
static void line(uint8_t *fb, float x0, float y0, float x1, float y1, float r, bool on)
{
    const float d = sqrtf(((x1 - x0) * (x1 - x0)) + ((y1 - y0) * (y1 - y0))); const int n = (int)(d * 1.6f) + 1;
    for (int i = 0; i <= n; ++i) { const float k = (float)i / (float)n, x = x0 + ((x1 - x0) * k), y = y0 + ((y1 - y0) * k); if (r < .9f) px(fb, (int)floorf(x), (int)floorf(y), on); else oval(fb, x, y, r, r, on); }
}
static void arc(uint8_t *fb, float cx, float cy, float rx, float ry, float a, float b, float r, bool on)      /* a and b in turns, 0 is right, going down */
{
    float px_ = cx + (rx * cosf(a * TAU)), py = cy + (ry * sinf(a * TAU)); const int n = 14;
    for (int i = 1; i <= n; ++i) { const float q = (a + ((b - a) * (float)i / (float)n)) * TAU, x = cx + (rx * cosf(q)), y = cy + (ry * sinf(q)); line(fb, px_, py, x, y, r, on); px_ = x; py = y; }
}
typedef struct { char c; uint8_t w; uint8_t r[7]; } glyph_t;
static const glyph_t FONT[] = {
 {' ',2,{0}}, {'A',5,{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'B',5,{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}}, {'C',5,{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
 {'D',5,{0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}}, {'E',5,{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'F',5,{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
 {'G',5,{0x0E,0x11,0x10,0x17,0x11,0x11,0x0E}}, {'H',5,{0x11,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'I',3,{0x07,0x02,0x02,0x02,0x02,0x02,0x07}},
 {'J',5,{0x07,0x02,0x02,0x02,0x02,0x12,0x0C}}, {'K',5,{0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L',5,{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
 {'M',7,{0x41,0x63,0x55,0x49,0x41,0x41,0x41}}, {'N',6,{0x21,0x31,0x29,0x25,0x23,0x21,0x21}}, {'O',5,{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
 {'P',5,{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}}, {'Q',5,{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R',5,{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
 {'S',5,{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T',5,{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}}, {'U',5,{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
 {'V',5,{0x11,0x11,0x11,0x0A,0x0A,0x0A,0x04}}, {'W',7,{0x41,0x41,0x41,0x49,0x55,0x63,0x41}}, {'X',5,{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
 {'Y',5,{0x11,0x11,0x0A,0x04,0x04,0x04,0x04}}, {'Z',5,{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}}, {'0',5,{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
 {'1',5,{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}}, {'2',5,{0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}}, {'3',5,{0x0E,0x11,0x01,0x06,0x01,0x11,0x0E}},
 {'4',5,{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5',5,{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}}, {'6',5,{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}},
 {'7',5,{0x1F,0x01,0x02,0x04,0x04,0x08,0x08}}, {'8',5,{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9',5,{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
 {'\'',1,{1,1,0,0,0,0,0}}, {'!',1,{1,1,1,1,1,0,1}}, {'?',5,{0x0E,0x11,0x01,0x06,0x04,0x00,0x04}}, {'.',1,{0,0,0,0,0,0,1}}, {':',1,{0,0,1,0,1,0,0}}, {'^',3,{2,5,2,0,0,0,0}}, {',',2,{0,0,0,0,0,1,2}}, {'-',3,{0,0,0,7,0,0,0}},
};
static const glyph_t *glyph(char c) { for (unsigned i = 0; i < sizeof(FONT) / sizeof(FONT[0]); ++i) if (FONT[i].c == c) return &FONT[i]; return &FONT[0]; }
static int text_w(const char *s, int k) { int w = 0; for (; *s; ++s) w += (glyph(*s)->w + 1) * k; return w - k; }
static bool gbit(const glyph_t *q, int x, int y) { return x >= 0 && y >= 0 && x < q->w && y < 7 && ((q->r[y] >> (q->w - 1 - x)) & 1); }
static void text(uint8_t *fb, int x, int y, const char *s, int k, bool on)
{
    for (; *s; ++s) {
        const glyph_t *q = glyph(*s);
        for (int Y = 0; Y < 7 * k; ++Y) for (int X = 0; X < q->w * k; ++X) {
            const int a = X / k, b = Y / k, u = X % k, v = Y % k; bool c = gbit(q, a, b);
            if (k > 1) {                             /* big letters get their steps smoothed off */
                const int sx = u * 2 + 1 > k ? 1 : (u * 2 + 1 < k ? -1 : 0), sy = v * 2 + 1 > k ? 1 : (v * 2 + 1 < k ? -1 : 0);
                if (!c && sx && sy && gbit(q, a + sx, b) && gbit(q, a, b + sy) && !gbit(q, a + sx, b + sy)) { const int du = sx > 0 ? k - 1 - u : u, dv = sy > 0 ? k - 1 - v : v; c = du + dv < k - 1; }
            }
            if (c) px(fb, x + X, y + Y, on);
        }
        x += (q->w + 1) * k;
    }
}
static void mid(uint8_t *fb, int cx, int y, const char *s, int k, bool on) { text(fb, cx - (text_w(s, k) / 2), y, s, k, on); }

