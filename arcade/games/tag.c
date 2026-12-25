/* SPDX-License-Identifier: GPL-3.0-or-later
 * TAG: the controls, the drawing and the sound; the rules are in tag_rules.h. (sumo_disc is SUMO's.) */
#include "tag_rules.h"

enum { TA_VERSUS, TA_LEVEL, TA_SECS, TA_PLACE };
static tag_t ta;
static uint8_t ta_demo, ta_force, ta_at;
static float ta_owed, ta_top;                            /* ta_top: where the place's top edge is on the screen */
static uint32_t ta_drawn, ta_hit;

static void tag_start(int demo)
{
    static const float SECS[3] = {60.0f, 90.0f, 120.0f};
    ta_demo = (uint8_t)demo;
    ta_owed = 0.0f;
    ta_force = 1;
    ta_hit = 0;
    ta_top = demo ? -5.0f : 22.0f;
    if (demo) { tg_new(&ta, 1, 1, 1, 40.0f, ta_at & 3, seed()); ta_at++; }       /* the title page shows all the places in turn */
    else tg_new(&ta, 0, !opt(TA_VERSUS), opt(TA_LEVEL), SECS[opt(TA_SECS)], opt(TA_PLACE), seed());
}

static const char *tag_who(void)
{
    int two = opt(TA_VERSUS);
    return ta.it ? two ? "RIGHT IS IT" : "FM-1 IS IT" : two ? "LEFT IS IT" : "YOU ARE IT";
}

static void tag_event(uint32_t ev)
{
    if (ev & TGV_CAUGHT) ta_hit = plat_ms() | 1u;
    if (ta_demo) return;
    if (ev & TGV_END) {
        static char under[28];
        char t[8];
        uint32_t a = (uint32_t)ta.p[0].free, b = (uint32_t)ta.p[1].free;
        int two = opt(TA_VERSUS);
        under[0] = 0;
        num(under, a);
        put(under, sizeof under, " TO ");
        num(t, b);
        put(under, sizeof under, t);
        game_over(a == b ? "A DRAW" : two ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, two || a > b);
    } else if (ev & TGV_CAUGHT) { beep(196, 260); say(tag_who(), ""); }
    else if (ev & TGV_GO) { beep(784, 160); say("GO", ""); }
    else if (ev & TGV_LAST) { beep(988, 220); say("TEN SECONDS", ""); }
    else if (ev & TGV_LOOSE) beep(523, 90);
    else if (ev & TGV_PUFFED) beep(147, 90);
    else if (ev & TGV_DASH) beep(659, 35);
}

static void tag_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(TA_VERSUS);
    float to;
    if (!ta_demo) {                      /* sprint: either key of a pair; alone, any of the four */
        ta.p[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) ta.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (ta_owed += dt; ta_owed >= STEP; ta_owed -= STEP) {
        int was = (int)ta.time;
        uint32_t ev = tg_step(&ta);
        if (ev) tag_event(ev);
        else if (!ta_demo && ta.st == TK2_RUN && ta.time < 5.0f && (int)ta.time != was) beep(988, 40);
        if (ta_demo && ta.st == TK2_OVER) tag_start(1);
    }
    if (ta_demo) {                       /* less room there: it follows the two */
        to = u_clamp(97.0f - (ta.p[0].y + ta.p[1].y) * 0.5f, (float)DEMO_H - TG_H, 22.0f);
        ta_top += (to - ta_top) * u_clamp(dt * 2.5f, 0.0f, 1.0f);
    }
}

static void tag_knob(int k, int32_t d, int fast)
{
    if (opt(TA_VERSUS) && k != KNOB_SEL && k != 0) return;       /* two players: SELECT left, K1 right; one: any knob */
    tg_turn(&ta, opt(TA_VERSUS) && k == 0, (fast ? 24.0f : 15.0f) * (float)d);
}

static void tag_changes(void)
{
    uint32_t now = plat_ms();
    if (!ta_force && now - ta_drawn < 33u) return;
    ta_force = 0;
    ta_drawn = now;
    dirty(0, 0, 240, ta_demo ? DEMO_H : 240);
}

static void tag_tile(int c, int r, int32_t x, int32_t y)
{
    static const uint16_t FLOOR[4][2] = {{RGB(150, 110, 74), RGB(138, 98, 64)}, {RGB(74, 138, 66), RGB(68, 128, 60)}, {RGB(142, 150, 156), RGB(130, 138, 146)}, {RGB(206, 204, 190), RGB(192, 190, 178)}};
    const uint16_t *f = FLOOR[ta.stage];
    char m = ta.map[r][c];
    int up = r == 0 || ta.map[r - 1][c] != m, dn = r == TG_ROWS - 1 || ta.map[r + 1][c] != m, lf = c == 0 || ta.map[r][c - 1] != m, rt = c == TG_COLS - 1 || ta.map[r][c + 1] != m;
    uint16_t body = 0, hi = 0, lo = 0;
    if (ta.stage == 0) { bar(x, y, 12, 12, f[0]); bar(x, y + 11, 12, 1, f[1]); if ((c + r * 2) % 4 == 0) bar(x, y, 1, 12, f[1]); }        /* boards */
    else if (ta.stage == 1) { bar(x, y, 12, 12, f[0]); if ((c * 7 + r * 5) % 4 == 0) bar(x + 3, y + 4, 2, 4, f[1]); if ((c * 5 + r * 11) % 13 == 0) bar(x + 7, y + 6, 2, 2, RGB(240, 226, 120)); }
    else bar(x, y, 12, 12, f[(c / 2 + r / 2) & 1]);
    switch (m) {
    case '.': return;
    case 'w': bar(x, y, 12, 12, RGB(52, 118, 178)); if ((c + r + (int)(ta_drawn / 400u)) % 3 == 0) bar(x + 3, y + 5, 6, 2, RGB(120, 186, 226)); return;
    case 's': bar(x, y, 12, 12, RGB(222, 196, 132)); bar(x + (c * 5 + r * 3) % 9, y + (c * 3 + r * 7) % 9, 2, 2, RGB(196, 168, 106)); return;
    case 'o': bar(x + 1, y + 2, 10, 8, RGB(150, 200, 226)); bar(x + 3, y + 4, 4, 2, C_WHITE); return;
    case 't': sumo_disc(x + 6, y + 8, 9, RGB(40, 84, 40)); sumo_disc(x + 6, y + 5, 8, RGB(44, 112, 50)); sumo_disc(x + 4, y + 3, 4, RGB(86, 160, 72)); return;
    case 'P': bar(x + 2, y + 5, 8, 7, RGB(178, 84, 54)); sumo_disc(x + 6, y + 4, 5, RGB(52, 128, 66)); bar(x + 4, y + 1, 3, 3, RGB(116, 190, 100)); return;
    case 'd': bar(x, y + 1, 12, 8, RGB(204, 158, 96)); bar(x, y + 9, 12, 2, RGB(122, 84, 48)); bar(x + 3, y + 3, 5, 4, C_WHITE); return;
    case 'b': bar(x, y + 2, 12, 3, RGB(176, 116, 66)); bar(x, y + 6, 12, 3, RGB(176, 116, 66)); bar(x, y + 9, 12, 2, RGB(96, 60, 36)); return;
    case 'g': bar(x + 1, y + 1, 10, 2, RGB(226, 72, 72)); bar(x + 1, y + 9, 10, 2, RGB(226, 72, 72)); bar(x + 1, y + 1, 2, 10, RGB(250, 206, 70)); bar(x + 9, y + 1, 2, 10, RGB(250, 206, 70)); return;
    case '#': body = RGB(226, 214, 196); hi = RGB(250, 242, 228); lo = RGB(96, 70, 62); break;
    case 'K': body = RGB(196, 206, 210); hi = RGB(232, 240, 242); lo = RGB(96, 108, 120); break;
    case 'T': body = RGB(112, 68, 42); hi = RGB(152, 98, 62); lo = RGB(62, 36, 26); break;
    case 'S': body = RGB(172, 62, 78); hi = RGB(214, 98, 110); lo = RGB(96, 32, 48); break;
    case 'B': body = RGB(84, 118, 196); hi = RGB(240, 240, 246); lo = RGB(44, 62, 120); break;
    case 'W': body = RGB(150, 210, 230); hi = RGB(244, 250, 252); lo = RGB(150, 160, 170); break;
    case 'h': body = RGB(40, 98, 48); hi = RGB(74, 146, 70); lo = RGB(24, 60, 34); break;
    case 'f': body = RGB(176, 180, 190); hi = RGB(220, 224, 232); lo = RGB(100, 104, 118); break;
    case 'L': body = RGB(62, 128, 156); hi = RGB(104, 172, 198); lo = RGB(30, 68, 90); break;
    case 'H': body = RGB(124, 96, 80); hi = RGB(166, 134, 112); lo = RGB(66, 48, 42); break;
    default: body = RGB(90, 96, 112); hi = RGB(140, 148, 168); lo = RGB(48, 50, 62); break;      /* C, the tills */
    }
    bar(x, y, 12, 12, body);
    if (up) bar(x, y, 12, m == 'B' ? 6 : 2, hi);
    if (dn) bar(x, y + 8, 12, 4, lo);
    if (lf) bar(x, y, 1, 12, lo);
    if (rt) bar(x + 11, y, 1, 12, lo);
    if (m == 'K' && c == 2) { bar(x + 2, y + 2, 3, 3, lo); bar(x + 7, y + 2, 3, 3, lo); }
    else if (m == 'K' && c == 4) bar(x + 2, y + 3, 8, 4, RGB(120, 170, 200));
    else if (m == 'L') { bar(x + 5, y, 1, 8, lo); bar(x + 8, y + 4, 2, 2, C_WHITE); }
    else if (m == 'h') { bar(x + (c * 5 + r) % 8 + 1, y + 3, 3, 2, hi); }
    else if (m == 'f') { int32_t q = (int32_t)(ta_drawn / 180u) % 3; bar(x + 4 - q, y + 4, 4 + 2 * q, 2, RGB(140, 206, 240)); }
    else if (m == 'C') { bar(x + 2, y + 2, 8, 4, c & 1 ? RGB(110, 226, 130) : RGB(240, 206, 90)); }
    else if (m == 'H') {                                  /* goods of all colours */
        static const uint16_t G[6] = {RGB(232, 84, 74), RGB(246, 200, 72), RGB(84, 176, 104), RGB(82, 140, 216), RGB(240, 240, 236), RGB(200, 104, 190)};
        for (int i = 0; i < 2; i++) bar(x + 2 + i * 5, y + 3, 4, 4, G[(c * 2 + i + r * 3) % 6]);
    }
}

static void tag_runner(int s)            /* from above: a platypus on the left, a quokka on the right */
{
    static const uint16_t FUR[2][3] = {{RGB(12, 70, 88), RGB(56, 196, 214), RGB(168, 244, 250)}, {RGB(124, 58, 20), RGB(250, 146, 54), RGB(255, 214, 160)}};
    const kid_t *p = &ta.p[s];
    int32_t x = (int32_t)p->x, y = (int32_t)(p->y + ta_top);
    float hs = dr_sin(p->a + 720.0f - 360.0f * (float)(int)(p->a / 360.0f)), hc = -dr_cos(p->a + 720.0f - 360.0f * (float)(int)(p->a / 360.0f));
    int step = (int)(ta_drawn / (p->run ? 60u : 120u)) & 1;
#define TA_AT(f, o) x + (int32_t)(hs * (f) - hc * (o)), y + (int32_t)(hc * (f) + hs * (o))       /* so far ahead, so far to its right */
#define TA_BLOB(f, o, h, c) do { int32_t q_[2] = {TA_AT(f, o)}; bar(q_[0] - (h) / 2, q_[1] - (h) / 2, h, h, c); } while (0)
    if (ta.it == s) sumo_disc(x, y, p->still > 0.0f ? 9 + (int32_t)(p->still * 4.0f) : 11 + (int)(ta_drawn / 160u & 1u), p->still > 0.0f && ta.st == TK2_RUN ? RGB(150, 60, 70) : RGB(240, 52, 60));
    if (p->run) for (int i = 0; i < 3; i++) TA_BLOB(-12.0f - 5.0f * (float)i, step ? 3.0f - 2.0f * (float)i : 2.0f * (float)i - 3.0f, 4 - i, C_WHITE);
    sumo_disc(x + 1, y + 3, 7, RGB(36, 34, 40));
    if (p->still <= 0.0f && ta.st == TK2_RUN) { TA_BLOB(step ? 5.0f : 0.0f, 7.0f, 4, FUR[s][0]); TA_BLOB(step ? 0.0f : 5.0f, -7.0f, 4, FUR[s][0]); }        /* its feet */
    TA_BLOB(-8.0f, 0.0f, s ? 3 : 6, FUR[s][0]);           /* its tail: flat, or thin */
    if (s) { TA_BLOB(-11.0f, 0.0f, 2, FUR[s][0]); TA_BLOB(3.0f, 6.0f, 5, FUR[s][0]); TA_BLOB(3.0f, -6.0f, 5, FUR[s][0]); }
    sumo_disc(x, y, 7, FUR[s][0]);
    sumo_disc(x, y, 6, FUR[s][1]);
    if (s) { TA_BLOB(3.0f, 6.0f, 2, FUR[s][2]); TA_BLOB(3.0f, -6.0f, 2, FUR[s][2]); TA_BLOB(7.0f, 0.0f, 4, FUR[s][2]); TA_BLOB(9.0f, 0.0f, 2, C_BLACK); }     /* round ears, a small nose */
    else { TA_BLOB(8.0f, 2.0f, 4, RGB(255, 206, 74)); TA_BLOB(8.0f, -2.0f, 4, RGB(255, 206, 74)); TA_BLOB(10.0f, 0.0f, 4, RGB(255, 206, 74)); }                /* a wide bill */
    TA_BLOB(4.0f, 3.0f, 2, C_BLACK);
    TA_BLOB(4.0f, -3.0f, 2, C_BLACK);
#undef TA_BLOB
#undef TA_AT
}

static void tag_scene(void)
{
    static const char *const PLACE[4] = {"THE HOUSE", "THE PARK", "THE SCHOOL", "THE SHOP"};
    int32_t top = (int32_t)(ta_top + 32.0f) - 32;
    char t[8];
    for (int pass = 0; pass < 2; pass++)                 /* the trees last: they are wider than their tile */
        for (int r = 0; r < TG_ROWS; r++) {
            int32_t y = top + r * TG_T;
            if (y + 18 < oy || y - 4 > oy + (int32_t)cv_h) continue;
            for (int c = 0; c < TG_COLS; c++) if (!pass || ta.map[r][c] == 't') tag_tile(c, r, c * TG_T, y);
        }
    tag_runner(!ta.it);
    tag_runner(ta.it);
    if (ta_hit && ta_drawn - ta_hit < 320u) {
        float q = 8.0f + (float)(ta_drawn - ta_hit) * 0.08f;
        for (int i = 0; i < 8; i++) bar((int32_t)(ta.hx + dr_sin(45.0f * (float)i + 20.0f) * q) - 2, top + (int32_t)(ta.hy - dr_cos(45.0f * (float)i + 20.0f) * q) - 2, 4, 4, i & 1 ? C_WHITE : RGB(255, 226, 110));
    }
    {                                                    /* who is it, over its head */
        const kid_t *p = &ta.p[ta.it];
        int32_t x = (int32_t)u_clamp(p->x, 9.0f, 231.0f), y = top + (int32_t)p->y - 26;
        if (y < top) y += 40;
        bar(x - 9, y - 1, 18, 13, C_BLACK);
        centred(x + 1, y + 1, 2, "IT", RGB(255, 90, 90));
    }
    if (ta_demo) { bar(0, 0, 240, top, C_BLACK); return; }
    bar(0, 0, 240, 22, C_BLACK);
    bar(0, 226, 240, 14, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const kid_t *p = &ta.p[s];
        int32_t w = (int32_t)(p->breath * 104.0f);
        num(t, (uint32_t)p->free);
        blocks(s ? 234 - blocks_w(t, 3) : 6, 4, 3, t, ta.it == s ? GREY : s ? C_OR : C_CY);      /* grey: it isn't counting */
        bar(s ? 130 : 6, 229, 104, 8, RGB(44, 44, 54));
        bar(s ? 234 - w : 6, 229, w, 8, p->puffed ? RGB(200, 60, 60) : s ? C_OR : C_CY);
    }
    t[0] = 0;
    num(t, (uint32_t)(ta.time + 0.99f));
    centred(120, 4, 3, t, ta.time <= 10.0f && ta_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    if (ta.st == TK2_READY) {
        bar(24, 84, 192, 78, C_BLACK);
        centred(120, 90, 2, PLACE[ta.stage], GREY);
        centred(120, 106, 3, tag_who(), ta.it ? C_OR : C_CY);
        centred(120, 128, 2, opt(TA_VERSUS) ? "SELECT AND K1 STEER" : "ANY KNOB STEERS", C_WHITE);
        centred(120, 145, 2, "HOLD A KEY TO SPRINT", RGB(255, 236, 130));
    }
}

#ifdef PLAT_HOST
static int tag_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = ta.st;
    else if (!strcmp(what, "it")) *got = ta.it;
    else if (!strcmp(what, "tags")) *got = ta.tags;
    else if (!strcmp(what, "free")) *got = (int)(ta.p[0].free + ta.p[1].free);
    else if (!strcmp(what, "free0")) *got = (int)ta.p[0].free;
    else if (!strcmp(what, "free1")) *got = (int)ta.p[1].free;
    else if (!strcmp(what, "head0")) *got = (int)(ta.p[0].want + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(ta.p[1].want + 0.5f);
    else if (!strcmp(what, "breath0")) *got = (int)(ta.p[0].breath * 100.0f);
    else if (!strcmp(what, "breath1")) *got = (int)(ta.p[1].breath * 100.0f);
    else return 0;
    return 1;
}
#endif

static const cart_t TAG_CART = {
    "TAG", RGB(255, 112, 112),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"60", "90", "120"}}, {"PLACE", 4, 0, {"HOUSE", "PARK", "SCHOOL", "SHOP"}}},
    tag_start, tag_step, tag_knob, tag_changes, tag_scene, CART_EXPECT(tag_expect), 0};
