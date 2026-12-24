/* SPDX-License-Identifier: GPL-3.0-or-later
 * REEL: the controls, the drawing and the sound; the rules are in reel_rules.h.
 * The knob is the reel. Three keys a player, the same way round on both sides: row left, row right, strike (held: give line). */
#include "reel_rules.h"

enum { RL_VERSUS, RL_LEVEL, RL_SECS, RL_LAKE };
static lake_t lk;
static uint8_t w_demo, w_force;
static float w_owed, w_age, w_pop[2];     /* pop: how long a player's word (word[]) still shows */
static uint32_t w_drawn;
static const char *w_word[2];

static void reel_start(int demo)
{
    static const uint8_t SECS[3] = {60, 90, 120};
    w_demo = (uint8_t)demo;
    w_owed = w_age = w_pop[0] = w_pop[1] = 0.0f;
    w_force = 1;
    if (demo) rl_new(&lk, 1, 1, 1, 90.0f, 0, seed());
    else rl_new(&lk, 0, !opt(RL_VERSUS), opt(RL_LEVEL), (float)SECS[opt(RL_SECS)], opt(RL_LAKE), seed());
}

static void reel_event(uint32_t ev, const uint8_t *was)
{
    static const char *const WORD[RF_KINDS] = {"+1", "+2", "+4", "+8", "+10", "A BOOT"};
    int two = opt(RL_VERSUS);
    for (int s = 0; s < 2; s++) {
        const angler_t *p = &lk.p[s];
        const char *w = 0;
        if (p->got && p->got_t > 0.99f) w = WORD[p->got - 1];
        else if (p->st == RA_BROKEN && was[s] == RA_ON) w = "SNAP";
        else if (p->st == RA_IDLE && was[s] == RA_ON) w = ev & RLV_STEAL ? "STOLEN" : "GONE";
        else if (p->st == RA_IDLE && was[s] == RA_BITE) w = "MISSED";
        if (w) { w_word[s] = w; w_pop[s] = 1.0f; }
    }
    if (w_demo) return;
    if (ev & RLV_END) {
        static char line[28];
        char t[8];
        int l = lk.p[0].points, r = lk.p[1].points;
        num(line, (uint32_t)l);
        put(line, sizeof line, " TO ");
        num(t, (uint32_t)r);
        put(line, sizeof line, t);
        game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
    } else if (ev & RLV_SNAP) beep(87, 220);
    else if (ev & RLV_STEAL) beep(622, 200);
    else if (ev & RLV_LAND) note(lk.p[0].got_t > 0.99f ? 10465u : 13184u, 2);
    else if (ev & RLV_BOOT) beep(98, 260);
    else if (ev & RLV_STRIKE) beep(523, 70);
    else if (ev & RLV_BITE) beep(988, 40);
    else if (ev & RLV_LOST) beep(165, 140);
    else if (ev & RLV_LAST) beep(880, 300);
    else if (ev & RLV_RUN) beep(247, 60);
}

static void reel_step(float dt)
{
    uint32_t k = keys_down();
    w_age += dt;
    if (!w_demo) {                  /* alone, either three */
        int two = opt(RL_VERSUS), l = !two;
        angler_t *a = &lk.p[0], *b = &lk.p[1];
        a->left = (k & TF_KL0) || (l && (k & TF_KR0));
        a->right = (k & TF_KL1) || (l && (k & TF_KR1));
        a->strike = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            b->left = (k & TF_KR0) != 0u;
            b->right = (k & TF_KR1) != 0u;
            b->strike = (k & TF_KR2) != 0u;
        }
    }
    for (int s = 0; s < 2; s++) if (w_pop[s] > 0.0f) w_pop[s] -= dt;
    for (w_owed += dt; w_owed >= STEP; w_owed -= STEP) {
        uint8_t was[2] = {lk.p[0].st, lk.p[1].st};
        uint32_t ev = rl_step(&lk);
        if (ev) reel_event(ev, was);
        if (w_demo && lk.over) reel_start(1);
    }
}

static void reel_knob(int k, int32_t d, int fast)        /* two players: SELECT left, K1 right; one: any knob. Clockwise winds in */
{
    int s = opt(RL_VERSUS) && k == 0;
    if (opt(RL_VERSUS) && k != KNOB_SEL && k != 0) return;
    for (int32_t i = 0; i < (d < 0 ? -d : d); i++) rl_wind(&lk, s, d > 0 ? 1 : -1, fast);
    if (lk.p[s].st == RA_ON) beep(400u + (uint32_t)(lk.p[s].tight * 900.0f), 7);         /* the line sings higher as it tightens */
}

static void reel_changes(void)
{
    uint32_t now = plat_ms();
    if (!w_force && now - w_drawn < 33u) return;
    w_force = 0;
    w_drawn = now;
    dirty(0, 0, 240, w_demo ? DEMO_H : 240);
}

static void reel_fish(int32_t x, int32_t y, int kind, int right, int up)
{
    static const uint16_t BODY[RF_KINDS] = {RGB(170, 200, 210), RGB(120, 190, 90), RGB(222, 130, 62), RGB(126, 104, 150), RGB(255, 214, 70), RGB(112, 78, 52)};
    static const uint16_t FIN[RF_KINDS] = {RGB(110, 146, 164), RGB(226, 110, 60), RGB(166, 84, 40), RGB(84, 66, 106), RGB(226, 150, 30), RGB(74, 50, 34)};
    static const uint8_t LEN[RF_KINDS] = {5, 8, 11, 16, 10, 0}, TALL[RF_KINDS] = {1, 3, 5, 5, 4, 0};
    int32_t l = LEN[kind], h = TALL[kind], d = right ? 1 : -1, wag = (int32_t)(w_drawn / 110u & 1u);
    if (kind == RF_BOOT) {
        bar(x - 4, y - 8, 7, 11, BODY[kind]);
        bar(x - 4, y + 3, 13, 5, BODY[kind]);
        bar(x - 4, y + 7, 13, 2, FIN[kind]);
        bar(x - 5, y - 9, 9, 2, FIN[kind]);
        return;
    }
    if (up) {                            /* on the line: nose up, below the hook */
        for (int32_t i = 0; i < l * 2; i += 2) {
            int32_t w = i < l ? 1 + h * i / l : h - h * (i - l) / l;
            bar(x - w, y + i, w * 2 + 1, 2, BODY[kind]);
        }
        bar(x - h - 1 + wag, y + l * 2, h * 2 + 2, 3, FIN[kind]);
        bar(x, y + 3, 2, 2, C_BLACK);
        return;
    }
    for (int32_t i = -l; i < l; i += 2) {
        int32_t a = i < 0 ? -i : i, w = 1 + h - h * a / l;
        bar(x + i, y - w, 2, w * 2, BODY[kind]);
    }
    bar(x - d * (l + 2) - 2, y - h + wag, 4, h * 2, FIN[kind]);
    bar(x - 2, y - h - 2, 5, 2, FIN[kind]);
    if (kind == RF_CAT) { bar(x + d * l - 1, y + 3, 2, 5, FIN[kind]); bar(x + d * (l - 4) - 1, y + 4, 2, 5, FIN[kind]); }
    bar(x + d * (l - 4), y - 2, 2, 2, C_BLACK);
}

static void reel_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t n = (y1 > y0 ? y1 - y0 : y0 - y1) / 3 + 1;
    for (int32_t i = 0; i <= n; i++) bar(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, 1, 3, c);
}

static void reel_scene(void)
{
    static const uint16_t WATER[6] = {RGB(58, 140, 164), RGB(42, 116, 148), RGB(30, 94, 130), RGB(22, 74, 110), RGB(16, 56, 90), RGB(12, 42, 72)};
    static const uint16_t COAT[2] = {RGB(70, 225, 240), RGB(255, 150, 50)};
    int32_t top = w_demo ? 66 : 78, i, x, y;        /* the surface */
    char t[8];
    bar(0, 0, 240, 28, RGB(250, 196, 130));              /* dawn */
    bar(0, 28, 240, 24, RGB(252, 214, 158));
    bar(0, 52, 240, 30, RGB(254, 232, 190));
    sumo_disc(176, top - 22, 13, RGB(255, 248, 224));
    for (i = 0; i < 9; i++) {                            /* hills and firs */
        x = i * 31 - 6;
        bar(x, top - 12 - i * 5 % 9, 31, 24, RGB(110, 128, 120));
        for (y = 0; y < 4; y++) bar(x + 8 - y * 2, top - 26 - i * 5 % 9 + y * 5, 3 + y * 4, 5, RGB(70, 96, 88));
    }
    for (i = 0; i < 6; i++) bar(0, top + i * 28, 240, i == 5 ? 60 : 28, WATER[i]);
    bar(0, 230, 240, 10, RGB(96, 84, 62));
    for (i = 0; i < 9; i++) { x = i * 29 + 5; for (y = 0; y < 5; y++) bar(x + (int32_t)((w_drawn / 380u + (uint32_t)(y + i)) & 1u) * 2, 228 - y * 4 - i % 3 * 3, 2, 5, RGB(44, 110, 84)); }
    for (i = 0; i < 12; i++) bar((i * 47 + (int32_t)(w_drawn / 160u)) % 250 - 8, top + 3 + i * 7 % 18, 8, 1, RGB(130, 196, 206));
    for (i = 0; i < RL_FISH; i++) if (!lk.f[i].on) reel_fish((int32_t)lk.f[i].x, top + (int32_t)lk.f[i].y, lk.f[i].kind, lk.f[i].v > 0.0f, 0);
    for (int s = 0; s < 2; s++) {
        const angler_t *p = &lk.p[s];
        int32_t d = s ? -1 : 1, bx = (int32_t)p->x, by = top + (int32_t)(dr_sin((float)(w_drawn % 3600u) * 0.1f + 90.0f * (float)s) * 1.5f), tx = (int32_t)rl_tip(&lk, s), bend = p->st == RA_ON ? 2 + (int32_t)(p->tight * 9.0f) : 0, hx = (int32_t)p->hx, hy = top + (int32_t)p->hy;
        uint16_t line = p->st != RA_ON ? RGB(236, 240, 236) : p->tight > 0.8f ? w_drawn / 60u & 1u ? RGB(255, 80, 60) : C_WHITE : p->tight > 0.6f ? RGB(255, 210, 90) : RGB(236, 240, 236);
        if (p->st != RA_BROKEN) {
            reel_line(tx, by - 24 + bend, hx, hy, line);
            if (p->st == RA_ON) reel_fish(hx, hy, lk.f[p->fish].kind, 0, 1);
            else {
                if (p->st == RA_BITE) reel_fish(hx + d * (4 + (int32_t)(w_drawn / 50u & 1u) * 2), hy, lk.f[p->fish].kind, d < 0, 0);
                bar(hx, hy, 2, 6, C_WHITE);              /* the hook and its worm */
                bar(hx - 3, hy + 4, 3, 2, C_WHITE);
                bar(hx - 3, hy + 2, 2, 2, RGB(255, 120, 130));
            }
        } else reel_line(tx, by - 24, tx + d * 5, by - 8, RGB(236, 240, 236));
        bar(bx - 18, by - 5, 36, 5, RGB(150, 92, 54));   /* the boat, the angler, the rod */
        bar(bx - 15, by, 30, 4, RGB(112, 66, 40));
        bar(bx - 11, by + 4, 22, 2, RGB(84, 48, 30));
        bar(bx - 5, by - 15, 9, 11, COAT[s]);
        bar(bx - 3, by - 22, 6, 7, RGB(240, 196, 156));
        bar(bx - 6, by - 24, 12, 3, RGB(92, 74, 52));
        bar(bx - 3, by - 27, 6, 3, RGB(92, 74, 52));
        reel_line(bx + d * 4, by - 11, tx, by - 24 + bend, RGB(70, 50, 36));
        bar(bx + d * 4 - 2, by - 12, 4, 4, RGB(40, 40, 48));
        if (p->st == RA_BITE && w_drawn / 80u & 1u) { centred(bx, by - 42, 2, "!!", RGB(200, 40, 40)); }
        if (w_pop[s] > 0.0f) {
            y = by - 42 - (int32_t)((1.0f - w_pop[s]) * 6.0f);
            x = bx < 34 ? 34 : bx > 206 ? 206 : bx;
            centred(x + 1, y + 1, 2, w_word[s], C_BLACK);
            centred(x, y, 2, w_word[s], C_WHITE);
        }
    }
    if (w_demo) return;
    bar(0, 0, 240, 24, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const angler_t *p = &lk.p[s];
        int32_t w = (int32_t)(u_clamp(p->tight, 0.0f, 1.0f) * 60.0f), l = s ? 140 : 40;
        num(t, (uint32_t)p->points);
        blocks(s ? 236 - blocks_w(t, 3) : 4, 5, 3, t, COAT[s]);
        if (p->st == RA_ON) {                            /* the line's tension: slack, good, too much */
            bar(l, 7, 60, 10, RGB(40, 44, 54));
            bar(s ? l + 60 - w : l, 7, w, 10, p->tight > 0.8f ? RGB(255, 80, 60) : p->tight > 0.6f ? RGB(255, 210, 90) : p->tight < 0.12f ? RGB(120, 150, 200) : RGB(100, 220, 130));
            bar(s ? l + 11 : l + 48, 5, 1, 14, C_WHITE);
        } else if (p->st == RA_BITE) centred(l + 30, 7, 2, "STRIKE", w_drawn / 80u & 1u ? C_WHITE : RGB(255, 210, 90));
    }
    num(t, (uint32_t)(lk.time + 0.99f));
    centred(120, 7, 2, t, lk.time < 10.0f && w_drawn / 200u & 1u ? RGB(255, 90, 70) : C_WHITE);
    if (w_age < 4.0f) {
        bar(12, 172, 216, 58, C_BLACK);
        centred(120, 179, 2, opt(RL_VERSUS) ? "SELECT AND K1 ARE REELS" : "ANY KNOB IS THE REEL", C_WHITE);
        centred(120, 195, 2, "KEYS LEFT - RIGHT - STRIKE", RGB(255, 225, 110));
        centred(120, 211, 2, "HOLD STRIKE TO GIVE LINE", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int reel_expect(const char *what, int *got)
{
    if (!strcmp(what, "depth0")) *got = (int)(lk.p[0].hy + 0.5f);
    else if (!strcmp(what, "depth1")) *got = (int)(lk.p[1].hy + 0.5f);
    else if (!strcmp(what, "x0")) *got = (int)lk.p[0].x;
    else if (!strcmp(what, "x1")) *got = (int)lk.p[1].x;
    else if (!strcmp(what, "points1")) *got = lk.p[1].points;
    else if (!strcmp(what, "time")) *got = (int)lk.time;
    else return 0;
    return 1;
}
#endif

static const cart_t REEL_CART = {
    "REEL", RGB(255, 170, 120),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"60", "90", "120"}}, {"LAKE", 2, 0, {"CALM", "WILD"}}},
    reel_start, reel_step, reel_knob, reel_changes, reel_scene, CART_EXPECT(reel_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
