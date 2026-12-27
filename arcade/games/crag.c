/* SPDX-License-Identifier: GPL-3.0-or-later
 * CRAG: the controls, the drawing and the sound; the rules are in crag_rules.h. The hills stand at the two sides of the
 * screen, and each follows its own climber; the pole between them shows who is higher. (sumo_disc is SUMO's.) */
#include "crag_rules.h"

enum { CGO_VERSUS, CGO_LEVEL, CGO_SECS };
static crag_t crg;
static uint8_t cg_demo, cg_force, cg_what[2];            /* cg_what: 1 held, 2 ice, 3 crumbled */
static float cg_owed, cg_cam[2], cg_arm[2];              /* the height at the climber's row; the arm as it is drawn */
static uint32_t cg_drawn, cg_when[2];
static float cg_eh[2], cg_ed[2];                         /* where that was */
static const uint16_t CG_INK[2] = {C_CY, C_OR};

static int32_t cg_row(void) { return cg_demo ? 126 : 148; }

static void crag_start(int demo)
{
    static const float SECS[3] = {60.0f, 90.0f, 120.0f};
    cg_demo = (uint8_t)demo;
    cg_owed = 0.0f;
    cg_force = 1;
    cg_when[0] = cg_when[1] = 0;
    if (demo) cg_new(&crg, 1, 1, 1, 60.0f, seed());
    else cg_new(&crg, 0, !opt(CGO_VERSUS), opt(CGO_LEVEL), SECS[opt(CGO_SECS)], seed());
    for (int s = 0; s < 2; s++) { cg_cam[s] = 40.0f; cg_arm[s] = CG_COCK; }
}

static void crag_event(int s, uint32_t ev)
{
    const climb_t *p = &crg.p[s];
    if (ev & (CGV_HOLD | CGV_ICE | CGV_CRUMBLE)) {
        float a = p->a < 0.0f ? 40.0f : p->a;
        cg_when[s] = plat_ms() | 1u;
        cg_what[s] = ev & CGV_HOLD ? 1 : ev & CGV_ICE ? 2 : 3;
        cg_eh[s] = ev & CGV_ICE ? p->h + CG_ARM * dr_cos(a) : p->th;
        cg_ed[s] = cg_wall(&crg, cg_eh[s]);
    }
    if (cg_demo) return;
    if (ev & CGV_TEN) { note(s ? 13184u : 10465u, 1); if (!p->cpu) { static char t[8]; num(t, (uint32_t)(p->tens * 50)); say(t, "METRES"); } }
    else if (p->cpu) return;
    else if (ev & CGV_HOLD) beep(s ? 1245 : 1047, 35);
    else if (ev & CGV_ICE) beep(2637, 25);
    else if (ev & CGV_CRUMBLE) beep(92, 220);
    else if (ev & CGV_JUMP) beep(s ? 440 : 349, 45);
    else if (ev & CGV_LAND) beep(110, 70);
}

static void crag_step(float dt)
{
    uint32_t k = keys_down(), by[2];
    if (!cg_demo) {                      /* either key of a pair jumps; alone, any of the four */
        int two = opt(CGO_VERSUS);
        crg.p[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) crg.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (cg_owed += dt; cg_owed >= STEP; cg_owed -= STEP) {
        int was = (int)crg.time;
        uint32_t ev = cg_step(&crg, by);
        for (int s = 0; s < 2; s++) if (by[s]) crag_event(s, by[s]);
        if (cg_demo) { if (ev & CGV_END) { crag_start(1); return; } continue; }
        if (ev & CGV_END) {
            static char under[28];
            char t[8];
            int a = cg_metres(&crg.p[0]), b = cg_metres(&crg.p[1]), two = opt(CGO_VERSUS);
            under[0] = 0;
            num(under, (uint32_t)a);
            put(under, sizeof under, " TO ");
            num(t, (uint32_t)b);
            put(under, sizeof under, t);
            put(under, sizeof under, " METRES");
            game_over(a == b ? "A DRAW" : two ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, two || a > b);
        } else if (ev & CGV_GO) { beep(784, 160); say("CLIMB", ""); }
        else if (ev & CGV_LAST) { beep(988, 220); say("TEN SECONDS", ""); }
        else if (crg.st == CGK_CLIMB && crg.time < 5.0f && (int)crg.time != was) beep(988, 40);
    }
    for (int s = 0; s < 2; s++) {
        cg_cam[s] += (crg.p[s].h + 8.0f - cg_cam[s]) * u_clamp(dt * 6.0f, 0.0f, 1.0f);
        cg_arm[s] += (crg.p[s].a - cg_arm[s]) * u_clamp(dt * 26.0f, 0.0f, 1.0f);
        if (cg_cam[s] < 40.0f) cg_cam[s] = 40.0f;
    }
}

static void crag_knob(int k, int32_t d, int fast)        /* two players: SELECT left, K1 right; one: any knob. To the left swings to the left */
{
    int s = opt(CGO_VERSUS) && k == 0;
    if (opt(CGO_VERSUS) && k != KNOB_SEL && k != 0) return;
    cg_swing(&crg, s, (s ? 1.0f : -1.0f) * CG_CLICK * (fast ? 1.6f : 1.0f) * (float)d);
}

static void crag_changes(void)
{
    uint32_t now = plat_ms();
    if (!cg_force && now - cg_drawn < 33u) return;
    cg_force = 0;
    cg_drawn = now;
    dirty(0, 0, 240, cg_demo ? DEMO_H : 240);
}

static void cg_bar(int s, float d, float h, int32_t w, int32_t t, uint16_t c)    /* a block, its middle there */
{
    int32_t x = s ? 240 - (int32_t)d : (int32_t)d;
    bar(x - w / 2, cg_row() - (int32_t)(h - cg_cam[s] + 1000.5f) + 1000 - t / 2, w, t, c);
}
static void cg_dot(int s, float d, float h, int32_t r, uint16_t c)
{
    sumo_disc(s ? 240 - (int32_t)d : (int32_t)d, cg_row() - (int32_t)(h - cg_cam[s] + 1000.5f) + 1000, r, c);
}

static uint16_t cg_mix(uint16_t a, uint16_t b, int32_t q)        /* q: 0 .. 32 */
{
    int32_t r = (a >> 11) * (32 - q) + (b >> 11) * q, g = (a >> 5 & 63) * (32 - q) + (b >> 5 & 63) * q, l = (a & 31) * (32 - q) + (b & 31) * q;
    return (uint16_t)((r >> 5) << 11 | (g >> 5) << 5 | l >> 5);
}

static void cg_sky(void)
{
    static const uint16_t UP[3] = {RGB(120, 196, 240), RGB(66, 110, 200), RGB(20, 22, 66)}, LOW[3] = {RGB(214, 238, 246), RGB(180, 206, 238), RGB(86, 70, 134)};
    float top = cg_cam[0] > cg_cam[1] ? cg_cam[0] : cg_cam[1];
    int32_t q = (int32_t)u_clamp(top / 2600.0f * 32.0f, 0.0f, 63.9f), i = q / 32, at = q % 32;
    uint16_t a = cg_mix(UP[i], UP[i + 1], at), b = cg_mix(LOW[i], LOW[i + 1], at);       /* darker the higher */
    for (int32_t y = 0; y < 240; y += 20) bar(0, y, 240, 20, cg_mix(a, b, y * 32 / 240));
    if (q > 34) for (int32_t j = 0; j < 30; j++) bar((j * 71) % 236, (j * 43 + (int32_t)(top / 14.0f)) % 236, 1 + j % 4 / 3, 1 + j % 4 / 3, RGB(230, 230, 250));
    for (int32_t j = 0; j < 7; j++) {                    /* far mountains sink away, clouds pass */
        int32_t y = 150 + (int32_t)(top * 0.05f) + (j * 37) % 40, x = j * 40 - 10;
        if (y > 300) continue;
        for (int32_t r = 0; r < 12; r++) bar(x + 30 - r * 5, y + r * 9, r * 10 + 6, 9, r < 2 ? RGB(240, 244, 250) : cg_mix(RGB(120, 140, 180), b, 12));
    }
    for (int32_t j = 0; j < 5; j++) {
        int32_t y = (j * 97 + (int32_t)(top * 0.22f)) % 300 - 30, x = (j * 83 + (int32_t)(cg_drawn / 90u)) % 300 - 40;
        bar(x, y, 40, 7, cg_mix(C_WHITE, a, 8));
        bar(x + 8, y - 6, 20, 6, cg_mix(C_WHITE, a, 4));
    }
}

static void cg_hill(int s)
{
    static const uint16_t SKIN[4][3] = {{RGB(94, 150, 74), RGB(132, 96, 66), RGB(108, 76, 54)}, {RGB(150, 132, 104), RGB(128, 108, 92), RGB(104, 86, 76)}, {RGB(190, 196, 206), RGB(116, 118, 134), RGB(94, 96, 114)}, {RGB(246, 250, 255), RGB(130, 144, 178), RGB(106, 118, 156)}};
    int32_t hh = cg_demo ? DEMO_H : 240, from = oy, to = oy + (int32_t)cv_h;
    if (to > hh) to = hh;
    for (int32_t y = from - from % 3; y < to; y += 3) {
        float h = cg_cam[s] + (float)(cg_row() - y);
        int32_t w, zone, x, row = (int32_t)(h + 3000.0f) / 3;
        int kind;
        const uint16_t *c;
        uint16_t edge, body;
        if (h < -17.0f) {                                /* the ground */
            bar(s ? 120 : 0, y, 120, 3, h > -21.0f ? RGB(126, 190, 90) : RGB(96, 66, 46));
            continue;
        }
        zone = (int32_t)h / 1300;                        /* green, then stone, then snow */
        if (zone > 3) zone = 3;
        c = SKIN[zone];
        w = (int32_t)cg_wall(&crg, h);
        kind = cg_kind(&crg, h);
        body = (row / 7 + (int32_t)(cg_hash(9u, row / 7) % 3u)) & 1 ? c[1] : c[2];
        edge = c[0];
        if (kind == CGR_ICE) { edge = row & 3 ? RGB(170, 236, 255) : C_WHITE; body = RGB(104, 184, 224); }
        if (kind == CGR_LOOSE) { edge = row & 1 ? RGB(236, 176, 96) : RGB(150, 92, 48); body = row & 1 ? RGB(178, 116, 64) : RGB(130, 80, 46); }
        bar(s ? 240 - w : 0, y, w, 3, body);
        bar(s ? 240 - w : w - 7, y, 7, 3, edge);
        if (kind == CGR_ICE) { x = w - 14 - row % 5; bar(s ? 240 - x - 4 : x, y, 4, 3, RGB(210, 246, 255)); }
        else if (cg_hash(77u, row) % 9u == 0u) { x = (int32_t)(cg_hash(78u, row) % (uint32_t)(w - 10)); bar(s ? 240 - x - 5 : x, y, 5, 3, c[0]); }
    }
}

static void cg_climber(int s)            /* a goat on the left, a red panda on the right */
{
    const climb_t *p = &crg.p[s];
    uint16_t fur = s ? RGB(196, 84, 40) : RGB(236, 230, 218), dark = s ? RGB(86, 40, 30) : RGB(168, 158, 146), ink = CG_INK[s], deep = s ? RGB(160, 76, 20) : RGB(18, 104, 128);
    float a = cg_arm[s], n = a < 0.0f ? -dr_sin(-a) : dr_sin(a), c = dr_cos(a < 0.0f ? -a : a), d = p->d, h = p->h, sway = p->st == CGS_HANG ? 2.0f * dr_sin((float)((cg_drawn / 4u + (uint32_t)s * 90u) % 360u)) : 0.0f, k = p->st == CGS_AIR && p->vh > 0.0f ? 3.0f : 0.0f;
#define CG_AT(o, u) d + (o), h + (u)                     /* + o: away from the hill */
    if (p->st == CGS_HANG && p->on == CGR_LOOSE) d += (float)(cg_drawn / 40u & 1u);
    cg_bar(s, CG_AT(-4.0f + sway, -16.0f + k), 4, 8, dark);      /* legs */
    cg_bar(s, CG_AT(4.0f + sway * 1.5f, -17.0f + k * 1.5f), 4, 8, dark);
    if (s) for (int i = 0; i < 4; i++) cg_dot(s, CG_AT(9.0f + 3.0f * (float)i, -11.0f - (float)i + sway), 4 - i / 2, i & 1 ? RGB(240, 180, 120) : fur);         /* a ringed tail */
    else cg_dot(s, CG_AT(9.0f, -9.0f + sway), 2, C_WHITE);
    cg_dot(s, CG_AT(0.0f, -7.0f), 9, deep);
    cg_dot(s, CG_AT(0.0f, -6.0f), 8, ink);
    cg_bar(s, CG_AT(7.0f, -6.0f), 5, 11, RGB(196, 60, 60));      /* a rucksack */
    cg_dot(s, CG_AT(-1.0f, 6.0f), 7, dark);              /* the head, towards the hill */
    cg_dot(s, CG_AT(-1.0f, 6.0f), 6, fur);
    if (s) { cg_bar(s, CG_AT(-5.0f, 13.0f), 4, 5, dark); cg_bar(s, CG_AT(4.0f, 13.0f), 4, 5, dark); cg_bar(s, CG_AT(-4.0f, 4.0f), 5, 4, C_WHITE); }
    else { for (int i = 0; i < 4; i++) cg_bar(s, CG_AT(1.0f + (float)i * 1.6f, 12.0f + (float)i * 1.4f), 3, 3, RGB(128, 104, 80)); cg_bar(s, CG_AT(-7.0f, 2.0f), 4, 5, C_WHITE); }        /* horns, a beard */
    cg_bar(s, CG_AT(-4.0f, 7.0f), 2, 3, C_BLACK);
    cg_bar(s, CG_AT(-8.0f, 5.0f), 2, 2, C_BLACK);
    for (int i = 3; i < 26; i += 2) cg_bar(s, CG_AT(-n * (float)i, c * (float)i), i < 14 ? 5 : 3, i < 14 ? 5 : 3, i < 14 ? deep : RGB(150, 98, 54));     /* the arm, the handle, the head of the pick */
    cg_dot(s, CG_AT(-n * 13.0f, c * 13.0f), 3, fur);
    for (int i = -7; i <= 7; i++) {
        float f = 26.0f - (float)(i * i) * 0.07f, o = (float)i;          /* across the handle, bent back */
        cg_bar(s, CG_AT(-n * f - c * o, c * f - n * o), 3, 3, i > 4 || i < -4 ? C_WHITE : RGB(150, 160, 180));
    }
#undef CG_AT
}

static void crag_scene(void)
{
    char t[12];
    int two = opt(CGO_VERSUS);
    cg_sky();
    for (int s = 0; s < 2; s++) cg_hill(s);
    for (int s = 0; s < 2; s++) {
        uint32_t since = cg_drawn - cg_when[s];
        cg_climber(s);
        if (!cg_when[s] || since > 500u) continue;
        for (int i = 0; i < (cg_what[s] == 3 ? 9 : 5); i++) {    /* sparks, splinters, stones */
            float q = (float)since * 0.001f, vx = 16.0f + (float)(i * 23 % 40), vy = 50.0f - (float)(i * 31 % 90);
            int32_t w = cg_what[s] == 3 ? 5 - i % 3 : 3;
            if (cg_what[s] == 1 && since > 200u) break;
            cg_bar(s, cg_ed[s] + vx * q * (cg_what[s] == 1 ? 2.0f : 1.0f), cg_eh[s] + vy * q - 200.0f * q * q, w, w, cg_what[s] == 1 ? RGB(255, 226, 110) : cg_what[s] == 2 ? i & 1 ? C_WHITE : RGB(170, 236, 255) : i & 1 ? RGB(178, 116, 64) : RGB(110, 70, 44));
        }
    }
    if (cg_demo) return;
    {                                                    /* the pole: who is higher */
        float most = crg.p[0].top > crg.p[1].top ? crg.p[0].top : crg.p[1].top;
        if (most < 1000.0f) most = 1000.0f;
        bar(118, 30, 5, 204, C_BLACK);
        for (int32_t i = 0; i < 17; i++) bar(119, 31 + i * 12, 3, 6, i & 1 ? C_WHITE : RGB(226, 70, 66));
        for (int s = 0; s < 2; s++) {
            int32_t y = 228 - (int32_t)(crg.p[s].h / most * 188.0f);
            if (y < 34) y = 34;
            bar(s ? 122 : 107, y - 5, 12, 10, C_BLACK);
            bar(s ? 123 : 108, y - 4, 10, 8, CG_INK[s]);
        }
    }
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, (uint32_t)cg_metres(&crg.p[s]));
        put(t, sizeof t, "M");
        blocks(s ? 236 - blocks_w(t, 3) : 6, 4, 3, t, CG_INK[s]);
    }
    num(t, (uint32_t)(crg.time + 0.99f));
    centred(120, 4, 3, t, crg.time <= 10.0f && cg_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    if (crg.st == CGK_READY) {
        bar(20, 40, 200, 66, C_BLACK);
        centred(120, 46, 2, two ? "SELECT AND K1: THE PICK" : "KNOB: THE PICK", C_WHITE);
        centred(120, 61, 2, "TURN IT INTO THE HILL", RGB(255, 226, 110));
        centred(120, 76, 2, "TURN ON TO PULL UP", RGB(255, 226, 110));
        centred(120, 91, 2, "THEN A KEY TO JUMP", RGB(130, 230, 140));
    } else if (crg.st == CGK_CLIMB) for (int s = 0; s < 2; s++) {         /* at first: what to do now */
        const climb_t *p = &crg.p[s];
        const char *w;
        int32_t cx = s ? 184 : 56, n;
        int jump = p->st == CGS_STAND || (p->st == CGS_HANG && p->a > 108.0f);
        if (p->cpu || p->top > 600.0f) continue;
        w = jump ? "JUMP" : p->st == CGS_AIR ? "TURN" : "TURN ON";
        n = blocks_w(w, 3);
        bar(cx - n / 2 - 5, 214, n + 10, 22, C_BLACK);
        centred(cx, 218, 3, w, jump ? RGB(130, 230, 140) : RGB(255, 226, 110));
    }
}

#ifdef PLAT_HOST
static int crag_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = crg.st;
    else if (!strcmp(what, "st0")) *got = crg.p[0].st;
    else if (!strcmp(what, "st1")) *got = crg.p[1].st;
    else if (!strcmp(what, "arm0")) *got = (int)crg.p[0].a + 100;
    else if (!strcmp(what, "arm1")) *got = (int)crg.p[1].a + 100;
    else if (!strcmp(what, "m0")) *got = cg_metres(&crg.p[0]);
    else if (!strcmp(what, "m1")) *got = cg_metres(&crg.p[1]);
    else return 0;
    return 1;
}
#endif

static const cart_t CRAG_CART = {
    "CRAG", RGB(170, 220, 255),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"SECONDS", 3, 1, {"60", "90", "120"}}},
    crag_start, crag_step, crag_knob, crag_changes, crag_scene, CART_EXPECT(crag_expect), 0};
