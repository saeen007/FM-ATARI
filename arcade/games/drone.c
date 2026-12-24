/* SPDX-License-Identifier: GPL-3.0-or-later
 * DRONE: the controls, the drawing and the sound; the rules are in drone_rules.h.
 * The whole view moves, so it is drawn whole, 30 times a second. */
#include "drone_rules.h"

enum { DR_LEVEL, DR_DRONES };
static drone_t dg;
static uint8_t d_demo, d_force, d_two;   /* d_two: the second note of a sound is due */
static float d_owed, d_cx, d_cy;         /* the view's middle */
static uint32_t d_drawn, d_keys, d_boom, d_two_at;
static float d_bx, d_by;                 /* where the last drone was wrecked */

static void drone_start(int demo)
{
    static const uint8_t N[3] = {1, 3, 5};
    d_demo = (uint8_t)demo;
    d_owed = 0.0f;
    d_force = 1;
    d_two = 0;
    d_boom = 0;
    d_keys = keys_down();
    dr_new(&dg, demo ? 1 : opt(DR_LEVEL), demo ? 1 : N[opt(DR_DRONES)], seed());
    d_cx = dg.x;
    d_cy = dg.y;
}

static void drone_event(uint32_t ev)
{
    if (ev & DEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(dg.points);
        line[0] = under[0] = 0;
        num(t, dg.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, dg.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (dg.points <= was) put(under, sizeof under, t);
        beep(58, 420);
        game_over(line, under, dg.points > was);
    } else if (ev & DEV_KILL) beep(140, 150);
    else if (ev & DEV_CRASH) { beep(58, 420); say("CRASH", ""); }
    else if (ev & DEV_CLEAR) { beep(659, 120); d_two = 2; d_two_at = plat_ms() + 130u; say("TUNNELS CLEAR", ""); }
    else if (ev & DEV_GOLD) { beep(988, 50); d_two = 1; d_two_at = plat_ms() + 55u; }
    else if (ev & DEV_FIRE) beep(740, 25);
    else if (ev & DEV_ROUND) {
        char t[8];
        num(t, dg.round + 1u);
        say("ROUND", t);
    }
}

static void drone_step(float dt)
{
    uint32_t k = keys_down(), hit = k & ~d_keys;
    float lead, tx, ty;
    d_keys = k;
    if (!d_demo) dg.fire = (k & KEY_R2) != 0u;    /* the highest white key fires, the one beside it flies back */
    if (!d_demo && (hit & KEY_R1) && dr_back(&dg)) beep(dg.back ? 220 : 330, 40);
    if (d_two && (int32_t)(plat_ms() - d_two_at) >= 0) { beep(d_two == 1 ? 1319 : 988, d_two == 1 ? 70 : 260); d_two = 0; }
    for (d_owed += dt; d_owed >= STEP; d_owed -= STEP) {
        uint32_t ev;
        float x = dg.x, y = dg.y;
        if (d_demo) dr_pilot(&dg);
        ev = dr_step(&dg);
        if (ev & (DEV_CRASH | DEV_KILL)) {
            d_bx = x;
            d_by = y;
            for (int i = 0; i < dg.nfoe && !(ev & DEV_CRASH); i++)      /* (the enemy just shot is where it was) */
                if (dg.foe[i].away > 8.99f) { d_bx = dg.foe[i].x; d_by = dg.foe[i].y; }
            d_boom = plat_ms() | 1u; }
        if (ev & DEV_ROUND) { d_cx = dg.x; d_cy = dg.y; }
        if (!d_demo) drone_event(ev);
        else if (dg.st == DS_OVER) drone_start(1);
    }
    lead = dg.st == DS_HOVER ? 0.0f : dg.back ? -34.0f : 34.0f;   /* the view looks ahead of the drone */
    tx = dg.x + dr_sin(dg.a) * lead;
    ty = dg.y - dr_cos(dg.a) * lead;
    d_cx += (tx - d_cx) * u_clamp(dt * 4.0f, 0.0f, 1.0f);
    d_cy += (ty - d_cy) * u_clamp(dt * 4.0f, 0.0f, 1.0f);
}

static void drone_knob(int k, int32_t d, int fast)       /* any knob turns it */
{
    (void)k;
    dr_turn(&dg, (fast ? 18.0f : 12.0f) * (float)d);
}

static void drone_changes(void)
{
    uint32_t now = plat_ms();
    if (!d_force && now - d_drawn < 33u) return;
    d_force = 0;
    d_drawn = now;
    dirty(0, 0, 240, d_demo ? DEMO_H : 240);
}

static void drone_dot(int32_t x, int32_t y, int32_t r, uint16_t c) { bar(x - r, y - r, 2 * r + 1, 2 * r + 1, c); }

static void drone_map(void)              /* bottom right: the tunnels flown, and dimly the forks not tried yet */
{
    int32_t w = dg.cols * 7 + 5, h = dg.rows * 7 + 5, x0 = 236 - w, y0 = 236 - h, px, py;
    bar(x0, y0, w, h, RGB(8, 8, 14));
    for (int pass = 0; pass < 2; pass++)
        for (int e = 0; e < dg.ne; e++) {
            int a = dg.ea[e], b = dg.eb[e], near = 0;
            int32_t ax = x0 + 4 + a % dg.cols * 7, ay = y0 + 4 + a / dg.cols * 7, bx = x0 + 4 + b % dg.cols * 7, by = y0 + 4 + b / dg.cols * 7;
            if (dg.seen[e] != pass) continue;
            if (!pass) {
                for (int q = 0; q < dg.ne; q++)
                    near |= dg.seen[q] && (dg.ea[q] == a || dg.eb[q] == a || dg.ea[q] == b || dg.eb[q] == b);
                if (!near) continue;
            }
            bar(ax < bx ? ax : bx, ay < by ? ay : by, (ax < bx ? bx - ax : ax - bx) + 3, (ay < by ? by - ay : ay - by) + 3,
                !pass ? RGB(70, 58, 50) : dr_rich(&dg, e) ? RGB(230, 180, 50) : RGB(110, 150, 165));
        }
    for (int i = 0; i < dg.nfoe; i++) {                  /* enemies near enough to hear */
        float dx = dg.foe[i].x - dg.x, dy = dg.foe[i].y - dg.y;
        if (dg.foe[i].away > 0.0f || dx * dx + dy * dy > 170.0f * 170.0f) continue;
        drone_dot(x0 + 5 + (int32_t)((dg.foe[i].x - 60.0f) * 7.0f / DR_GAP), y0 + 5 + (int32_t)((dg.foe[i].y - 60.0f) * 7.0f / DR_GAP), 1, RGB(255, 70, 60));
    }
    px = x0 + 5 + (int32_t)((dg.x - 60.0f) * 7.0f / DR_GAP);
    py = y0 + 5 + (int32_t)((dg.y - 60.0f) * 7.0f / DR_GAP);
    if (d_drawn / 250u & 1u) drone_dot(px, py, 1, C_WHITE);
}

static void drone_scene(void)
{
    static const uint16_t NUGGET[5] = {0x0C, 0x1E, 0x3F, 0x3E, 0x1C};
    static const uint16_t INK[3] = {RGB(52, 36, 34), RGB(140, 100, 72), RGB(24, 26, 36)};
    int32_t mid = d_demo ? 118 : 131, vx = (int32_t)d_cx - 120, vy = (int32_t)d_cy - mid, h = d_demo ? DEMO_H : 240;
    int32_t c0 = vx >= 0 ? vx / DR_TILE : (vx - DR_TILE + 1) / DR_TILE, r0 = vy >= 0 ? vy / DR_TILE : (vy - DR_TILE + 1) / DR_TILE;
    int32_t x, y, i;
    float s = dr_sin(dg.a), c = dr_cos(dg.a);
    char t[8];
    bar(0, 0, 240, 240, INK[0]);
    for (int32_t r = r0; r * DR_TILE - vy < h; r++) {    /* the tunnels, in runs along each row */
        int was = DT_ROCK;
        int32_t from = c0;
        y = r * DR_TILE - vy;
        if (y + DR_TILE <= oy || y >= oy + (int32_t)cv_h) continue;
        for (i = c0; i <= c0 + 62; i++) {
            int now = i == c0 + 62 ? 3 : dr_tile(&dg, i, r);
            if (now == was) continue;
            if (was != DT_ROCK) bar(from * DR_TILE - vx, y, (i - from) * DR_TILE, DR_TILE, INK[was]);
            was = now;
            from = i;
        }
    }
    for (i = 0; i < dg.ng; i++) {
        if (!dg.gon[i]) continue;
        x = (int32_t)dg.gx[i] - vx;
        y = (int32_t)dg.gy[i] - vy;
        sprite(x - 6, y - 5, 2, NUGGET, 6, 5, 0, RGB(250, 195, 45));
        bar(x - 2, y - 3, 3, 2, (d_drawn / 180u + (uint32_t)i) % 5u ? RGB(255, 235, 150) : C_WHITE);
    }
    for (i = 0; i < dg.nfoe; i++) {                      /* an enemy: a red dart with two rotors and a yellow eye */
        const foe_t *f = &dg.foe[i];
        if (f->away > 0.0f) continue;
        x = (int32_t)f->x - vx;
        y = (int32_t)f->y - vy;
        if (x < -12 || x > 252 || y < -12 || y > 252) continue;
        for (int32_t q = -6; q <= 7; q++) {
            int32_t half = q < -2 ? 3 : (7 - q) / 3;     /* wide behind, a point in front */
            for (int32_t w = -half; w <= half; w++)
                bar(x + (int32_t)(f->dx * (float)q - f->dy * (float)w), y + (int32_t)(f->dy * (float)q + f->dx * (float)w), 2, 2, RGB(215, 50, 55));
        }
        for (int32_t w = -7; w <= 7; w += 14) {
            int32_t rx = x + (int32_t)(-f->dx * 3.0f - f->dy * (float)w), ry = y + (int32_t)(-f->dy * 3.0f + f->dx * (float)w);
            int spin = (int)(d_drawn / 40u) & 1;
            bar(rx - 2, ry - 2, 5, 5, RGB(96, 30, 44));
            bar(rx - (spin ? 3 : 0), ry - (spin ? 0 : 3), spin ? 7 : 1, spin ? 1 : 7, RGB(255, 150, 130));
        }
        drone_dot(x + (int32_t)(f->dx * 2.0f), y + (int32_t)(f->dy * 2.0f), 1, RGB(255, 225, 80));
    }
    for (i = 0; i < DR_SHOTS; i++)
        if (dg.bolt[i].on)
            for (int32_t q = 0; q < 4; q++)
                drone_dot((int32_t)(dg.bolt[i].x - dg.bolt[i].dx * 2.0f * (float)q) - vx, (int32_t)(dg.bolt[i].y - dg.bolt[i].dy * 2.0f * (float)q) - vy, 1, q ? RGB(110, 220, 120) : C_WHITE);
    if (d_boom && d_drawn - d_boom < 700u) {             /* a wreck: bits flying off */
        int32_t q = (int32_t)(d_drawn - d_boom) / 22;
        x = (int32_t)d_bx - vx;
        y = (int32_t)d_by - vy;
        for (i = 0; i < 8; i++)
            drone_dot(x + (int32_t)(dr_sin((float)i * 45.0f + 20.0f) * (float)q), y - (int32_t)(dr_cos((float)i * 45.0f + 20.0f) * (float)q),
                      i & 1, i & 1 ? RGB(255, 120, 50) : RGB(255, 220, 120));
    }
    if (dg.st != DS_OVER && (dg.st != DS_HOVER || d_drawn / 110u & 1u || dg.t < 0.5f)) {
        float way = dg.back ? -1.0f : 1.0f;
        x = (int32_t)dg.x - vx;
        y = (int32_t)dg.y - vy;
        for (i = 0; i < 3; i++) {                        /* the way it is going */
            float q = way * (16.0f + 7.0f * (float)i);
            drone_dot(x + (int32_t)(s * q), y - (int32_t)(c * q), i == 0, dg.back ? RGB(200, 80, 70) : RGB(90, 200, 190));
        }
        for (i = -5; i <= 5; i++) {                      /* the arms, the rotors, the body and its gun */
            float q = (float)i;
            drone_dot(x + (int32_t)((s + c) * q), y + (int32_t)((s - c) * q), 1, RGB(150, 160, 175));
            drone_dot(x + (int32_t)((s - c) * q), y + (int32_t)((-s - c) * q), 1, RGB(150, 160, 175));
        }
        for (i = 0; i < 4; i++) {
            float f = i & 1 ? 5.5f : -5.5f, q = i & 2 ? 5.5f : -5.5f;
            int32_t rx = x + (int32_t)(s * f + c * q), ry = y + (int32_t)(-c * f + s * q);
            int spin = (int)(d_drawn / 40u + (uint32_t)i) & 1;
            uint16_t ink = i & 1 ? RGB(120, 235, 225) : RGB(245, 170, 90);   /* the front pair, the back pair */
            bar(rx - 3, ry - 1, 7, 3, RGB(62, 84, 98));  /* a disc, and the blade across it */
            bar(rx - 1, ry - 3, 3, 7, RGB(62, 84, 98));
            bar(rx - 2, ry - 2, 5, 5, RGB(62, 84, 98));
            bar(rx - (spin ? 3 : 0), ry - (spin ? 0 : 3), spin ? 7 : 1, spin ? 1 : 7, ink);
        }
        drone_dot(x, y, 2, RGB(235, 240, 245));
        drone_dot(x + (int32_t)(s * way * 7.0f), y - (int32_t)(c * way * 7.0f), 1, C_WHITE);   /* the gun, the way it flies */
    }
    if (d_demo) return;
    drone_map();
    bar(0, 0, 240, 22, C_BLACK);
    num(t, dg.points);
    blocks(8, 4, 3, t, C_WHITE);
    sprite(104, 6, 2, NUGGET, 6, 5, 0, RGB(250, 195, 45));
    num(t, (uint32_t)dg.left);
    blocks(120, 4, 3, t, RGB(250, 195, 45));
    for (i = 0; i < dg.drones; i++) {
        bar(226 - i * 14, 6, 10, 2, RGB(120, 235, 225));
        bar(226 - i * 14, 14, 10, 2, RGB(120, 235, 225));
        bar(230 - i * 14, 6, 2, 10, C_WHITE);
    }
    if (dg.st == DS_HOVER) {
        char line[12] = "ROUND ";
        num(t, dg.round + 1u);
        put(line, sizeof line, t);
        centred(120, 34, 3, line, C_WHITE);
        if (!dg.round && !dg.points) {                   /* the first drone: what does what */
            centred(120, 60, 2, "ANY KNOB TURNS", RGB(200, 205, 215));
            centred(120, 76, 2, "LEFT LIT KEY REVERSES", RGB(200, 205, 215));
            centred(120, 92, 2, "RIGHT LIT KEY FIRES", RGB(200, 205, 215));
        }
    }
    if (dg.st == DS_CLEAR) {
        bar(20, 60, 200, 34, C_BLACK);
        centred(120, 70, 3, "TUNNELS CLEAR", RGB(250, 195, 45));
    }
}

#ifdef PLAT_HOST
static int drone_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)dg.points;
    else if (!strcmp(what, "drones")) *got = dg.drones;
    else if (!strcmp(what, "gold")) *got = dg.left;
    else if (!strcmp(what, "bolts")) *got = dg.bolt[0].on + dg.bolt[1].on + dg.bolt[2].on;
    else if (!strcmp(what, "back")) *got = dg.back;
    else if (!strcmp(what, "head")) *got = (int)(dg.a + 0.5f);
    else return 0;
    return 1;
}
#endif

static const cart_t DRONE_CART = {
    "DRONE", RGB(120, 235, 225),
    {{"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"DRONES", 3, 1, {"1", "3", "5"}}},
    drone_start, drone_step, drone_knob, drone_changes, drone_scene, CART_EXPECT(drone_expect), KEY_R1 | KEY_R2};
