/* SPDX-License-Identifier: GPL-3.0-or-later
 * TANK FIGHT: the controls, the drawing and the sound; the rules are in tank_rules.h.
 * Three keys a player, the same way round on both sides: drive, fire, the special round. */
#include "tank_rules.h"

enum { TF_VERSUS, TF_LEVEL, TF_WINS, TF_LAND };
#define TF_KL0 (1u << 0)                 /* the three lowest white keys, and the three highest */
#define TF_KL1 (1u << 2)
#define TF_KL2 (1u << 4)
#define TF_KR0 (1u << 23)
#define TF_KR1 (1u << 24)
#define TF_KR2 (1u << 26)
static fight_t fg;
static uint8_t f_demo, f_force;
static float f_owed, f_pop[2];           /* f_pop: how long a tank's lost health still shows */
static uint32_t f_drawn, f_blast, f_spark;

static void tank_start(int demo)
{
    f_demo = (uint8_t)demo;
    f_owed = f_pop[0] = f_pop[1] = 0.0f;
    f_force = 1;
    f_blast = f_spark = 0;
    if (demo) tf_new(&fg, 1, 1, 1, 9, (int)(plat_ms() / 9u % 4u), seed());
    else tf_new(&fg, 0, !opt(TF_VERSUS), opt(TF_LEVEL), 1 + opt(TF_WINS), opt(TF_LAND), seed());
}

static void tank_event(uint32_t ev)
{
    uint32_t now = plat_ms();
    int two = opt(TF_VERSUS);
    if (ev & FEV_BLAST) f_blast = now | 1u;
    if (ev & (FEV_HIT | FEV_BLAST)) {
        f_spark = now | 1u;
        for (int s = 0; s < 2; s++) if (fg.hurt[s] && f_pop[s] <= 0.0f) f_pop[s] = 0.7f;
    }
    if (f_demo) return;
    if (ev & FEV_END) {
        static char line[28];
        char t[8];
        int left = fg.win == 1;
        num(line, fg.score[0]);
        put(line, sizeof line, " TO ");
        num(t, fg.score[1]);
        put(line, sizeof line, t);
        game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", line, two || left);
    } else if (ev & FEV_ROUND) {
        beep(52, 450);
        say(!fg.p[0].hp && !fg.p[1].hp ? "BOTH OUT" : fg.p[1].hp ? two ? "RIGHT WINS THE ROUND" : "FM-1 WINS THE ROUND" : two ? "LEFT WINS THE ROUND" : "YOU WIN THE ROUND", "");
    } else if (ev & FEV_BLAST) beep(62, 340);
    else if (ev & FEV_HIT) beep(123, 90);
    else if (ev & FEV_BIG) beep(87, 160);
    else if (ev & FEV_GO) beep(659, 180);
    else if (ev & FEV_LOADED) beep(988, 90);
    else if (ev & FEV_HOT) beep(147, 200);
    else if (ev & FEV_COOL) beep(494, 70);
    else if (ev & FEV_FIRE) beep(233, 32);
    else if (ev & FEV_WALL) beep(98, 60);
}

static void tank_step(float dt)
{
    uint32_t k = keys_down();
    if (!f_demo) {                       /* alone, either three */
        int two = opt(TF_VERSUS), l = !two;
        tank_t *a = &fg.p[0], *b = &fg.p[1];
        a->drive = (k & TF_KL0) || (l && (k & TF_KR0));
        a->fire = (k & TF_KL1) || (l && (k & TF_KR1));
        a->big = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            b->drive = (k & TF_KR0) != 0u;
            b->fire = (k & TF_KR1) != 0u;
            b->big = (k & TF_KR2) != 0u;
        }
    }
    for (int s = 0; s < 2; s++) if (f_pop[s] > 0.0f && (f_pop[s] -= dt) <= 0.0f) fg.hurt[s] = 0;
    for (f_owed += dt; f_owed >= STEP; f_owed -= STEP) {
        uint32_t ev = tf_step(&fg);
        if (ev) tank_event(ev);
        if (f_demo && fg.st == FK_OVER) tank_start(1);
    }
}

static void tank_knob(int k, int32_t d, int fast)        /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(TF_VERSUS) && k != KNOB_SEL && k != 0) return;
    tf_turn(&fg, opt(TF_VERSUS) && k == 0, (fast ? 20.0f : 12.0f) * (float)d);
}

static void tank_changes(void)
{
    uint32_t now = plat_ms();
    if (!f_force && now - f_drawn < 33u) return;
    f_force = 0;
    f_drawn = now;
    dirty(0, 0, 240, f_demo ? DEMO_H : 240);
}

static void tank_one(int s, int32_t y0)
{
    static const uint16_t BODY[2] = {RGB(44, 164, 180), RGB(232, 122, 46)}, DARK[2] = {RGB(20, 92, 108), RGB(148, 66, 22)};
    const tank_t *p = &fg.p[s];
    float hs = dr_sin(p->a), hc = -dr_cos(p->a);
    int32_t x = (int32_t)(p->x + 0.5f), y = y0 + (int32_t)(p->y + 0.5f), roll = p->drive ? (int32_t)(f_drawn / 60u) : 0;
    int dead = !p->hp, hot = p->cool > 0.0f;
    for (int32_t v = -6; v <= 6; v += 2)                 /* the tracks, the hull between them */
        for (int32_t u = -7; u <= 7; u += 2) {
            int track = v < -3 || v > 3;
            uint16_t c = dead ? RGB(52, 46, 46) : track ? ((u + 9) / 2 + roll) & 1 ? RGB(34, 32, 36) : RGB(84, 80, 84) : u < -5 ? DARK[s] : BODY[s];
            if (!track && (u > 6 || u < -6)) continue;
            bar(x + (int32_t)(hs * (float)u - hc * (float)v) - 1, y + (int32_t)(hc * (float)u + hs * (float)v) - 1, 3, 3, c);
        }
    for (int32_t u = 2; u <= 12; u += 2)                 /* the gun: red while it cools, bright at the end with the special in */
        bar(x + (int32_t)(hs * (float)u) - 1, y + (int32_t)(hc * (float)u) - 1, 3, 3,
            dead ? RGB(40, 36, 36) : u == 12 && p->special <= 0.0f && f_drawn / 120u & 1u ? RGB(255, 240, 110) : hot ? RGB(236, 80, 60) : RGB(226, 226, 220));
    sumo_disc(x, y, 4, dead ? RGB(40, 36, 36) : DARK[s]);
    if (!dead) bar(x - 1, y - 1, 2, 2, RGB(240, 240, 230));
    if (dead)
        for (int32_t i = 0; i < 4; i++) {                /* smoke */
            int32_t q = (int32_t)(f_drawn / 40u + (uint32_t)i * 9u) % 36;
            sumo_disc(x + (i & 1 ? q / 5 : -q / 6), y - q, 2 + q / 9, i & 1 ? RGB(90, 86, 86) : RGB(122, 116, 112));
        }
}

static void tank_scene(void)
{
    static const uint16_t LAND[4][2] = {{RGB(176, 148, 104), RGB(164, 136, 94)}, {RGB(128, 144, 92), RGB(118, 134, 84)},
                                        {RGB(108, 130, 78), RGB(98, 120, 70)}, {RGB(150, 142, 134), RGB(138, 130, 122)}};
    int32_t y0 = f_demo ? -18 : 36, i, x, y;
    char t[8];
    bar(0, 0, 240, 240, LAND[fg.land][0]);
    for (i = 0; i < 46; i++) bar(i * 71 % 238, y0 + i * 43 % 202, 3, 2, LAND[fg.land][1]);
    for (int r = 0; r < TF_ROWS; r++) {
        y = y0 + r * TF_T;
        if (y + TF_T <= oy || y >= oy + (int32_t)cv_h) continue;
        for (int c = 0; c < TF_COLS; c++) {
            x = c * TF_T;
            switch (fg.map[r][c]) {
            case TT_STEEL:
                bar(x, y, 12, 12, RGB(86, 92, 104));
                bar(x, y, 12, 2, RGB(160, 168, 182));
                bar(x, y + 10, 12, 2, RGB(48, 52, 62));
                bar(x + 5, y + 5, 2, 2, RGB(48, 52, 62));
                break;
            case TT_BRICK:
                bar(x, y, 12, 12, RGB(92, 48, 38));
                for (i = 0; i < 3; i++) {
                    if (3 - i > fg.hp[r][c]) continue;   /* it crumbles from the top */
                    bar(x + (i & 1 ? 0 : 1), y + i * 4, i & 1 ? 5 : 10, 3, RGB(190, 92, 62));
                    if (i & 1) bar(x + 6, y + i * 4, 6, 3, RGB(190, 92, 62));
                }
                break;
            case TT_WATER:
                bar(x, y, 12, 12, RGB(48, 104, 158));
                bar(x + (int32_t)((f_drawn / 220u + (uint32_t)(r * 5 + c * 3)) % 8u), y + 5, 4, 1, RGB(140, 190, 226));
                break;
            default:
                break;
            }
        }
    }
    tank_one(0, y0);
    tank_one(1, y0);
    for (int r = 0; r < TF_ROWS; r++)                    /* the bushes last: they cover a tank */
        for (int c = 0; c < TF_COLS; c++)
            if (fg.map[r][c] == TT_BUSH) {
                x = c * TF_T;
                y = y0 + r * TF_T;
                bar(x, y + 1, 12, 10, RGB(50, 96, 46));
                bar(x + 1, y, 10, 12, RGB(50, 96, 46));
                bar(x + 2, y + 2, 4, 3, RGB(96, 152, 70));
                bar(x + 7, y + 6, 3, 3, RGB(96, 152, 70));
                bar(x + 3, y + 8, 2, 2, RGB(30, 66, 32));
            }
    for (i = 0; i < TF_SHOTS; i++) {
        const round_t *b = &fg.s[i];
        if (!b->on) continue;
        x = (int32_t)b->x;
        y = y0 + (int32_t)b->y;
        if (b->big) {
            sumo_disc(x - (int32_t)(b->dx * 6.0f), y - (int32_t)(b->dy * 6.0f), 3, RGB(240, 110, 40));
            sumo_disc(x, y, 5, RGB(70, 30, 20));
            sumo_disc(x, y, 4, RGB(255, 232, 110));
        } else {
            bar(x - 2, y - 2, 5, 5, RGB(50, 40, 36));
            bar(x - 1, y - 1, 3, 3, b->by ? RGB(255, 214, 150) : RGB(180, 246, 255));
        }
    }
    if (f_blast && f_drawn - f_blast < 420u) {
        int32_t r = 8 + (int32_t)(f_drawn - f_blast) / 14;
        if (r > 28) r = 28;
        sumo_disc((int32_t)fg.bx, y0 + (int32_t)fg.by, r, RGB(236, 92, 40));
        sumo_disc((int32_t)fg.bx, y0 + (int32_t)fg.by, r * 2 / 3, RGB(255, 190, 70));
        sumo_disc((int32_t)fg.bx, y0 + (int32_t)fg.by, r / 3, RGB(255, 250, 210));
    } else if (f_spark && f_drawn - f_spark < 160u)
        for (i = 0; i < 6; i++) bar((int32_t)(fg.hx + dr_sin(60.0f * (float)i) * 10.0f) - 1, y0 + (int32_t)(fg.hy - dr_cos(60.0f * (float)i) * 10.0f) - 1, 3, 3, C_WHITE);
    if (f_demo) return;
    for (int s = 0; s < 2; s++)
        if (f_pop[s] > 0.0f && fg.hurt[s]) {             /* the health just lost, over the tank */
            t[0] = '-'; t[1] = 0;
            num(t + 1, (uint32_t)fg.hurt[s]);
            y = y0 + (int32_t)fg.p[s].y - 24 - (int32_t)((0.7f - f_pop[s]) * 14.0f);
            centred((int32_t)fg.p[s].x + 1, y + 1, 2, t, C_BLACK);
            centred((int32_t)fg.p[s].x, y, 2, t, C_WHITE);
        }
    bar(0, 0, 240, 36, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const tank_t *p = &fg.p[s];
        int32_t w = p->hp * 72 / 100, l = s ? 136 : 4;
        uint16_t ink = s ? C_OR : C_CY;
        num(t, (uint32_t)p->hp);                         /* the health */
        blocks(s ? 236 - blocks_w(t, 2) : 4, 3, 2, t, C_WHITE);
        bar(s ? 136 : 32, 3, 72, 10, RGB(54, 50, 56));
        bar(s ? 208 - w : 32, 3, w, 10, p->hp <= 25 ? f_drawn / 160u & 1u ? RGB(255, 70, 60) : RGB(170, 40, 40) : ink);
        if (p->cool > 0.0f) {                            /* the rounds; a hot gun's bar goes down */
            bar(l, 16, 100, 7, RGB(54, 50, 56));
            bar(s ? l + 100 - (int32_t)(p->cool * 20.0f) : l, 16, (int32_t)(p->cool * 20.0f), 7, RGB(236, 80, 60));
        } else
            for (i = 0; i < TF_MAG; i++) bar(s ? 224 - i * 88 / 6 : 4 + i * 88 / 6, 16, 12, 7, i < p->rounds ? RGB(226, 226, 220) : RGB(54, 50, 56));
        w = (int32_t)((TF_SPECIAL - p->special) * 10.0f);
        bar(l, 26, 100, 7, RGB(54, 50, 56));             /* the special */
        bar(s ? l + 100 - w : l, 26, w, 7, p->special > 0.0f ? RGB(150, 124, 40) : f_drawn / 160u & 1u ? RGB(255, 240, 110) : RGB(255, 196, 50));
        for (i = 0; i < fg.to; i++) bar(s ? 123 : 111, 4 + i * 10, 7, 7, i < fg.score[s] ? ink : RGB(54, 50, 56));
    }
    if (fg.st == FK_READY) {
        char line[12] = "ROUND ";
        num(t, fg.round);
        put(line, sizeof line, t);
        bar(16, 76, 208, fg.round == 1 ? 72 : 30, C_BLACK);
        centred(120, 84, 3, line, C_WHITE);
        if (fg.round == 1) {
            centred(120, 108, 2, opt(TF_VERSUS) ? "SELECT AND K1 TURN" : "ANY KNOB TURNS", C_WHITE);
            centred(120, 122, 2, "THREE LIT KEYS", RGB(255, 225, 110));
            centred(120, 136, 2, "DRIVE - FIRE - SPECIAL", RGB(255, 225, 110));
        }
    }
}

#ifdef PLAT_HOST
static int tank_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = fg.st;
    else if (!strcmp(what, "hp0")) *got = fg.p[0].hp;
    else if (!strcmp(what, "hp1")) *got = fg.p[1].hp;
    else if (!strcmp(what, "head0")) *got = (int)(fg.p[0].a + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(fg.p[1].a + 0.5f);
    else if (!strcmp(what, "x0")) *got = (int)fg.p[0].x;
    else if (!strcmp(what, "x1")) *got = (int)fg.p[1].x;
    else if (!strcmp(what, "rounds0")) *got = fg.p[0].rounds;
    else if (!strcmp(what, "cool0")) *got = (int)(fg.p[0].cool * 10.0f);
    else if (!strcmp(what, "special0")) *got = (int)(fg.p[0].special * 10.0f);
    else return 0;
    return 1;
}
#endif

static const cart_t TANK_CART = {
    "TANK FIGHT", RGB(240, 214, 130),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"WINS", 3, 1, {"1", "2", "3"}}, {"MAP", 4, 0, {"YARD", "RIVER", "WOODS", "RUINS"}}},
    tank_start, tank_step, tank_knob, tank_changes, tank_scene, CART_EXPECT(tank_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
