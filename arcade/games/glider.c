/* SPDX-License-Identifier: GPL-3.0-or-later
 * GLIDER: the controls, the drawing and the sound; the rules are in glider_rules.h. Two players have half the screen each.
 * (tw_scr and tw_bar, which draw within such a half, are TOW's.) */
#include "glider_rules.h"

enum { GLO_VERSUS, GLO_LEVEL, GLO_PLANES };
#define GL_BASE 300                      /* the street's row in the picture's world */
static glide_t gl;
static uint8_t gl_demo, gl_force;
static float gl_owed, gl_cy[2];
static uint32_t gl_drawn;
static const uint16_t GL_INK[2] = {C_CY, C_OR};

static void gl_look(float q)
{
    float h = gl_demo ? (float)DEMO_H : gl.two ? 108.0f : 218.0f;
    for (int s = 0; s <= gl.two; s++) {
        float y = u_clamp((float)GL_BASE - gl.p[s].h - h * (gl_demo ? 0.52f : gl.two ? 0.27f : 0.36f), -8.0f, (float)GL_BASE + 14.0f - h);
        gl_cy[s] += (y - gl_cy[s]) * q;
    }
}

static void glider_start(int demo)
{
    static const uint8_t N[3] = {1, 3, 5};
    int vs = opt(GLO_VERSUS);
    gl_demo = (uint8_t)demo;
    gl_owed = 0.0f;
    gl_force = 1;
    if (demo) gl_new(&gl, 0, 1, 0, 1, 1, seed());
    else gl_new(&gl, vs != 0, 0, vs == 1, opt(GLO_LEVEL), N[opt(GLO_PLANES)], seed());
    gl_look(1.0f);
}

static void glider_over(void)
{
    static char line[16], under[28];
    char t[8];
    uint32_t a = (uint32_t)gl_metres(&gl.p[0]), b = (uint32_t)gl_metres(&gl.p[1]);
    int vs = opt(GLO_VERSUS);
    line[0] = under[0] = 0;
    if (vs) {
        num(under, a);
        put(under, sizeof under, " TO ");
        num(t, b);
        put(under, sizeof under, t);
        put(under, sizeof under, " METRES");
        game_over(!gl.win ? "A DRAW" : vs == 2 ? gl.win == 1 ? "LEFT WINS" : "RIGHT WINS" : gl.win == 1 ? "YOU WIN" : "FM-1 WINS", under, vs == 2 || gl.win == 1);
        return;
    }
    num(t, a);
    put(line, sizeof line, t);
    put(line, sizeof line, " METRES");
    if (opt(GLO_PLANES) == 1) {                          /* the best is kept for three planes */
        uint32_t was = best(0), top = best(a);
        put(under, sizeof under, a > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (a <= was) put(under, sizeof under, t);
        game_over(line, under, a > was);
    } else game_over(line, "GOOD FLYING", a >= 100u);
}

static void glider_event(int s, uint32_t ev)
{
    const plane_t *p = &gl.p[s];
    if (gl_demo) return;
    if (ev & GLV_DOWN) { beep(98, 260); if (!p->cpu) say("DOWN", ""); }
    else if (p->cpu) return;
    else if (ev & GLV_LAMP) { note(10465u, 1); say("LANTERN", ""); }
    else if (ev & GLV_BLOW) beep(330, 90);
    else if (ev & GLV_STALL) { beep(147, 160); say("TOO SLOW", ""); }
    else if (ev & GLV_WARM) note(5233u, 0);
    else if (ev & GLV_THROW) beep(587, 70);
}

static void glider_step(float dt)
{
    uint32_t k = keys_down(), by[2];
    if (!gl_demo) {                      /* either key of a pair blows; alone, any of the four */
        int two = opt(GLO_VERSUS) == 2;
        gl.p[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) gl.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (gl_owed += dt; gl_owed >= STEP; gl_owed -= STEP) {
        uint32_t ev = gl_step(&gl, by);
        for (int s = 0; s < 2; s++) if (by[s]) glider_event(s, by[s]);
        if (ev & GLV_END) { if (gl_demo) { glider_start(1); return; } glider_over(); }
        else if ((ev & GLV_GO) && !gl_demo) { beep(784, 160); say("GO", ""); }
    }
    gl_look(u_clamp(dt * 5.0f, 0.0f, 1.0f));
}

static void glider_knob(int k, int32_t d, int fast)
{
    (void)fast;
    if (opt(GLO_VERSUS) == 2 && k != KNOB_SEL && k != 0) return;         /* two players: SELECT left, K1 right; one: any knob */
    gl_tilt(&gl, opt(GLO_VERSUS) == 2 && k == 0, (int)d);
}

static void glider_changes(void)
{
    uint32_t now = plat_ms();
    if (!gl_force && now - gl_drawn < 33u) return;
    gl_force = 0;
    gl_drawn = now;
    dirty(0, 0, 240, gl_demo ? DEMO_H : 240);
}

static void gl_draw_house(int32_t k)
{
    static const uint16_t WALL[4] = {RGB(38, 40, 72), RGB(52, 36, 70), RGB(30, 50, 76), RGB(58, 44, 62)};
    house_t o = gl_house(&gl, k);
    int32_t top = GL_BASE - o.h, w = o.x1 - o.x0;
    uint16_t c = WALL[o.look];
    uint32_t r = gl_hash(gl.city + 3u, k);
    tw_bar(o.x0, top, w, o.h, c);
    tw_bar(o.x0, top, w, 3, RGB(120, 124, 168));
    tw_bar(o.x1 - 3, top + 3, 3, o.h - 3, RGB(18, 18, 38));
    for (int32_t y = top + 9, i = 0; y < GL_BASE - 8; y += 13)           /* who is still up? */
        for (int32_t x = o.x0 + 6; x < o.x1 - 9; x += 11, i++)
            tw_bar(x, y, 5, 7, (r >> (i * 7 % 31)) & 1u ? RGB(255, 206, 110) : (r >> (i * 5 % 29)) % 5u == 0u ? RGB(130, 200, 220) : RGB(20, 20, 42));
    tw_bar(o.cx - 5, top - 12, 10, 12, RGB(126, 70, 62));                /* the chimney */
    tw_bar(o.cx - 6, top - 13, 12, 3, RGB(176, 104, 84));
    if (o.fire) {                                        /* warm air: streaks on their way up */
        tw_bar(o.cx - 3, top - 14, 6, 2, RGB(255, 150, 60));
        for (int i = 0; i < 15; i++) {
            int32_t up = (int32_t)((gl_drawn / 11u + (uint32_t)i * 47u) % 170u), side = (i * 11) % 31 - 15;
            uint16_t q = up < 60 ? RGB(236, 140, 96) : up < 115 ? RGB(168, 104, 110) : RGB(100, 78, 112);
            tw_bar(o.cx + side * (up < 24 ? up : 24) / 24, top - 16 - up, 2, 9, q);
        }
    }
    if (o.lamp) {
        int32_t x = k * GL_CELL + 36, y = GL_BASE - o.lamp + (int32_t)(gl_drawn / 300u + (uint32_t)k) % 3;
        int gone = tw_vx + 64 > x + 14;
        if (!gone) {
            tw_bar(x - 7, y - 7, 14, 14, RGB(110, 62, 50));
            tw_bar(x - 5, y - 6, 10, 12, RGB(250, 130, 60));
            tw_bar(x - 3, y - 3, 6, 7, RGB(255, 226, 140));
            tw_bar(x - 3, y + 6, 6, 2, RGB(90, 50, 40));
        }
    }
}

static void gl_plane(int s)
{
    const plane_t *p = &gl.p[s];
    int32_t x = (int32_t)p->x, y = GL_BASE - (int32_t)p->h;
    float c = dr_cos(p->a < 0.0f ? -p->a : p->a), n = gl_sin(p->a);
    if (p->down > 0.0f || p->planes <= 0) {              /* paper again */
        tw_bar(x - 5, y - 4, 10, 9, RGB(200, 206, 224));
        tw_bar(x - 3, y - 6, 6, 12, C_WHITE);
        tw_bar(x - 2, y - 2, 4, 3, GL_INK[s]);
        return;
    }
    if (p->blow > 0.0f)
        for (int i = 0; i < 5; i++) {
            float f = -14.0f - (float)i * 5.0f - (0.4f - p->blow) * 30.0f;
            tw_bar(x + (int32_t)(f * c), y - (int32_t)(f * n) + (i & 1 ? 4 : -4), 5 - i / 2, 3, RGB(196, 226, 244));
        }
    for (int i = 0; i < 11; i++) {                       /* from the tail to the nose: the wing, a stripe, the keel */
        float f = (float)(i * 2 - 10);
        int deep = (10 - i) * 7 / 10;
        for (int o = -1; o <= deep; o += 2)
            tw_bar(x + (int32_t)(f * c + (float)o * n + 100.5f) - 101, y - (int32_t)(f * n - (float)o * c + 100.5f) + 99, 3, 3,
                   o < 0 ? C_WHITE : o < 3 ? GL_INK[s] : RGB(176, 186, 212));
        if (i < 7) tw_bar(x + (int32_t)(f * c - 3.0f * n + 100.5f) - 101, y - (int32_t)(f * n + 3.0f * c + 100.5f) + 99, 3, 2, RGB(216, 222, 238));
    }
}

static void gl_mark(int32_t far, uint16_t c)             /* a line of dots to beat */
{
    for (int32_t y = 0; y < GL_BASE; y += 12) tw_bar(far, y, 2, 6, c);
}

static void gl_view(int s, int32_t v0, int32_t vh)
{
    const plane_t *p = &gl.p[s];
    const char *t = 0;
    int32_t k0;
    tw_v0 = v0;
    tw_vh = vh;
    tw_vx = (int32_t)p->x - 64;
    tw_vy = (int32_t)(gl_cy[s] + 64.0f) - 64;
    for (int i = 0; i < 5; i++) {
        static const uint16_t SKY[5] = {RGB(8, 10, 30), RGB(14, 16, 44), RGB(22, 24, 60), RGB(36, 32, 76), RGB(58, 42, 88)};
        int32_t a = i ? i * 62 - 8 : -16;
        tw_bar(tw_vx, a, 240, i == 4 ? 90 : 70, SKY[i]);
    }
    for (int i = 0; i < 26; i++) tw_scr((i * 83 + 400000 - tw_vx / 24) % 240, (i * 47) % 210 - tw_vy / 3, 1 + i % 5 / 4, 1 + i % 5 / 4, i % 3 ? RGB(150, 160, 200) : C_WHITE);
    {                                                    /* the moon */
        int32_t x = 186, y = 58 - tw_vy / 3;
        tw_scr(x - 7, y - 12, 14, 24, RGB(238, 236, 214));
        tw_scr(x - 10, y - 10, 20, 20, RGB(238, 236, 214));
        tw_scr(x - 12, y - 7, 24, 14, RGB(238, 236, 214));
        tw_scr(x - 5, y - 5, 5, 4, RGB(208, 206, 190));
        tw_scr(x + 3, y + 3, 4, 3, RGB(208, 206, 190));
    }
    {                                                    /* the city far away */
        int32_t at = tw_vx / 3 + 4000, first = at / 20;
        for (int32_t i = first; i < first + 14; i++) {
            int32_t h = 40 + (int32_t)(gl_hash(5u, i) % 62u);
            tw_scr(i * 20 - at, 284 - h - tw_vy * 9 / 10, 20, h + 60, RGB(28, 26, 58));
            if (i & 1) tw_scr(i * 20 - at + 7, 292 - h - tw_vy * 9 / 10, 2, 3, RGB(150, 126, 96));
        }
    }
    tw_bar(tw_vx, GL_BASE, 240, 14, RGB(30, 30, 44));
    k0 = tw_vx < 0 ? -1 : tw_vx / GL_CELL;
    for (int32_t k = k0 - 1; k <= k0 + 4; k++) {
        gl_draw_house(k);
        tw_bar(k * GL_CELL - 1, GL_BASE - 16, 2, 16, RGB(90, 94, 120));    /* street lamps */
        tw_bar(k * GL_CELL - 2, GL_BASE - 18, 4, 3, RGB(255, 236, 170));
    }
    if (!gl_demo && !gl.two && opt(GLO_PLANES) == 1 && best(0)) gl_mark((int32_t)best(0) * 10 + 20, RGB(255, 226, 110));
    if (gl.two && gl.p[!s].planes <= 0) gl_mark((int32_t)gl.p[!s].far, GL_INK[!s]);
    if (gl.two) gl_plane(!s);
    gl_plane(s);
    if (gl_demo || gl.st != GLK_FLY) return;
    if (p->planes <= 0) t = "NO PLANES LEFT";
    else if (p->down > 0.0f) t = "ANOTHER PLANE";
    else if (p->stall) t = "TOO SLOW";
    if (t) {
        int32_t w = blocks_w(t, 2);
        bar(116 - w / 2, v0 + 2, w + 8, 14, C_BLACK);
        centred(120, v0 + 4, 2, t, p->stall && p->down <= 0.0f ? RGB(255, 120, 100) : GL_INK[s]);
    }
}

static void glider_scene(void)
{
    char t[12];
    int32_t y = gl.two && !gl_demo ? 108 : 0;
    if (gl_demo) { gl_view(0, 0, DEMO_H); return; }
    if (gl.two) {
        if (oy < 108) gl_view(0, 0, 108);
        if (oy + (int32_t)cv_h > 132) gl_view(1, 132, 108);
    } else gl_view(0, 22, 218);
    bar(0, y, 240, gl.two ? 24 : 22, C_BLACK);
    for (int s = 0; s <= gl.two; s++) {                  /* how far, the planes left, the breath */
        const plane_t *p = &gl.p[s];
        int32_t w = (int32_t)(p->breath * 48.0f), n = p->planes;
        num(t, (uint32_t)gl_metres(p));
        put(t, sizeof t, "M");
        blocks(s ? 236 - blocks_w(t, 3) : 6, y + (gl.two ? 5 : 4), 3, t, GL_INK[s]);
        if (gl.two) {
            bar(s ? 126 : 66, y + 14, 48, 5, RGB(44, 44, 54));
            bar(s ? 174 - w : 66, y + 14, w, 5, p->breath >= 1.0f ? C_WHITE : GREY);
            for (int i = 0; i < n; i++) bar(s ? 169 - i * 9 : 66 + i * 9, y + 5, 6, 5, GL_INK[s]);
        } else {
            bar(96, 8, 48, 7, RGB(44, 44, 54));
            bar(96, 8, w, 7, p->breath >= 1.0f ? C_WHITE : GREY);
            for (int i = 0; i < n; i++) bar(228 - i * 11, 7, 8, 8, C_CY);
        }
    }
    if (gl.st == GLK_READY) {
        y = gl.two ? 84 : 158;
        bar(20, y, 200, 72, C_BLACK);
        centred(120, y + 6, 2, opt(GLO_VERSUS) == 2 ? "SELECT AND K1 TILT" : "ANY KNOB TILTS", C_WHITE);
        centred(120, y + 22, 2, "DOWN IS SPEED", RGB(255, 236, 130));
        centred(120, y + 38, 2, "WARM AIR LIFTS", RGB(255, 160, 100));
        centred(120, y + 54, 2, "A KEY BLOWS", RGB(196, 226, 244));
    }
}

#ifdef PLAT_HOST
static int glider_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = gl.st;
    else if (!strcmp(what, "far0")) *got = gl_metres(&gl.p[0]);
    else if (!strcmp(what, "far1")) *got = gl_metres(&gl.p[1]);
    else if (!strcmp(what, "nose0")) *got = gl.p[0].nose + 10;
    else if (!strcmp(what, "nose1")) *got = gl.p[1].nose + 10;
    else if (!strcmp(what, "breath0")) *got = (int)(gl.p[0].breath * 100.0f);
    else if (!strcmp(what, "breath1")) *got = (int)(gl.p[1].breath * 100.0f);
    else if (!strcmp(what, "planes0")) *got = gl.p[0].planes;
    else return 0;
    return 1;
}
#endif

static const cart_t GLIDER_CART = {
    "GLIDER", RGB(196, 214, 255),
    {{"VERSUS", 3, 0, {"SOLO", "FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"PLANES", 3, 1, {"1", "3", "5"}}},
    glider_start, glider_step, glider_knob, glider_changes, glider_scene, CART_EXPECT(glider_expect), 0};
