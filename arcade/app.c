/* SPDX-License-Identifier: GPL-3.0-or-later
 * FM-ATARI for the M-VAVE FM-1: the shell the games run in. A title page for each game (SELECT turns through them) with
 * its settings on K1..K4, PLAY to start and pause, HOME to go back, the sound, the drawing and the saved settings.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "cart.h"

/* ================================================================ the games === */
#include "games/comet.c"
#include "games/moths.c"
#include "games/trench.c"
#include "games/kiln.c"
#include "games/drone.c"
#include "games/brood.c"
#include "games/echo.c"
#include "games/sumo.c"
#include "games/tandem.c"
#include "games/ink.c"
#include "games/mortar.c"
#include "games/beacon.c"
#include "games/saucer.c"
#include "games/tank.c"
#include "games/harpoon.c"
#include "games/reel.c"
#include "games/orbit.c"
#include "games/forge.c"
#include "games/yarn.c"
#include "games/hoops.c"
#include "games/puck.c"
#include "games/slugger.c"
#include "games/tag.c"
#include "games/tow.c"
#include "games/glider.c"
#include "games/doors.c"
#include "games/vroom.c"
#include "games/boxing.c"
#include "games/crag.c"

/* a game's place in this list is its place in the saved settings: add new ones at the end (MAX_CARTS at most) */
static const cart_t *const CARTS[] = {&COMET_CART, &MOTHS_CART, &TRENCH_CART, &KILN_CART, &DRONE_CART, &BROOD_CART, &ECHO_CART, &SUMO_CART, &TANDEM_CART,
                                      &INK_CART, &MORTAR_CART, &BEACON_CART, &SAUCER_CART, &TANK_CART, &HARPOON_CART, &REEL_CART, &ORBIT_CART, &FORGE_CART, &YARN_CART, &HOOPS_CART, &PUCK_CART, &SLUGGER_CART, &TAG_CART, &TOW_CART, &GLIDER_CART, &DOORS_CART, &VROOM_CART, &BOXING_CART, &CRAG_CART};
#define NCART ((int)(sizeof CARTS / sizeof CARTS[0]))
#define MAX_CARTS 32

/* =============================================================== settings === */
#define SET_MAGIC 0x41524331u            /* "ARC1" */
typedef struct {
    uint32_t magic;
    uint32_t top[MAX_CARTS];             /* each game's best score */
    uint8_t opt[MAX_CARTS][4];           /* each game's settings, plus one; 0: never set, its default */
    uint8_t cart, rsv[3];                /* the game last played */
} settings_t;
static settings_t set;
static uint8_t set_dirty;
static const cart_t *cart;               /* the game on the screen */

static int opt(int k)
{
    uint32_t v = set.opt[set.cart][k];
    return v && v <= cart->opt[k].n ? (int)v - 1 : cart->opt[k].def;
}

static uint32_t best(uint32_t score)
{
    if (score > set.top[set.cart]) {
        set.top[set.cart] = score;
        set_dirty = 1;
    }
    return set.top[set.cart];
}

static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC) {
        uint8_t *p = (uint8_t *)&set;
        for (uint32_t i = 0; i < sizeof set; i++)
            p[i] = 0;
        set.magic = SET_MAGIC;
    }
    if (set.cart >= NCART)
        set.cart = 0;
    cart = CARTS[set.cart];
}

static void settings_save(void)          /* only where nothing moves: a save stops the screen for a moment */
{
    if (set_dirty && plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0)
        set_dirty = 0;
}

/* ================================================================== sound === */
/* one voice: a square wave, or a bell (note()). The main loop sets a tone and bumps tone_seq; the audio interrupt plays it */
static volatile uint32_t tone_new, tone_len, tone_kind, tone_seq;   /* its phase step, its length, 0 square, 1 and 2 the bells */
static uint32_t tone_seen, tone_left, tone_phase, tone_inc, tone_wave;
static float gain_now, tone_level, tone_ring;

static void tone(uint32_t hz, uint32_t ms)
{
    tone_new = hz * 97391u;              /* 2^32 / 44100 */
    tone_len = ms * 441u / 10u;
    tone_kind = 0;
    tone_seq++;
}

#include "screen.h"

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    float gain = (float)master_q12 / 4096.0f * 8300000.0f * 0.22f;
    uint32_t i, pkt;
    while (plat_midi_in(&pkt, 0))        /* only the big screen's page is listened to */
        bs_midi(pkt);
    if (tone_seq != tone_seen) {
        tone_seen = tone_seq;
        tone_left = tone_len;
        tone_inc = tone_new;
        tone_wave = tone_kind;
        tone_ring = 1.0f;
    }
    for (i = 0; i < n; i++) {
        float s;
        gain_now += (gain - gain_now) * 0.004f;
        tone_level += ((tone_left ? 1.0f : 0.0f) - tone_level) * 0.03f;   /* ~1 ms edges: no clicks */
        if (tone_left)
            tone_left--;
        tone_phase += tone_inc;
        if (!tone_wave)
            s = tone_phase >> 31 ? 1.0f : -1.0f;
        else {                           /* a triangle, and its octave: louder in the bright voice */
            int32_t a = (int32_t)tone_phase, b = (int32_t)(tone_phase << 1);
            float hi = tone_wave == 2u ? 0.8f : 0.25f;
            s = ((float)(a < 0 ? ~a : a) * 9.313e-10f - 1.0f + ((float)(b < 0 ? ~b : b) * 9.313e-10f - 1.0f) * hi * tone_ring) * tone_ring * 1.7f;
            tone_ring *= 0.99990f;
        }
        s *= tone_level * gain_now;
        lr[2 * i] = lr[2 * i + 1] = (int32_t)s;
    }
}

void app_panic(void)
{
    tone_seen = tone_seq;
    tone_left = 0;
    tone_level = 0.0f;
}


/* =============================================================== the state === */
enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_OVER };
#define NDIRTY 24
#define INTRO_MS 1500u                   /* the name lighting up at power-on, a note a letter */
static struct {
    uint8_t intro, notes;                /* 0 not yet, 1 showing, 2 done; the letters lit */
    uint32_t intro_at;
    uint8_t st, all, won, tune;          /* all: draw the whole screen; the last game's end, and its tune's next note */
    uint8_t nd;
    int16_t d[NDIRTY][4];                /* the parts of the screen to draw */
    uint32_t lit, last, btn, keys, turned[5], tune_at, msg_until;
    const char *line, *under;            /* how the game ended */
    char msg[2][24];                     /* the platform's messages */
    char spoken[64];                     /* what a screen reader that starts listening hears */
} ui;

static uint32_t keys_down(void) { return ui.keys; }
static uint32_t seed(void) { return (plat_ms() + 1u) * 2654435761u | 1u; }
static void light(uint32_t keys) { ui.lit = keys; }
static uint32_t ui_lit(void) { return ui.lit; }
static void note(uint32_t hz10, int voice)
{
    if (ui.st == ST_TITLE)
        return;
    tone_new = hz10 * 9739u;             /* 2^32 / 441000 */
    tone_len = 44100u;
    tone_kind = voice ? 2u : 1u;
    tone_seq++;
}
static void beep(uint32_t hz, uint32_t ms) { if (ui.st != ST_TITLE) tone(hz, ms); }

static void put(char *d, uint32_t room, const char *s)
{
    uint32_t i = 0;
    while (d[i])
        i++;
    for (; *s && i + 1u < room; i++)
        d[i] = *s++;
    d[i] = 0;
}
static void num(char *d, uint32_t v)
{
    char t[8];
    int n = 0;
    do t[n++] = (char)('0' + v % 10u); while ((v /= 10u) && n < 6);
    while (n) *d++ = t[--n];
    *d = 0;
}

static void say(const char *a, const char *b)
{
    ui.spoken[0] = 0;
    put(ui.spoken, sizeof ui.spoken, a);
    if (b[0]) {
        put(ui.spoken, sizeof ui.spoken, " ");
        put(ui.spoken, sizeof ui.spoken, b);
    }
    if (ann_on())
        ann_say(ui.spoken, 0, ANN_NOW);
}

void app_say(const char *a, const char *b)
{
    ui.msg[0][0] = ui.msg[1][0] = 0;
    put(ui.msg[0], sizeof ui.msg[0], a ? a : "");
    put(ui.msg[1], sizeof ui.msg[1], b ? b : "");
    ui.msg_until = plat_ms() + 1300u;
    ui.all = 1;
    say(ui.msg[0], ui.msg[1]);
}

static void title(void)
{
    ui.st = ST_TITLE;
    ui.all = 1;
    cart->start(1);
    say(cart->name, "PRESS PLAY");
}

static void play(void)
{
    settings_save();
    ui.st = ST_PLAY;
    ui.all = 1;
    ui.last = plat_ms();
    cart->start(0);
    beep(392, 60);
    say("START", "");
}

static void game_over(const char *line, const char *under, int won)
{
    if (ui.st != ST_PLAY)
        return;
    ui.st = ST_OVER;
    ui.all = 1;
    ui.line = line;
    ui.under = under;
    ui.won = (uint8_t)won;
    ui.tune = 0;
    ui.tune_at = plat_ms() + 450u;
    say(line, under);
}

/* =============================================================== controls === */
static void menu_turn(int k, int32_t d)
{
    int was, v;
    if (!cart->opt[k].n)
        return;
    was = opt(k);
    v = clamp(was + (d > 0 ? 1 : -1), 0, cart->opt[k].n - 1);
    if (v == was)
        return;
    set.opt[set.cart][k] = (uint8_t)(v + 1);
    set_dirty = 1;
    ui.all = 1;
    tone(392, 16);
    say(cart->opt[k].name, cart->opt[k].val[v]);
}

static void input(void)
{
    uint32_t btn = plat_buttons(), hit = btn & ~ui.btn, now = plat_ms();
    int32_t d;
    ui.btn = btn;
    ui.keys = plat_keys();
    if (hit >> B_PLAY & 1u) {
        if (ui.st == ST_TITLE || ui.st == ST_OVER)
            play();
        else {
            ui.st = ui.st == ST_PLAY ? ST_PAUSE : ST_PLAY;
            ui.all = 1;
            say(ui.st == ST_PAUSE ? "PAUSED" : "PLAY", "");
        }
    } else if ((hit >> B_HOME & 1u) && ui.st != ST_TITLE) {
        settings_save();                 /* (a best score) */
        title();
    }
    d = plat_enc(EN_SELECT);
    if (d && NCART > 1 && ui.st == ST_TITLE) {           /* the next game's title page */
        set.cart = (uint8_t)((set.cart + (d > 0 ? 1 : NCART - 1)) % NCART);
        cart = CARTS[set.cart];
        set_dirty = 1;
        tone(392, 16);
        title();
    } else if (d && ui.st == ST_PLAY) {
        cart->knob(KNOB_SEL, d, now - ui.turned[KNOB_SEL] < 30u);
        ui.turned[KNOB_SEL] = now;
    }
    for (int k = 0; k < 4; k++) {
        if ((d = plat_enc(EN_K1 + k)) == 0)
            continue;
        if (ui.st == ST_TITLE)
            menu_turn(k, d);
        else if (ui.st == ST_PLAY)
            cart->knob(k, d, now - ui.turned[k] < 30u);
        ui.turned[k] = now;
    }
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
}

void app_input_only(void) { if (ui.intro != 1u && !bs.on) input(); }

/* ================================================================ drawing === */
/* Everything is rectangles. The parts that changed are drawn again, each on a small canvas: ox, oy is its corner. */
static void bar(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x - ox, y - oy, w, h, c); }

/* rows of w bits, the highest bit leftmost, s pixels a bit; flip: mirrored */
static void sprite(int32_t x, int32_t y, int32_t s, const uint16_t *rows, int32_t w, int32_t h, int flip, uint16_t c)
{
    if (x - ox >= (int32_t)cv_w || x + w * s <= ox || y - oy >= (int32_t)cv_h || y + h * s <= oy)
        return;
    for (int32_t r = 0; r < h; r++)
        for (int32_t i = 0; i < w; i++)
            if (rows[r] >> (flip ? i : w - 1 - i) & 1)
                bar(x + i * s, y + r * s, s, s, c);
}

/* 3 x 5 blocks a character, an octal digit a row from the top: 0-9, A-Z (M and W are 5 wide: WIDE) */
static const uint16_t BLOCK[36] = {
    075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717,
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755,
    065555, 075557, 065644, 025573, 065655, 034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};

static int32_t blocks(int32_t x, int32_t y, int32_t s, const char *t, uint16_t c)   /* returns where it ends */
{
    if (y - oy >= (int32_t)cv_h || y + 5 * s <= oy)
        return x;
    for (; *t; t++, x += 4 * s) {
        if (*t == 'M' || *t == 'W') {
            static const uint16_t WIDE[2][5] = {{17, 27, 21, 17, 17}, {17, 17, 21, 21, 10}};
            sprite(x, y, s, WIDE[*t == 'W'], 5, 5, 0, c);
            x += 2 * s;
            continue;
        }
        uint32_t m = *t >= '0' && *t <= '9' ? BLOCK[*t - '0'] : *t >= 'A' && *t <= 'Z' ? BLOCK[*t - 'A' + 10]
                     : *t == '-' ? 000700u : *t == '.' ? 000002u : *t == ':' ? 002020u : 0u;
        for (int32_t i = 0; i < 15; i++)
            if (m >> (14 - i) & 1u)
                bar(x + i % 3 * s, y + i / 3 * s, s, s, c);
    }
    return x - s;
}
static int32_t blocks_w(const char *t, int32_t s)
{
    int32_t n = 0;
    for (; *t; t++) n += *t == 'M' || *t == 'W' ? 6 : 4;
    return n ? (n - 1) * s : 0;
}
static void centred(int32_t cx, int32_t y, int32_t s, const char *t, uint16_t c) { blocks(cx - blocks_w(t, s) / 2, y, s, t, c); }

static void sign(const char *t, const char *u)           /* a message over the game, on black */
{
    int32_t s = blocks_w(t, 4) > 220 ? 3 : 4, w = blocks_w(t, s), v = blocks_w(u, 2);
    if (v > w) w = v;
    bar(120 - w / 2 - 8, 96, w + 16, 54, C_BLACK);
    centred(120, 104, s, t, C_WHITE);
    centred(120, 132, 2, u, RGB(170, 170, 180));
}

static void menu(void)
{
    static const char *const KNOB[4] = {"K1", "K2", "K3", "K4"};
    int32_t s = 10;
    while (blocks_w(cart->name, s) > 200) s--;           /* as big as it fits */
    centred(123, 33, s, cart->name, C_BLACK);            /* its shadow */
    centred(120, 30, s, cart->name, cart->ink);
    centred(122, 146, 3, "PRESS PLAY", C_BLACK);
    centred(120, 144, 3, "PRESS PLAY", C_WHITE);
    if (NCART > 1) {                                     /* a block for each game, this one lit */
        int32_t each = NCART > 19 ? 194 / NCART : 10, x = 120 - (32 + NCART * each) / 2;    /* closer together when there are many */
        bar(x - 5, 4, 32 + NCART * each + 6, 18, C_BLACK);
        blocks(x, 8, 2, "SEL", GREY);
        for (int i = 0; i < NCART; i++)
            bar(x + 30 + i * each, 10, each > 8 ? 6 : each - 2, 6, i == set.cart ? cart->ink : RGB(70, 70, 80));
    }
    bar(0, DEMO_H, 240, 68, C_BLACK);
    bar(0, DEMO_H, 240, 2, cart->ink);
    for (int k = 0; k < 4; k++) {
        if (!cart->opt[k].n)
            continue;
        centred(30 + 60 * k, 184, 2, cart->opt[k].name, GREY);
        centred(30 + 60 * k, 202, 2, cart->opt[k].val[opt(k)], C_WHITE);
        centred(30 + 60 * k, 224, 2, KNOB[k], GREY);
    }
    if (set.top[set.cart] && !cart->opt[2].n && !cart->opt[3].n) {   /* where there is room */
        char t[8];
        num(t, set.top[set.cart]);
        centred(180, 184, 2, "BEST", GREY);
        centred(180, 202, 2, t, cart->ink);
    }
}

static void dirty(int32_t x, int32_t y, int32_t w, int32_t h)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 240) w = 240 - x;
    if (y + h > 240) h = 240 - y;
    if (w <= 0 || h <= 0)
        return;
    if (ui.nd == NDIRTY) {                               /* too many pieces: all of it */
        ui.all = 1;
        return;
    }
    ui.d[ui.nd][0] = (int16_t)x;
    ui.d[ui.nd][1] = (int16_t)y;
    ui.d[ui.nd][2] = (int16_t)w;
    ui.d[ui.nd++][3] = (int16_t)h;
}

static void intro_scene(int lit)         /* the firmware's name; the letters from `lit` on still dark */
{
    static const uint16_t INK[8] = {RGB(255, 200, 60), RGB(255, 200, 60), GREY, RGB(255, 130, 60), RGB(255, 90, 90),
                                    RGB(205, 120, 255), RGB(110, 170, 255), RGB(120, 235, 225)};
    static const char NAME[] = APP_NAME;
    int32_t x = 120 - blocks_w(NAME, 7) / 2;
    for (int i = 0; NAME[i]; i++) {
        char t[2] = {NAME[i], 0};
        blocks(x, 96, 7, t, i < lit ? INK[i & 7] : RGB(38, 38, 48));
        if (i < lit) bar(x, 140, blocks_w(t, 7), 4, INK[i & 7]);
        x += blocks_w(t, 7) + 7;
    }
    if (lit >= 8) centred(120, 160, 2, "GAMES FOR THE KNOBS", GREY);
}

static void screen_scene(void)           /* what this screen shows while the page has the game */
{
    static const uint16_t INK[5] = {RGB(255, 200, 60), RGB(255, 130, 60), RGB(255, 90, 90), RGB(205, 120, 255), RGB(110, 170, 255)};
    bar(0, 0, 240, 240, C_BLACK);
    bar(48, 34, 144, 88, RGB(120, 120, 135));            /* a big screen, a small FM-1 under it */
    bar(52, 38, 136, 80, RGB(16, 18, 34));
    for (int i = 0; i < 5; i++) bar(66 + i * 22, 98 - i * 10, 18, 12 + i * 10, INK[i]);
    bar(108, 122, 24, 10, RGB(120, 120, 135));
    bar(88, 132, 64, 5, RGB(120, 120, 135));
    centred(120, 156, 3, "BIG SCREEN", C_WHITE);
    centred(120, 184, 2, "PLAY WITH THESE CONTROLS", RGB(255, 200, 60));
    centred(120, 202, 2, "LOOK AT THE COMPUTER", GREY);
}

void app_splash(void)                    /* before anything runs: the same screen, unlit */
{
    ox = 0;
    oy = 0;
    cv_begin(240, 120, C_BLACK);
    intro_scene(0);
    cv_blit(0, 0);
    oy = 120;
    cv_begin(240, 120, C_BLACK);
    intro_scene(0);
    cv_blit(0, 120);
}

static void piece(int32_t x, int32_t y, int32_t w, int32_t h)   /* this part of the screen, drawn */
{
    ox = x;
    oy = y;
    cv_begin((uint32_t)w, (uint32_t)h, C_BLACK);
    if (ui.intro == 1u) {
        intro_scene(ui.notes);
        cv_blit((uint32_t)x, (uint32_t)y);
        return;
    }
    if (bs.on) {
        screen_scene();
        cv_blit((uint32_t)x, (uint32_t)y);
        return;
    }
    cart->scene();
    if (ui.st == ST_TITLE) menu();
    if (ui.st == ST_PAUSE) sign("PAUSED", "PLAY OR HOME");
    if (ui.st == ST_OVER) sign(ui.line, ui.under);
    if (ui.msg_until) sign(ui.msg[0], ui.msg[1]);
    cv_blit((uint32_t)x, (uint32_t)y);
}

static void whole(void)
{
    piece(0, 0, 240, 120);
    piece(0, 120, 240, 120);
}

static void draw(void)
{
    ui.nd = 0;
    cart->changes();
    if (ui.all) {
        ui.all = 0;
        whole();
        return;
    }
    for (int i = 0; i < ui.nd; i++)
        for (int32_t y = ui.d[i][1], end = y + ui.d[i][3]; y < end; y += 120)   /* (a canvas holds 144 full rows) */
            piece(ui.d[i][0], y, ui.d[i][2], end - y < 120 ? end - y : 120);
}

/* =============================================================== the loop === */
static void end_tune(uint32_t now)       /* up for a win, down for a loss */
{
    static const uint16_t UP[5] = {392, 494, 587, 740, 988}, DOWN[5] = {392, 370, 330, 247, 165};
    if (ui.st == ST_OVER && ui.tune == 5u && now - ui.tune_at > 400u) {
        settings_save();                 /* a best score, once the tune is over */
        ui.tune++;
    }
    if (ui.st != ST_OVER || ui.tune >= 5u || (int32_t)(now - ui.tune_at) < 0)
        return;
    tone((ui.won ? UP : DOWN)[ui.tune], ui.tune == 4u ? 300u : 90u);
    ui.tune++;
    ui.tune_at = now + 120u;
}

/* the name and its tune, once a power-on. False when it is over, or a button cuts it short */
static int intro(uint32_t now)
{
    static const uint16_t NOTE[8] = {262, 392, 0, 330, 494, 440, 587, 784};
    uint32_t ms = now - ui.intro_at, n;
    if (ui.intro != 1u)
        return 0;
    if (ms >= INTRO_MS || plat_buttons() & ~ui.btn) {
        ui.intro = 2;
        ui.all = 1;
        ui.btn = plat_buttons();         /* (that press starts nothing) */
        ui.last = now;
        return 0;
    }
    n = ms < 150u ? 0u : (ms - 150u) / 85u + 1u;         /* (the output has come up by then) */
    if (n > 8u) n = 8u;
    if (n != ui.notes) {
        ui.notes = (uint8_t)n;
        if (NOTE[n - 1u]) tone(NOTE[n - 1u], n == 8u ? 420u : 70u);
        whole();
    }
    return 1;
}

void app_init(void)                      /* once a power-on, before app_ui_init */
{
    settings_load();
    ui.intro = ui.notes = 0;
}

void app_ui_init(void)
{
    if (!ui.intro) {                     /* (the platform calls this again after a restore) */
        ui.intro = 1;
        ui.intro_at = plat_ms();
    }
    ui.last = plat_ms();
    ui.btn = plat_buttons();
    title();
}

static int screen(void)                  /* the page has the game: this FM-1 is its controls */
{
    uint32_t now = plat_ms(), keys, btn;
    int live = bs_live(now), first = live && !bs.on;
    if (live != bs.on) {
        bs.on = (uint8_t)live;
        if (live) {
            app_panic();
            settings_save();
            if (ui.st == ST_PLAY) ui.st = ST_PAUSE;      /* a game under way waits */
            ui.msg_until = 0;
        } else {
            for (int k = 0; k < NE; k++) (void)plat_enc(k);
            ui.btn = plat_buttons();
            ui.last = now;
        }
        whole();
        say(live ? "BIG SCREEN" : "FM-ATARI", live ? "LOOK AT THE COMPUTER" : "");
    }
    if (ann_on() && ann_where())
        ann_say(ui.spoken, 0, ANN_NOW);
    if (!live) return 0;
    ann_tick(now);
    bs_controls(now, first);
    keys = bs_in[0] | bs_in[1] << 7 | bs_in[2] << 14 | bs_in[3] << 21;
    btn = bs_in[4] | bs_in[5] << 7;
    plat_glow(1);
    plat_leds(btn, keys);
    return 1;
}

void app_frame(void)
{
    uint32_t now, ms;
    if (ui.intro == 1u) {
        now = plat_ms();
        if (ann_on() && ann_where())
            ann_say(ui.spoken, 0, ANN_NOW);
        ann_tick(now);
        if (intro(now))
            return;
    }
    if (screen()) return;
    input();
    now = plat_ms();
    ms = now - ui.last;
    ui.last = now;
    if (ui.st == ST_TITLE || ui.st == ST_PLAY)
        cart->step((float)(ms > 50u ? 50u : ms) * 0.001f);       /* after a stop (a save): no leap */
    end_tune(now);
    if (ui.msg_until && (int32_t)(now - ui.msg_until) >= 0) {
        ui.msg_until = 0;
        ui.all = 1;
    }
    if (ann_on() && ann_where())
        ann_say(ui.spoken, 0, ANN_NOW);
    ann_tick(now);
    plat_glow(1);
    plat_leds(1u << B_PLAY | (ui.st == ST_PAUSE || ui.st == ST_OVER ? 1u << B_HOME : 0u),
              ui.st != ST_PLAY ? 0u : cart->keys == KEYS_LIVE ? ui.lit : cart->keys ? cart->keys : KEY_L1 | KEY_L2 | KEY_R1 | KEY_R2);
    draw();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "state")) *got = ui.st;            /* 0 title, 1 play, 2 pause, 3 over */
    else if (!strcmp(what, "intro")) *got = ui.intro;
    else if (!strcmp(what, "cart")) *got = set.cart;
    else if (!strncmp(what, "opt", 3)) *got = opt(what[3] - '1');   /* opt1 .. opt4 */
    else if (!strcmp(what, "stale")) {                   /* pixels the piecemeal drawing left wrong */
        static uint16_t was[240 * 240];
        memcpy(was, fb, sizeof was);
        whole();
        *got = 0;
        for (uint32_t i = 0; i < 240u * 240u; i++)
            *got += was[i] != ((uint16_t *)fb)[i];
    } else
        return cart->expect ? cart->expect(what, got) : 0;
    return 1;
}
#endif
