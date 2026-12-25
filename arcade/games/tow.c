/* SPDX-License-Identifier: GPL-3.0-or-later
 * TOW: the controls, the drawing and the sound; the rules are in tow_rules.h. Two players have half the screen each. */
#include "tow_rules.h"

enum { TWO_VERSUS, TWO_LEVEL, TWO_MINS, TWO_ROPE };
static tow_t tw;
static uint8_t tw_demo, tw_force;
static float tw_owed, tw_cx[2], tw_cy[2];                /* each view's corner in the world */
static uint32_t tw_drawn, tw_bang[2], tw_paid[2];
static uint8_t tw_wet[2], tw_tip[2], tw_big[2];
static int32_t tw_v0, tw_vh, tw_vx, tw_vy;               /* the view being drawn: its rows on the screen, its corner in the world */
static const uint16_t TW_INK[2] = {C_CY, C_OR};

static int32_t tw_high(void) { return tw_demo ? DEMO_H : tw.two ? 108 : 218; }

static void tw_look(float q)
{
    float h = (float)tw_high();
    for (int s = 0; s <= tw.two; s++) {
        const heli_t *p = &tw.p[s];
        float x = u_clamp(p->x + p->vx * 0.6f - 120.0f, 0.0f, TW_W - 240.0f), y = u_clamp(p->y - h * (tw_demo ? 0.58f : tw.two ? 0.30f : 0.40f), -8.0f, TW_H - h);
        tw_cx[s] += (x - tw_cx[s]) * q;
        tw_cy[s] += (y - tw_cy[s]) * q;
    }
}

static void tow_start(int demo)
{
    static const float SECS[3] = {120.0f, 180.0f, 300.0f};
    int vs = opt(TWO_VERSUS);
    tw_demo = (uint8_t)demo;
    tw_owed = 0.0f;
    tw_force = 1;
    tw_bang[0] = tw_bang[1] = tw_paid[0] = tw_paid[1] = 0;
    if (demo) tw_new(&tw, 0, 1, 0, 1, 90.0f, 42.0f, seed());
    else tw_new(&tw, vs != 0, 0, vs == 1, opt(TWO_LEVEL), SECS[opt(TWO_MINS)], opt(TWO_ROPE) ? 58.0f : 42.0f, seed());
    tw_look(1.0f);
}

static void tow_over(void)
{
    static char line[16], under[28];
    char t[8];
    int a = tw.p[0].money, b = tw.p[1].money, vs = opt(TWO_VERSUS);
    line[0] = under[0] = 0;
    if (vs) {
        num(under, (uint32_t)a);
        put(under, sizeof under, " TO ");
        num(t, (uint32_t)b);
        put(under, sizeof under, t);
        game_over(a == b ? "A DRAW" : vs == 2 ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, vs == 2 || a > b);
        return;
    }
    num(t, (uint32_t)a);
    put(line, sizeof line, t);
    put(line, sizeof line, " EARNED");
    if (opt(TWO_MINS) == 1) {                            /* the best is kept for three minutes */
        uint32_t was = best(0), top = best((uint32_t)a);
        put(under, sizeof under, (uint32_t)a > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if ((uint32_t)a <= was) put(under, sizeof under, t);
        game_over(line, under, (uint32_t)a > was);
    } else {
        num(t, (uint32_t)tw.p[0].jobs);
        put(under, sizeof under, t);
        put(under, sizeof under, tw.p[0].jobs == 1 ? " DELIVERY" : " DELIVERIES");
        game_over(line, under, tw.p[0].jobs > 0);
    }
}

static const char *const TW_NAME[3] = {"CRATE", "CAKE", "PIANO"};

static void tow_event(int s, uint32_t ev)
{
    uint32_t now = plat_ms() | 1u;
    const heli_t *p = &tw.p[s];
    int mine = !p->cpu;
    if (ev & (TWV_BREAK | TWV_CRASH)) { tw_bang[s] = now; tw_wet[s] = (ev & TWV_SPLASH) != 0u; }
    if (ev & TWV_PAID) { tw_paid[s] = now; tw_tip[s] = (ev & TWV_TIP) != 0u; tw_big[s] = p->to > 6; }
    if (tw_demo) return;
    if (ev & TWV_CRASH) { beep(55, 450); if (mine) say("CRASH", ""); }
    else if (ev & TWV_BREAK) { beep(ev & TWV_SPLASH ? 123 : 82, 300); if (mine) say(ev & TWV_SPLASH ? "IN THE WATER" : "BROKEN", TW_NAME[p->load]); }
    else if (ev & TWV_PAID) { if (mine) { note(ev & TWV_TIP ? 13185u : 8800u, 1); say(ev & TWV_TIP ? "DELIVERED GENTLY" : "DELIVERED", ""); } else beep(330, 90); }
    else if (ev & TWV_HOOK) { if (mine) { beep(880, 60); say(TW_NAME[p->load], TW_PAD[p->to].name); } }
    else if (mine && (ev & TWV_DROP)) beep(494, 45);
    else if (mine && (ev & TWV_THUD)) beep(110, 40);
}

static void tow_step(float dt)
{
    uint32_t k = keys_down(), by[2];
    if (!tw_demo) {                      /* a pair: lift, let go; alone, either pair */
        int two = opt(TWO_VERSUS) == 2;
        tw.p[0].lift = (k & (KEY_L1 | (two ? 0u : KEY_R1))) != 0u;
        tw.p[0].drop = (k & (KEY_L2 | (two ? 0u : KEY_R2))) != 0u;
        if (two) {
            tw.p[1].lift = (k & KEY_R1) != 0u;
            tw.p[1].drop = (k & KEY_R2) != 0u;
        }
    }
    for (tw_owed += dt; tw_owed >= STEP; tw_owed -= STEP) {
        int was = (int)tw.time;
        uint32_t ev = tw_step(&tw, by);
        for (int s = 0; s < 2; s++) if (by[s]) tow_event(s, by[s]);
        if (tw_demo) { if (ev & TWV_END) { tow_start(1); return; } continue; }
        if (ev & TWV_END) tow_over();
        else if (ev & TWV_LAST) { beep(988, 220); say("TEN SECONDS", ""); }
        else if (ev & TWV_GO) { beep(784, 160); say("GO", ""); }
        else if (tw.st == TWK_FLY && tw.time < 5.0f && (int)tw.time != was) beep(988, 40);
    }
    tw_look(u_clamp(dt * 4.0f, 0.0f, 1.0f));
}

static void tow_knob(int k, int32_t d, int fast)
{
    (void)fast;
    if (opt(TWO_VERSUS) == 2 && k != KNOB_SEL && k != 0) return;         /* two players: SELECT left, K1 right; one: any knob */
    tw_tilt(&tw, opt(TWO_VERSUS) == 2 && k == 0, (int)d);
}

static void tow_changes(void)
{
    uint32_t now = plat_ms();
    if (!tw_force && now - tw_drawn < 33u) return;
    tw_force = 0;
    tw_drawn = now;
    dirty(0, 0, 240, tw_demo ? DEMO_H : 240);
}

static void tw_scr(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)       /* within the view: screen columns, rows of the view */
{
    if (y < 0) { h += y; y = 0; }
    if (y + h > tw_vh) h = tw_vh - y;
    if (h > 0 && w > 0) bar(x, y + tw_v0, w, h, c);
}
static void tw_bar(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { tw_scr(x - tw_vx, y - tw_vy, w, h, c); }       /* in the world */

static void tw_land_draw(void)
{
    static const uint16_t WALL[4][2] = {{RGB(152, 84, 74), RGB(250, 214, 130)}, {RGB(82, 96, 132), RGB(180, 224, 240)}, {RGB(190, 160, 120), RGB(96, 120, 150)}, {RGB(110, 84, 124), RGB(252, 206, 120)}};
    static const uint16_t ROCK[4] = {RGB(186, 92, 58), RGB(166, 76, 50), RGB(206, 116, 72), RGB(150, 66, 48)};
    int c0 = (int)(tw_vx / TW_T), wave = (int)(tw_drawn / 350u);
    for (int c = c0; c <= c0 + 20 && c < TW_COLS; c++) {
        int32_t x = c * TW_T, y = (int32_t)TW_H - (TW_LAND[c] - 'a') * TW_T, n = c ? TW_LAND[c - 1] : 'a', m = c < TW_COLS - 1 ? TW_LAND[c + 1] : 'a', me = TW_LAND[c];
        if (c >= 2 && c < 14) {                          /* the sea */
            tw_bar(x, y, 12, 24, RGB(36, 104, 158));
            tw_bar(x, y, 12, 2, RGB(130, 200, 226));
            tw_bar(x + (c * 5 + wave) % 9, y + 7 + c % 3 * 4, 4, 1, RGB(90, 164, 204));
        } else if (c >= 14 && c < 18) {                  /* the pier */
            tw_bar(x, (int32_t)TW_SEA, 12, 24, RGB(36, 104, 158));
            tw_bar(x + 4, y, 4, 48, RGB(92, 62, 44));
            tw_bar(x, y, 12, 5, RGB(170, 122, 78));
            tw_bar(x, y + 5, 12, 2, RGB(92, 62, 44));
        } else if (c < 2 || (c >= 40 && c < 66) || c >= 90) {        /* rock, in layers */
            for (int32_t r = y; r < (int32_t)TW_H; r += 12) tw_bar(x, r, 12, 12, ROCK[r / 12 & 3]);
            tw_bar(x, y, 12, 3, c < 50 || c > 57 ? RGB(238, 176, 108) : RGB(226, 150, 92));
            if (n < me) tw_bar(x, y, 2, (me - n) * 12, RGB(226, 140, 88));
            if (m < me) tw_bar(x + 9, y, 3, (me - m) * 12, RGB(112, 48, 42));
        } else if (me == 'c') {                          /* street, or railway */
            tw_bar(x, y, 12, 24, c < 40 ? RGB(84, 86, 98) : RGB(142, 120, 84));
            if (c < 40) { tw_bar(x, y, 12, 3, RGB(150, 152, 160)); if (c & 1) tw_bar(x + 2, y + 10, 8, 2, RGB(230, 220, 160)); }
            else { tw_bar(x, y, 12, 3, RGB(200, 204, 212)); tw_bar(x + 1, y + 3, 4, 3, RGB(88, 58, 42)); tw_bar(x + 7, y + 3, 4, 3, RGB(88, 58, 42)); }
        } else {                                         /* houses; the station */
            const uint16_t *w = WALL[c >= 80 ? 0 : (me - 'a') & 3];
            tw_bar(x, y, 12, (me - 'a') * 12, w[0]);
            for (int32_t r = y + 9; r < (int32_t)TW_SEA - 8; r += 12) tw_bar(x + 4, r, 4, 6, (c * 7 + r / 12 * 5) % 4 ? w[1] : RGB(52, 54, 74));
            tw_bar(x, y, 12, 4, RGB(226, 226, 220));
            if (n < me) tw_bar(x, y + 4, 1, (me - n) * 12 - 4, RGB(236, 210, 190));
            if (m < me) tw_bar(x + 10, y + 4, 2, (me - m) * 12 - 4, RGB(50, 40, 58));
        }
    }
    {                                                    /* the lighthouse, on its rock */
        for (int i = 0; i < 5; i++) tw_bar(3, 156 + i * 12, 12, 12, i & 1 ? RGB(226, 74, 66) : C_WHITE);
        tw_bar(1, 153, 16, 3, RGB(60, 60, 80));
        tw_bar(5, 144, 8, 9, tw_drawn / 700u & 1u ? RGB(255, 240, 150) : RGB(210, 170, 90));
        tw_bar(4, 141, 10, 3, RGB(60, 60, 80));
    }
    {                                                    /* the ship */
        int32_t x = (int32_t)tw.sx, y = (int32_t)tw.sy;
        tw_bar(x - 46, y, 92, 5, RGB(220, 222, 226));
        tw_bar(x - 44, y + 5, 88, 5, RGB(196, 60, 56));
        tw_bar(x - 40, y + 10, 80, 6, RGB(140, 38, 44));
        tw_bar(x - 44, y - 20, 18, 20, C_WHITE);
        tw_bar(x - 42, y - 16, 14, 5, RGB(70, 130, 170));
        tw_bar(x - 40, y - 28, 6, 8, RGB(240, 150, 50));
        tw_bar(x - 48, y + 15, 96, 2, RGB(200, 230, 240));
    }
    {                                                    /* the train */
        int32_t x = (int32_t)tw.tx, y = (int32_t)TW_SEA;
        tw_bar(x, y - 24, 14, 21, RGB(46, 120, 88));
        tw_bar(x + 3, y - 20, 8, 7, RGB(180, 224, 236));
        tw_bar(x + 14, y - 16, 14, 13, RGB(58, 146, 106));
        tw_bar(x + 20, y - 24, 5, 8, RGB(40, 44, 54));
        tw_bar(x + 28, y - 7, 2, 2, C_BLACK);
        tw_bar(x + 30, y - 12, 58, 6, RGB(214, 164, 70));
        tw_bar(x + 30, y - 6, 58, 3, RGB(110, 78, 44));
        for (int i = 0; i < 6; i++) { int32_t wx = x + (i < 2 ? 2 + i * 14 : 34 + (i - 2) * 14); tw_bar(wx, y - 6, 8, 6, RGB(34, 34, 42)); tw_bar(wx + 2 + (int)(tw_drawn / 120u & 1u) * 2, y - 4, 2, 2, GREY); }
        if (tw.tvx != 0.0f) for (int i = 0; i < 3; i++) { int32_t q = (int32_t)(tw_drawn / 60u + (uint32_t)i * 7u) % 21; tw_bar(x + 21 - (tw.tvx > 0.0f ? q : -q), y - 28 - q, 3 + q / 5, 3 + q / 5, RGB(226, 226, 230)); }
    }
}

static void tw_load(int32_t x, int32_t y, int kind)      /* its middle */
{
    x -= 6;
    y -= 6;
    if (kind == TWL_CRATE) {
        tw_bar(x, y, 12, 12, RGB(110, 66, 34));
        tw_bar(x + 1, y + 1, 10, 10, RGB(204, 142, 76));
        for (int i = 0; i < 5; i++) { tw_bar(x + 1 + i * 2, y + 1 + i * 2, 2, 2, RGB(110, 66, 34)); tw_bar(x + 9 - i * 2, y + 1 + i * 2, 2, 2, RGB(110, 66, 34)); }
    } else if (kind == TWL_CAKE) {
        tw_bar(x, y + 6, 12, 6, RGB(250, 150, 180));
        tw_bar(x, y + 6, 12, 2, C_WHITE);
        tw_bar(x + 3, y + 2, 6, 4, RGB(140, 80, 56));
        tw_bar(x + 3, y + 2, 6, 1, C_WHITE);
        tw_bar(x + 5, y, 2, 2, RGB(255, 226, 90));
    } else {
        tw_bar(x, y, 12, 10, RGB(26, 24, 34));
        tw_bar(x + 1, y + 1, 10, 3, RGB(70, 64, 90));
        tw_bar(x, y + 5, 12, 3, C_WHITE);
        for (int i = 0; i < 3; i++) tw_bar(x + 2 + i * 3, y + 5, 1, 2, C_BLACK);
        tw_bar(x + 1, y + 10, 2, 2, RGB(26, 24, 34));
        tw_bar(x + 9, y + 10, 2, 2, RGB(26, 24, 34));
    }
}

static void tw_heli(int s)
{
    /* columns of 2 pixels from the tail to the nose: from row, to row */
    static const int8_t SHAPE[15][2] = {{-9, 1}, {-7, 0}, {-3, 0}, {-3, 0}, {-3, 0}, {-3, 0}, {-3, 1}, {-6, 4}, {-7, 6}, {-7, 6}, {-7, 6}, {-7, 6}, {-6, 6}, {-4, 6}, {-1, 5}};
    static const uint16_t SKIN[2][2] = {{RGB(40, 186, 208), RGB(18, 104, 128)}, {RGB(250, 146, 50), RGB(168, 80, 22)}};
    const heli_t *p = &tw.p[s];
    int32_t x = (int32_t)p->x, y = (int32_t)p->y, f = p->face ? 1 : -1;
    float slope = (float)p->lean * 0.055f;
    if (p->down > 0.0f) return;
    {                                                    /* the rope, and what hangs on it */
        float dx = p->lx - p->x, dy = p->ly - (p->hooked ? 6.0f : 0.0f) - p->y - 6.0f;
        int n = (int)(tw_len(dx, dy) / 3.0f) + 1;
        for (int i = 0; i <= n; i++) tw_bar((int32_t)(p->x + dx * (float)i / (float)n), (int32_t)(p->y + 6.0f + dy * (float)i / (float)n), 1, 3, RGB(50, 40, 40));
        if (p->hooked) tw_load((int32_t)p->lx, (int32_t)p->ly, p->load);
        else { tw_bar((int32_t)p->lx - 3, (int32_t)p->ly - 3, 6, 3, C_BLACK); tw_bar((int32_t)p->lx - 2, (int32_t)p->ly - 2, 4, 3, RGB(250, 214, 80)); }
    }
#define TW_SH(d) ((int32_t)((float)(d) * slope + 100.5f) - 100)  /* leaning */
    for (int i = 0; i < 15; i++) {
        int32_t d = f * (i * 2 - 20), q = y + TW_SH(d);
        tw_bar(x + d - 1, q + SHAPE[i][0], 2, SHAPE[i][1] - SHAPE[i][0], SKIN[s][0]);
        if (i > 6) tw_bar(x + d - 1, q + SHAPE[i][1] - 3, 2, 3, SKIN[s][1]);
        if (i > 9 && i < 14) tw_bar(x + d - 1, q - 5 + (i == 13), 2, 6 - (i == 13), RGB(214, 240, 248));
        if (i > 6 && i < 14) tw_bar(x + d - 1, q + 8, 2, 1, RGB(40, 40, 50));     /* the skids */
        if (i == 8 || i == 12) tw_bar(x + d - 1, q + 6, 1, 3, RGB(40, 40, 50));
    }
    {                                                    /* who flies: a pelican, a puffin */
        int32_t q = y + TW_SH(f * 2);
        tw_bar(x + f * 2 - 2, q - 4, 4, 5, s ? RGB(24, 24, 30) : C_WHITE);
        if (s) tw_bar(x + f * 3 - 1, q - 3, 2, 3, C_WHITE);
        tw_bar(x + f * 5 - 1, q - 2, 3, 2, s ? RGB(240, 80, 40) : RGB(255, 190, 40));
        if (!s) tw_bar(x + f * 3 - 1, q - 3, 1, 1, C_BLACK);
    }
    {                                                    /* the rotors */
        int32_t w = tw_drawn / 34u & 1u ? 17 : 9;
        tw_bar(x - 1, y - 10, 2, 4, RGB(40, 40, 50));
        for (int32_t d = -w; d < w; d += 3) tw_bar(x + d, y - 11 + TW_SH(d), 3, 2, w > 10 ? RGB(236, 240, 246) : RGB(120, 126, 140));
        w = tw_drawn / 34u & 1u ? 5 : 2;
        tw_bar(x - f * 21, y - 4 - w + TW_SH(-f * 20), 2, 2 * w, RGB(236, 240, 246));
    }
#undef TW_SH
}

static void tw_arrow(int32_t x, int32_t y, int way, uint16_t c)  /* 0 left, 1 right, 2 down; in the view, on a dark edge */
{
    for (int e = 1; e >= 0; e--)
        for (int i = 0; i < 6; i++) {
            int32_t h = 2 + i * 2 + e * 3;
            if (way == 2) tw_scr(x - h / 2, y + (5 - i) * 2 - e, h, 2 + e * 2, e ? C_BLACK : c);
            else tw_scr(way ? x + (5 - i) * 2 - e : x - 12 + i * 2 - e, y - h / 2, 2 + e * 2, h, e ? C_BLACK : c);
        }
}

static void tw_view(int s, int32_t v0, int32_t vh)
{
    const heli_t *p = &tw.p[s];
    char t[28];
    int32_t bob = (int32_t)(tw_drawn / 130u % 4u), gx = 0, gy = 0;
    tw_v0 = v0;
    tw_vh = vh;
    tw_vx = (int32_t)tw_cx[s];
    tw_vy = (int32_t)(tw_cy[s] + 64.0f) - 64;
    for (int i = 0; i < 6; i++) {                        /* the evening sky */
        static const uint16_t SKY[6] = {RGB(70, 92, 160), RGB(104, 118, 180), RGB(148, 142, 190), RGB(196, 162, 184), RGB(236, 180, 164), RGB(250, 204, 158)};
        int32_t a = i ? i * 44 - 12 : -16;
        tw_bar(tw_vx, a, 240, (i == 5 ? 100 : i ? 44 : 48), SKY[i]);
    }
    tw_scr(176 - tw_vx / 16, 150 - tw_vy * 2 / 3, 22, 22, RGB(255, 236, 176));     /* a low sun, clouds and hills, slower the farther they are */
    tw_scr(173 - tw_vx / 16, 153 - tw_vy * 2 / 3, 28, 16, RGB(255, 236, 176));
    for (int i = 0; i < 8; i++) {
        int32_t x = i * 97 + (i * 41) % 50 - tw_vx / 3, y = 24 + (i * 53) % 90 - tw_vy * 2 / 3;
        tw_scr(x, y, 34, 6, RGB(214, 200, 220));
        tw_scr(x + 7, y - 5, 18, 5, RGB(236, 224, 234));
    }
    for (int i = 0; i < 41; i++) {
        int32_t x = i * 16 - tw_vx / 2, h = 34 + (i * 29 + i * i * 7) % 23 + (i % 7 < 3 ? 18 : 0);
        if (x < 240 && x > -16) tw_scr(x, 262 - h - tw_vy, 16, h + 30, RGB(150, 110, 146));
    }
    tw_land_draw();
    if (p->out && !p->hooked) { gx = (int32_t)p->cx; gy = (int32_t)p->cy - 9; }
    else if (p->hooked) {                                /* where to: a mat in the player's colour, a flag at each end */
        float x0, x1, v;
        int k;
        tw_pad(&tw, p->to, &x0, &x1);
        gx = (int32_t)((x0 + x1) * 0.5f);
        gy = (int32_t)tw_top(&tw, (x0 + x1) * 0.5f, &v, &k);
        tw_bar((int32_t)x0, gy, (int32_t)(x1 - x0), 3, tw_drawn / 200u & 1u ? C_WHITE : TW_INK[s]);
        for (int i = 0; i < 2; i++) {
            int32_t x = i ? (int32_t)x1 - 2 : (int32_t)x0;
            tw_bar(x, gy - 14, 2, 14, C_WHITE);
            tw_bar(i ? x - 6 : x + 2, gy - 14, 6, 5, TW_INK[s]);
        }
        gy -= 2;
    }
    for (int i = tw.two; i >= 0; i--) {                  /* the other one behind */
        const heli_t *o = &tw.p[i == 0 ? s : !s];
        if (o->out && !o->hooked) tw_load((int32_t)o->cx, (int32_t)o->cy, o->load);
        tw_heli(i == 0 ? s : !s);
    }
    for (int i = 0; i <= tw.two; i++) {
        const heli_t *o = &tw.p[i];
        uint32_t since = tw_drawn - tw_bang[i];
        if (tw_bang[i] && since < 800u) {                /* bits fly, and fall */
            float q = (float)since * 0.001f;
            for (int j = 0; j < 10; j++) {
                float a = tw_wet[i] ? 300.0f + 13.0f * (float)j : 36.0f * (float)j;
                if (a >= 360.0f) a -= 360.0f;
                tw_bar((int32_t)(o->bx + dr_sin(a) * q * 60.0f) - 2, (int32_t)(o->by - dr_cos(a) * q * 70.0f + q * q * 130.0f) - 2, 4, 4,
                       tw_wet[i] ? RGB(190, 226, 240) : j % 3 == 0 ? C_WHITE : j % 3 == 1 ? RGB(255, 170, 60) : RGB(120, 70, 50));
            }
        }
    }
    if (gx && !tw_demo) {
        int32_t x = gx - tw_vx, y = gy - tw_vy;
        if (x < 8 || x > 232) tw_arrow(x < 8 ? 16 : 224 - 1, vh / 2, x > 232, TW_INK[s]);
        else if (u_abs((float)(p->ly - (float)gy)) > 16.0f || !p->hooked) tw_arrow(x, y > vh - 6 ? vh - 18 : y - 20 - bob, 2, TW_INK[s]);
    }
    if (tw_demo) return;
    if (tw_paid[s] && tw_drawn - tw_paid[s] < 1500u) {
        int32_t y = (int32_t)p->by - tw_vy - 26 - (int32_t)((tw_drawn - tw_paid[s]) / 60u), x = (int32_t)p->bx - tw_vx;
        num(t, 100u + (tw_big[s] ? 50u : 0u) + (tw_tip[s] ? 50u : 0u));
        if (y < 18) y = 18;
        if (y < vh - 32 && x > 30 && x < 210) {
            tw_scr(x - 22, y - 2, 44, 19, C_BLACK);
            centred(x, v0 + y, 3, t, RGB(255, 226, 90));
        }
        if (tw_tip[s]) { bar(66, v0 + 2, 108, 14, C_BLACK); centred(120, v0 + 4, 2, "SOFT LANDING", RGB(255, 226, 90)); return; }
    }
    if (tw.st != TWK_FLY) return;
    t[0] = 0;
    if (p->down > 0.0f) put(t, sizeof t, "CRASHED");
    else if (p->hooked) { put(t, sizeof t, "TO "); put(t, sizeof t, TW_PAD[p->to].name); }
    else if (p->out) { put(t, sizeof t, "FETCH THE "); put(t, sizeof t, TW_NAME[p->load]); }
    else if (p->broken && tw_bang[s] && tw_drawn - tw_bang[s] < 1500u) put(t, sizeof t, tw_wet[s] ? "IN THE WATER" : "BROKEN");
    if (t[0]) {
        int32_t w = blocks_w(t, 2);
        bar(116 - w / 2, v0 + 2, w + 8, 14, C_BLACK);
        centred(120, v0 + 4, 2, t, TW_INK[s]);
    }
}

static void tow_scene(void)
{
    char t[12], q[8];
    int32_t y = tw.two && !tw_demo ? 108 : 0, sec = (int32_t)(tw.time + 0.99f);
    if (tw_demo) { tw_view(0, 0, DEMO_H); return; }
    if (tw.two) {
        if (oy < 108) tw_view(0, 0, 108);
        if (oy + (int32_t)cv_h > 132) tw_view(1, 132, 108);
    } else tw_view(0, 22, 218);
    bar(0, y, 240, tw.two ? 24 : 22, C_BLACK);
    y += tw.two ? 5 : 4;
    num(t, (uint32_t)tw.p[0].money);
    blocks(6, y, 3, t, C_CY);
    if (tw.two) {
        num(t, (uint32_t)tw.p[1].money);
        blocks(236 - blocks_w(t, 3), y, 3, t, C_OR);
    }
    t[0] = 0;
    num(t, (uint32_t)(sec / 60));
    put(t, sizeof t, sec % 60 < 10 ? ":0" : ":");
    num(q, (uint32_t)(sec % 60));
    put(t, sizeof t, q);
    if (tw.two) centred(120, y, 3, t, tw.time <= 10.0f && tw_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    else blocks(236 - blocks_w(t, 3), y, 3, t, tw.time <= 10.0f && tw_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    if (tw.st == TWK_READY) {
        y = tw.two ? 84 : 160;
        bar(20, y, 200, 72, C_BLACK);
        centred(120, y + 6, 2, opt(TWO_VERSUS) == 2 ? "SELECT AND K1 TILT" : "ANY KNOB TILTS", C_WHITE);
        centred(120, y + 22, 2, "KEY 1 - UP", RGB(255, 236, 130));
        centred(120, y + 38, 2, "KEY 2 - LET GO", RGB(255, 236, 130));
        centred(120, y + 54, 2, "SET IT DOWN SOFTLY", GREY);
    }
}

#ifdef PLAT_HOST
static int tow_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = tw.st;
    else if (!strcmp(what, "money0")) *got = tw.p[0].money;
    else if (!strcmp(what, "money1")) *got = tw.p[1].money;
    else if (!strcmp(what, "lean0")) *got = tw.p[0].lean + 10;
    else if (!strcmp(what, "lean1")) *got = tw.p[1].lean + 10;
    else if (!strcmp(what, "y0")) *got = (int)tw.p[0].y;
    else if (!strcmp(what, "y1")) *got = (int)tw.p[1].y;
    else if (!strcmp(what, "hook0")) *got = tw.p[0].hooked;
    else return 0;
    return 1;
}
#endif

static const cart_t TOW_CART = {
    "TOW", RGB(250, 190, 90),
    {{"VERSUS", 3, 0, {"SOLO", "FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"MINUTES", 3, 1, {"2", "3", "5"}}, {"ROPE", 2, 0, {"SHORT", "LONG"}}},
    tow_start, tow_step, tow_knob, tow_changes, tow_scene, CART_EXPECT(tow_expect), 0};
