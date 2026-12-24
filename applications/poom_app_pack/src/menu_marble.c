// I'M LOSING MY MARBLES, by Jay Chugstein
// SPDX-License-Identifier: MIT
//
// The hardware side: the motion chip, the screen, the lights, the buzzer, the buttons and the save.
// The board, the rolling and the pictures are in marble_core.c, which can also be tested on a computer.
//
// The screen and the motion chip share one wire, which the firmware runs at 100 kHz. Both are made for
// 400, so while this is open they get their own 400 kHz connection. If that doesn't answer cleanly, it
// carries on at the firmware's speed.

#include "menu_marble.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "Arduboy2.h"
#include "bsp_pong.h"
#include "button_driver.h"
#include "buzzer.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c.h"
#include "input_events.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "poom_imu_stream.h"
#include "poom_led_rainbow.h"
#include "poom_sbus.h"
#include "marble_core.h"
#include "ws2812.h"

#define MAX_TAG "lostmarble"
#define MAX_STACK (8192U)
#define MAX_PRIO (4U)
#define MAX_FRAME_US (33333LL)
#define MAX_MENU_RESUME "poom/menu/resume"
#define MAX_NVS "lostmarble"
#define MAX_LED_MOST (3800U)         /* all the light values added up: about 300 mA. Full white on all nine would be 540 */
#define MAX_WIRE_HZ (400000U)
#define MAX_WIRE_MS (20)

#define IMU_ADDR (0x6BU)
#define IMU_WHO_AM_I (0x0FU)
#define IMU_ID (0x6AU)
#define IMU_FIFO_STATUS1 (0x3AU)
#define IMU_FIFO_DATA (0x3EU)
#define IMU_BURST (12)

#define SCREEN_ADDR (0x3CU)
#define SCREEN_FIRST_COLUMN (2U)     /* this screen's memory is a little wider than its glass */

static TaskHandle_t s_task;
static volatile bool s_active;
static bool s_subscribed;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_press[16];
static volatile uint8_t s_head, s_tail;
static ma_t *s_g;
static uint8_t *s_shown;             /* what's on the screen now */
static uint8_t *s_map;
static bool s_shown_ok;
static i2c_master_dev_handle_t s_imu, s_screen;
static ws2812_strip_t s_strip;
static bool s_strip_ok, s_rainbow_was;
static bool s_fast;                  /* turning sensor at 500 degrees a second (rolling) or 125 (finding level, as in 1.1) */
static int s_settle;                 /* readings to skip just after the range changes */
static bool s_direct;                /* the chip's store never filled, so its latest reading is read directly */
static uint8_t s_led_last[MA_LEDS][3];

/* ------------------------------------------------------------------ the wire */

static bool imu_read_(uint8_t reg, uint8_t *to, uint16_t len)
{
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit_receive(s_imu, &reg, 1U, to, len, MAX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, &reg, 1U, false, true) == 0U) && (i2c_rx_dev(IMU_ADDR, to, len) == 0U);
    }
    i2c_unlock();
    return ok;
}

static bool imu_write_(uint8_t reg, uint8_t value)
{
    uint8_t b[2] = {reg, value};
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit(s_imu, b, sizeof(b), MAX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, b, sizeof(b), true, true) == 0U);
    }
    i2c_unlock();
    return ok;
}

static void wire_slow_(void)
{
    i2c_lock();
    if (s_imu != NULL)
    {
        (void)i2c_master_bus_rm_device(s_imu);
        s_imu = NULL;
    }
    if (s_screen != NULL)
    {
        (void)i2c_master_bus_rm_device(s_screen);
        s_screen = NULL;
    }
    i2c_unlock();
}

/* opens the fast connection, and only keeps it if the chip answers right every time */
static bool wire_fast_(void)
{
    i2c_master_bus_handle_t bus = NULL;
    if ((i2c_master_get_bus_handle(I2C_PORT_NUM, &bus) != ESP_OK) || (bus == NULL))
    {
        return false;
    }
    i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = IMU_ADDR, .scl_speed_hz = MAX_WIRE_HZ};
    i2c_lock();
    bool ok = (i2c_master_bus_add_device(bus, &cfg, &s_imu) == ESP_OK);
    cfg.device_address = SCREEN_ADDR;
    ok = ok && (i2c_master_bus_add_device(bus, &cfg, &s_screen) == ESP_OK);
    i2c_unlock();
    for (int i = 0; ok && (i < 60); ++i)
    {
        uint8_t id = 0U;
        ok = imu_read_(IMU_WHO_AM_I, &id, 1U) && (id == IMU_ID);
    }
    static const uint8_t nop[2] = {0x00U, 0xE3U};
    for (int i = 0; ok && (i < 20); ++i)
    {
        i2c_lock();
        ok = (i2c_master_transmit(s_screen, nop, sizeof(nop), MAX_WIRE_MS) == ESP_OK);
        i2c_unlock();
    }
    if (!ok)
    {
        wire_slow_();
    }
    return ok;
}

/* ------------------------------------------------------------------ the motion chip */

/* Sets the chip up from nothing, every register the game relies on, then reads them back. Other apps can leave the chip in all sorts
   of states (their own store settings, tap detection, even the hidden bank of extra registers, which hides the normal ones), so
   nothing is taken for granted */
static int s_tries;                  /* how many times the chip has been set up since the game started */
static bool imu_start_(void)
{
    uint8_t v = 0U;
    ++s_tries;
    bool ok = imu_write_(0x01U, 0x00U);              /* back to the normal registers, in case another app left the extra bank open */
    ok = ok && imu_write_(0x12U, 0x01U);             /* reset everything to how it left the factory */
    for (int i = 0; ok && (i < 25); ++i)
    {
        vTaskDelay(pdMS_TO_TICKS(2));
        ok = imu_read_(0x12U, &v, 1U);
        if (ok && ((v & 0x01U) == 0U))
        {
            break;
        }
    }
    ok = ok && imu_read_(IMU_WHO_AM_I, &v, 1U) && (v == IMU_ID);
    static const uint8_t SET[][2] = {
        {0x0AU, 0x00U},      /* the store off while it's set up */
        {0x06U, 0x00U}, {0x07U, 0x00U}, {0x09U, 0x00U},      /* no store threshold, no step counter or timer in it */
        {0x0DU, 0x00U}, {0x0EU, 0x00U}, {0x58U, 0x00U}, {0x5EU, 0x00U}, {0x5FU, 0x00U},      /* no taps or alarms */
        {0x13U, 0x00U}, {0x14U, 0x00U}, {0x15U, 0x00U}, {0x16U, 0x00U}, {0x17U, 0x00U},      /* no sleep, no extra filters */
        {0x10U, 0x50U},      /* movement: 208 a second, up to 2 g */
        {0x12U, 0x44U},      /* whole readings only, and let long reads run on */
        {0x08U, 0x09U},      /* store every reading of both */
        {0x0AU, 0x2EU},      /* keep storing at 208, dropping the oldest if it fills */
    };
    for (size_t i = 0; ok && (i < (sizeof(SET) / sizeof(SET[0]))); ++i)
    {
        ok = imu_write_(SET[i][0], SET[i][1]);
    }
    ok = ok && imu_write_(0x11U, s_fast ? 0x54U : 0x52U);      /* turning: 208 a second. 500 degrees a second while rolling (at 125 a quick flick ran off the scale and the tilt lagged), 125 everywhere else, its finest setting, as in 1.1 */
    uint8_t c1 = 0U, c2 = 0U, f3 = 0U, f5 = 0U;
    ok = ok && imu_read_(0x10U, &c1, 1U) && imu_read_(0x11U, &c2, 1U) && imu_read_(0x08U, &f3, 1U) && imu_read_(0x0AU, &f5, 1U);
    ok = ok && (c1 == 0x50U) && (c2 == (s_fast ? 0x54U : 0x52U)) && (f3 == 0x09U) && (f5 == 0x2EU);
    s_settle = 24;                   /* the turning sensor takes a moment to wake */
    ESP_LOGW(MAX_TAG, "motion chip set up %s (try %d)", ok ? "ok" : "FAILED", s_tries);
    return ok;
}

/* true if the chip answers to its name, even when setting it up didn't check out: the readings themselves then decide */
static bool imu_here_(void)
{
    uint8_t v = 0U;
    return imu_read_(IMU_WHO_AM_I, &v, 1U) && (v == IMU_ID);
}

/* the last resort: if the store never fills, read the chip's latest reading directly each frame, and count it for the time since */
static bool imu_direct_(ma_t *g)
{
    static int64_t last;
    static int16_t r[6];
    uint8_t st = 0U;
    if (!imu_read_(0x1EU, &st, 1U))
    {
        return false;
    }
    const int64_t now = esp_timer_get_time();
    if ((st & 0x03U) != 0x03U)
    {
        return true;                 /* nothing new yet */
    }
    if (!imu_read_(0x22U, (uint8_t *)r, sizeof(r)))
    {
        return false;
    }
    int n = (last == 0) ? 1 : (int)((((now - last) * 208LL) + 500000LL) / 1000000LL);
    n = (n < 1) ? 1 : ((n > 40) ? 40 : n);
    last = now;
    const float k = s_fast ? 0.0175f : 0.004375f;
    const float d[3] = {(float)r[0] * k, (float)r[1] * k, (float)r[2] * k};
    const float a[3] = {(float)r[3] * 0.061f, (float)r[4] * 0.061f, (float)r[5] * 0.061f};
    for (int i = 0; i < n; ++i)
    {
        ma_motion(g, a, d);
    }
    return true;
}

/* changes the turning range, and empties the store so old readings at the other range aren't misread */
static bool imu_range_(bool fast)
{
    const bool was = s_fast;
    s_fast = fast;
    if (imu_write_(0x0AU, 0x00U) && imu_write_(0x11U, fast ? 0x54U : 0x52U) && imu_write_(0x0AU, 0x2EU))
    {
        s_settle = 12;
        return true;
    }
    s_fast = was;
    return false;
}

/* collects everything stored since last time, so no wobble is missed. False if the chip didn't answer */
static int s_got;                    /* readings collected last time */
static bool imu_collect_(ma_t *g)
{
    s_got = 0;
    static int16_t r[IMU_BURST][6];
    uint8_t st[4];
    if (!imu_read_(IMU_FIFO_STATUS1, st, sizeof(st)))
    {
        return false;
    }
    int words = st[0] | ((st[1] & 0x07) << 8);
    const int part = (st[2] | ((st[3] & 0x03) << 8)) % 6;
    if ((part != 0) && (words >= 6))
    {
        uint8_t skip[10];                    /* start on a whole reading */
        if (!imu_read_(IMU_FIFO_DATA, skip, (uint16_t)((6 - part) * 2)))
        {
            return false;
        }
        words -= (6 - part);
    }
    int left = words / 6;
    while (left > 0)
    {
        const int n = (left > IMU_BURST) ? IMU_BURST : left;
        if (!imu_read_(IMU_FIFO_DATA, (uint8_t *)r, (uint16_t)(n * 12)))
        {
            return false;
        }
        left -= n;
        for (int i = 0; i < n; ++i)
        {
            if (s_settle > 0)
            {
                --s_settle;              /* the chip needs a moment after a range change */
                continue;
            }
            const float k = s_fast ? 0.0175f : 0.004375f;      /* thousandths of a degree a second per step: 17.5 at 500, 4.375 at 125 */
            const float d[3] = {(float)r[i][0] * k, (float)r[i][1] * k, (float)r[i][2] * k};
            const float a[3] = {(float)r[i][3] * 0.061f, (float)r[i][4] * 0.061f, (float)r[i][5] * 0.061f};
            ma_motion(g, a, d);
            ++s_got;
        }
    }
    return true;
}

/* ------------------------------------------------------------------ the screen */

static bool screen_send_(int page, int x, const uint8_t *from, int n)
{
    static uint8_t b[MA_W + 1];
    const uint8_t col = (uint8_t)(x + SCREEN_FIRST_COLUMN);
    const uint8_t at[4] = {0x00U, (uint8_t)(col & 0x0FU), (uint8_t)(0x10U | (col >> 4)), (uint8_t)(0xB0U | page)};
    b[0] = 0x40U;
    (void)memcpy(&b[1], from, (size_t)n);
    i2c_lock();
    const bool ok = (i2c_master_transmit(s_screen, at, sizeof(at), MAX_WIRE_MS) == ESP_OK) &&
                    (i2c_master_transmit(s_screen, b, (size_t)n + 1U, MAX_WIRE_MS) == ESP_OK);
    i2c_unlock();
    return ok;
}

/* sends only what changed */
static void screen_push_(const uint8_t *fb)
{
    if (s_screen == NULL)
    {
        (void)memcpy(poom_arduboy_get_buffer(), fb, MA_W * MA_H / 8);
        poom_arduboy_display();
        return;
    }
    for (int page = 0; page < (MA_H / 8); ++page)
    {
        const uint8_t *now = &fb[page * MA_W];
        uint8_t *was = &s_shown[page * MA_W];
        int x = 0;
        while (x < MA_W)
        {
            while (s_shown_ok && (x < MA_W) && (now[x] == was[x]))
            {
                ++x;
            }
            if (x >= MA_W)
            {
                break;
            }
            const int start = x;
            int last = x;
            for (; (x < MA_W) && ((x - last) < 8); ++x)
            {
                if (!s_shown_ok || (now[x] != was[x]))
                {
                    last = x;
                }
            }
            if (!screen_send_(page, start, &now[start], last - start + 1))
            {
                s_shown_ok = false;          /* send it all again next time */
                return;
            }
            (void)memcpy(&was[start], &now[start], (size_t)(last - start + 1));
        }
    }
    s_shown_ok = true;
}

/* ------------------------------------------------------------------ lights */

static void leds_begin_(void)
{
    s_rainbow_was = poom_led_rainbow_deinit();
    s_strip_ok = (ws2812_init(&s_strip, PIN_NUM_WS2812, PIN_NUM_LEDS, false, (10 * 1000 * 1000)) == ESP_OK);
    if (s_strip_ok)
    {
        ws2812_set_brightness(&s_strip, 255U);
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
    }
    (void)memset(s_led_last, 0, sizeof(s_led_last));
}

static void leds_push_(const ma_t *g)
{
    if (!s_strip_ok || (memcmp(s_led_last, g->leds, sizeof(s_led_last)) == 0))
    {
        return;
    }
    (void)memcpy(s_led_last, g->leds, sizeof(s_led_last));
    /* as bright as they go, unless so many are lit at once that it would ask too much of the battery */
    uint32_t sum = 0U;
    for (int i = 0; i < MA_LEDS; ++i)
    {
        sum += (uint32_t)g->leds[i][0] + g->leds[i][1] + g->leds[i][2];
    }
    const uint32_t k = (sum > MAX_LED_MOST) ? ((MAX_LED_MOST * 256U) / sum) : 256U;
    for (int i = 0; (i < MA_LEDS) && (i < PIN_NUM_LEDS); ++i)
    {
        ws2812_set_pixel(&s_strip, i, (uint8_t)((g->leds[i][0] * k) >> 8), (uint8_t)((g->leds[i][1] * k) >> 8), (uint8_t)((g->leds[i][2] * k) >> 8), 0);
    }
    (void)ws2812_show(&s_strip);
}

static void leds_end_(void)
{
    if (s_strip_ok)
    {
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
        ws2812_deinit(&s_strip);
        s_strip_ok = false;
    }
#ifndef APP_NO_BLINK   /* by itself in the GAME SLOT, starting these would blink a light twice */
    poom_led_rainbow_init();
#endif
    if (s_rainbow_was)
    {
        (void)poom_led_rainbow_start();
    }
}

/* ------------------------------------------------------------------ the buzzer */

/* the firmware's own buzzer call waits for each note to end. This sets the note and carries on */
static void buzz_(uint16_t hz, uint8_t loud)
{
    static uint16_t was_hz;
    static uint8_t was_loud;
    if ((hz == was_hz) && (loud == was_loud))
    {
        return;
    }
    if ((hz >= 100U) && (hz != was_hz))
    {
        (void)ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz);
    }
    (void)ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, (hz >= 100U) ? ((4096U * loud * loud) / 10000U) : 0U);
    (void)ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    was_hz = hz;
    was_loud = loud;
}

/* ------------------------------------------------------------------ buttons and the save */

static void button_cb_(const poom_sbus_msg_t *msg, void *ctx)
{
    button_event_msg_t ev;
    (void)ctx;
    if (!s_active || (msg == NULL) || (msg->len < sizeof(ev)))
    {
        return;
    }
    (void)memcpy(&ev, msg->data, sizeof(ev));
    if (ev.event != BUTTON_PRESS_DOWN)
    {
        return;
    }
    uint8_t b;
    switch (ev.button)
    {
        case BUTTON_A: b = MA_A; break;
        case BUTTON_B: b = MA_B; break;
        case BUTTON_UP: b = MA_UP; break;
        case BUTTON_DOWN: b = MA_DOWN; break;
        case BUTTON_LEFT: b = MA_LEFT; break;
        case BUTTON_RIGHT: b = MA_RIGHT; break;
        default: return;
    }
    portENTER_CRITICAL(&s_lock);
    const uint8_t next = (uint8_t)((s_head + 1U) % sizeof(s_press));
    if (next != s_tail)
    {
        s_press[s_head] = b;
        s_head = next;
    }
    portEXIT_CRITICAL(&s_lock);
}

static void save_(const ma_t *g)
{
    nvs_handle_t h;
    if (nvs_open(MAX_NVS, NVS_READWRITE, &h) == ESP_OK)
    {
        (void)nvs_set_u8(h, "mute", g->mute ? 1U : 0U);
        (void)nvs_set_u8(h, "unlit", g->unlit ? 1U : 0U);
        (void)nvs_set_u8(h, "up", g->up);
        (void)nvs_set_blob(h, "times20", g->best, sizeof(g->best));
        (void)nvs_set_u8(h, "far20", g->reached);
        (void)nvs_set_blob(h, "bag", g->bag, sizeof(g->bag));
        (void)nvs_set_u16(h, "skee3", g->sk.best);
        (void)nvs_set_u32(h, "perfect20", g->perfect);
        (void)nvs_set_u8(h, "outs", g->outs);
        (void)nvs_set_u8(h, "clam", g->clam ? 1U : 0U);
        (void)nvs_set_u8(h, "kept", g->sk.kept);
        (void)nvs_set_u8(h, "champ", g->champ ? 1U : 0U);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

static void load_(ma_t *g)
{
    nvs_handle_t h;
    uint8_t mute = 0U;
    uint8_t unlit = 0U;
    g->up = 2U;
    (void)memset(g->bag, 0xFF, sizeof(g->bag));
    if (nvs_open(MAX_NVS, NVS_READONLY, &h) == ESP_OK)
    {
        (void)nvs_get_u8(h, "mute", &mute);
        (void)nvs_get_u8(h, "unlit", &unlit);
        (void)nvs_get_u8(h, "up", &g->up);
        size_t n = sizeof(g->best);
        if ((nvs_get_blob(h, "times20", g->best, &n) != ESP_OK) || (n != sizeof(g->best)))
        {
            (void)memset(g->best, 0, sizeof(g->best));
        }
        (void)nvs_get_u8(h, "far20", &g->reached);
        uint8_t won = 0U;
        (void)nvs_get_u8(h, "champ", &won);
        (void)nvs_get_u32(h, "perfect20", &g->perfect);
        (void)nvs_get_u8(h, "outs", &g->outs);
        (void)nvs_get_u16(h, "skee3", &g->sk.best);
        g->champ = (won == 1U);
        won = 0U;
        (void)nvs_get_u8(h, "clam", &won);
        g->clam = (won == 1U);
        (void)nvs_get_u8(h, "kept", &g->sk.kept);
        n = sizeof(g->bag);
        if ((nvs_get_blob(h, "bag", g->bag, &n) != ESP_OK) || (n != sizeof(g->bag)))
        {
            (void)memset(g->bag, 0xFF, sizeof(g->bag));
        }
        nvs_close(h);
    }
    g->mute = (mute == 1U);
    g->unlit = (unlit == 1U);
    g->up = (g->up > 3U) ? 2U : g->up;
}

/* ------------------------------------------------------------------ running it */

static void finish_(void)
{
    s_active = false;
    if (s_subscribed)
    {
        (void)poom_sbus_unsubscribe_cb("input/button", button_cb_, "menu_marble");
        s_subscribed = false;
    }
    heap_caps_free(s_shown);
    s_shown = NULL;
    heap_caps_free(s_g);
    s_g = NULL;
    heap_caps_free(s_map);
    s_map = NULL;
    const uint8_t token = 1U;
    (void)poom_sbus_publish(MAX_MENU_RESUME, &token, sizeof(token), 0);
}

static void task_(void *arg)
{
    ma_t *const g = s_g;
    (void)arg;
    leds_begin_();
    s_fast = false;                                    /* finding level comes first */
    s_settle = 0;
    s_direct = false;
    s_tries = 0;
    (void)imu_write_(0x01U, 0x00U);                    /* the normal registers, before anything asks who the chip is */
    const bool found = poom_imu_stream_try_init();     /* wakes the chip, and puts it on the firmware's list */
    const bool fast = wire_fast_();
    bool chip = imu_start_() || imu_here_();           /* set up from nothing, whether or not the firmware found it */
    (void)found;
    load_(g);
    ma_init(g, esp_random(), (uint32_t)(esp_timer_get_time() / 1000LL));
    buzzer_init(PIN_NUM_BUZZER);
    g->no_chip = !chip;
    s_shown_ok = false;
    ESP_LOGI(MAX_TAG, "wire %s, motion chip %s", fast ? "fast" : "slow", chip ? "ok" : "missing");

    int64_t next = esp_timer_get_time();
    int64_t last = next - MAX_FRAME_US;
    int64_t retry = 0;
    uint8_t misses = 0U;
    int64_t quiet_since = next;
    int restarts = 0;
    while (!g->quit)
    {
        const int64_t t = esp_timer_get_time();
        if (chip)
        {
            if (s_direct ? imu_direct_(g) : imu_collect_(g))
            {
                misses = 0U;
                if (s_direct || (s_got > 0))
                {
                    quiet_since = t;
                }
                else if ((t - quiet_since) > 600000LL)      /* the chip answers, but nothing comes out of its store */
                {
                    quiet_since = t;
                    if (++restarts > 3)
                    {
                        s_direct = true;     /* read it directly instead */
                        ESP_LOGW(MAX_TAG, "the store stays empty: reading the motion chip directly");
                    }
                    else
                    {
                        (void)imu_start_();
                    }
                }
            }
            else if (++misses > 10U)
            {
                chip = false;
                g->no_chip = true;
                retry = t + 3000000LL;
            }
        }
        else if (t > retry)
        {
            retry = t + 3000000LL;
            chip = imu_start_() || imu_here_();
            g->no_chip = !chip;
            misses = 0U;
        }
        for (;;)
        {
            portENTER_CRITICAL(&s_lock);
            const bool any = (s_tail != s_head);
            const uint8_t b = s_press[s_tail];
            if (any)
            {
                s_tail = (uint8_t)((s_tail + 1U) % sizeof(s_press));
            }
            portEXIT_CRITICAL(&s_lock);
            if (!any)
            {
                break;
            }
            ma_press(g, b, (uint32_t)(esp_timer_get_time() / 1000LL));
        }
        g->direct = s_direct;
        g->chip_tries = (uint8_t)((s_tries > 99) ? 99 : s_tries);
        const int64_t at = esp_timer_get_time();
        ma_tick(g, (float)(at - last) * 1e-6f, (uint32_t)(at / 1000LL));
        if (chip && (ma_fast_turn(g) != s_fast))
        {
            (void)imu_range_(ma_fast_turn(g));      /* tries again next frame if the chip didn't answer */
        }
        last = at;
        buzz_(g->tone, g->loud);
        leds_push_(g);
        screen_push_(g->fb);

        if (g->save_dirty)
        {
            g->save_dirty = false;       /* saved right away, in case it's just switched off */
            save_(g);
        }
        const int64_t end = esp_timer_get_time();
        next += MAX_FRAME_US;
        if (next < end)
        {
            next = end;
        }
        const TickType_t rest = pdMS_TO_TICKS((uint32_t)((next - end) / 1000LL));
        vTaskDelay((rest > 0U) ? rest : 1U);
    }

    /* ---- leaving: everything back the way it was ---- */
    s_active = false;
    save_(g);
    buzz_(0U, 0U);
    wire_slow_();
    (void)poom_imu_stream_try_init();
    leds_end_();
    poom_arduboy_set_x_shift((int8_t)POOM_ARDUBOY_OLED_X_SHIFT);   /* also makes the firmware redraw everything */
    poom_arduboy_clear();
    poom_arduboy_display();
    s_task = NULL;
    finish_();
    vTaskDelete(NULL);
}

void menu_marble_show(void)
{
    if (s_task != NULL)
    {
        return;
    }
    s_g = (ma_t *)heap_caps_calloc(1U, sizeof(ma_t), MALLOC_CAP_8BIT);
    s_shown = (uint8_t *)heap_caps_calloc(1U, MA_W * MA_H / 8, MALLOC_CAP_8BIT);
    s_map = (uint8_t *)heap_caps_calloc(1U, MA_MAP_W * MA_MAP_H / 4, MALLOC_CAP_8BIT);      /* the board, two bits a dot */
    if (s_g != NULL)
    {
        s_g->map = s_map;
    }
    s_head = 0U;
    s_tail = 0U;
    if ((s_g == NULL) || (s_shown == NULL) || (s_map == NULL))
    {
        finish_();
        return;
    }
    s_active = true;
    s_subscribed = poom_sbus_subscribe_cb("input/button", button_cb_, "menu_marble");
    if (!s_subscribed || (xTaskCreate(task_, "lostmarble", MAX_STACK, NULL, MAX_PRIO, &s_task) != pdPASS))
    {
        s_task = NULL;
        finish_();
    }
}
