/* SPDX-License-Identifier: GPL-3.0-or-later
 * CRICKET: the controls, the drawing and the sound; the rules are in cricket_rules.h. Each player has a half of the screen:
 * from behind the bat, and once the ball is hit, the whole field from above. (ft_bar and ft_egg, which draw within a half,
 * are FOOTY's.) */
#include "cricket_rules.h"

enum { KTO_VERSUS, KTO_LEVEL, KTO_BALLS };
static over_t kt;
static uint8_t kt_demo, kt_force, kt_did[2];
static float kt_owed;
static uint32_t kt_drawn, kt_hum, kt_swung[2];
static const uint16_t KT_INK[2] = {C_CY, C_OR};
static const char *const KT_NAME[KTB_KINDS] = {"FAST", "MEDIUM", "SWING", "OFF SPIN", "LEG SPIN"};
#define KT_HOR 100
#define KT_LENS 150.0f
#define KT_EYE 2.4f
#define KT_BACK 5.0f                     /* metres behind the bat */

static void cricket_start(int demo)
{
    static const uint8_t OF[3] = {6, 12, 18};
    kt_demo = (uint8_t)demo;
    kt_owed = 0.0f;
    kt_force = 1;
    kt_hum = 0;
    kt_did[0] = kt_did[1] = 0;
    if (demo) kt_new(&kt, 1, 1, 1, 12, seed());
    else kt_new(&kt, 0, !opt(KTO_VERSUS), opt(KTO_LEVEL), OF[opt(KTO_BALLS)], seed());
}

static void cricket_event(int s, uint32_t ev)
{
    const bats_t *p = &kt.p[s];
    int me = !p->cpu;
    if (kt_demo) return;
    if (ev & KTV_HIT) beep(ev & KTV_SWEET ? 1568 : p->power > KT_RED ? 415 : 988, 55);
    if (ev & KTV_SIX) { note(s ? 13184u : 10465u, 2); if (me) say("SIX", ""); }
    else if (ev & KTV_FOUR) { note(s ? 9878u : 7840u, 2); if (me) say("FOUR", ""); }
    else if (ev & KTV_OUT) { beep(98, 380); if (me) say(p->how == KTR_BOWLED ? "BOWLED" : "CAUGHT", ""); }
    else if (ev & KTV_RUNS) beep(s ? 784 : 659, 70);
}

static void cricket_over(void)
{
    static char under[28];
    char t[8];
    int a = kt.p[0].runs, b = kt.p[1].runs, two = opt(KTO_VERSUS);
    under[0] = 0;
    num(under, (uint32_t)a);
    put(under, sizeof under, " TO ");
    num(t, (uint32_t)b);
    put(under, sizeof under, t);
    put(under, sizeof under, " RUNS");
    game_over(a == b ? "A DRAW" : two ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, two || a > b);
}

static void cricket_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms(), by[2];
    if (!kt_demo) {                      /* either key of a pair; alone, any of the four */
        int two = opt(KTO_VERSUS);
        kt.p[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) kt.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
        for (int s = 0; s <= two; s++)
            if (!kt.p[s].swung && kt.p[s].hold > 0.0f && now - kt_hum > 60u) {   /* the power, rising */
                float w = u_clamp(kt.p[s].hold / KT_FULL, 0.0f, 1.0f);
                kt_hum = now;
                beep(w > KT_RED ? 140u : (s ? 260u : 200u) + (uint32_t)(w * 420.0f), 22);
            }
    }
    for (kt_owed += dt; kt_owed >= STEP; kt_owed -= STEP) {
        uint32_t ev = kt_step(&kt, by);
        for (int s = 0; s < 2; s++) {
            if (kt.p[s].swung && kt.p[s].hold > 0.0f && !kt_did[s]) { kt_did[s] = 1; kt_swung[s] = now; }
            if (!kt.p[s].swung) kt_did[s] = 0;
            if (by[s]) cricket_event(s, by[s]);
        }
        if (ev & KTV_END) { if (kt_demo) { cricket_start(1); return; } cricket_over(); }
        else if (!kt_demo && (ev & KTV_BOWL)) beep(330, 40);
        else if (!kt_demo && (ev & KTV_BOUNCE)) beep(147, 30);
    }
}

static void cricket_knob(int k, int32_t d, int fast)     /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(KTO_VERSUS) && k != KNOB_SEL && k != 0) return;
    kt_turn(&kt, opt(KTO_VERSUS) && k == 0, (int)(fast ? d * 2 : d));
}

static void cricket_changes(void)
{
    uint32_t now = plat_ms();
    if (!kt_force && now - kt_drawn < 33u) return;
    kt_force = 0;
    kt_drawn = now;
    dirty(0, 0, 240, kt_demo ? DEMO_H : 240);
}

static void kt_see(int32_t cx, float side, float out, float up, int32_t *x, int32_t *y)
{
    float q = KT_LENS / (out + KT_BACK);
    *x = cx + (int32_t)(side * q + 500.5f) - 500;
    *y = KT_HOR + (int32_t)((KT_EYE - up) * q + 500.5f) - 500;
}

static void kt_wicket(int32_t cx, float out, int flat)   /* three stumps; flat: they fly */
{
    float q = KT_LENS / (out + KT_BACK);
    int32_t w = q > 24.0f ? 3 : 1, h = (int32_t)(0.74f * q), x, y;
    for (int i = -1; i <= 1; i++) {
        kt_see(cx, 0.125f * (float)i, out, 0.0f, &x, &y);
        if (flat) { ft_bar(x - 1 + i * 7, y - h + 4 + (i ? 4 : 0), w, h / 2, RGB(236, 200, 130)); ft_bar(x - 1 + i * 4, y - h / 2, w, h / 2, RGB(236, 200, 130)); }
        else ft_bar(x - w / 2, y - h, w, h, RGB(236, 200, 130));
    }
    if (!flat) { kt_see(cx, -0.16f, out, 0.0f, &x, &y); ft_bar(x, y - h - 1, (int32_t)(0.34f * q), w > 1 ? 2 : 1, C_WHITE); }
}

static void kt_bowler(int32_t cx)        /* a dingo in white; far off, so everything is in metres */
{
    static const float STEPS[KTB_KINDS] = {5.6f, 3.8f, 4.2f, 1.9f, 1.9f};
    float to = kt.st == KTK_RUN ? kt.t : 0.0f, out = KT_PITCH + 0.6f + to * STEPS[kt.kind], q, side = 0.55f;
    int32_t x, y, run = (int32_t)(kt_drawn / (kt.kind == KTB_FAST ? 75u : kt.kind < KTB_OFF ? 100u : 170u)) & 1, u;
    q = KT_LENS / (out + KT_BACK) * 1.35f;               /* (a little larger than life) */
    kt_see(cx, side, out, 0.0f, &x, &y);
    u = (int32_t)(q * 0.28f);
    if (u < 2) u = 2;
#define KT_P(sx, sy, w, h, c) ft_bar(x + (int32_t)((sx) * q), y - (int32_t)((sy) * q), (int32_t)((w) * q) + 1, (int32_t)((h) * q) + 1, c)
    ft_egg(x, y, u, 1, RGB(120, 104, 70));
    if (kt.st == KTK_RUN) { KT_P(-0.22f, run ? 0.75f : 0.62f, 0.16f, 0.6f, RGB(214, 218, 226)); KT_P(0.06f, run ? 0.62f : 0.75f, 0.16f, 0.6f, RGB(214, 218, 226)); }
    else { KT_P(-0.26f, 0.75f, 0.16f, 0.74f, RGB(214, 218, 226)); KT_P(0.12f, 0.75f, 0.16f, 0.6f, RGB(214, 218, 226)); }
    KT_P(-0.26f, 1.32f, 0.52f, 0.6f, C_WHITE);
    KT_P(-0.20f, 1.74f, 0.40f, 0.42f, RGB(226, 146, 72));        /* its head and ears */
    KT_P(-0.22f, 1.92f, 0.12f, 0.2f, RGB(226, 146, 72));
    KT_P(0.10f, 1.92f, 0.12f, 0.2f, RGB(226, 146, 72));
    KT_P(-0.08f, 1.50f, 0.16f, 0.16f, C_WHITE);
    KT_P(0.26f, run ? 1.25f : 1.05f, 0.12f, 0.4f, RGB(226, 146, 72));
    if (kt.st == KTK_RUN && kt.t < 0.22f) { KT_P(-0.40f, 2.25f, 0.14f, 1.0f, RGB(226, 146, 72)); KT_P(-0.40f, 2.40f, 0.16f, 0.16f, RGB(214, 40, 44)); }       /* over goes the arm */
    else if (kt.st == KTK_RUN) { KT_P(-0.40f, run ? 1.05f : 1.25f, 0.12f, 0.4f, RGB(226, 146, 72)); KT_P(-0.42f, run ? 0.72f : 0.92f, 0.14f, 0.14f, RGB(214, 40, 44)); }
    else KT_P(-0.16f, 0.95f, 0.5f, 0.12f, RGB(226, 146, 72));
#undef KT_P
}

static void kt_batter(int s, int32_t x, int32_t y)       /* from behind: a kangaroo, a crocodile */
{
    const bats_t *p = &kt.p[s];
    uint16_t fur = s ? RGB(92, 158, 74) : RGB(190, 128, 82), dark = s ? RGB(60, 112, 52) : RGB(140, 88, 54), ink = KT_INK[s];
    float w = p->swung ? 0.0f : u_clamp(p->hold / KT_FULL, 0.0f, 1.0f), a = 160.0f - 135.0f * (w > 0.0f ? u_clamp(w * 4.0f, 0.0f, 1.0f) : 0.0f) - 25.0f * w, q;
    uint32_t since = kt_drawn - kt_swung[s];
    int32_t bx, by, dy = !p->swung && w <= 0.0f ? (int32_t)(kt_drawn / 260u) & 1 : 0;
    if (p->swung && p->hold > 0.0f) { q = u_clamp((float)since / 130.0f, 0.0f, 1.0f); a = 20.0f + (170.0f + 60.0f) * q; }         /* down, through, and up on the other side */
    ft_egg(x + 2, y + 1, 15, 3, RGB(150, 130, 88));
    if (s) for (int i = 0; i < 7; i++) ft_bar(x - 12 - i * 3, y - 8 + i, 5, 7 - i, i & 1 ? dark : fur);         /* its tail */
    else for (int i = 0; i < 6; i++) ft_bar(x - 10 - i * 3, y - 9 + i, 5, 6 - i / 2, dark);
    ft_bar(x - 9, y - 16, 7, 16, C_WHITE);               /* the pads */
    ft_bar(x + 3, y - 16, 7, 16, C_WHITE);
    ft_bar(x - 9, y - 11, 7, 1, GREY); ft_bar(x - 9, y - 6, 7, 1, GREY); ft_bar(x + 3, y - 11, 7, 1, GREY); ft_bar(x + 3, y - 6, 7, 1, GREY);
    ft_egg(x, y - 27 + dy, 11, 13, fur);
    ft_egg(x, y - 28 + dy, 10, 10, ink);
    if (s) for (int i = 0; i < 4; i++) ft_bar(x - 1, y - 38 + i * 6 + dy, 3, 3, dark);
    if (s) { ft_egg(x, y - 45 + dy, 8, 7, fur); ft_bar(x - 7, y - 54 + dy, 4, 4, fur); ft_bar(x + 4, y - 54 + dy, 4, 4, fur); }
    else { ft_bar(x - 7, y - 63 + dy, 4, 13, fur); ft_bar(x + 3, y - 63 + dy, 4, 13, fur); ft_bar(x - 6, y - 61 + dy, 1, 9, dark); ft_bar(x + 5, y - 61 + dy, 1, 9, dark); ft_egg(x, y - 45 + dy, 7, 7, fur); }
    ft_egg(x, y - 48 + dy, 8, 5, ink);                   /* the helmet */
    ft_bar(x - 8, y - 45 + dy, 17, 2, s ? RGB(160, 76, 20) : RGB(20, 104, 124));
    bx = x + 11;
    by = y - 27 + dy;
    ft_bar(x + 5, y - 33 + dy, 8, 5, fur);               /* its arms, the bat */
    for (int o = 1; o >= 0; o--)
        for (int i = 0; i < 9; i++) {
            float l = 2.0f + 3.0f * (float)i;
            int32_t r = i < 3 ? 1 : 2;
            ft_egg(bx + (int32_t)(dr_sin(a) * l + 100.5f) - 100, by - (int32_t)(dr_cos(a) * l + 100.5f) + 100, r + o, r + o, o ? RGB(80, 54, 30) : i < 3 ? RGB(60, 60, 74) : RGB(240, 206, 140));
        }
    ft_egg(bx, by, 3, 3, C_WHITE);
}

static void kt_oval(int32_t cx, int32_t cy, float qx, float qy)  /* the ground: the rope around it, the pitch */
{
    int32_t a = (int32_t)(KT_ROPE * qx), b = (int32_t)(KT_ROPE * qy);
    ft_egg(cx, cy, a + 1, b + 1, C_WHITE);
    ft_egg(cx, cy, a, b, RGB(84, 160, 70));
    ft_egg(cx, cy, a * 5 / 9, b * 5 / 9, RGB(94, 172, 78));
    ft_bar(cx - (qx > 0.6f ? 3 : 1), cy - (int32_t)(20.0f * qy), qx > 0.6f ? 7 : 3, (int32_t)(20.0f * qy), RGB(216, 188, 130));
}

static void kt_map(int s, int32_t cx)    /* where they stand, and where it is meant to go */
{
    const bats_t *p = &kt.p[s];
    int32_t cy = 70;
    ft_bar(cx - 27, 23, 55, 54, C_BLACK);
    ft_l = cx - 26; ft_r = cx + 27;
    kt_oval(cx, cy, 0.37f, 0.66f);
    ft_l = s * 120 + (s ? 1 : 0); ft_r = s * 120 + (s ? 120 : 119);
    if (!p->cpu) for (int i = 2; i < 27; i++) ft_bar(cx + (int32_t)(dr_sin(p->a) * (float)i * 0.92f + 50.5f) - 51, cy - (int32_t)(dr_cos(p->a) * (float)i * 1.65f + 0.5f) - 1, 2, 2, KT_INK[s]);
    for (int i = 0; i < kt.men; i++) {
        int32_t x = cx + (int32_t)(dr_sin(kt.ma[i]) * kt.mr[i] * 0.37f + 50.5f) - 50, y = cy - (int32_t)(dr_cos(kt.ma[i]) * kt.mr[i] * 0.66f);
        ft_bar(x - 2, y - 2, 5, 5, C_BLACK);
        ft_bar(x - 1, y - 1, 3, 3, RGB(255, 236, 120));
    }
    ft_bar(cx - 1, cy - 1, 3, 3, C_WHITE);
}

static void kt_bat_view(int s)
{
    static const uint16_t HAT[6] = {RGB(214, 90, 90), RGB(90, 160, 214), RGB(232, 196, 90), RGB(130, 190, 110), RGB(226, 226, 232), RGB(190, 120, 200)};
    static const uint8_t AT[9] = {0, 3, 7, 13, 22, 36, 58, 90, 140};
    const bats_t *p = &kt.p[s];
    int32_t x0 = s * 120, cx = x0 + 60, x, y, z, gy = KT_HOR + 7, r;
    float t = kt.st == KTK_BALL || kt.st == KTK_SHOW ? kt.t : 0.0f, side = 0.0f, out = 99.0f, up = 0.0f;
    int ball = kt.st == KTK_BALL && !p->hit;
    ft_bar(x0, 0, 120, 80, RGB(120, 190, 236));
    if (!kt_demo) kt_map(s, cx);                         /* (the stand hides its lower part) */
    ft_bar(x0, 74, 120, gy - 74, RGB(72, 74, 104));      /* the stand */
    ft_bar(x0, 71, 120, 4, RGB(226, 228, 234));
    for (int i = 0; i < 60; i++) {
        x = x0 + 2 + i % 15 * 8 + (i / 15 & 1) * 4;
        y = 80 + i / 15 * 6;
        ft_bar(x, y, 4, 3, HAT[(i * 5 + i / 15) % 6]);
        ft_bar(x + 1, y - 2, 2, 2, i % 3 ? RGB(232, 186, 150) : RGB(150, 100, 70));
    }
    ft_bar(x0, gy - 4, 120, 4, C_WHITE);
    for (z = 0; z < 8; z++) ft_bar(x0, gy + AT[z], 120, AT[z + 1] - AT[z], z & 1 ? RGB(80, 156, 68) : RGB(92, 170, 76));
    {                                                    /* the pitch, widening towards us */
        int32_t a, b, c, d;
        kt_see(cx, 1.35f, KT_PITCH + 1.5f, 0.0f, &a, &b);
        kt_see(cx, 1.35f, -1.6f, 0.0f, &c, &d);
        for (y = b; y < 240; y++) { x = a - cx + (c - a) * (y - b) / (d - b); ft_bar(cx - x, y, 2 * x + 1, 1, RGB(214, 186, 128)); }
        for (int i = 0; i < 14; i++) ft_bar(cx - 14 + (i * 13) % 30, 134 + (i * 29) % 70, 3, 1, RGB(190, 160, 104));
        kt_see(cx, 1.3f, 0.35f, 0.0f, &a, &b);
        ft_bar(2 * cx - a, b, 2 * (a - cx), 2, C_WHITE);
        kt_see(cx, 1.3f, KT_PITCH, 0.0f, &a, &b);
        ft_bar(2 * cx - a, b, 2 * (a - cx), 1, C_WHITE);
    }
    kt_see(cx, -1.15f, KT_PITCH + 0.8f, 0.0f, &x, &y);   /* the umpire */
    ft_bar(x - 2, y - 13, 5, 10, C_WHITE); ft_bar(x - 2, y - 4, 5, 4, RGB(40, 40, 50)); ft_bar(x - 1, y - 16, 3, 3, RGB(232, 186, 150)); ft_bar(x - 3, y - 17, 7, 2, C_WHITE);
    kt_wicket(cx, KT_PITCH + 0.8f, 0);
    kt_bowler(cx);
    if (ball) kt_ball(&kt, t, &side, &out, &up);
    if (ball && out <= 0.0f) kt_batter(s, cx - 19, 172);
    if (ball && out > -2.2f) {
        int near = kt.level == 0 && !p->swung && u_abs(kt.len - t) < 0.10f;      /* EASY: it flashes when it is time */
        kt_see(cx, side, out, 0.0f, &x, &y);
        r = (int32_t)(28.0f / (out + KT_BACK));
        if (r < 2) r = 2;
        ft_egg(x, y, r, 1, RGB(150, 124, 78));
        kt_see(cx, side, out, up, &x, &y);
        ft_egg(x, y, r + 1, r + 1, near ? C_WHITE : RGB(84, 10, 16));
        ft_egg(x, y, r, r, near ? RGB(255, 236, 90) : RGB(222, 40, 46));
        if (r > 2) ft_bar(x - r + 1, y, 2 * r - 1, 1, C_WHITE);
    }
    if (!(ball && out <= 0.0f)) kt_batter(s, cx - 19, 172);
    kt_wicket(cx, -0.8f, p->how == KTR_BOWLED);
    if (!p->swung && !p->cpu && !kt_demo)                /* which way */
        for (int i = 4; i < 10; i++) ft_bar(cx + (int32_t)(dr_sin(p->a) * (float)i * 6.5f + 100.5f) - 101, 168 - (int32_t)(dr_cos(p->a) * (float)i * 5.0f), 3, 3, i & 1 ? C_WHITE : KT_INK[s]);
}

static void kt_man(int32_t x, int32_t y, int run)
{
    ft_bar(x - 2, y + 4, 6, 2, RGB(60, 120, 52));
    ft_bar(x - 2, y + 2 - (run && kt_drawn / 80u & 1u), 2, 3, RGB(200, 204, 214));
    ft_bar(x + 1, y + 1 + (run && kt_drawn / 80u & 1u), 2, 3, RGB(200, 204, 214));
    ft_bar(x - 2, y - 3, 5, 5, C_WHITE);
    ft_bar(x - 1, y - 6, 3, 3, RGB(232, 186, 150));
    ft_bar(x - 2, y - 7, 5, 2, RGB(255, 236, 120));
}

static void kt_field_view(int s)         /* the whole ground: watch it go */
{
    const bats_t *p = &kt.p[s];
    const float qx = 0.90f, qy = 2.05f;
    int32_t x0 = s * 120, cx = x0 + 60, cy = 196, x, y;
    float q = u_clamp(p->t / (p->len * 0.92f), 0.0f, 1.0f), r, h = 0.0f, sx, sy;
    ft_bar(x0, 0, 120, 240, RGB(56, 58, 88));
    for (int i = 0; i < 90; i++) ft_bar(x0 + (i * 37) % 118, 26 + (i * i * 7 + i * 13) % 150, 3, 3, i % 3 ? RGB(110, 100, 130) : i % 2 ? RGB(190, 90, 90) : RGB(90, 140, 190));
    kt_oval(cx, cy, qx, qy);
    if (p->air) {
        float land = p->stop > p->far + 0.5f ? 0.62f : 1.0f;     /* it may roll on */
        if (q < land) { float u = q / land; r = p->far * u; h = 4.0f * u * (1.0f - u); }
        else r = p->far + (p->stop - p->far) * (q - land) / (1.0f - land);
    } else r = p->stop * q * (2.0f - q);
    sx = dr_sin(p->dir); sy = dr_cos(p->dir);
    for (int i = 0; i < kt.men; i++) {
        float mx = dr_sin(kt.ma[i]) * kt.mr[i], my = dr_cos(kt.ma[i]) * kt.mr[i];
        int run = i == p->man && q < 1.0f;
        if (i == p->man) { float u = q * 1.15f; if (u > 1.0f) u = 1.0f; mx += (sx * p->stop - mx) * u; my += (sy * p->stop - my) * u; }
        kt_man(cx + (int32_t)(mx * qx + 100.5f) - 100, cy - (int32_t)(my * qy), run);
    }
    for (int i = 0; i < 2; i++) {                        /* they run */
        float u = p->last > 0 && p->last < 4 ? q * (float)p->last : 0.0f;
        while (u > 2.0f) u -= 2.0f;
        if (u > 1.0f) u = 2.0f - u;
        if (i) u = 1.0f - u;
        ft_bar(cx - 4 + i * 7, cy - 4 - (int32_t)(u * 34.0f), 3, 6, KT_INK[s]);
        ft_bar(cx - 4 + i * 7, cy - 6 - (int32_t)(u * 34.0f), 3, 2, C_WHITE);
    }
    for (int i = 1; i < 12; i++) {                       /* its trail */
        float u = r * (float)i / 12.0f;
        ft_bar(cx + (int32_t)(sx * u * qx + 100.5f) - 101, cy - (int32_t)(sy * u * qy) - 1, 2, 2, p->air ? RGB(255, 236, 120) : RGB(210, 236, 200));
    }
    x = cx + (int32_t)(sx * r * qx + 100.5f) - 100;
    y = cy - (int32_t)(sy * r * qy);
    ft_egg(x, y, 2, 1, RGB(40, 84, 36));
    y -= (int32_t)(h * 22.0f);
    if (y < 28) y = 28;
    if (x < ft_l + 4) x = ft_l + 4;
    if (x > ft_r - 5) x = ft_r - 5;
    ft_egg(x, y, 3 + (int32_t)(h * 2.0f), 3 + (int32_t)(h * 2.0f), RGB(84, 10, 16));
    ft_egg(x, y, 2 + (int32_t)(h * 2.0f), 2 + (int32_t)(h * 2.0f), RGB(230, 44, 50));
}

static void kt_half(int s)
{
    const bats_t *p = &kt.p[s];
    int32_t x0 = s * 120, cx = x0 + 60, x, z;
    char t[16];
    ft_l = x0 + (s ? 1 : 0);
    ft_r = x0 + (s ? 120 : 119);
    if (p->hit && p->t > 0.22f && !kt_demo) kt_field_view(s);
    else kt_bat_view(s);
    if (kt_demo) return;
    if (!p->swung) {                                     /* the power: green stays on the grass, amber flies, red is a slog */
        float w = u_clamp(p->hold / KT_FULL, 0.0f, 1.0f);
        x = s ? 229 : 3;
        bar(x, 140, 8, 72, C_BLACK);
        bar(x + 1, 211 - (int32_t)(KT_LOFT * 70.0f), 6, (int32_t)(KT_LOFT * 70.0f), RGB(30, 84, 40));
        bar(x + 1, 211 - (int32_t)(KT_RED * 70.0f), 6, (int32_t)((KT_RED - KT_LOFT) * 70.0f) + 1, RGB(116, 88, 24));
        bar(x + 1, 141, 6, (int32_t)((1.0f - KT_RED) * 70.0f), RGB(128, 34, 34));
        z = (int32_t)(w * 70.0f);
        bar(x + 1, 211 - z, 6, z, w > KT_RED ? RGB(255, 60, 50) : w > KT_LOFT ? RGB(255, 214, 80) : RGB(110, 240, 130));
    }
    if (p->told) {
        const char *w = p->how == KTR_SIX ? "SIX" : p->how == KTR_FOUR ? "FOUR" : p->last < 0 ? "OUT" : "NO RUN", *u = "";
        uint16_t c = p->how == KTR_SIX ? RGB(255, 226, 90) : p->how == KTR_FOUR ? RGB(150, 240, 160) : p->last < 0 ? RGB(255, 100, 84) : p->last ? C_WHITE : GREY;
        if (p->last > 0 && p->last < 4) { num(t, (uint32_t)p->last); put(t, sizeof t, p->last == 1 ? " RUN" : " RUNS"); w = t; }
        if (p->how == KTR_BOWLED) u = "BOWLED - 5";
        else if (p->how == KTR_CAUGHT) u = "CAUGHT - 5";
        else if (!p->hit) u = p->hold <= 0.0f ? "LEFT IT" : p->late < 0.0f ? "TOO EARLY" : "TOO LATE";
        else if (u_abs(p->late) < kt_window(&kt) * 0.3f) u = "WELL TIMED";
        else u = p->late < 0.0f ? "EARLY" : "LATE";
        bar(cx - 50, 128, 100, 38, C_BLACK);
        centred(cx, 133, 3, w, c);
        centred(cx, 153, 2, u, KT_INK[s]);
    }
}

static void cricket_scene(void)
{
    char t[24], q[8];
    kt_half(0);
    kt_half(1);
    bar(119, 0, 2, 240, C_BLACK);
    if (kt_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, (uint32_t)kt.p[s].runs);
        blocks(s ? 236 - blocks_w(t, 3) : 6, 4, 3, t, KT_INK[s]);
    }
    num(t, (uint32_t)kt.n);
    put(t, sizeof t, " OF ");
    num(q, (uint32_t)kt.of);
    put(t, sizeof t, q);
    centred(120, 6, 2, t, C_WHITE);
    bar(0, 218, 240, 22, C_BLACK);
    if (kt.st == KTK_SHOW || (kt.st == KTK_BALL && kt.t > kt.len)) centred(120, 224, 2, KT_NAME[kt.kind], C_WHITE);       /* what kind of a ball that was */
    else if (kt.n < 3) centred(120, 224, 2, kt.n == 1 ? opt(KTO_VERSUS) ? "SEL AND K1 AIM FOR A GAP" : "KNOB: AIM FOR A GAP" : "HOLD - LET GO TO HIT", RGB(255, 226, 110));
}

#ifdef PLAT_HOST
static int cricket_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = kt.st;
    else if (!strcmp(what, "n")) *got = kt.n;
    else if (!strcmp(what, "aim0")) *got = (int)kt.p[0].a + 100;
    else if (!strcmp(what, "aim1")) *got = (int)kt.p[1].a + 100;
    else if (!strcmp(what, "swung0")) *got = kt.p[0].swung;
    else if (!strcmp(what, "swung1")) *got = kt.p[1].swung;
    else if (!strcmp(what, "runs0")) *got = kt.p[0].runs;
    else if (!strcmp(what, "runs1")) *got = kt.p[1].runs;
    else return 0;
    return 1;
}
#endif

static const cart_t CRICKET_CART = {
    "CRICKET", RGB(130, 230, 140),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"BALLS", 3, 1, {"6", "12", "18"}}},
    cricket_start, cricket_step, cricket_knob, cricket_changes, cricket_scene, CART_EXPECT(cricket_expect), 0};
