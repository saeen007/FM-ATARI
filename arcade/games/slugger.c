/* SPDX-License-Identifier: GPL-3.0-or-later
 * SLUGGER: the controls, the drawing and the sound; the rules are in slugger_rules.h.
 * A knob aims; a key is held for power and let go to swing. Each player has a half of the screen, seen from above. */
#include "slugger_rules.h"

enum { SG_VERSUS, SG_LEVEL, SG_PITCHES };
static park_t pk;
static uint8_t sg_demo, sg_force;
static float sg_owed;
static uint32_t sg_drawn, sg_hum;
static const char *const SG_NAME[BSP_KINDS] = {"FAST", "PLAIN", "SLOW", "CURVE", "CHANGE", "SNAKE", "HEAVY"};
static const uint16_t SG_INK[2] = {RGB(70, 220, 235), RGB(255, 150, 50)};

static void slugger_start(int demo)
{
    static const uint8_t OF[3] = {5, 10, 15};
    sg_demo = (uint8_t)demo;
    sg_owed = 0.0f;
    sg_force = 1;
    sg_hum = 0;
    if (demo) sg_new(&pk, 1, 1, 1, 10, seed());
    else sg_new(&pk, 0, !opt(SG_VERSUS), opt(SG_LEVEL), OF[opt(SG_PITCHES)], seed());
}

static void slugger_event(uint32_t ev)
{
    int two = opt(SG_VERSUS);
    if (sg_demo) return;
    if (ev & SGV_END) {
        static char line[28];
        char t[8];
        int l = pk.p[0].points, r = pk.p[1].points;
        num(line, (uint32_t)l);
        put(line, sizeof line, " TO ");
        num(t, (uint32_t)r);
        put(line, sizeof line, t);
        put(line, sizeof line, " M");
        game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
    } else if (ev & SGV_RING) note(13184u, 2);
    else if (ev & SGV_HOMER) note(10465u, 2);
    else if (ev & SGV_SWEET) beep(1568, 90);
    else if (ev & SGV_WILD) beep(415, 60);
    else if (ev & SGV_HIT) beep(1047, 45);
    else if (ev & SGV_MISS) beep(98, 200);
    else if (ev & SGV_LAND) beep(147, 50);
    else if (ev & SGV_PITCH) beep(330, 40);
    else if (ev & SGV_NEW) beep(659, 60);
}

static void slugger_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms(), by[2];
    if (!sg_demo) {                      /* alone, any of the four */
        int two = opt(SG_VERSUS);
        pk.p[0].key = (k & (KEY_L1 | KEY_L2)) || (!two && (k & (KEY_R1 | KEY_R2)));
        if (two) pk.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
        for (int s = 0; s <= two; s++)
            if (pk.p[s].hold > 0.0f && now - sg_hum > 60u) {     /* the power, rising */
                float w = pk.p[s].hold / SG_FULL;
                sg_hum = now;
                beep(w > SG_BEST ? 140u : (s ? 260u : 200u) + (uint32_t)(w * 420.0f), 22);
            }
    }
    for (sg_owed += dt; sg_owed >= STEP; sg_owed -= STEP) {
        uint32_t ev = sg_step(&pk, by);
        if (ev) slugger_event(ev);
        if (sg_demo && pk.st == BSK_OVER) slugger_start(1);
    }
}

static void slugger_knob(int k, int32_t d, int fast)     /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(SG_VERSUS) && k != KNOB_SEL && k != 0) return;
    sg_turn(&pk, opt(SG_VERSUS) && k == 0, (int)(fast ? d * 2 : d));
}

static void slugger_changes(void)
{
    uint32_t now = plat_ms();
    if (!sg_force && now - sg_drawn < 33u) return;
    sg_force = 0;
    sg_drawn = now;
    dirty(0, 0, 240, sg_demo ? DEMO_H : 240);
}

static void sg_part(int32_t x, int32_t y, float a, float u, float v, int32_t r, uint16_t c)      /* a round piece, so far ahead and to the right */
{
    float hs = dr_sin(a), hc = -dr_cos(a);
    sumo_disc(x + (int32_t)(hs * u - hc * v + 100.5f) - 100, y + (int32_t)(hc * u + hs * v + 100.5f) - 100, r, c);
}

static void sg_batter(int s, int32_t x, int32_t y)       /* a wombat and an echidna, from above, side on to the plate */
{
    const bat_t *p = &pk.p[s];
    uint16_t fur = s ? RGB(120, 92, 70) : RGB(150, 118, 96), dark = s ? RGB(232, 214, 170) : RGB(112, 84, 68);
    float bat = p->hold > 0.0f ? -150.0f - u_clamp(p->hold / SG_FULL, 0.0f, 1.0f) * 55.0f : -140.0f, a = 60.0f;
    if (p->swing < 0.5f) bat = p->swing < 0.13f ? -190.0f + p->swing / 0.13f * 280.0f : 90.0f;
    if (p->hold > 0.0f) a = 45.0f;
    if (p->swing < 0.5f) a = p->swing < 0.13f ? 45.0f - p->swing * 500.0f : -20.0f;
    sumo_disc(x + 2, y + 3, 9, RGB(40, 78, 34));
    for (int pass = 0; pass < 2; pass++) {               /* the outline, then the animal */
        int o = pass ? 0 : 1;
        sg_part(x, y, a, -2.0f, 0.0f, 8 + o, pass ? fur : C_BLACK);
        if (s) for (int i = 0; i < 7; i++) sg_part(x, y, a + 100.0f + 27.0f * (float)i, 9.0f, 0.0f, 1 + o, pass ? dark : C_BLACK);     /* its spines */
        sg_part(x, y, a, 0.0f, 0.0f, 6 + o, pass ? SG_INK[s] : C_BLACK);
        sg_part(x, y, a, 7.0f, 0.0f, 4 + o, pass ? fur : C_BLACK);
        if (s) { sg_part(x, y, a, 11.0f, 0.0f, 1 + o, pass ? C_BLACK : C_BLACK); sg_part(x, y, a, 14.0f, 0.0f, 1, C_BLACK); }
        else { sg_part(x, y, a, 6.0f, 4.0f, 1 + o, pass ? dark : C_BLACK); sg_part(x, y, a, 6.0f, -4.0f, 1 + o, pass ? dark : C_BLACK); sg_part(x, y, a, 11.0f, 0.0f, 1 + o, pass ? RGB(60, 44, 40) : C_BLACK); }
    }
    for (int i = 0; i < 8; i++) sg_part(x + 5, y - 3, bat, 4.0f + 2.6f * (float)i, 0.0f, i > 4 ? 3 : 2, C_BLACK);
    for (int i = 0; i < 8; i++) sg_part(x + 5, y - 3, bat, 4.0f + 2.6f * (float)i, 0.0f, i > 4 ? 2 : 1, RGB(226, 178, 112));
}

static void sg_magpie(int32_t x, int32_t y)
{
    float w = pk.st == BSK_AIM ? u_clamp((pk.t - SG_LOOK + 0.5f) / 0.5f, 0.0f, 1.0f) : pk.st == BSK_PITCH ? 1.0f - u_clamp(pk.t * 5.0f, 0.0f, 1.0f) : 0.0f;    /* winding up, and throwing */
    sumo_disc(x, y + 2, 11, RGB(196, 142, 92));          /* the mound */
    sumo_disc(x, y, 7, C_BLACK);
    sumo_disc(x, y - 2, 4, C_WHITE);
    bar(x - 11 - (int32_t)(w * 3.0f), y - 2 - (int32_t)(w * 5.0f), 6, 6, C_BLACK);
    bar(x + 6 + (int32_t)(w * 3.0f), y - 2 - (int32_t)(w * 5.0f), 6, 6, C_BLACK);
    bar(x - 10, y - (int32_t)(w * 5.0f), 3, 2, C_WHITE);
    bar(x + 8, y - (int32_t)(w * 5.0f), 3, 2, C_WHITE);
    sumo_disc(x, y + 6, 4, C_BLACK);
    bar(x - 1, y + 9, 3, 4, RGB(190, 196, 206));
    bar(x - 3, y + 5, 2, 2, RGB(220, 90, 50));
    bar(x + 2, y + 5, 2, 2, RGB(220, 90, 50));
}

static void sg_baseball(int32_t x, int32_t y, int32_t r)
{
    sumo_disc(x, y, r + 1, RGB(30, 30, 40));
    sumo_disc(x, y, r, C_WHITE);
    if (r > 2) { bar(x - r + 1, y - 1, 1, 3, RGB(214, 60, 60)); bar(x + r - 1, y - 1, 1, 3, RGB(214, 60, 60)); }
}

#define SG_SCALE 1.16f                   /* pixels to a metre */
static void sg_half(int s, int32_t base)
{
    const bat_t *p = &pk.p[s];
    int32_t x0 = s * 120, cx = x0 + 60, l = x0 + (s ? 1 : 0), r = x0 + (s ? 120 : 119), i, x, y, z;
    char t[8];
    float u, off;
    for (i = 0; i < 12; i++) bar(l, base - 190 + i * 20, r - l, 20, i & 1 ? RGB(76, 146, 62) : RGB(86, 158, 70));        /* the grass */
    for (i = -26; i <= 26; i++) {                        /* beyond the fence: the crowd */
        x = cx + (int32_t)(dr_sin((float)i) * SG_FENCE * SG_SCALE);
        y = base - (int32_t)(dr_cos((float)i) * SG_FENCE * SG_SCALE);
        if (x < l) x = l;
        if (x > r - 3) x = r - 3;
        bar(x, base - 190, 3, y - base + 190, RGB(40, 38, 62));
        bar(x, y - 2, 3, 4, RGB(236, 206, 90));
    }
    for (i = 0; i < 24; i++) {
        static const uint16_t HAT[5] = {RGB(214, 90, 90), RGB(90, 160, 214), RGB(232, 196, 90), RGB(130, 190, 110), RGB(220, 220, 226)};
        x = l + 4 + i % 12 * 10 + i / 12 * 5;
        y = base - 172 + i / 12 * 10 - (p->how == BSR_HIT && p->down && (sg_drawn / 90u + (uint32_t)i) & 1u ? 2 : 0);
        if (x > r - 4) continue;
        bar(x - 3, y, 7, 4, HAT[(i + 2) % 5]);
        sumo_disc(x, y, 2, i % 3 ? RGB(92, 62, 44) : RGB(222, 180, 90));
    }
    for (i = 0; i < 3; i++) sumo_disc(cx, base - 34 + i * 6, 34 - i * 3, RGB(196, 142, 92));     /* the dirt, the grass inside it */
    bar(cx - 15, base - 48, 30, 30, RGB(86, 158, 70));
    for (i = 0; i < 26; i++) {                           /* the foul lines */
        z = 8 + i * 5;
        x = (int32_t)((float)z * 0.445f);
        if (x < 57) { bar(cx - x - 1, base - z, 2, 5, C_WHITE); bar(cx + x, base - z, 2, 5, C_WHITE); }
    }
    x = cx + (int32_t)(dr_sin(pk.ra) * pk.rd * SG_SCALE);        /* the ring */
    y = base - (int32_t)(dr_cos(pk.ra) * pk.rd * SG_SCALE);
    if (pk.st <= BSK_FLY) {
        int hit = p->ring && sg_drawn / 80u & 1u;
        for (z = 0; z < 2; z++)
            for (i = 0; i < 30; i++) bar(x + (int32_t)(dr_sin(12.0f * (float)i) * (SG_RING * SG_SCALE - (float)(z * 3))) - 1, y - (int32_t)(dr_cos(12.0f * (float)i) * (SG_RING * SG_SCALE - (float)(z * 3))) - 1, 3, 3, hit ? C_WHITE : z ? RGB(220, 120, 20) : RGB(255, 220, 70));
        centred(x + 1, y - 4, 2, "X2", hit ? C_WHITE : RGB(255, 230, 110));
    }
    sg_magpie(cx, base - 92);
    bar(cx - 4, base - 3, 9, 5, C_WHITE);                /* the plate */
    bar(cx - 2, base + 2, 5, 2, C_WHITE);
    if (pk.st <= BSK_PITCH && p->how == BSR_NONE && !sg_demo) {
        for (i = 2; i < 13; i++) {                       /* the aim */
            z = i * 8;
            bar(cx + (int32_t)(dr_sin(p->a) * (float)z) - 1, base - (int32_t)(dr_cos(p->a) * (float)z) - 1, 3, 3, i & 1 ? C_WHITE : SG_INK[s]);
        }
        if (p->hold > 0.0f && !opt(SG_LEVEL)) {          /* EASY: how far it would go */
            float d = sg_metres(p->hold / SG_FULL) * SG_SCALE;
            for (i = 0; i < 12; i++) bar(cx + (int32_t)(dr_sin(p->a) * d + dr_sin(30.0f * (float)i) * 6.0f) - 1, base - (int32_t)(dr_cos(p->a) * d + dr_cos(30.0f * (float)i) * 6.0f) - 1, 3, 3, SG_INK[s]);
        }
    }
    sg_batter(s, cx - 15, base);
    if (pk.st == BSK_PITCH && p->how != BSR_HIT) {         /* the pitch */
        sg_ball(&pk, &u, &off);
        if (u < 1.28f) sg_baseball(cx + (int32_t)(off * 20.0f), base - 80 + (int32_t)(u * 80.0f), 3);
    }
    if (p->how == BSR_HIT) {                              /* the hit, nearer the eye the higher it is */
        float q = p->down ? 1.0f : p->t / p->len, h = q * (1.0f - q) * 4.0f, d = p->far * q * SG_SCALE;
        x = cx + (int32_t)(dr_sin(p->dir) * d);
        y = base - (int32_t)(dr_cos(p->dir) * d);
        x = x < l + 4 ? l + 4 : x > r - 5 ? r - 5 : x;
        if (!p->down) sumo_disc(x + (int32_t)(h * 5.0f), y + (int32_t)(h * 9.0f), 3, RGB(46, 88, 40));
        sg_baseball(x, y, 3 + (int32_t)(h * 4.0f));
    }
    if (!sg_demo && pk.st <= BSK_PITCH && p->how == BSR_NONE) {    /* the power, its sweet spot */
        x = s ? 230 : 3;
        bar(x, base - 62, 7, 66, C_BLACK);
        bar(x + 1, base + 3 - (int32_t)(SG_BEST * 64.0f), 5, (int32_t)((SG_BEST - SG_SWEET) * 64.0f), RGB(60, 120, 60));
        bar(x + 1, base - 61, 5, (int32_t)((1.0f - SG_BEST) * 64.0f), RGB(110, 34, 34));
        z = (int32_t)(u_clamp(p->hold / SG_FULL, 0.0f, 1.0f) * 64.0f);
        bar(x + 1, base + 3 - z, 5, z, p->hold / SG_FULL > SG_BEST ? RGB(255, 60, 50) : p->hold / SG_FULL > SG_SWEET ? RGB(110, 240, 130) : RGB(255, 214, 80));
    }
    if (sg_demo) return;
    if (p->down) {                                       /* what it was worth */
        const char *w = p->how == BSR_MISS ? "STRIKE" : p->ring ? "IN THE RING" : p->far > SG_FENCE ? "HOME RUN" : "";
        bar(cx - 48, 112, 96, w[0] ? 38 : 22, C_BLACK);
        num(t, p->last);
        put(t, sizeof t, " M");
        if (p->how == BSR_HIT) centred(cx, 116, 3, t, p->ring ? RGB(255, 220, 70) : C_WHITE);
        if (w[0]) centred(cx, p->how == BSR_MISS ? 124 : 136, p->how == BSR_MISS ? 3 : 2, w, p->how == BSR_MISS ? RGB(255, 100, 80) : RGB(255, 220, 70));
    }
}

static void slugger_scene(void)
{
    char t[24], q[8];
    int32_t w;
    bar(0, 0, 240, 240, RGB(76, 146, 62));
    sg_half(0, sg_demo ? 168 : 204);
    sg_half(1, sg_demo ? 168 : 204);
    bar(119, 0, 2, 240, C_BLACK);
    if (sg_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, pk.p[s].points);
        put(t, sizeof t, "M");
        w = blocks_w(t, 3);
        blocks(s ? 238 - w : 2, 4, 3, t, SG_INK[s]);
    }
    num(t, pk.n);
    put(t, sizeof t, " OF ");
    num(q, pk.of);
    put(t, sizeof t, q);
    centred(120, 6, 2, t, C_WHITE);
    if (pk.st == BSK_FLY) {                               /* what kind of a pitch that was */
        w = blocks_w(SG_NAME[pk.kind], 2);
        bar(116 - w / 2, 222, w + 8, 16, C_BLACK);
        centred(120, 225, 2, SG_NAME[pk.kind], RGB(180, 190, 210));
    } else if (pk.n == 1) {
        bar(6, 24, 228, 32, C_BLACK);
        centred(120, 27, 2, opt(SG_VERSUS) ? "SELECT AND K1 AIM" : "ANY KNOB AIMS", C_WHITE);
        centred(120, 42, 2, "HOLD - LET GO TO SWING", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int slugger_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = pk.st;
    else if (!strcmp(what, "n")) *got = pk.n;
    else if (!strcmp(what, "aim0")) *got = (int)pk.p[0].a;
    else if (!strcmp(what, "aim1")) *got = (int)pk.p[1].a;
    else if (!strcmp(what, "hold0")) *got = (int)(pk.p[0].hold * 100.0f);
    else if (!strcmp(what, "points0")) *got = pk.p[0].points;
    else if (!strcmp(what, "points1")) *got = pk.p[1].points;
    else return 0;
    return 1;
}
#endif

static const cart_t SLUGGER_CART = {
    "SLUGGER", RGB(255, 226, 110),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"PITCHES", 3, 1, {"5", "10", "15"}}},
    slugger_start, slugger_step, slugger_knob, slugger_changes, slugger_scene, CART_EXPECT(slugger_expect), 0};
