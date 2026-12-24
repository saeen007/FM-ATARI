/* SPDX-License-Identifier: GPL-3.0-or-later
 * MOTHS: the controls, the drawing and the sound; the rules are in moths_rules.h. */
#include "moths_rules.h"

enum { MO_PLAYERS, MO_LEVEL, MO_TIME, MO_WASPS };
static moths_t mg;
static struct {
    int32_t ky[2], len[2], bx[MO_NBUG], by[MO_NBUG];
    uint16_t s[2], secs;
    uint8_t dazed[2], on[MO_NBUG], kind[MO_NBUG], flap, hint;
} mv;
static uint8_t m_demo;
static float m_owed, m_age;               /* m_age: seconds since the start */

static void moths_start(int demo)
{
    static const uint8_t SECS[3] = {60, 90, 120}, WASPS[3] = {0, 1, 2};
    m_demo = (uint8_t)demo;
    m_owed = m_age = 0.0f;
    if (demo) mo_new(&mg, (float)DEMO_H, 1, 1, 1, 60.0f, 1, seed());
    else mo_new(&mg, 240.0f, 0, !opt(MO_PLAYERS), opt(MO_LEVEL), (float)SECS[opt(MO_TIME)], WASPS[opt(MO_WASPS)], seed());
}

static void moths_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(MO_PLAYERS);
    m_age += dt;
    for (m_owed += dt; m_owed >= STEP; m_owed -= STEP) {
        uint32_t ev;
        if (!m_demo) {                   /* the trigger: either key of a pair; one player, any of the four */
            mg.k[0].trig = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
            if (two) mg.k[1].trig = (k & (KEY_R1 | KEY_R2)) != 0u;
        }
        ev = mo_step(&mg);
        if (m_demo) {
            if (mg.over) moths_start(1);
            continue;
        }
        if (ev & MEV_END) {
            static char line[28];
            char t[8];
            int l = mg.k[0].score, r = mg.k[1].score;
            num(line, (uint32_t)l);
            put(line, sizeof line, " TO ");
            num(t, (uint32_t)r);
            put(line, sizeof line, t);
            game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
        } else if (ev & MEV_STING) beep(82, 260);
        else if (ev & MEV_POINT) beep(784, 90);
        else if (ev & MEV_CATCH) beep(523, 50);
        else if (ev & MEV_FLICK) beep(196, 25);
    }
}

static void moths_knob(int k, int32_t d, int fast)
{
    if (opt(MO_PLAYERS) && k != KNOB_SEL && k != 0)
        return;                          /* two players: SELECT left, K1 right; one: any of the five */
    mo_move(&mg, opt(MO_PLAYERS) && k == 0, -8.0f * (float)d * (fast ? 1.6f : 1.0f));
}

static void tongue_dirty(int s, int32_t len, int32_t y)
{
    if (len) dirty(s ? 216 - len - 3 : 24, y - 3, len + 3, 7);
}

static void moths_changes(void)
{
    uint8_t flap = (uint8_t)(plat_ms() / 90u & 1u);
    uint16_t secs = (uint16_t)(mg.left + 0.99f);
    for (int s = 0; s < 2; s++) {
        int32_t y = (int32_t)(mg.k[s].y + 0.5f), len = (int32_t)mg.k[s].len, top = y < mv.ky[s] ? y : mv.ky[s];
        uint8_t dz = mg.k[s].stun > 0.0f;
        if (y != mv.ky[s] || dz != mv.dazed[s]) dirty(s ? 212 : 0, top - 12, 28, y + mv.ky[s] - 2 * top + 40);
        if (len != mv.len[s] || y != mv.ky[s]) {         /* (only one of the two moves at a time) */
            tongue_dirty(s, len > mv.len[s] ? len : mv.len[s], mv.ky[s]);
            if (y != mv.ky[s]) tongue_dirty(s, len, y);
        }
        mv.ky[s] = y;
        mv.len[s] = len;
        mv.dazed[s] = dz;
        if (mg.k[s].score != mv.s[s]) {
            mv.s[s] = mg.k[s].score;
            if (!m_demo) dirty(s ? 150 : 32, 8, 60, 20);
        }
    }
    {   /* the first seconds: what to do, and with two players whose knob is whose */
        uint8_t hint = !m_demo && m_age < 4.0f;
        if (hint != mv.hint) dirty(14, 196, 212, 28);
        mv.hint = hint;
    }
    if (secs != mv.secs) {
        mv.secs = secs;
        if (!m_demo) dirty(100, 8, 40, 20);
    }
    for (int i = 0; i < MO_NBUG; i++) {
        const bug_t *b = &mg.b[i];
        int32_t x = (int32_t)b->x, y = (int32_t)(b->y + 16.0f) - 16;
        uint8_t on = b->away <= 0.0f;
        if (on == mv.on[i] && x == mv.bx[i] && y == mv.by[i] && flap == mv.flap && b->kind == mv.kind[i]) continue;
        if (on && mv.on[i] && x - mv.bx[i] < 12 && mv.bx[i] - x < 12 && y - mv.by[i] < 12 && mv.by[i] - y < 12) {
            int32_t lx = x < mv.bx[i] ? x : mv.bx[i], ly = y < mv.by[i] ? y : mv.by[i];
            dirty(lx - 7, ly - 6, x + mv.bx[i] - 2 * lx + 14, y + mv.by[i] - 2 * ly + 12);
        } else {
            if (mv.on[i]) dirty(mv.bx[i] - 7, mv.by[i] - 6, 14, 12);
            if (on) dirty(x - 7, y - 6, 14, 12);
        }
        mv.on[i] = on;
        mv.bx[i] = x;
        mv.by[i] = y;
        mv.kind[i] = b->kind;
    }
    mv.flap = flap;
}

static void moths_scene(void)
{
    static const uint16_t GECKO[14] = {0x0E0, 0x1F0, 0x1F0, 0x4E4, 0x6EC, 0x3F8, 0x0E0, 0x0E0, 0x3F8, 0x6EC, 0x4E4, 0x040, 0x060, 0x030};
    static const uint16_t WING[2][6] = {{0x63, 0x77, 0x7F, 0x3E, 0x1C, 0x08}, {0x00, 0x1C, 0x3E, 0x7F, 0x77, 0x22}};
    static const uint16_t WASP[2][6] = {{0x36, 0x1C, 0x3E, 0x3E, 0x1C, 0x08}, {0x00, 0x1C, 0x3E, 0x7F, 0x1C, 0x08}};
    int32_t h = m_demo ? DEMO_H : 240, c = h / 2;
    char t[8];
    bar(0, 0, 240, 240, RGB(18, 14, 36));
    bar(60, c - 60, 120, 120, RGB(28, 21, 44));          /* the lantern's light, in steps */
    bar(80, c - 40, 80, 80, RGB(44, 32, 50));
    bar(98, c - 24, 44, 48, RGB(70, 50, 52));
    bar(119, 0, 2, c - 16, RGB(80, 74, 100));            /* its chain, its cap and its glass */
    bar(110, c - 18, 20, 4, RGB(130, 120, 140));
    bar(112, c - 14, 16, 26, RGB(255, 205, 100));
    bar(117, c - 8, 6, 14, RGB(255, 250, 220));
    bar(110, c + 12, 20, 4, RGB(130, 120, 140));
    bar(0, 0, 10, h, RGB(74, 48, 34));                   /* the posts */
    bar(230, 0, 10, h, RGB(74, 48, 34));
    for (int32_t y = 14; y < h; y += 34) {
        bar(2, y, 4, 8, RGB(98, 66, 46));
        bar(234, y + 12, 4, 8, RGB(98, 66, 46));
    }
    if (!m_demo) {
        num(t, mv.s[0]);
        blocks(34, 8, 4, t, C_CY);
        num(t, mv.s[1]);
        blocks(206 - blocks_w(t, 4), 8, 4, t, C_OR);
        num(t, mv.secs);
        centred(120, 8, 3, t, mv.secs <= 10u ? RGB(255, 90, 80) : RGB(200, 195, 220));
    }
    if (mv.hint) {
        if (opt(MO_PLAYERS)) {
            blocks(34, 198, 2, "SELECT", C_CY);
            blocks(206 - blocks_w("K1", 2), 198, 2, "K1", C_OR);
        }
        centred(120, 212, 2, "HOLD A LIT KEY", RGB(200, 195, 220));
    }
    for (int s = 0; s < 2; s++) {
        int32_t y = mv.ky[s], x = s ? 214 : 4;
        uint16_t skin = mv.dazed[s] ? GREY : s ? C_OR : C_CY;
        if (mv.len[s]) {
            bar(s ? 216 - mv.len[s] : 24, y - 1, mv.len[s], 3, RGB(240, 90, 120));
            bar((s ? 216 - mv.len[s] : 24 + mv.len[s]) - 3, y - 3, 6, 6, RGB(240, 90, 120));
        }
        sprite(x, y - 6, 2, GECKO, 11, 14, s, skin);
        bar(s ? 222 : 14, y - 2, 3, 3, C_BLACK);         /* the eye */
    }
    for (int i = 0; i < MO_NBUG; i++)
        if (mv.on[i])
            sprite(mv.bx[i] - 7, mv.by[i] - 6, 2, mv.kind[i] == BUG_WASP ? WASP[mv.flap] : WING[mv.flap], 7, 6, 0,
                   mv.kind[i] == BUG_WASP ? RGB(255, 70, 60) : mv.kind[i] == BUG_GOLD ? RGB(255, 225, 70) : RGB(205, 200, 215));
}

#ifdef PLAT_HOST
static int moths_expect(const char *what, int *got)
{
    if (!strcmp(what, "left")) *got = mg.k[0].score;
    else if (!strcmp(what, "right")) *got = mg.k[1].score;
    else if (!strcmp(what, "pad0")) *got = (int)(mg.k[0].y + 0.5f);
    else if (!strcmp(what, "pad1")) *got = (int)(mg.k[1].y + 0.5f);
    else if (!strcmp(what, "len1")) *got = (int)mg.k[1].len;
    else if (!strcmp(what, "len0")) *got = (int)mg.k[0].len;
    else return 0;
    return 1;
}
#endif

static const cart_t MOTHS_CART = {
    "MOTHS", RGB(205, 160, 255),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"60", "90", "120"}}, {"WASPS", 3, 1, {"NONE", "ONE", "TWO"}}},
    moths_start, moths_step, moths_knob, moths_changes, moths_scene, CART_EXPECT(moths_expect), 0};
