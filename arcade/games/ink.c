/* SPDX-License-Identifier: GPL-3.0-or-later
 * INK: the controls, the drawing and the sound; the rules are in ink_rules.h. */
#include "ink_rules.h"

enum { IK_VERSUS, IK_LEVEL, IK_SECS, IK_POTS };
static ink_t kn;
static struct { int32_t x[2], y[2], bx[2], by[2]; uint8_t a[2], dz[2], fly[2], load[2], pct[2], hint; uint16_t secs; } kv;
static uint8_t i_demo;
static float i_owed, i_age;

static void ink_start(int demo)
{
    static const uint8_t SECS[3] = {30, 60, 90};
    i_demo = (uint8_t)demo;
    i_owed = i_age = 0.0f;
    if (demo) ik_new(&kn, 40, 1, 1, 1, 40.0f, 0, seed());
    else ik_new(&kn, IK_ROWS, 0, !opt(IK_VERSUS), opt(IK_LEVEL), (float)SECS[opt(IK_SECS)], opt(IK_POTS), seed());
}

static uint8_t ink_pct(int s) { return (uint8_t)(kn.n[s] * 100 / kn.all); }

static void ink_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(IK_VERSUS);
    i_age += dt;
    if (!i_demo) {
        kn.p[0].trig = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) kn.p[1].trig = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (i_owed += dt; i_owed >= STEP; i_owed -= STEP) {
        uint32_t ev = ik_step(&kn);
        if (i_demo) { if (kn.over) ink_start(1); continue; }
        if (ev & IEV_END) {
            static char line[28];
            char t[8];
            int l = kn.n[0], r = kn.n[1];
            num(line, ink_pct(0));
            put(line, sizeof line, " TO ");
            num(t, ink_pct(1));
            put(line, sizeof line, t);
            put(line, sizeof line, " PERCENT");
            game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
        } else if (ev & IEV_DAZE) beep(110, 240);
        else if (ev & IEV_BLOT) beep(165, 90);
        else if (ev & IEV_THROW) beep(494, 40);
    }
}

static void ink_knob(int k, int32_t d, int fast)
{
    if (opt(IK_VERSUS) && k != KNOB_SEL && k != 0) return;       /* two players: SELECT left, K1 right; one: any knob */
    ik_turn(&kn, opt(IK_VERSUS) && k == 0, (fast ? 24.0f : 15.0f) * (float)d);
}

#define IK_X 4
#define IK_Y (i_demo ? 8 : 28)

static void ink_changes(void)
{
    uint16_t secs = (uint16_t)(kn.left + 0.99f);
    uint8_t hint = !i_demo && i_age < 3.0f;
    int hud = secs != kv.secs;
    for (int s = 0; s < 2; s++) {
        beetle_t *p = &kn.p[s];
        int32_t x = IK_X + (int32_t)(p->x + 0.5f), y = IK_Y + (int32_t)(p->y + 0.5f);
        uint8_t a = (uint8_t)((int32_t)((p->a + 720.0f) / 5.0f) % 72), dz = p->daze > 0.0f, fly = p->fly > 0.0f, load = (uint8_t)p->load, pct = ink_pct(s);
        if (x != kv.x[s] || y != kv.y[s] || a != kv.a[s] || dz != kv.dz[s]) {
            int32_t lx = x < kv.x[s] ? x : kv.x[s], ly = y < kv.y[s] ? y : kv.y[s];
            dirty(lx - 14, ly - 14, x + kv.x[s] - 2 * lx + 28, y + kv.y[s] - 2 * ly + 28);
        }
        kv.x[s] = x; kv.y[s] = y; kv.a[s] = a; kv.dz[s] = dz;
        if (fly || kv.fly[s]) {                          /* the blot in the air, and where it lands */
            float q = u_clamp(p->fly / 0.28f, 0.0f, 1.0f);
            int32_t bx = IK_X + (int32_t)(p->bx + (p->x - p->bx) * q), by = IK_Y + (int32_t)(p->by + (p->y - p->by) * q - 60.0f * q * (1.0f - q));
            if (kv.fly[s]) dirty(kv.bx[s] - 6, kv.by[s] - 6, 12, 12);
            if (fly) dirty(bx - 6, by - 6, 12, 12);
            kv.bx[s] = bx; kv.by[s] = by; kv.fly[s] = fly;
        }
        if (p->out) { p->out = 0; dirty(IK_X + (int32_t)p->bx - 26, IK_Y + (int32_t)p->by - 26, 52, 52); }
        if (load != kv.load[s] || pct != kv.pct[s]) hud = 1;
        kv.load[s] = load; kv.pct[s] = pct;
    }
    kv.secs = secs;
    if (hint != kv.hint) dirty(16, 190, 208, 42);
    kv.hint = hint;
    if (hud && !i_demo) dirty(0, 0, 240, 27);
}

static const uint16_t IK_INK[2] = {RGB(38, 150, 168), RGB(226, 104, 44)};

static void ink_beetle(int s)
{
    float a = (float)kv.a[s] * 5.0f, hs = dr_sin(a), hc = -dr_cos(a);
    int32_t x = kv.x[s], y = kv.y[s];
    uint16_t shell = kv.dz[s] ? GREY : s ? RGB(150, 52, 16) : RGB(12, 82, 104), shine = kv.dz[s] ? RGB(200, 200, 205) : s ? RGB(255, 190, 120) : RGB(130, 226, 236);
    for (int k = -1; k < 2; k++)                         /* the legs */
        for (int e = -1; e < 2; e += 2) {
            float f = (float)k * 5.0f, w = (float)e * 9.0f;
            bar(x + (int32_t)(hs * f - hc * w) - 1, y + (int32_t)(hc * f + hs * w) - 1, 3, 3, RGB(40, 34, 40));
        }
    sumo_disc(x + (int32_t)(hs * 8.0f), y + (int32_t)(hc * 8.0f), 4, RGB(40, 34, 40));
    sumo_disc(x, y, 8, RGB(40, 34, 40));
    sumo_disc(x, y, 7, shell);
    for (int k = -6; k < 6; k += 2) bar(x + (int32_t)(hs * (float)k), y + (int32_t)(hc * (float)k), 1, 1, RGB(40, 34, 40));     /* the seam of its wings */
    bar(x - 4, y - 4, 3, 2, shine);
    for (int e = -1; e < 2; e += 2)
        bar(x + (int32_t)(hs * 12.0f - hc * 3.0f * (float)e), y + (int32_t)(hc * 12.0f + hs * 3.0f * (float)e), 2, 2, RGB(40, 34, 40));
}

static void ink_scene(void)
{
    static const uint16_t PAPER = RGB(240, 232, 212);
    int32_t top = IK_Y, x, y;
    char t[8];
    bar(0, 0, 240, 240, RGB(70, 52, 46));                /* the desk */
    bar(IK_X, top, IK_COLS * IK_CELL, kn.rows * IK_CELL, PAPER);
    for (int32_t j = 0; j < kn.rows; j++) {
        int was = 0;
        int32_t from = 0;
        y = top + j * IK_CELL;
        if (y + IK_CELL <= oy || y >= oy + (int32_t)cv_h) continue;
        if (j % 5 == 4) bar(IK_X, y, IK_COLS * IK_CELL, 1, RGB(204, 208, 214));  /* ruled */
        for (int32_t i = 0; i <= IK_COLS; i++) {
            int now = i == IK_COLS ? 9 : kn.c[j][i];
            if (now == was) continue;
            if (was == 1 || was == 2) bar(IK_X + from * IK_CELL, y, (i - from) * IK_CELL, IK_CELL, IK_INK[was - 1]);
            was = now;
            from = i;
        }
    }
    for (int k = 0; k < kn.npot; k++) {
        x = IK_X + (int32_t)kn.px[k];
        y = top + (int32_t)kn.py[k];
        sumo_disc(x, y, 14, RGB(52, 48, 66));
        sumo_disc(x, y, 11, RGB(104, 100, 128));
        sumo_disc(x, y, 7, RGB(22, 20, 34));
        bar(x - 4, y - 4, 3, 2, RGB(150, 146, 180));
    }
    ink_beetle(0);
    ink_beetle(1);
    for (int s = 0; s < 2; s++)
        if (kv.fly[s]) { sumo_disc(kv.bx[s], kv.by[s], 5, RGB(40, 34, 40)); sumo_disc(kv.bx[s], kv.by[s], 4, IK_INK[s]); }
    if (i_demo) return;
    bar(0, 0, 240, 20, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, kv.pct[s]);
        blocks(s ? 234 - blocks_w(t, 3) : 6, 3, 3, t, s ? C_OR : C_CY);
        for (int i = 0; i < 2; i++) {                    /* the blots ready to throw */
            x = s ? 184 - i * 12 : 50 + i * 12;
            bar(x, 6, 8, 8, i < kv.load[s] ? s ? C_OR : C_CY : RGB(56, 54, 62));
        }
    }
    num(t, kv.secs);
    centred(120, 3, 3, t, kv.secs <= 10u ? RGB(255, 90, 80) : C_WHITE);
    bar(0, 20, 240, 6, RGB(240, 232, 212));              /* the two shares, growing to the middle */
    bar(0, 20, kv.pct[0] * 240 / 100, 6, IK_INK[0]);
    bar(240 - kv.pct[1] * 240 / 100, 20, kv.pct[1] * 240 / 100, 6, IK_INK[1]);
    if (kv.hint) {
        bar(16, 190, 208, 42, C_BLACK);
        centred(120, 197, 2, opt(IK_VERSUS) ? "SELECT AND K1 STEER" : "ANY KNOB STEERS", C_WHITE);
        centred(120, 215, 2, "A KEY THROWS A BLOT", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int ink_expect(const char *what, int *got)
{
    if (!strcmp(what, "left")) *got = ink_pct(0);
    else if (!strcmp(what, "right")) *got = ink_pct(1);
    else if (!strcmp(what, "head0")) *got = (int)(kn.p[0].a + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(kn.p[1].a + 0.5f);
    else if (!strcmp(what, "load0")) *got = (int)kn.p[0].load;
    else return 0;
    return 1;
}
#endif

static const cart_t INK_CART = {
    "INK", RGB(90, 200, 215),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"30", "60", "90"}}, {"POTS", 2, 0, {"NONE", "FOUR"}}},
    ink_start, ink_step, ink_knob, ink_changes, ink_scene, CART_EXPECT(ink_expect), 0};
