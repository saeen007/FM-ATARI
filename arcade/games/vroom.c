/* SPDX-License-Identifier: GPL-3.0-or-later
 * VROOM: the controls, the drawing and the sound; the rules are in vroom_rules.h. Alone the picture follows the car, with a
 * radar in the corner; two cars have the whole house on one screen. (sumo_disc is SUMO's.) */
#include "vroom_rules.h"

enum { VRO_VERSUS, VRO_LEVEL, VRO_SECS };
static rush_t vm;
static uint8_t vm_demo, vm_force;
static float vm_owed;
static uint32_t vm_drawn, vm_at[2];                      /* vm_at: when a car last got a coin */
static int32_t vm_t, vm_x, vm_y;                         /* a tile's size, and where the house's corner is on the screen */
static const uint16_t VM_INK[2] = {C_CY, C_OR};

static void vroom_start(int demo)
{
    static const float SECS[3] = {60.0f, 90.0f, 120.0f};
    int vs = opt(VRO_VERSUS);
    vm_demo = (uint8_t)demo;
    vm_owed = 0.0f;
    vm_force = 1;
    vm_at[0] = vm_at[1] = 0;
    if (demo) vr_new(&vm, 0, 1, 0, 1, 0.0f, seed());
    else vr_new(&vm, vs != 0, 0, vs == 1, opt(VRO_LEVEL), SECS[opt(VRO_SECS)], seed());
}

static void vroom_over(void)
{
    static char line[16], under[28];
    char t[8];
    int vs = opt(VRO_VERSUS), a = vm.c[0].coins, b = vm.c[1].coins;
    line[0] = under[0] = 0;
    if (vs) {
        num(under, (uint32_t)a);
        put(under, sizeof under, " TO ");
        num(t, (uint32_t)b);
        put(under, sizeof under, t);
        put(under, sizeof under, " COINS");
        game_over(a == b ? "A DRAW" : vs == 2 ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, vs == 2 || a > b);
    } else {
        uint32_t was = best(0), top = best((uint32_t)vm.score);
        num(t, (uint32_t)vm.score);
        put(line, sizeof line, t);
        put(under, sizeof under, (uint32_t)vm.score > was ? "A NEW BEST" : "BEST ");
        if ((uint32_t)vm.score <= was) { num(t, top); put(under, sizeof under, t); }
        game_over(line, under, (uint32_t)vm.score > was);
    }
}

static void vroom_step(float dt)
{
    uint32_t k = keys_down(), by[2];
    if (!vm_demo) {                      /* a sock: either key of a pair; alone, any of the four */
        int two = opt(VRO_VERSUS) == 2;
        vm.c[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) vm.c[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (vm_owed += dt; vm_owed >= STEP; vm_owed -= STEP) {
        int was = (int)vm.time;
        uint32_t ev = vr_step(&vm, by);
        for (int s = 0; s < 2; s++) if (by[s] & VRV_COIN) vm_at[s] = plat_ms() | 1u;
        if (vm_demo) { if (ev & VRV_END) { vroom_start(1); return; } continue; }
        for (int s = 0; s < 2; s++) {
            if (!by[s]) continue;
            if (by[s] & VRV_CAUGHT) { beep(98, 420); if (!vm.c[s].cpu) say("CAUGHT", ""); }
            else if (by[s] & VRV_COIN) note(s ? 13184u : 10465u, 1);
            else if (by[s] & VRV_CAT) { beep(622, 160); if (!vm.c[s].cpu) say("MEOW", ""); }
            else if (by[s] & VRV_FLAT) { beep(147, 300); say("BATTERY", "LOW"); }
            else if (by[s] & VRV_SOCK) beep(262, 50);
        }
        if (ev & VRV_END) vroom_over();
        else if (ev & VRV_CLEAR) { note(15680u, 2); say("ROOM CLEAR", ""); }
        else if (ev & VRV_JAM) beep(185, 200);
        else if (ev & VRV_GO) { beep(784, 160); say("GO", ""); }
        else if (ev & VRV_LAST) { beep(988, 220); say("TEN SECONDS", ""); }
        else if (vm.two && vm.st == VRK_DRIVE && vm.time < 5.0f && (int)vm.time != was) beep(988, 40);
    }
}

static void vroom_knob(int k, int32_t d, int fast)
{
    if (opt(VRO_VERSUS) == 2 && k != KNOB_SEL && k != 0) return;         /* two players: SELECT left, K1 right; one: any knob */
    vr_turn(&vm, opt(VRO_VERSUS) == 2 && k == 0, (fast ? 24.0f : 15.0f) * (float)d);       /* as in SUMO */
}

static void vroom_changes(void)
{
    uint32_t now = plat_ms();
    if (!vm_force && now - vm_drawn < 33u) return;
    vm_force = 0;
    vm_drawn = now;
    dirty(0, 0, 240, vm_demo ? DEMO_H : 240);
}

static int vm_wall(int c, int r)                         /* is this tile furniture? */
{
    int n = vm.n, x = c / 3, y = r / 3, a = c % 3, b = r % 3, i;
    if (c < 0 || r < 0 || c >= n * 3 || r >= n * 3) return 1;
    i = y * n + x;
    if (a == 1 && b == 1) return 0;
    if (a == 1) return !(vm.way[i] >> (b ? 2 : 0) & 1);
    if (b == 1) return !(vm.way[i] >> (a ? 1 : 3) & 1);
    return 1;
}

static uint32_t vm_hash(int a, int b) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)vm.room * 97u; h = (h ^ h >> 13) * 1274126177u; return h ^ h >> 16; }

static void vm_tiles(void)
{
    static const uint16_t FLOOR[4][2] = {{RGB(164, 116, 74), RGB(150, 104, 64)}, {RGB(196, 206, 204), RGB(170, 184, 186)}, {RGB(118, 92, 140), RGB(108, 82, 130)}, {RGB(92, 138, 128), RGB(82, 126, 118)}};
    static const uint16_t WOOD[5][3] = {{RGB(96, 54, 40), RGB(142, 88, 60), RGB(56, 30, 26)}, {RGB(172, 60, 72), RGB(220, 104, 108), RGB(98, 30, 46)}, {RGB(54, 92, 150), RGB(98, 142, 200), RGB(28, 50, 92)}, {RGB(70, 112, 74), RGB(116, 160, 104), RGB(36, 64, 44)}, {RGB(200, 160, 84), RGB(238, 206, 134), RGB(122, 90, 44)}};
    int set = (vm.room - 1) & 3, t = vm_t;
    for (int r = (-vm_y) / t - 1; r <= (240 - vm_y) / t; r++) {
        int32_t y = vm_y + r * t;
        if (y >= oy + (int32_t)cv_h || y + t <= oy) continue;
        for (int c = (-vm_x) / t - 1; c <= (240 - vm_x) / t; c++) {
            int32_t x = vm_x + c * t;
            if (vm_wall(c, r)) {
                int in = c > 0 && r > 0 && c < vm.n * 3 - 1 && r < vm.n * 3 - 1;
                const uint16_t *w;
                static const uint16_t EDGE[3] = {RGB(52, 48, 70), RGB(92, 88, 116), RGB(30, 28, 44)};
                w = in ? WOOD[vm_hash((c + 1) / 3, (r + 1) / 3) % 5u] : EDGE;
                bar(x, y, t, t, w[0]);
                if (!vm_wall(c, r - 1)) bar(x, y, t, t / 8 + 1, w[1]);
                if (!vm_wall(c - 1, r)) bar(x, y, t / 12 + (t > 12), t, w[1]);
                if (!vm_wall(c + 1, r)) bar(x + t - t / 12 - (t > 12), y, t / 12 + (t > 12), t, w[2]);
                if (!vm_wall(c, r + 1)) bar(x, y + t - t / 4, t, t / 4, w[2]);
            } else {
                bar(x, y, t, t, FLOOR[set][(c + r) & 1 && set == 1]);
                if (set == 0) { bar(x, y + t / 2 * (c & 1), t, 1, FLOOR[0][1]); bar(x + (c & 1 ? t / 3 : t * 2 / 3), y, 1, t, FLOOR[0][1]); }
                else if (set != 1) for (int i = 0; i < 3; i++) bar(x + (int32_t)(vm_hash(c + i, r) % (uint32_t)t), y + (int32_t)(vm_hash(r, c + i) % (uint32_t)t), t / 12 + 1, t / 12, FLOOR[set][1]);
                if (vm_wall(c, r - 1)) bar(x, y, t, t / 8 + 1, RGB(48, 40, 52));     /* its shadow */
            }
        }
    }
    for (int r = (-vm_y) / t - 2; r <= (240 - vm_y) / t + 1; r++) {      /* what lies on the furniture */
        int32_t y = vm_y + r * t;
        if (y >= oy + (int32_t)cv_h || y + 2 * t <= oy) continue;
        for (int c = (-vm_x) / t - 2; c <= (240 - vm_x) / t + 1; c++) {
            int32_t x = vm_x + c * t;
            const uint16_t *w = WOOD[vm_hash((c + 1) / 3, (r + 1) / 3) % 5u];
            if (c < 0 || r < 0 || c >= vm.n * 3 - 1 || r >= vm.n * 3 - 1 || c % 3 != 2 || r % 3 != 2) continue;
            {    /* a corner of four: something on it */
                    int32_t u = t / 12, mx = x + t, my = y + t;
                    switch (vm_hash(c, r) % 5u) {
                    case 0: bar(mx - 6 * u, my - 5 * u, 12 * u, 8 * u, C_WHITE); bar(mx - 5 * u, my - 4 * u, 4 * u, 5 * u, RGB(90, 160, 220)); bar(mx + u, my - 4 * u, 4 * u, 5 * u, RGB(250, 200, 90)); break;       /* a book */
                    case 1: sumo_disc(mx, my, 6 * u, RGB(38, 92, 52)); sumo_disc(mx - u, my - u, 4 * u, RGB(84, 164, 84)); break;                /* a plant */
                    case 2: sumo_disc(mx, my, 5 * u, C_WHITE); sumo_disc(mx, my, 3 * u, RGB(176, 206, 226)); break;                             /* a plate */
                    case 3: bar(mx - 6 * u, my - 6 * u, 12 * u, 11 * u, w[1]); bar(mx - 4 * u, my - 4 * u, 8 * u, 7 * u, w[0]); break;           /* a cushion */
                    default: break;
                    }
                }
        }
    }
}

static void vm_see(int at, int d, float go, int32_t *x, int32_t *y)
{
    float a, b;
    vr_place(&vm, at, d, go, &a, &b);
    *x = vm_x + (int32_t)(a * (float)vm_t);
    *y = vm_y + (int32_t)(b * (float)vm_t);
}

/* a block of something that faces a way: so far ahead of the middle, so far to its right */
static void vm_part(int32_t x, int32_t y, int d, int32_t f0, int32_t f1, int32_t o0, int32_t o1, uint16_t c)
{
    if (d == 0) bar(x + o0, y - f1, o1 - o0, f1 - f0, c);
    else if (d == 2) bar(x - o1, y + f0, o1 - o0, f1 - f0, c);
    else if (d == 1) bar(x + f0, y + o0, f1 - f0, o1 - o0, c);
    else bar(x - f1, y - o1, f1 - f0, o1 - o0, c);
}

static void vm_car(int s)
{
    const toy_t *c = &vm.c[s];
    int32_t x, y, u = vm_t / 12, d = c->dir;
    uint16_t ink = VM_INK[s], dark = s ? RGB(156, 74, 18) : RGB(16, 96, 120);
    if (c->safe > 0.0f && c->stun <= 0.0f && vm.st == VRK_DRIVE && vm_drawn / 90u & 1u) return;
    vm_see(c->at, d, c->go, &x, &y);
    if (c->stun > 0.0f) d = (d + (int)(vm_drawn / 110u)) & 3;    /* it spins */
#define VM_P(f0, f1, o0, o1, col) vm_part(x, y, d, (f0) * u, (f1) * u, (o0) * u, (o1) * u, col)
    if (c->dir != 1 && c->dir != 3) bar(x - 4 * u, y - 5 * u, 10 * u, 13 * u, RGB(60, 50, 60)); else bar(x - 6 * u, y - 3 * u, 14 * u, 9 * u, RGB(60, 50, 60));
    VM_P(-5, -2, -5, 5, C_BLACK);                        /* wheels */
    VM_P(2, 5, -5, 5, C_BLACK);
    VM_P(-7, 7, -3, 3, dark);
    VM_P(-6, 6, -4, 4, ink);
    VM_P(-3, 1, -3, 3, RGB(28, 34, 60));                 /* the windows, a stripe, the lamps */
    VM_P(-2, 0, -2, 2, ink);
    VM_P(2, 6, -1, 1, C_WHITE);
    VM_P(6, 7, -4, -2, RGB(255, 246, 180));
    VM_P(6, 7, 2, 4, RGB(255, 246, 180));
    VM_P(-7, -6, -4, -2, RGB(255, 60, 60));
    VM_P(-7, -6, 2, 4, RGB(255, 60, 60));
    bar(x - (d == 1 ? 6 : d == 3 ? -5 : 4) * u, y - (d == 2 ? 14 : 7) * u, u, 6 * u, C_BLACK);                 /* the aerial */
    bar(x - (d == 1 ? 6 : d == 3 ? -5 : 4) * u, y - (d == 2 ? 15 : 8) * u, 2 * u, 2 * u, RGB(255, 80, 80));
#undef VM_P
}

static void vm_arrow(int s)              /* where the knob points: round the car, always there */
{
    const toy_t *c = &vm.c[s];
    int32_t x, y, u = vm_t / 12;
    float hs = dr_sin(c->aim), hc = -dr_cos(c->aim), k = vm.two ? 1.0f : 2.0f;
    if (c->cpu || vm.st == VRK_CAUGHT || vm.st == VRK_CLEAR) return;
    vm_see(c->at, c->dir, c->go, &x, &y);
    for (int e = 1; e >= 0; e--)
        for (int i = 0; i < 9; i++)
            for (int o = -i; o <= i; o++) {
                float f = (17.5f - 0.8f * (float)i) * k, q = (float)o * 0.55f * k;
                bar(x + (int32_t)(hs * f - hc * q + 200.5f) - 201 - e * u, y + (int32_t)(hc * f + hs * q + 200.5f) - 201 - e * u, 2 + 2 * e * u, 2 + 2 * e * u, e ? C_BLACK : vm.two ? VM_INK[s] : C_WHITE);
            }
}

static void vm_vac(const vac_t *v)       /* a round one, with a temper */
{
    int32_t x, y, u = vm_t / 12, d = v->dir;
    int jam = v->jam > 0.0f;
    vm_see(v->at, d, v->go, &x, &y);
    if (jam) x += (int32_t)(vm_drawn / 50u & 1u);
    sumo_disc(x + u, y + 2 * u, 6 * u, RGB(48, 40, 50));
    vm_part(x, y, d, 3 * u, 7 * u, (vm_drawn / 70u & 1u ? -6 : -5) * u, (vm_drawn / 70u & 1u ? -3 : -2) * u, RGB(250, 220, 90));          /* the brush */
    sumo_disc(x, y, 6 * u, RGB(30, 30, 40));
    sumo_disc(x, y, 5 * u, RGB(222, 226, 234));
    sumo_disc(x, y, 3 * u, RGB(150, 158, 174));
    vm_part(x, y, d, 2 * u, 5 * u, -4 * u, 4 * u, RGB(40, 40, 52));
    vm_part(x, y, d, 3 * u, 4 * u, -3 * u, -u, jam ? GREY : RGB(255, 50, 50));
    vm_part(x, y, d, 3 * u, 4 * u, u, 3 * u, jam ? GREY : RGB(255, 50, 50));
    if (jam) {                           /* half a sock out of its mouth */
        vm_part(x, y, d, 5 * u, 10 * u, -2 * u, 2 * u, RGB(240, 90, 120));
        vm_part(x, y, d, 7 * u, 8 * u, -2 * u, 2 * u, C_WHITE);
        for (int i = 0; i < 3; i++) { int32_t q = (int32_t)(vm_drawn / 40u + (uint32_t)i * 8u) % 24; bar(x - 6 * u + i * 5 * u, y - 6 * u - q * u / 3, 2 * u, 2 * u, RGB(200, 200, 210)); }
    }
}

static void vm_things(void)
{
    int32_t x, y, u = vm_t / 12;
    for (int i = 0; i < VR_SOCKS; i++) {
        const spot_t *p = &vm.sock[i];
        if (!p->on) continue;
        vm_see(p->at, p->dir, p->go, &x, &y);
        bar(x - 3 * u, y - 5 * u, 4 * u, 7 * u, RGB(240, 90, 120));
        bar(x - 3 * u, y + u, 8 * u, 4 * u, RGB(240, 90, 120));
        bar(x - 3 * u, y - 4 * u, 4 * u, u, C_WHITE);
        bar(x - 3 * u, y - 2 * u, 4 * u, u, C_WHITE);
        bar(x + 3 * u, y + u, 2 * u, 4 * u, vm.two ? VM_INK[p->by] : C_WHITE);
    }
    for (int i = 0; i < vm.coins; i++) {                 /* they turn, and shine */
        static const int8_t WIDE[6] = {5, 4, 2, 1, 2, 4};
        const spot_t *p = &vm.coin[i];
        int32_t w = WIDE[(vm_drawn / 110u + (uint32_t)i) % 6u] * u;
        if (!p->on) continue;
        vm_see(p->at, p->dir, p->go, &x, &y);
        if (w > 3 * u) {
            sumo_disc(x, y, w + u, RGB(120, 70, 10));
            sumo_disc(x, y, w, RGB(255, 206, 50));
            bar(x - w / 2, y - w / 2, u, w, RGB(255, 246, 180));
        } else {
            bar(x - w - u, y - 4 * u, 2 * w + 2 * u, 8 * u, RGB(120, 70, 10));
            bar(x - w, y - 5 * u, 2 * w, 10 * u, RGB(120, 70, 10));
            bar(x - w, y - 4 * u, 2 * w, 8 * u, RGB(255, 206, 50));
        }
    }
    for (int i = 0; i < vm.cats; i++) {                  /* asleep, curled up */
        const spot_t *p = &vm.cat[i];
        if (!p->on) continue;
        vm_see(p->at, p->dir, p->go, &x, &y);
        sumo_disc(x, y + u, 5 * u, RGB(60, 34, 24));
        sumo_disc(x, y + u, 4 * u, i & 1 ? RGB(120, 120, 134) : RGB(232, 140, 60));
        bar(x - 5 * u, y + 3 * u, 8 * u, 2 * u, i & 1 ? RGB(90, 90, 104) : RGB(196, 104, 40));
        sumo_disc(x - 3 * u, y - u, 3 * u, i & 1 ? RGB(140, 140, 154) : RGB(246, 164, 84));
        bar(x - 6 * u, y - 5 * u, 2 * u, 3 * u, i & 1 ? RGB(140, 140, 154) : RGB(246, 164, 84));
        bar(x - 2 * u, y - 5 * u, 2 * u, 3 * u, i & 1 ? RGB(140, 140, 154) : RGB(246, 164, 84));
        if (vm_drawn / 500u & 1u) blocks(x + 4 * u, y - 8 * u, u, "Z", C_WHITE);
    }
}

static void vm_radar(void)
{
    int32_t w = vm.n * 6 + 2, x0 = 237 - w, y0 = 237 - w, x, y;
    float a, b;
    bar(x0 - 2, y0 - 2, w + 4, w + 4, RGB(120, 220, 140));
    bar(x0 - 1, y0 - 1, w + 2, w + 2, RGB(8, 30, 20));
    for (int i = 0; i < vm.n * vm.n; i++) {              /* the ways, faintly */
        x = x0 + 3 + i % vm.n * 6;
        y = y0 + 3 + i / vm.n * 6;
        bar(x, y, vm.way[i] & 2 ? 7 : 1, 1, RGB(22, 70, 46));
        bar(x, y, 1, vm.way[i] & 4 ? 7 : 1, RGB(22, 70, 46));
    }
#define VM_DOT(p, r, c) do { vr_place(&vm, (p)->at, (p)->dir, (p)->go, &a, &b); x = x0 + (int32_t)(a * 2.0f); y = y0 + (int32_t)(b * 2.0f); bar(x - (r) / 2, y - (r) / 2, r, r, c); } while (0)
    for (int i = 0; i < vm.coins; i++) if (vm.coin[i].on) VM_DOT(&vm.coin[i], 3, RGB(255, 214, 60));
    for (int i = 0; i < vm.vacs; i++) VM_DOT(&vm.v[i], 4, vm.v[i].jam > 0.0f ? GREY : RGB(255, 60, 60));
    VM_DOT(&vm.c[0], 5, vm_drawn / 150u & 1u ? C_WHITE : C_CY);
#undef VM_DOT
}

static void vroom_scene(void)
{
    char t[12];
    const toy_t *c = &vm.c[0];
    if (vm.two && !vm_demo) { vm_t = 12; vm_x = 12; vm_y = 23; }
    else {
        float x, y;
        vm_t = 24;
        vr_place(&vm, c->at, c->dir, c->go, &x, &y);
        vm_x = 120 - (int32_t)(x * 24.0f);
        vm_y = (vm_demo ? 112 : 126) - (int32_t)(y * 24.0f);
    }
    vm_tiles();
    vm_things();
    for (int i = 0; i < vm.vacs; i++) vm_vac(&vm.v[i]);
    for (int s = vm.two; s >= 0; s--) vm_car(s);
    if (!vm_demo) for (int s = vm.two; s >= 0; s--) vm_arrow(s);
    for (int s = 0; s <= vm.two; s++) if (vm_at[s] && vm_drawn - vm_at[s] < 420u) {      /* a coin: it sparkles */
        int32_t x, y, q = 8 + (int32_t)(vm_drawn - vm_at[s]) / 24;
        vm_see(vm.c[s].at, vm.c[s].dir, vm.c[s].go, &x, &y);
        for (int i = 0; i < 4; i++) { bar(x + (i & 1 ? q : -q) - 1, y + (i & 2 ? q : -q) - 1, 3, 3, RGB(255, 236, 120)); bar(x + (i == 0 ? q : i == 1 ? -q : 0) - 1, y + (i == 2 ? q : i == 3 ? -q : 0) - 1, 3, 3, C_WHITE); }
    }
    if (vm_demo) return;
    if (!vm.two) vm_radar();
    bar(0, 0, 240, 22, C_BLACK);
    if (vm.two) {
        for (int s = 0; s < 2; s++) {
            int32_t w = (int32_t)(vm.c[s].power * 40.0f);
            num(t, (uint32_t)vm.c[s].coins);
            blocks(s ? 236 - blocks_w(t, 3) : 6, 4, 3, t, VM_INK[s]);
            bar(s ? 154 : 46, 8, 40, 6, RGB(44, 44, 54));        /* the socks: a quarter each */
            bar(s ? 194 - w : 46, 8, w, 6, vm.c[s].power > 0.25f ? RGB(240, 90, 120) : GREY);
        }
        num(t, (uint32_t)(vm.time + 0.99f));
        centred(120, 4, 3, t, vm.time <= 10.0f && vm_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    } else {
        int32_t w = (int32_t)(c->power * 58.0f);
        num(t, (uint32_t)vm.score);
        blocks(6, 4, 3, t, C_CY);
        bar(98, 6, 62, 10, GREY);                        /* the battery */
        bar(160, 9, 3, 4, GREY);
        bar(100, 8, 58, 6, C_BLACK);
        bar(100, 8, w, 6, c->power < 0.25f ? vm_drawn / 200u & 1u ? RGB(255, 80, 60) : RGB(140, 30, 30) : RGB(110, 230, 120));
        for (int i = 0; i < vm.lives; i++) { vm_part(226 - i * 16, 11, 1, -6, 6, -4, 4, C_CY); vm_part(226 - i * 16, 11, 1, -3, 1, -3, 3, RGB(28, 34, 60)); }
    }
    if (vm.st == VRK_READY) {
        int first = vm.two || (vm.room == 1 && vm.lives == 3);
        bar(24, 82, 192, first ? 74 : 26, C_BLACK);
        if (vm.two) put(t + (t[0] = 0), sizeof t, "GET READY");
        else { char q[8]; t[0] = 0; put(t, sizeof t, "ROOM "); num(q, (uint32_t)vm.room); put(t, sizeof t, q); }
        centred(120, 88, 3, t, C_CY);
        if (first) {
            centred(120, 109, 2, opt(VRO_VERSUS) == 2 ? "SELECT AND K1 POINT" : "POINT WITH THE KNOB", C_WHITE);
            centred(120, 124, 2, "A KEY DROPS A SOCK", RGB(255, 140, 160));
            centred(120, 139, 2, vm.two ? "MOST COINS WINS" : "GET ALL TEN COINS", RGB(255, 214, 60));
        }
    } else if (vm.st == VRK_CAUGHT || vm.st == VRK_CLEAR) {
        bar(34, 74, 172, 26, C_BLACK);
        centred(120, 80, 3, vm.st == VRK_CLEAR ? "ROOM CLEAR" : "CAUGHT", vm.st == VRK_CLEAR ? RGB(255, 214, 60) : RGB(255, 100, 90));
    }
}

#ifdef PLAT_HOST
static int vroom_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = vm.st;
    else if (!strcmp(what, "score")) *got = vm.score;
    else if (!strcmp(what, "lives")) *got = vm.lives;
    else if (!strcmp(what, "turn0")) *got = (int)(vm.c[0].aim + 0.5f);
    else if (!strcmp(what, "turn1")) *got = (int)(vm.c[1].aim + 0.5f);
    else if (!strcmp(what, "coins0")) *got = vm.c[0].coins;
    else if (!strcmp(what, "coins1")) *got = vm.c[1].coins;
    else if (!strcmp(what, "socks")) { *got = 0; for (int i = 0; i < VR_SOCKS; i++) *got += vm.sock[i].on; }
    else return 0;
    return 1;
}
#endif

static const cart_t VROOM_CART = {
    "VROOM", RGB(255, 96, 96),
    {{"VERSUS", 3, 0, {"SOLO", "FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"SECONDS", 3, 1, {"60", "90", "120"}}},
    vroom_start, vroom_step, vroom_knob, vroom_changes, vroom_scene, CART_EXPECT(vroom_expect), 0};
