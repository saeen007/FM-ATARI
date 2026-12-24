/* SPDX-License-Identifier: GPL-3.0-or-later
 * TRENCH: the controls, the drawing and the sound; the rules are in trench_rules.h.
 * The whole view moves, so it is drawn whole, 30 times a second. */
#include "trench_rules.h"

enum { TR_LEVEL, TR_HULLS };
static trench_t tg;
static uint8_t t_demo, t_force;
static float t_owed;
static uint32_t t_drawn;

static void trench_start(int demo)
{
    t_demo = (uint8_t)demo;
    t_owed = 0.0f;
    t_force = 1;
    tr_new(&tg, demo ? 1 : opt(TR_LEVEL), demo ? 1 : 3 + 2 * opt(TR_HULLS), seed());
}

static void trench_step(float dt)
{
    if (!t_demo) tg.fire = (keys_down() & (KEY_L1 | KEY_L2 | KEY_R1 | KEY_R2)) != 0u;
    for (t_owed += dt; t_owed >= STEP; t_owed -= STEP) {
        uint32_t ev;
        if (t_demo) tr_pilot(&tg);
        ev = tr_step(&tg);
        if (t_demo) {
            if (tg.over) trench_start(1);
            continue;
        }
        if (ev & TEV_END) {
            static char line[16], under[28];
            char t[8];
            uint32_t was = best(0), top = best(tg.points);
            line[0] = under[0] = 0;
            num(t, tg.points);
            put(line, sizeof line, t);
            put(line, sizeof line, " POINTS");
            put(under, sizeof under, tg.points > was ? "A NEW BEST" : "BEST ");
            num(t, top);
            if (tg.points <= was) put(under, sizeof under, t);
            beep(65, 420);
            game_over(line, under, tg.points > was);
        } else if (ev & TEV_CRASH) { beep(65, 420); say("HIT", ""); }
        else if (ev & TEV_DOOR) beep(131, 260);
        else if (ev & TEV_BOOM) beep(104, 130);
        else if (ev & TEV_AIR) beep(988, 120);
        else if (ev & TEV_PEARL) beep(587u + 59u * tg.streak, 45);
        else if (ev & TEV_KNOCK) beep(175, 60);
        else if (ev & TEV_LOW) { beep(440, 60); if (tg.air > TR_LOW - 1.1f) say("LOW AIR", ""); }
        else if (ev & TEV_SHOT) beep(622, 30);
    }
}

static void trench_knob(int k, int32_t d, int fast)      /* K4: how fast it sinks; the others steer */
{
    if (k == 3) {
        int32_t was = tg.gear;
        tg.gear = (uint8_t)clamp(was + (d > 0 ? 1 : -1), 0, 2);
        if (tg.gear != was) beep(tg.gear > was ? 330 : 247, 40);
    } else
        tr_steer(&tg, 7.0f * (float)d * (fast ? 1.6f : 1.0f));
}

static void trench_changes(void)
{
    uint32_t now = plat_ms();
    if (!t_force && now - t_drawn < 33u)
        return;
    t_force = 0;
    t_drawn = now;
    dirty(0, 0, 240, t_demo ? DEMO_H : 240);
}

static void trench_scene(void)
{
    static const uint16_t SUB[12] = {0x0CC, 0x030, 0x078, 0x3FF, 0x2FD, 0x0FC, 0x0FC, 0x0FC, 0x0FC, 0x0FC, 0x078, 0x030};
    static const uint16_t MINE[8] = {0x18, 0x5A, 0x3C, 0xFF, 0xFF, 0x3C, 0x5A, 0x18};
    static const uint16_t JELLY[2][8] = {{0x3C, 0x7E, 0xFF, 0xFF, 0x5A, 0x5A, 0x24, 0x24}, {0x3C, 0x7E, 0xFF, 0xFF, 0x5A, 0xA5, 0x81, 0x42}};
    static const uint16_t PEARL[4] = {0x6, 0xF, 0xF, 0x6};
    static const uint16_t BUBBLE[8] = {0x3C, 0x42, 0x99, 0xB1, 0xA1, 0x81, 0x42, 0x3C};
    int32_t h = t_demo ? DEMO_H : 240, top = (int32_t)tg.top, r, i, dark = top / 60;
    uint32_t now = t_drawn;
    uint16_t sea, rock, edge;
    char t[8];
    if (dark > 60) dark = 60;                            /* darker as it goes down */
    sea = RGB(10, 78 - dark, 118 - dark);
    rock = RGB(88 - dark / 2, 62 - dark / 2, 70 - dark / 3);
    edge = RGB(150 - dark / 2, 108 - dark / 2, 96 - dark / 3);
    bar(0, 0, 240, h, sea);
    for (r = top / TR_ROW; r * TR_ROW < top + h; r++) {
        int32_t y = r * TR_ROW - top, l = tg.wl[r % TR_NROW], w = tg.wr[r % TR_NROW];
        bar(0, y, l - 3, TR_ROW, rock);
        bar(l - 3, y, 3, TR_ROW, edge);
        bar(w, y, 3, TR_ROW, edge);
        bar(w + 3, y, 237 - w, TR_ROW, rock);
        if (tg.ir[r % TR_NROW]) {                        /* an island */
            int32_t a = tg.il[r % TR_NROW], q = tg.ir[r % TR_NROW];
            bar(a, y, q - a, TR_ROW, edge);
            if (q - a > 6) bar(a + 3, y, q - a - 6, TR_ROW, rock);
        }
    }
    for (i = 0; i < TR_NOBJ; i++) {
        const ob_t *o = &tg.o[i];
        int32_t x = (int32_t)o->x, y = (int32_t)o->y - top;
        if (o->kind == OB_NONE || y > h + 10) continue;
        if (o->kind == OB_DOOR) {
            int32_t row = tr_row(o->y) % TR_NROW, l = tg.wl[row], w = tg.wr[row] - l;
            bar(l, y - 7, w, 14, o->hp == 3 ? RGB(190, 190, 175) : o->hp == 2 ? RGB(205, 140, 90) : RGB(220, 85, 60));
            for (int32_t q = l + 14; q < l + w - 2; q += 16) bar(q, y - 7, 2, 14, rock);
        } else if (o->kind == OB_MINE) sprite(x - 8, y - 8, 2, MINE, 8, 8, 0, RGB(235, 75, 70));
        else if (o->kind == OB_JELLY) sprite(x - 8, y - 8, 2, JELLY[now / 260u & 1u], 8, 8, 0, RGB(235, 130, 220));
        else if (o->kind == OB_PEARL) {
            sprite(x - 4, y - 4, 2, PEARL, 4, 4, 0, RGB(240, 232, 250));
            bar(x - 2, y - 2, 2, 2, RGB(255, 170, 215));
        } else sprite(x - 8, y - 8, 2, BUBBLE, 8, 8, 0, RGB(190, 245, 255));
    }
    for (i = 0; i < TR_NSHOT; i++)
        if (tg.s[i].on) bar((int32_t)tg.s[i].x - 1, (int32_t)tg.s[i].y - top - 5, 3, 9, RGB(255, 240, 150));
    if (tg.safe <= 0.0f || now / 90u & 1u) {             /* the submarine, its light ahead; it blinks while it is safe */
        int32_t x = (int32_t)tg.x, y = (int32_t)TR_SY;
        sprite(x - 10, y - 12, 2, SUB, 10, 12, 0, RGB(255, 205, 60));
        bar(x - 2, y + 2, 4, 4, RGB(60, 90, 120));
        bar(x - 3, y + 11, 6, 3, C_WHITE);
    }
    if (!t_demo) {                                       /* points, hulls, and the air along the foot */
        int32_t w = (int32_t)(tg.air / TR_AIR * 174.0f);
        int low = tg.air < TR_LOW, lit = !low || now / 200u & 1u;
        uint16_t ink = low ? RGB(255, 70, 60) : tg.air < TR_AIR * 0.6f ? RGB(250, 205, 70) : RGB(90, 220, 200);
        num(t, tg.points);
        bar(0, 0, 240, 22, C_BLACK);
        blocks(8, 4, 3, t, C_WHITE);
        if (tg.streak > 1u) {                            /* pearls in a row */
            num(t, tg.streak);
            sprite(112, 7, 2, PEARL, 4, 4, 0, RGB(240, 232, 250));
            blocks(124, 6, 2, t, RGB(255, 170, 215));
        }
        for (i = 0; i < tg.hulls; i++) bar(224 - i * 14, 6, 10, 10, RGB(255, 205, 60));
        bar(0, 216, 240, 24, C_BLACK);                   /* the air: a tank that empties, and flashes when it is low */
        blocks(6, 221, 3, "AIR", lit ? ink : GREY);
        bar(52, 219, 182, 18, lit ? ink : GREY);
        bar(54, 221, 178, 14, C_BLACK);
        bar(56, 223, 174, 10, RGB(34, 38, 48));
        bar(56, 223, w, 10, ink);
        for (i = 1; i < 6; i++) bar(56 + i * 29, 223, 2, 10, C_BLACK);
        if (low && lit) {
            bar(62, 194, 116, 18, C_BLACK);
            centred(120, 198, 2, "FIND A BUBBLE", C_WHITE);
        }
    }
}

#ifdef PLAT_HOST
static int trench_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)tg.points;
    else if (!strcmp(what, "hulls")) *got = tg.hulls;
    else if (!strcmp(what, "air")) *got = (int)tg.air;
    else if (!strcmp(what, "gear")) *got = tg.gear;
    else if (!strcmp(what, "subx")) *got = (int)(tg.x + 0.5f);
    else if (!strcmp(what, "shots")) *got = tg.s[0].on + tg.s[1].on + tg.s[2].on;
    else return 0;
    return 1;
}
#endif

static const cart_t TRENCH_CART = {
    "TRENCH", RGB(110, 215, 245),
    {{"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"HULLS", 2, 0, {"3", "5"}}},
    trench_start, trench_step, trench_knob, trench_changes, trench_scene, CART_EXPECT(trench_expect), 0};
