/* SPDX-License-Identifier: GPL-3.0-or-later
 * ECHO: the controls, the drawing and the sound; the rules are in echo_rules.h.
 * The left owl has the keys from the lowest F to the E above it, the right owl the octave over them. */
#include "echo_rules.h"

enum { EC_VERSUS, EC_LEVEL, EC_HEARTS, EC_KEYS };
#define NORB 10
static echo_t eg;
static struct { float t; uint8_t p, side; } eo[NORB];    /* notes on their way over the canyon; t: 0 .. 1, or none */
static uint8_t e_demo, e_force, e_next;
static float e_owed, e_think, e_sing[2], e_shake;        /* an owl's beak is open; a miss */
static uint32_t e_drawn, e_was;

static void echo_start(int demo)
{
    static const uint8_t HEARTS[3] = {1, 3, 5};
    e_demo = (uint8_t)demo;
    e_owed = e_sing[0] = e_sing[1] = e_shake = 0.0f;
    e_think = 0.6f;
    e_force = 1;
    e_was = keys_down();
    for (int i = 0; i < NORB; i++) eo[i].t = 2.0f;
    ec_new(&eg, demo ? 0 : opt(EC_VERSUS), demo ? 1 : opt(EC_LEVEL), demo ? 3 : HEARTS[opt(EC_HEARTS)], demo || !opt(EC_KEYS), seed());
}

static void echo_event(uint32_t ev)
{
    static const uint16_t HZ10[24] = {1746, 1850, 1960, 2077, 2200, 2331, 2469, 2616, 2772, 2937, 3111, 3296,
                                      3492, 3700, 3920, 4153, 4400, 4662, 4939, 5233, 5544, 5873, 6223, 6593};
    int two = eg.two;
    if (ev & HEV_NOTE) {
        eo[e_next].t = 0.0f;
        eo[e_next].p = eg.last;
        eo[e_next].side = eg.side;
        e_next = (uint8_t)((e_next + 1) % NORB);
        e_sing[eg.side] = 0.22f;
        if (!(ev & HEV_MISS)) note(HZ10[eg.last + 12 * eg.side], eg.side);
    }
    if (ev & HEV_MISS) {
        e_shake = 0.5f;
        beep(87, 380);
    }
    if (e_demo) return;
    if (ev & HEV_END) {
        static char line[16], under[28];
        char t[8];
        line[0] = under[0] = 0;
        if (two) {
            put(under, sizeof under, "TUNES OF ");
            num(t, eg.n);
            put(under, sizeof under, t);
            put(under, sizeof under, " NOTES");
            game_over(eg.win == 1 ? "LEFT WINS" : "RIGHT WINS", under, 1);
        } else {
            uint32_t was = best(0), top = best(eg.points);
            num(t, eg.points);
            put(line, sizeof line, t);
            put(line, sizeof line, " POINTS");
            put(under, sizeof under, eg.points > was ? "A NEW BEST" : "BEST ");
            num(t, top);
            if (eg.points <= was) put(under, sizeof under, t);
            game_over(line, under, eg.points > was);
        }
    } else if (ev & HEV_MISS) say("WRONG NOTE", "");
    else if (ev & HEV_GOOD) say("GOOD", "");
    else if (ev & HEV_TURN)
        say(eg.st == EK_CALL ? two ? eg.caller ? "RIGHT CALLS" : "LEFT CALLS" : "LISTEN" : two ? eg.caller ? "LEFT ANSWERS" : "RIGHT ANSWERS" : "YOUR TURN", "");
}

static void echo_step(float dt)
{
    uint32_t k = keys_down(), hit = k & ~e_was;
    e_was = k;
    if (!e_demo)
        for (int b = 0; b < 24; b++)     /* one player may sing on either half */
            if (hit >> b & 1u) echo_event(ec_press(&eg, eg.two ? b / 12 : 0, b % 12));
    for (int s = 0; s < 2; s++) if (e_sing[s] > 0.0f) e_sing[s] -= dt;
    if (e_shake > 0.0f) e_shake -= dt;
    for (int i = 0; i < NORB; i++) if (eo[i].t < 1.0f) eo[i].t += dt * 1.25f;
    if (e_demo && eg.st == EK_ANSWER && (e_think -= dt) <= 0.0f) {      /* the title page's owl slips now and then */
        int p = eg.tune[eg.at];
        e_think = 0.42f;
        if (eg.n > 4 && u_rand(&eg.rnd) > 0.85f) p = p > 4 ? p - 2 : p + 2;
        if (!ec_ok(&eg, p)) p = eg.tune[eg.at];
        echo_event(ec_press(&eg, 0, p));
    }
    for (e_owed += dt; e_owed >= STEP; e_owed -= STEP) {
        uint32_t ev = ec_step(&eg);
        if (ev) echo_event(ev);
        if (e_demo && eg.st == EK_OVER) echo_start(1);
    }
    if (!e_demo) {                       /* the lights: whose keys are live; a called note; on EASY the next one, if it takes long */
        uint32_t half = eg.whites ? EC_WHITE : 0xFFFu, on = 0;
        int who = eg.st == EK_CALL ? eg.caller : !eg.caller;
        int live = (eg.st == EK_CALL && ec_human(&eg, eg.caller)) || eg.st == EK_ANSWER;
        if (live) on = eg.two ? half << (who * 12) : half | half << 12;
        if (eg.level < 2u && e_sing[eg.side] > 0.0f && eg.side == eg.caller && eg.st != EK_ANSWER)
            on = 1u << eg.last | 1u << (eg.last + 12);
        if (eg.level == 0u && eg.st == EK_ANSWER && eg.t < EC_PATIENCE - 1.2f)
            on = eg.two ? 1u << (eg.tune[eg.at] + who * 12) : 1u << eg.tune[eg.at] | 1u << (eg.tune[eg.at] + 12);
        light(on);
    }
}

static void echo_knob(int k, int32_t d, int fast) { (void)k; (void)d; (void)fast; }

static void echo_changes(void)
{
    uint32_t now = plat_ms();
    if (!e_force && now - e_drawn < 33u) return;
    e_force = 0;
    e_drawn = now;
    dirty(0, 0, 240, e_demo ? DEMO_H : 240);
}

static uint16_t echo_ink(int p)          /* a colour a pitch; on HARD they all look alike */
{
    static const uint16_t C[12] = {RGB(255, 90, 90), RGB(255, 120, 70), RGB(255, 155, 60), RGB(255, 195, 70), RGB(240, 230, 90), RGB(170, 230, 90),
                                   RGB(95, 220, 120), RGB(80, 220, 190), RGB(90, 195, 250), RGB(120, 150, 255), RGB(180, 125, 255), RGB(245, 120, 220)};
    return eg.level == 2u ? RGB(235, 225, 200) : C[p];
}

static void echo_owl(int32_t x, int32_t y, int s)        /* side s looks over the canyon; its feet at y */
{
    uint16_t coat = s ? RGB(214, 120, 62) : RGB(66, 150, 164), dark = s ? RGB(150, 78, 46) : RGB(40, 98, 116), pale = RGB(238, 222, 190);
    int32_t f = s ? -1 : 1, sing = e_sing[s] > 0.0f, blink = (e_drawn / 140u + (uint32_t)s * 11u) % 27u == 0u;
    if (sing) y -= 2;
    if (e_shake > 0.0f && s == !eg.caller) x += (int32_t)(e_drawn / 40u & 1u) * 4 - 2;
    bar(x - 13, y - 30, 26, 26, coat);
    bar(x - 10, y - 34, 20, 32, coat);
    bar(x - 13, y - 39, 6, 8, coat);                     /* the ear tufts */
    bar(x + 7, y - 39, 6, 8, coat);
    bar(x - 13 * f - 3, y - 20 - sing * 3, 6, 16, dark); /* the far wing */
    bar(x - 6 + 2 * f, y - 16, 12, 13, pale);
    for (int32_t q = 0; q < 3; q++) bar(x - 4 + 2 * f + (q & 1) * 3, y - 14 + q * 4, 4, 2, dark);
    for (int32_t e = -1; e < 2; e += 2) {
        bar(x + e * 6 - 5 + f, y - 32, 10, 10, pale);
        if (blink) bar(x + e * 6 - 4 + f, y - 28, 8, 2, dark);
        else bar(x + e * 6 - 2 + 3 * f, y - 30, 5, 6, C_BLACK);
    }
    bar(x - 2 + 2 * f, y - 24, 4, sing ? 3 : 5, RGB(255, 190, 60));
    if (sing) bar(x - 2 + 2 * f, y - 19, 4, 3, RGB(255, 190, 60));
    bar(x - 7, y - 2, 5, 3, RGB(255, 190, 60));
    bar(x + 2, y - 2, 5, 3, RGB(255, 190, 60));
}

static void echo_keys(int32_t x, int s)                  /* an octave from F, as it is on the panel */
{
    static const int8_t AT[12] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6};
    int live = (eg.st == EK_CALL && ec_human(&eg, eg.caller) && (s == eg.caller)) || (eg.st == EK_ANSWER && (s != eg.caller || !eg.two));
    for (int pass = 0; pass < 2; pass++)
        for (int p = 0; p < 12; p++) {
            int white = EC_WHITE >> p & 1, on = e_sing[s] > 0.0f && eg.side == s && eg.last == p && !(eg.level == 2u && s == eg.caller);
            if (white == pass) continue;
            if (white) bar(x + AT[p] * 13, 190, 12, 24, on ? echo_ink(p) : live ? RGB(226, 222, 212) : RGB(92, 92, 108));
            else bar(x + AT[p] * 13 + 9, 190, 7, 13, on ? echo_ink(p) : live && !eg.whites ? RGB(70, 66, 92) : RGB(26, 24, 40));
        }
}

static void echo_scene(void)
{
    static const uint16_t SKY[6] = {RGB(18, 16, 48), RGB(32, 22, 66), RGB(56, 30, 82), RGB(92, 42, 92), RGB(140, 62, 92), RGB(190, 96, 88)};
    static const uint8_t STAR[10][2] = {{24, 34}, {52, 58}, {78, 30}, {97, 66}, {143, 38}, {163, 70}, {188, 28}, {212, 56}, {128, 80}, {40, 84}};
    int32_t top = e_demo ? 146 : 168, i, y;              /* the cliffs' edge */
    char t[8];
    for (i = 0; i < 6; i++) bar(0, i * 30, 240, 30, SKY[i]);
    for (i = 0; i < 10; i++) bar(STAR[i][0], STAR[i][1], 2, 2, (e_drawn / 400u + (uint32_t)i) % 5u ? RGB(190, 180, 220) : C_WHITE);
    bar(106, 34, 28, 36, RGB(250, 236, 196));            /* the moon */
    bar(102, 38, 36, 28, RGB(250, 236, 196));
    bar(112, 42, 7, 6, RGB(226, 208, 164));
    bar(122, 54, 9, 7, RGB(226, 208, 164));
    for (i = 0; i < 9; i++) {                            /* far hills */
        int32_t h = 12 + (i * 29 % 23);
        bar(60 + i * 14, top - h + 6, 14, 90, RGB(74, 34, 78));
    }
    for (y = 0; y < 90; y += 6) {                        /* the cliffs, rough where they face each other */
        int32_t in = (y * 7 / 6 * 13 % 9) + y / 8;
        bar(0, top + y, 82 - in, 6, y ? RGB(44, 30, 52) : RGB(92, 112, 70));
        bar(158 + in, top + y, 82 - in, 6, y ? RGB(44, 30, 52) : RGB(92, 112, 70));
    }
    for (i = 0; i < NORB; i++) {                         /* the notes: over the canyon in an arc, the higher the pitch the higher */
        float u = eo[i].t;
        int32_t x, p = eo[i].p;
        uint16_t c;
        if (u >= 1.0f) continue;
        c = echo_ink(p);
        x = (int32_t)(62.0f + 116.0f * u);
        if (eo[i].side) x = 240 - x;
        y = top - 24 - (int32_t)((eg.level == 2u ? 40.0f : 14.0f + 5.0f * (float)p) * 4.0f * u * (1.0f - u));
        bar(x - 5, y - 3, 10, 6, c);
        bar(x - 3, y - 5, 6, 10, c);
        bar(x - 2, y - 2, 3, 3, C_WHITE);
    }
    echo_owl(40, top, 0);
    echo_owl(200, top, 1);
    if (e_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++)
        for (i = 0; i < eg.hearts[s] && (eg.two || !s); i++) {
            int32_t x = s ? 225 - i * 14 : 6 + i * 14;
            uint16_t c = s ? C_OR : C_CY;
            bar(x, 6, 4, 5, c);
            bar(x + 6, 6, 4, 5, c);
            bar(x, 8, 10, 4, c);
            bar(x + 2, 12, 6, 2, c);
            bar(x + 4, 14, 2, 2, c);
        }
    if (!eg.two) {
        num(t, eg.points);
        blocks(234 - blocks_w(t, 3), 4, 3, t, C_WHITE);
    }
    {
        const char *w = eg.st == EK_READY ? eg.two ? eg.caller ? "RIGHT IS NEXT" : "LEFT IS NEXT" : "READY"
                      : eg.st == EK_CALL ? eg.two ? eg.caller ? "RIGHT CALLS" : "LEFT CALLS" : "LISTEN"
                      : eg.st == EK_ANSWER ? eg.two ? eg.caller ? "LEFT ANSWERS" : "RIGHT ANSWERS" : "YOUR TURN"
                      : eg.st == EK_GOOD ? "GOOD" : "WRONG NOTE";
        int mine = eg.st == EK_CALL || eg.st == EK_READY ? eg.caller : !eg.caller;
        centred(120, 6, 2, w, eg.st == EK_MISS ? RGB(255, 90, 80) : mine ? C_OR : C_CY);
    }
    if (eg.st == EK_READY && !eg.turn && eg.hearts[0] == eg.hearts[1]) {   /* before the first tune */
        bar(20, 82, 200, 40, C_BLACK);
        centred(120, 88, 2, eg.two ? "ONE CALLS A TUNE" : "THE FM-1 CALLS A TUNE", C_WHITE);
        centred(120, 104, 2, eg.two ? "THE OTHER SINGS IT BACK" : "SING IT BACK ON THE KEYS", C_WHITE);
    }
    bar(0, 184, 240, 56, C_BLACK);
    echo_keys(12, 0);
    echo_keys(137, 1);
    {   /* the tune: a block a note; filled as it is called, then again as it is answered */
        int32_t step = eg.n > 16 ? 7 : 13, x = 120 - eg.n * step / 2;
        int full = eg.st == EK_GOOD ? eg.n : eg.st == EK_READY ? 0 : eg.at;
        for (i = 0; i < eg.n; i++) {
            int32_t w = step - 3;
            if (i < full) bar(x + i * step, 222, w, 11, eg.st == EK_CALL && eg.level == 2u ? GREY : echo_ink(eg.tune[i]));
            else {
                bar(x + i * step, 222, w, 11, RGB(74, 72, 90));
                bar(x + i * step + 1, 223, w - 2, 9, C_BLACK);
            }
        }
        if (eg.st == EK_ANSWER && eg.t < 3.0f)           /* patience */
            bar(120 - (int32_t)(eg.t * 38.0f), 236, (int32_t)(eg.t * 76.0f), 3, RGB(255, 90, 80));
    }
}

#ifdef PLAT_HOST
static int echo_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)eg.points;
    else if (!strcmp(what, "phase")) *got = eg.st;
    else if (!strcmp(what, "caller")) *got = eg.caller;
    else if (!strcmp(what, "notes")) *got = eg.n;
    else if (!strcmp(what, "at")) *got = eg.at;
    else if (!strcmp(what, "hearts0")) *got = eg.hearts[0];
    else if (!strcmp(what, "hearts1")) *got = eg.hearts[1];
    else if (!strcmp(what, "lit")) *got = (int)ui_lit();
    else return 0;
    return 1;
}
#endif

static const cart_t ECHO_CART = {
    "ECHO", RGB(255, 165, 110),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"HEARTS", 3, 1, {"1", "3", "5"}}, {"KEYS", 2, 0, {"WHITE", "ALL"}}},
    echo_start, echo_step, echo_knob, echo_changes, echo_scene, CART_EXPECT(echo_expect), KEYS_LIVE};
