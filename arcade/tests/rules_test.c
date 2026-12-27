/* The games' rules alone: cc -O2 -Wall arcade/tests/rules_test.c -o /tmp/rules_test && /tmp/rules_test */
#include <stdio.h>
#include "../games/comet_rules.h"
#include "../games/moths_rules.h"
#include "../games/trench_rules.h"
#include "../games/kiln_rules.h"
#include "../games/drone_rules.h"
#include "../games/brood_rules.h"
#include "../games/echo_rules.h"
#include "../games/sumo_rules.h"
#include "../games/tandem_rules.h"
#include "../games/ink_rules.h"
#include "../games/mortar_rules.h"
#include "../games/beacon_rules.h"
#include "../games/saucer_rules.h"
#include "../games/tank_rules.h"
#include "../games/harpoon_rules.h"
#include "../games/reel_rules.h"
#include "../games/orbit_rules.h"
#include "../games/forge_rules.h"
#include "../games/yarn_rules.h"
#include "../games/hoops_rules.h"
#include "../games/puck_rules.h"
#include "../games/slugger_rules.h"
#include "../games/tag_rules.h"
#include "../games/tow_rules.h"
#include "../games/glider_rules.h"
#include "../games/doors_rules.h"
#include "../games/vroom_rules.h"
#include "../games/boxing_rules.h"
#include "../games/crag_rules.h"
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
static const char *const N[] = {"EASY", "NORMAL", "HARD"};

int main(void)
{
    comet_t c;
    moths_t m;
    static trench_t t;
    static kiln_t k;
    static drone_t d;
    static brood_t b;
    static echo_t e;
    static sumo_t u;
    static tandem_t n;
    static ink_t k2;
    static mortar_t mr;
    static beacon_t be;
    static saucer_t sc;
    static fight_t tk;
    static hunt_t hu;
    static lake_t lg2;
    static space_t sp;
    static shop_t sh;
    static room_t yr;
    static court_t ct;
    static tag_t tg;
    static tow_t tw;
    static glide_t gl;
    static yard_t yd;
    static rush_t vr;
    static bout_t bx;
    static crag_t crg;
    static rink_t rk;
    static park_t bp;
    for (int mode = 0; mode < 3; mode++)
        for (int lv = 0; lv < 3; lv++) {                 /* the computer against itself: every match ends */
            long hits = 0, points = 0, steps = 0;
            for (uint32_t s = 1; s <= 200; s++) {
                co_new(&c, 240.0f, 1, 1, lv, 7, mode, s * 2654435761u);
                for (long n = 0; !c.over; n++, steps++) {
                    uint32_t ev = co_step(&c);
                    CHECK(n < 2000000);
                    CHECK(c.y >= 0.0f && c.y <= 240.0f && c.pad[0] >= 20.0f && c.pad[0] <= 220.0f);
                    hits += !!(ev & EV_HIT); points += !!(ev & EV_POINT);
                }
            }
            printf("COMET  %-6s sun %d: %.1f hits a rally, a match to 7 takes %.0f s\n", N[lv], mode, (double)hits / points, steps * STEP / 200);
            CHECK(hits > points);
            co_new(&c, 240.0f, 0, 1, lv, 7, mode, 77);   /* a perfect player always wins */
            while (!c.over) {
                if (c.wait <= 0.0f) c.want[0] = c.pad[0] = u_clamp(c.y + 6.0f, 20.0f, 220.0f);
                co_step(&c);
            }
            CHECK(c.over == 1);
        }
    co_new(&c, 240.0f, 0, 0, 1, 7, SUN_STILL, 9);        /* shields stop at the walls */
    co_move(&c, 0, -999.0f);
    co_move(&c, 1, 999.0f);
    for (int i = 0; i < 200; i++) co_step(&c);
    CHECK(c.pad[0] < 20.5f && c.pad[1] > 219.5f);
    for (int lv = 0; lv < 3; lv++) {
        double sum = 0; int lo = 9999, hi = 0;
        for (uint32_t s = 1; s <= 200; s++) {
            mo_new(&m, 240.0f, 1, 1, lv, 90.0f, 1, s * 2654435761u);
            while (!m.over) {
                mo_step(&m);
                for (int k = 0; k < 2; k++) CHECK(m.k[k].len >= 0.0f && m.k[k].len <= MO_REACH + 2.0f && m.k[k].y >= 17.0f && m.k[k].y <= 219.0f);
            }
            for (int k = 0; k < 2; k++) { int v = m.k[k].score; sum += v; if (v < lo) lo = v; if (v > hi) hi = v; }
        }
        printf("MOTHS  %-6s a computer gecko eats %.0f in 90 s (%d to %d)\n", N[lv], sum / 400, lo, hi);
        CHECK(lo > 0);
    }
    mo_new(&m, 240.0f, 0, 0, 1, 60.0f, 1, 5);            /* a held tongue reaches its end, comes home once, and stops the climb */
    for (int i = 0; i < MO_NBUG; i++) m.b[i].away = 99.0f;
    m.k[0].trig = 1;
    { float far = 0.0f, y = m.k[0].y; int flicks = 0;
      for (int i = 0; i < 600; i++) { mo_move(&m, 0, m.k[0].out ? 5.0f : 0.0f); flicks += !!(mo_step(&m) & MEV_FLICK); if (m.k[0].len > far) far = m.k[0].len; }
      CHECK(far >= MO_REACH && far < MO_REACH + 2.0f && flicks == 1 && m.k[0].len == 0.0f && u_abs(m.k[0].y - y) < 1.0f); }
    mo_new(&m, 240.0f, 0, 0, 1, 60.0f, 1, 5);            /* a gold moth is worth 3 when it is home; a wasp stings */
    for (int i = 0; i < MO_NBUG; i++) m.b[i].away = 99.0f;
    m.b[3].away = 0.0f; m.b[3].kind = BUG_GOLD; m.b[3].x = 90.0f; m.b[3].y = m.k[0].y; m.b[3].turn = 9.0f;
    m.k[0].trig = 1;
    { int caught = 0; for (int i = 0; i < 400; i++) { uint32_t ev = mo_step(&m); if (ev & MEV_CATCH) { caught = 1; CHECK(m.k[0].score == 0); } } CHECK(caught && m.k[0].score == 3); }
    m.k[0].trig = 0; mo_step(&m); m.k[0].trig = 1;
    for (int i = 0; i < MO_NBUG; i++) m.b[i].away = 99.0f;
    m.b[0].away = 0.0f; m.b[0].x = 90.0f; m.b[0].y = m.k[0].y; m.b[0].turn = 9.0f;
    { int stung = 0; for (int i = 0; i < 200; i++) stung |= !!(mo_step(&m) & MEV_STING); CHECK(stung && m.k[0].stun > 0.0f && m.k[0].score == 3); }
    for (int lv = 0; lv < 3; lv++) {
        double depth = 0, pts = 0; int isles = 0, bubbles = 0, doors = 0, lo = 1 << 30;
        for (uint32_t s = 1; s <= 200; s++) {
            tr_new(&t, lv, 3, s * 2654435761u);
            for (long n = 0; !t.over && n < 150000; n++) {
                tr_pilot(&t);
                { uint32_t ev = tr_step(&t); doors += !!(ev & TEV_DOOR); bubbles += !!(ev & TEV_AIR); }
                int32_t r = tr_row(t.top + 120.0f) % TR_NROW;
                CHECK(t.wl[r] >= 3 && t.wr[r] <= 237 && t.wr[r] - t.wl[r] > 60);
                if (t.ir[r]) {                           /* both channels let the submarine by */
                    isles++;
                    CHECK(t.il[r] - t.wl[r] >= 26 && t.wr[r] - t.ir[r] >= 26 && t.ir[r] > t.il[r]);
                }
            }
            depth += t.top / TR_ROW; pts += t.points;
            if ((int)t.top / TR_ROW < lo) lo = (int)t.top / TR_ROW;
        }
        printf("TRENCH %-6s the pilot gets %.0f rows down (at least %d), %.0f points, %.1f doors, %.1f bubbles\n", N[lv], depth / 200, lo, pts / 200, doors / 200.0, bubbles / 200.0);
        CHECK(doors > 100 && isles > 1000 && bubbles > 200);
    }
    tr_new(&t, 1, 3, 5);                                 /* a door sinks a boat that doesn't shoot; three hits open it */
    for (int k = 0; k < 2; k++) {
        uint32_t seen = 0;
        tr_new(&t, 1, 3, 5);
        for (int i = 0; i < TR_NOBJ; i++) t.o[i].kind = OB_NONE;
        t.next_ob = t.next_air = t.next_isle = 99999;
        t.trail = 0;
        tr_add(&t, OB_DOOR, 120.0f, 20);
        t.fire = (uint8_t)k;
        for (int i = 0; i < 900; i++) { int32_t r = tr_row(t.top + 60.0f) % TR_NROW; t.want = (float)(t.wl[r] + t.wr[r]) * 0.5f; seen |= tr_step(&t); }
        CHECK(k ? (seen & TEV_DOOR) && !(seen & TEV_CRASH) && t.hulls == 3 : (seen & TEV_CRASH) && t.hulls == 2);
    }
    { uint32_t was, seen = 0;                            /* pearls: 2, 4, 6; a missed one starts again */
      tr_new(&t, 1, 3, 5);
      for (int i = 0; i < TR_NOBJ; i++) t.o[i].kind = OB_NONE;
      t.next_ob = t.next_air = t.next_isle = 99999;
      for (int i = 0; i < 3; i++) tr_add(&t, OB_PEARL, 120.0f, 12 + 2 * i);
      was = t.points;
      for (int i = 0; i < 400; i++) { float d = t.top; t.want = 120.0f; seen |= tr_step(&t); if (tr_row(t.top) != tr_row(d)) was++; }
      CHECK((seen & TEV_PEARL) && t.streak == 3 && t.points - was == 12u);
      tr_add(&t, OB_PEARL, t.x + 60.0f, tr_row(t.top) + 1);
      for (int i = 0; i < 700; i++) tr_step(&t);
      CHECK(t.streak == 0); }
    for (int nc = 3; nc <= 5; nc++) {
        double pts = 0, pcs = 0; int deep = 0, ended = 0, chains = 0;
        for (uint32_t s = 1; s <= 100; s++) {
            int n = 0;
            ki_new(&k, 1, nc, s * 2654435761u);
            while (k.st != KS_OVER && n < 600) {
                uint32_t ev;
                if (k.st == KS_FALL) { int c = k.p.c, u = 0; ki_plan(&k, &c, &u); k.p.c = (int8_t)c; k.p.turn = (uint8_t)u; ev = ki_land(&k); n++; }
                else ev = ki_step(&k);
                if (ev & KEV_MELT) { if (k.chain > deep) deep = k.chain; chains += k.chain == 2; }
                for (int c = 0; c < KI_W; c++) for (int r = 1; r < KI_H; r++) CHECK(!k.g[r - 1][c] || k.g[r][c]);   /* nothing hangs */
            }
            ended += k.st == KS_OVER; pts += k.points; pcs += n;
        }
        printf("KILN   %d colours: %.0f pieces, %.0f points, %d chains, the longest %d; %d of 100 ended by piece 600\n", nc, pcs / 100, pts / 100, chains, deep, ended);
    }
    ki_new(&k, 1, 4, 3);                                 /* four that touch round the drum's back melt; three don't */
    k.g[13][11] = k.g[13][0] = k.g[13][1] = 2;
    CHECK(ki_heat(&k) == 0);
    k.g[13][10] = 2;
    CHECK(ki_heat(&k) == 4);
    k.g[12][5] = KI_EMBER; k.g[13][5] = 3; k.g[13][7] = 3; k.g[13][3] = 1;   /* an ember: every cell of what it is on */
    CHECK(ki_heat(&k) == 7 && k.hot[13][7] && !k.hot[13][3]);
    ki_new(&k, 1, 4, 3);                                 /* a chain of two: 4 x 10, then 4 x 10 x 2 */
    k.p.shape = 0; k.p.n = 2; k.p.turn = 0; k.p.c = 0; k.p.r = 1; k.p.col[0] = 1; k.p.col[1] = 2;
    k.g[13][1] = k.g[13][2] = k.g[13][3] = 1; k.g[13][11] = k.g[13][10] = k.g[13][9] = 2;
    CHECK((ki_land(&k) & KEV_MELT) && k.points == 40);
    { int two = 0; for (int i = 0; i < 400; i++) { ki_step(&k); two |= k.chain == 2; } CHECK(two && k.points == 120); }
    ki_new(&k, 0, 4, 8);                                 /* twelve turns of the drum is all the way round */
    for (int i = 0; i < 12; i++) CHECK(ki_spin(&k, 1));
    CHECK(k.p.c == 0);
    for (int lv = 0; lv < 3; lv++) {
        double secs[10] = {0}; int wrecks = 0, dead = 0, backs = 0, kills = 0;
        for (uint32_t s = 1; s <= 40; s++) {             /* the pilot clears ten rounds: every bit of gold can be reached */
            long n = 0;
            dr_new(&d, lv, 250, s * 2654435761u);
            while (d.round < 10 && n < 4000000) {
                uint8_t was = d.back;
                dr_pilot(&d);
                backs += d.back != was;
                if (d.st == DS_FLY) secs[d.round] += STEP;
                { uint32_t ev = dr_step(&d); wrecks += !!(ev & DEV_CRASH); kills += !!(ev & DEV_KILL); }
                if (d.st == DS_FLY) CHECK(dr_tile(&d, (int)d.x / DR_TILE, (int)d.y / DR_TILE) == DT_FLOOR);
                n++;
            }
            CHECK(d.round == 10);
            for (int i = 0; i < d.nn; i++) dead += dr_ends(&d, i) == 1;
            CHECK((d.nx[d.nn - 1] + 40.0f) / DR_TILE < DR_MAP && (d.ny[d.nn - 1] + 40.0f) / DR_TILE < DR_MAP);
            CHECK(d.ne <= DR_EDGES && d.ng <= DR_GOLD);
        }
        printf("DRONE  %-6s a round takes the pilot %.0f s (1st), %.0f s (5th), %.0f s (10th); %.2f wrecks and %.1f kills a round; %.0f dead ends in the last\n",
               N[lv], secs[0] / 40, secs[4] / 40, secs[9] / 40, wrecks / 400.0, kills / 400.0, dead / 40.0);
        CHECK(backs > 400 && kills > 400 && wrecks < (lv == 2 ? 480 : 240));
    }
    { uint32_t ev = 0;                                   /* hands off: it flies into a wall. One drone: the end */
      dr_new(&d, 1, 1, 6);
      for (int i = 0; i < 10000; i++) ev |= dr_step(&d);
      CHECK((ev & DEV_END) && d.st == DS_OVER); }
    { float x, y;                                        /* there and back; a shot stops an enemy, an enemy stops a drone */
      dr_new(&d, 1, 3, 6);
      while (d.st == DS_HOVER) dr_step(&d);
      x = d.x; y = d.y;
      for (int i = 0; i < 125; i++) dr_step(&d);
      CHECK((d.x - x) * (d.x - x) + (d.y - y) * (d.y - y) > 200.0f);
      dr_back(&d);
      for (int i = 0; i < 205; i++) dr_step(&d);
      CHECK((d.x - x) * (d.x - x) + (d.y - y) * (d.y - y) < 60.0f && d.drones == 3);
      for (int k = 0; k < 2; k++) {                      /* the gun points the way it flies */
          dr_new(&d, 1, 3, 6);
          while (d.st == DS_HOVER) dr_step(&d);
          for (int i = 0; i < 100; i++) dr_step(&d);
          if (k) dr_back(&d);
          d.fire = 1;
          dr_step(&d);
          CHECK(d.bolt[0].on && (d.bolt[0].dx * dr_sin(d.a) - d.bolt[0].dy * dr_cos(d.a)) * (k ? -1.0f : 1.0f) > 0.9f);
      }
      for (int k = 0; k < 2; k++) {
          uint32_t ev = 0;
          dr_new(&d, 1, 3, 6);
          while (d.st == DS_HOVER) dr_step(&d);
          d.nfoe = 1;                                    /* one coming down the tunnel it faces */
          d.foe[0].away = 0.0f;
          d.foe[0].x = d.x + dr_sin(d.a) * 60.0f;
          d.foe[0].y = d.y - dr_cos(d.a) * 60.0f;
          d.foe[0].from = d.foe[0].to = 0;
          d.fire = (uint8_t)k;
          for (int i = 0; i < 200; i++) ev |= dr_step(&d);
          CHECK(k ? (ev & DEV_FIRE) && (ev & DEV_KILL) && d.drones == 3 && d.points >= 25 : (ev & DEV_CRASH) && d.drones == 2);
      } }
    for (int lv = 0; lv < 3; lv++) {
        double secs[12] = {0}; int hits = 0, chicks = 0, rails = 0, kinds = 0;
        for (uint32_t s = 1; s <= 60; s++) {             /* every stage can be crossed, by a hen that looks */
            br_new(&b, BR_ROWS, lv, 250, s * 2654435761u);
            while (b.stage < 12) {
                uint32_t ev;
                int st = b.stage;
                br_pilot(&b, 0.15f);
                ev = br_step(&b);
                if (b.st == BS_GO) secs[st] += STEP;
                hits += !!(ev & BEV_HIT); chicks += !!(ev & BEV_CHICK);
                CHECK(b.clock < 200.0f && b.c >= 0 && b.c < BR_COLS && b.r >= 0 && b.r < BR_ROWS);
                if (ev & BEV_STAGE)
                    for (int r = 1; r < BR_ROWS; r++) {
                        const lane_t *l = &b.l[r];
                        rails += l->kind == BL_RAIL;
                        if (l->kind != BL_ROAD) continue;
                        CHECK(l->n >= 3 && l->loop >= 304.0f);
                        for (int i = 0; i < l->n; i++) {
                            float next = i + 1 < l->n ? l->at[i + 1] : l->loop;
                            kinds |= 1 << l->car[i];
                            CHECK(next - l->at[i] - br_len(l->car[i]) >= 48.0f);
                        }
                    }
            }
        }
        printf("BROOD  %-6s a stage takes the pilot %.0f s (1st), %.0f s (6th), %.0f s (12th); hit %d times in 720 stages\n", N[lv], secs[0] / 60, secs[5] / 60, secs[11] / 60, hits);
        CHECK(hits < 72 && rails > 700 && kinds == 15);
    }
    { int warned = 0, hit = 0;                           /* a hen on the line has the whole warning to get off it */
      br_new(&b, BR_ROWS, 1, 3, 4);
      for (int r = 0; r < BR_ROWS; r++) if (b.l[r].kind == BL_RAIL) { b.r = (int8_t)r; b.y = br_y(r); b.l[r].off = 0.0f; }
      b.clock = 4.0f;
      while (!hit && warned < 5000) { hit = !!(br_step(&b) & BEV_HIT); if (br_warn(&b.l[b.r], b.clock)) warned++; }
      CHECK(hit && (float)warned * STEP > BR_WARN); }
    { uint32_t ev = 0;                                   /* a chick follows, a cell behind, and home is worth more with it */
      br_new(&b, BR_ROWS, 1, 3, 4);
      for (int r = 1; r < BR_ROWS; r++) { b.l[r].kind = BL_GRASS; b.l[r].bales = 0; }
      b.nk = 1; b.k[0].hc = b.c; b.k[0].hr = 9; br_start(&b);
      for (int i = 0; i < 11; i++) { br_ask(&b, 1); for (int j = 0; j < 40; j++) ev |= br_step(&b); if (i == 5) CHECK(b.k[0].with == 1 && b.k[0].r == b.r + 1); }
      CHECK((ev & BEV_CHICK) && (ev & BEV_CROSS) && b.points == 55 + 100 + 50 + 100); }
    br_new(&b, BR_ROWS, 1, 3, 4);                        /* a bale and the edge stop her */
    b.l[10].kind = BL_GRASS; b.l[10].bales = 0xFFF;
    br_ask(&b, 1);
    for (int i = 0; i < 60; i++) br_step(&b);
    CHECK(b.r == 11);
    for (int j = 0; j < 9; j++) { br_ask(&b, 3); for (int i = 0; i < 40; i++) br_step(&b); }
    CHECK(b.c == 0);
    for (int w = 0; w < 2; w++) {                        /* alone, never wrong: the tune grows to its end, only on keys it may use */
        for (uint32_t s = 1; s <= 200; s++) {
            long n = 0; int calls = 0;
            ec_new(&e, 0, 1, 3, w, s * 2654435761u);
            while (e.st != EK_OVER && n++ < 4000000) {
                uint32_t ev = ec_step(&e);
                if ((ev & HEV_NOTE) && e.side == 1) { CHECK(ec_ok(&e, e.last)); calls++; }
                if (e.st == EK_ANSWER) { int at = e.at; CHECK(ec_press(&e, 0, e.tune[at]) & HEV_NOTE); }
                CHECK(e.n <= EC_MAX);
            }
            CHECK(e.win == 1 && e.n == EC_MAX && e.hearts[0] == 3 && e.points == 5270 && calls == 527);
        }
    }
    { uint32_t ev = 0; uint8_t was[EC_MAX]; int p;       /* a wrong note costs a heart, and the same tune comes again; silence too */
      ec_new(&e, 0, 1, 3, 1, 9);
      while (e.st != EK_ANSWER) ec_step(&e);
      for (int i = 0; i < e.n; i++) was[i] = e.tune[i];
      p = e.tune[0] ? 0 : 2;
      CHECK((ec_press(&e, 0, p) & HEV_MISS) && e.hearts[0] == 2 && e.n == 2);
      CHECK(!ec_press(&e, 0, 0));
      while (e.st != EK_ANSWER) ec_step(&e);
      CHECK(e.n == 2 && e.tune[0] == was[0] && e.tune[1] == was[1]);
      CHECK(!ec_press(&e, 0, 1));                        /* a black key is dead on WHITE */
      for (int i = 0; i < 20000 && e.st != EK_OVER; i++) ev |= ec_step(&e);
      CHECK((ev & HEV_END) && e.hearts[0] == 0 && e.win == 2); }
    { int called[2] = {0, 0}, c0;                        /* two: they call in turn, only one may sing, a note longer when both have called */
      ec_new(&e, 1, 1, 3, 0, 5);
      c0 = e.caller;
      for (int k = 0; k < 6; k++) {
          int c = e.caller, n = e.n;
          CHECK(c == ((c0 + k) & 1) && n == 2 + k / 2);
          while (e.st != EK_CALL) ec_step(&e);
          CHECK(!ec_press(&e, !c, 5));
          for (int i = 0; i < n; i++) CHECK(ec_press(&e, c, (i * 5 + k) % 12) & HEV_NOTE);
          CHECK(e.st == EK_ANSWER && !ec_press(&e, c, 5));
          for (int i = 0; i < n; i++) CHECK(ec_press(&e, !c, (i * 5 + k) % 12) & HEV_NOTE);
          CHECK(e.st == EK_GOOD);
          called[c]++;
          while (e.st != EK_READY) ec_step(&e);
      }
      CHECK(called[0] == 3 && called[1] == 3);
      while (e.st != EK_ANSWER) ec_step(&e);             /* nobody calls: the FM-1 fills it in */
      for (int i = 0; i < e.n; i++) CHECK(e.tune[i] < 12); }
    printf("ECHO   ok\n");
    for (int ice = 0; ice < 2; ice++)
        for (int lv = 0; lv < 3; lv++) {                 /* every match ends; the sides are even; bumps decide most rounds */
            int left = 0, rounds = 0, bumps = 0, both = 0; double secs = 0;
            for (uint32_t s = 1; s <= 300; s++) {
                su_new(&u, 98.0f, 1, 1, lv, 3, ice, s * 2654435761u);
                for (long n = 0; u.st != SK_OVER; n++) {
                    uint32_t ev = su_step(&u);
                    CHECK(n < 400000);
                    CHECK(u_abs(u.p[0].x) < 900.0f && u_abs(u.p[1].y) < 900.0f && u.r >= 0.0f && u.clock < 66.0f);
                    bumps += !!(ev & SEV_BUMP);
                    if (ev & SEV_FALL) { rounds++; secs += u.clock; both += u.p[0].off && u.p[1].off; }
                }
                CHECK(u.score[u.win - 1] == 3 && u.score[2 - u.win] < 3);
                left += u.win == 1;
            }
            printf("SUMO   %-6s %s: a round lasts %.0f s with %.1f bumps; left wins %d of 300, both out %d times\n", N[lv], ice ? "ice " : "wood", secs / rounds, (double)bumps / rounds, left, both);
            CHECK(left > 100 && left < 200 && bumps > rounds);
        }
    { int won = 0;                                       /* hands off loses: it drifts over the edge by itself */
      for (uint32_t s = 1; s <= 50; s++) { su_new(&u, 98.0f, 0, 1, 0, 2, 0, s * 77u); while (u.st != SK_OVER) su_step(&u); won += u.win == 1; }
      CHECK(won < 15); }
    su_new(&u, 98.0f, 0, 0, 1, 3, 0, 3);                 /* head to head in the middle: that ends too */
    { uint32_t ev = 0; for (int i = 0; i < 17500; i++) ev |= su_step(&u); CHECK(ev & SEV_FALL); }
    { float v[2];                                        /* a longer wind-up darts faster */
      for (int k = 0; k < 2; k++) {
          su_new(&u, 98.0f, 0, 0, 1, 3, 0, 3);
          while (u.st != SK_FIGHT) su_step(&u);
          u.p[1].x = 500.0f; u.p[1].off = 0; u.r0 = 2000.0f;
          u.p[0].trig = 1;
          for (int i = 0; i < (k ? 230 : 40); i++) su_step(&u);
          u.p[0].trig = 0;
          CHECK(su_step(&u) & SEV_DART);
          v[k] = u.p[0].vx;
      }
      CHECK(v[1] > v[0] * 1.8f && v[1] > 130.0f); }
    for (int lv = 0; lv < 3; lv++) {                     /* two careful carriers get a long way; a level plank always fits */
        double cols = 0, pts = 0; int rolls = 0, hits = 0, legs = 0, lo = 1 << 30;
        for (uint32_t s = 1; s <= 200; s++) {
            tn_new(&n, 28.0f, 236.0f, 3, lv, s * 2654435761u);
            while (!n.over && tn_col(n.top) < 1500) {
                uint32_t ev = tn_step(&n);
                rolls += !!(ev & NEV_ROLL); hits += !!(ev & NEV_HIT); legs += !!(ev & NEV_LEG);
                CHECK(n.ne <= TN_EGGS);
                if (tn_col(n.top) != tn_col(n.top - 0.3f)) {
                    int t = 0, b = 999;
                    for (int c = tn_col(n.top + TN_XL - 8.0f); c <= tn_col(n.top + TN_XR + 8.0f); c++) {
                        int q = c % TN_NCOL;
                        CHECK(n.cb[q] - n.ct[q] >= 50);
                        if (n.ct[q] > t) t = n.ct[q];
                        if (n.cb[q] < b) b = n.cb[q];
                    }
                }
            }
            cols += tn_col(n.top); pts += n.points;
            if (tn_col(n.top) < lo) lo = tn_col(n.top);
        }
        printf("TANDEM %-6s the FM-1 at both ends goes %.0f columns (at least %d), %.0f points; %.1f eggs roll off, %.1f lost to rock\n", N[lv], cols / 200, lo, pts / 200, rolls / 200.0, hits / 200.0);
        CHECK(cols / 200 > 250 && legs > 200);
    }
    tn_new(&n, 28.0f, 236.0f, 0, 1, 3);                  /* level, the eggs stay; tilted, they roll to the low end and off */
    for (int i = 0; i < 700; i++) tn_step(&n);
    CHECK(n.ne == 3 && u_abs(n.e[0].s + 18.0f) < 1.0f);
    tn_move(&n, 1, 30.0f);
    for (int i = 0; i < 150; i++) tn_step(&n);
    CHECK(n.e[0].v > 5.0f && n.e[2].s > 19.0f);
    { uint32_t ev = 0; for (int i = 0; i < 700; i++) ev |= tn_step(&n); CHECK(ev & NEV_ROLL); }
    tn_new(&n, 28.0f, 236.0f, 0, 1, 3);                  /* hands off: the cave takes every egg */
    for (int i = 0; i < 60000; i++) tn_step(&n);
    CHECK(n.over && !n.ne);
    for (int lv = 0; lv < 3; lv++) {                     /* INK: the count is right, no beetle leaves the paper, the sides are even */
        double cover = 0; int left = 0, daze = 0, hard = 0;
        for (uint32_t s = 1; s <= 200; s++) {
            int32_t c[4] = {0, 0, 0, 0};
            ik_new(&k2, IK_ROWS, 1, 1, lv, 60.0f, s & 1, s * 2654435761u);
            while (!k2.over) {
                daze += !!(ik_step(&k2) & IEV_DAZE);
                for (int q = 0; q < 2; q++) CHECK(k2.p[q].x >= 6.9f && k2.p[q].x <= IK_W - 6.9f && k2.p[q].y >= 6.9f && k2.p[q].y <= 201.1f);
            }
            for (int j = 0; j < IK_ROWS; j++) for (int i = 0; i < IK_COLS; i++) c[k2.c[j][i]]++;
            CHECK(c[1] == k2.n[0] && c[2] == k2.n[1] && c[0] + c[1] + c[2] == k2.all);
            cover += (double)(k2.n[0] + k2.n[1]) / k2.all;
            left += k2.n[0] > k2.n[1];
        }
        printf("INK    %-6s after 60 s %.0f%% of the paper is inked; left wins %d of 200; %.1f dazed a match\n", N[lv], cover / 2, left, daze / 200.0);
        CHECK(cover / 200 > 0.6 && left > 65 && left < 135);
        (void)hard;
    }
    for (int gale = 0; gale < 3; gale++)
        for (int lv = 0; lv < 3; lv++) {                 /* MORTAR: every match ends; the mountain can be cleared */
            long shots = 0, hurts = 0, rounds = 0; int left = 0; double secs = 0;
            for (uint32_t s = 1; s <= 60; s++) {
                mr_new(&mr, 1, 1, lv, 2, gale, s * 2654435761u);
                for (long q = 0; mr.st != MK_OVER; q++, secs += STEP) {
                    uint32_t ev = mr_step(&mr);
                    CHECK(q < 1000000);
                    shots += !!(ev & MREV_FIRE); hurts += !!(ev & MREV_HURT); rounds += !!(ev & MREV_ROUND);
                    CHECK(mr.p[0].hp >= 0 && mr.p[1].hp <= 100);
                }
                left += mr.win == 1;
            }
            printf("MORTAR %-6s wind %d: %.1f shots a round, %.0f%% hurt; a match takes %.0f s; left wins %d of 60\n", N[lv], gale, (double)shots / rounds, 100.0 * hurts / shots, secs / 60, left);
            CHECK(hurts * 5 > shots && left > 12 && left < 48);
        }
    for (int lv = 0; lv < 3; lv++) {                     /* BEACON: ships kept in the light always come home */
        double nights = 0, pts = 0; int home = 0, wrecks = 0, buoys = 0;
        for (uint32_t s = 1; s <= 100; s++) {
            be_new(&be, 196.0f, 3, lv, s * 2654435761u);
            for (long q = 0; be.st != LK_OVER && be.night < 12 && q < 400000; q++) {
                uint32_t ev = be_step(&be);
                home += !!(ev & LEV_HOME); wrecks += !!(ev & LEV_WRECK); buoys += !!(ev & LEV_BUOY);
            }
            nights += be.night; pts += be.points;
        }
        printf("BEACON %-6s two computer keepers last %.1f nights, %.0f points; %d ships home, %d wrecked, %d buoys\n", N[lv], nights / 100, pts / 100, home, wrecks, buoys);
        CHECK(home > wrecks * 3 && buoys > 100);
    }
    { int home = 0, wrecks = 0;
      for (uint32_t s = 1; s <= 200; s++) {              /* one ship, in the light all the way */
          be_new(&be, 196.0f, 0, 1, s * 2654435761u);
          be.night = 8; be_night(&be);
          be.left = 200;
          while (be.st == LK_DUSK) be_step(&be);
          for (int q = 0; q < 60000 && be.st == LK_NIGHT; q++) {
              const ship_t *p = 0;
              uint32_t ev;
              for (int i = 0; i < BE_SHIPS; i++) if (be.s[i].on && (!p || be.s[i].y > p->y)) p = &be.s[i];
              be.tocome = p ? 0 : be.tocome;
              if (p) be.l[0].a = be.l[0].want = be_way(&be, 0, p->x, p->y);
              ev = be_step(&be);
              home += !!(ev & LEV_HOME); wrecks += !!(ev & LEV_WRECK);
          }
      }
      printf("BEACON a ship always in the light: %d home, %d wrecked\n", home, wrecks);
      CHECK(home > 150 && wrecks * 25 < home); }
    { uint32_t ev = 0;                                   /* nobody at the lamps: three wrecks */
      be_new(&be, 196.0f, 0, 1, 4);
      be.l[0].want = -20.0f; be.l[1].want = 20.0f;
      for (int i = 0; i < 60000; i++) ev |= be_step(&be);
      CHECK(ev & LEV_END); }
    for (int lv = 0; lv < 3; lv++) {                     /* SAUCER: every stage can be flown, with fuel to spare */
        printf("SAUCER %-6s fuel left at the end of each stage (tanks taken):", N[lv]);
        for (int st = 0; st < 14; st++) {
            int wrecks = 0, tanks = 0; long q = 0;
            sc_new(&sc, lv, 200, st, 1);
            CHECK(sc.nruby >= 3);
            while (sc.st != CK_DONE && q++ < 400000) {
                uint32_t ev;
                sc_pilot(&sc);
                ev = sc_step(&sc);
                wrecks += !!(ev & CEV_WRECK); tanks += !!(ev & CEV_TANK);
            }
            printf(" %.0f%%(%d)%s", sc.fuel * 100, tanks, wrecks ? "!" : "");
            CHECK(sc.st == CK_DONE && !wrecks && sc.fuel > 0.1f);
        }
        printf("\n");
    }
    { float up, top;                                     /* its weight: slow to lift, and it rises on when the key is let go */
      int lift = 0, on = 0;
      sc_new(&sc, 1, 3, 0, 1);
      while (sc.t > 0.0f) sc_step(&sc);
      sc.trig = 1;
      while (sc.rest) { sc_step(&sc); lift++; }
      for (int i = 0; i < 300; i++) sc_step(&sc);
      sc.trig = 0;
      up = sc.y;
      while (sc.vy < 0.0f) { sc_step(&sc); on++; }
      top = up - sc.y;
      printf("SAUCER lifts after %.1f s of thrust; let go, it rises on for %.1f s and %.0f pixels\n", lift * STEP, on * STEP, top);
      CHECK(lift * STEP > 0.15f && on * STEP > 0.5f && top > 8.0f);
      for (int i = 0; i < 5000 && sc.st == CK_FLY && !sc.rest; i++) sc_step(&sc);
      CHECK(sc.st == CK_WRECK && sc.ships == 2 && sc.left == sc.nruby); }        /* and dropped from there it breaks */
    for (int m = 0; m < 4; m++) {                        /* TANK FIGHT: the maps are fair, and there is a way over them without breaking a wall */
        float x, y;
        tf_new(&tk, 0, 0, 1, 1, m, 5);
        for (int r = 0; r < TF_ROWS; r++) for (int c = 0; c < TF_COLS; c++) CHECK(tk.map[r][c] == tk.map[TF_ROWS - 1 - r][TF_COLS - 1 - c]);
        CHECK(tf_room(&tk, tk.p[0].x, tk.p[0].y) && tf_room(&tk, tk.p[1].x, tk.p[1].y));
        CHECK(tf_route(&tk, 0, 0, &x, &y) && !tf_sees(&tk, tk.p[0].x, tk.p[0].y, tk.p[1].x, tk.p[1].y));
        for (int lv = 0; lv < 3; lv++) {
            double secs = 0; int left = 0, rounds = 0; long fired = 0, hits = 0, bigs = 0;
            for (uint32_t s = 1; s <= 60; s++) {
                tf_new(&tk, 1, 1, lv, 2, m, s * 2654435761u);
                for (long q = 0; tk.st != FK_OVER; q++) {
                    uint32_t ev = tf_step(&tk);
                    CHECK(q < 1000000);
                    fired += !!(ev & FEV_FIRE); hits += !!(ev & FEV_HIT); bigs += !!(ev & FEV_BIG);
                    if (ev & FEV_ROUND) { rounds++; secs += tk.clock; }
                    for (int k = 0; k < 2; k++) CHECK(tk.p[k].hp >= 0 && tk.p[k].hp <= 100 && tk.p[k].rounds <= TF_MAG && tk.p[k].x > 5.0f && tk.p[k].x < 235.0f && tk.p[k].y > 5.0f && tk.p[k].y < 199.0f);
                }
                left += tk.win == 1;
            }
            printf("TANK   %-6s map %d: a round lasts %.0f s, %.0f%% of the rounds hit, %.1f specials; left wins %d of 60\n", N[lv], m, secs / rounds, 100.0 * hits / fired, (double)bigs / rounds, left);
            CHECK(left > 12 && left < 48);
        }
    }
    { int n = 0; float at = 0.0f, back = 0.0f;           /* seven rounds, then 5 seconds of nothing; one special every 10 */
      tf_new(&tk, 0, 0, 1, 1, 0, 5);
      while (tk.st != FK_FIGHT) tf_step(&tk);
      tk.p[1].x = 220.0f; tk.p[1].y = 20.0f; tk.p[0].a = tk.p[0].want = 180.0f;
      tk.p[0].fire = 1;
      for (int i = 0; i < 2500 && !back; i++) {
          uint32_t ev = tf_step(&tk);
          if ((ev & FEV_FIRE) && at > 0.0f) back = tk.clock;
          n += !!(ev & FEV_FIRE);
          if (ev & FEV_HOT) { CHECK(n == 7); at = tk.clock; }
      }
      CHECK(n == 8 && u_abs(back - at - 5.0f) < 0.05f);
      tk.p[0].fire = 0;
      n = 0;
      for (int i = 0; i < 7000; i++) { tk.p[0].big = (uint8_t)(i & 1); if (tf_step(&tk) & FEV_BIG) { n++; if (n == 2) CHECK(u_abs(tk.clock - at - 10.0f) < 0.05f); at = tk.clock; } }
      CHECK(n == 3 || n == 2);
      tf_new(&tk, 0, 0, 1, 1, 0, 5);                     /* a hit is 5, a special 20 */
      while (tk.st != FK_FIGHT) tf_step(&tk);
      tk.p[0].x = 40.0f; tk.p[0].y = 14.0f; tk.p[1].x = 120.0f; tk.p[1].y = 14.0f;
      tk.p[0].fire = 1; tf_step(&tk); tk.p[0].fire = 0;
      for (int i = 0; i < 300; i++) tf_step(&tk);
      CHECK(tk.p[1].hp == 95);
      tk.p[0].special = 0.0f; tk.p[0].big = 1;
      for (int i = 0; i < 300; i++) tf_step(&tk);
      CHECK(tk.p[1].hp == 75 && tk.p[0].hp == 100); }
    for (int lv = 0; lv < 3; lv++)                       /* HARPOON: fair charts, nobody stuck in a rock, a hunt that ends */
        for (int dusk = 0; dusk < 2; dusk++) {
            double secs = 0, longest = 0; int left = 0; long shots = 0, hits = 0, pings = 0, bumps = 0;
            for (uint32_t s = 1; s <= 200; s++) {
                hp_new(&hu, 1, 1, lv, 3, dusk, s * 2654435761u);
                CHECK(hu.rocks >= 5 && !hp_in(&hu, hu.p[0].x, hu.p[0].y, HP_R + 4.0f) && !hp_in(&hu, hu.p[1].x, hu.p[1].y, HP_R + 4.0f));
                for (long q = 0; hu.st != HK_OVER; q++) {
                    uint32_t ev = hp_step(&hu);
                    CHECK(q < 1000000);
                    shots += !!(ev & HUV_FIRE); hits += !!(ev & HUV_HIT); pings += !!(ev & HUV_PING); bumps += !!(ev & HUV_BUMP);
                    CHECK(!hp_in(&hu, hu.p[0].x, hu.p[0].y, HP_R - 0.1f) && !hp_in(&hu, hu.p[1].x, hu.p[1].y, HP_R - 0.1f));
                }
                left += hu.win == 1; secs += hu.clock; if (hu.clock > longest) longest = hu.clock;
            }
            printf("HARPOON %-6s %s: %.0f s, the longest %.0f; %.0f%% of the shots hit, %.1f pings, %.1f bumps; left wins %d of 200\n", N[lv], dusk ? "dusk" : "dark", secs / 200, longest, 100.0 * hits / shots, pings / 200.0, bumps / 200.0, left);
            CHECK(left > 70 && left < 130);
        }
    for (int lv = 0; lv < 3; lv++) {                     /* the FM-1 finds and sinks one who does nothing */
        double secs = 0, longest = 0;
        for (uint32_t s = 1; s <= 200; s++) {
            hp_new(&hu, 0, 1, lv, 3, 1, s * 2654435761u);
            while (hu.st != HK_OVER && hu.clock < 900.0f) hp_step(&hu);
            CHECK(hu.win == 2);
            secs += hu.clock; if (hu.clock > longest) longest = hu.clock;
        }
        printf("HARPOON %-6s against one who does nothing: %.0f s, the longest %.0f\n", N[lv], secs / 200, longest);
    }
    { hp_new(&hu, 0, 0, 1, 3, 0, 7);                     /* silent: never shown. A ping shows both; a hit costs one hull */
      while (hu.st != HK_HUNT) hp_step(&hu);
      for (int i = 0; i < 1500; i++) hp_step(&hu);
      CHECK(hu.p[0].show <= 0.0f && hu.p[1].show <= 0.0f);
      hu.rocks = 0; hu.p[0].x = 60.0f; hu.p[0].y = 100.0f; hu.p[1].x = 120.0f; hu.p[1].y = 100.0f;
      hu.p[0].a = hu.p[0].want = hu.p[1].a = hu.p[1].want = 90.0f;
      hu.p[0].call = 1; hp_step(&hu); CHECK(hu.p[0].show > 1.0f && hu.p[1].show <= 0.0f);
      for (int i = 0; i < 125; i++) hp_step(&hu);
      CHECK(hu.p[1].show > 0.5f);
      hu.p[0].trig = 1;
      for (int i = 0; i < 250; i++) hp_step(&hu);
      CHECK(hu.p[1].hull == 2 && hu.p[0].hull == 3); }
    for (int lv = 0; lv < 3; lv++)                       /* REEL: even, busy, and better on the harder levels */
        for (int wild = 0; wild < 2; wild++) {
            static double was[2]; double pts = 0; long landed = 0, snapped = 0, stolen = 0; int left = 0, ties = 0;
            for (uint32_t s = 1; s <= 200; s++) {
                rl_new(&lg2, 1, 1, lv, 90.0f, wild, s * 2654435761u);
                while (!lg2.over) {
                    uint32_t ev = rl_step(&lg2);
                    landed += !!(ev & RLV_LAND); snapped += !!(ev & RLV_SNAP); stolen += !!(ev & RLV_STEAL);
                    for (int k = 0; k < 2; k++) CHECK(lg2.p[k].hy >= RL_TOP && lg2.p[k].hy <= RL_DEEP && lg2.p[k].hx > -20.0f && lg2.p[k].hx < 260.0f);
                    for (int k = 0; k < RL_FISH; k++) if (lg2.f[k].on) CHECK(lg2.p[lg2.f[k].on - 1].fish == k && lg2.p[lg2.f[k].on - 1].st != RA_IDLE);
                }
                left += lg2.p[0].points > lg2.p[1].points; ties += lg2.p[0].points == lg2.p[1].points; pts += lg2.p[0].points + lg2.p[1].points;
            }
            printf("REEL   %-6s %s: %.1f points each, %.1f fish, %.1f snaps, %.1f stolen; left wins %d of 200, %d draws\n", N[lv], wild ? "wild" : "calm", pts / 400, landed / 400.0, snapped / 400.0, stolen / 400.0, left, ties);
            CHECK(left + ties / 2 > 72 && left + ties / 2 < 128 && (!lv || pts > was[wild]));
            was[wild] = pts;
        }
    for (int kind = 0; kind < 5; kind++) {               /* winding on whatever happens lands the small ones and snaps on the big ones; with care all of them come up */
        int blunt = 0, care = 0;
        for (int how = 0; how < 2; how++)
            for (uint32_t s = 1; s <= 100; s++) {
                float c = 0.0f; uint32_t ev = 0;
                rl_new(&lg2, 0, 0, 1, 90.0f, 0, s * 2654435761u);
                for (int k = 1; k < RL_FISH; k++) lg2.f[k].on = 1;       /* out of the way */
                lg2.f[0].kind = (uint8_t)kind; lg2.p[0].hy = 90.0f; rl_hook(&lg2, 0, 0);
                lg2.p[0].cpu = lg2.p[1].cpu = 0; lg2.p[1].hy = RL_TOP;
                while (lg2.p[0].st == RA_ON && !lg2.over) {
                    if ((c += 8.0f * STEP) >= 1.0f) { c -= 1.0f; if (!how || (lg2.p[0].run <= 0.0f && lg2.p[0].tight < 0.75f)) rl_wind(&lg2, 0, 1, 0); }
                    ev = rl_step(&lg2);
                }
                if (ev & RLV_LAND) { if (how) care++; else blunt++; }
            }
        printf("REEL   fish of %d points: %d%% landed by winding on, %d%% with care\n", RL_PTS[kind], blunt, care);
        CHECK(care >= 95 && (kind > 1 || blunt >= 95) && (kind != RF_CAT || blunt <= 5));
    }
    for (int sky = 0; sky < 3; sky++) {                  /* ORBIT: with the engine off a ship goes round and round */
        ob_new(&sp, 0, 0, 1, 3, sky, 5);
        while (sp.clock < 120.0f) ob_step(&sp);
        CHECK(sp.p[0].lives == 3 && sp.p[1].lives == 3);
        for (int lv = 0; lv < 3; lv++) {
            double secs = 0, idle = 0; int left = 0, ties = 0; long shots = 0, hits = 0, crashes = 0, backs = 0;
            for (uint32_t s = 1; s <= 100; s++) {
                ob_new(&sp, 1, 1, lv, 5, sky, s * 2654435761u);
                while (sp.st != OK_OVER) {
                    uint32_t ev = ob_step(&sp);
                    CHECK(sp.clock < 600.0f);
                    shots += !!(ev & OBV_FIRE); hits += !!(ev & OBV_BOOM); crashes += !!(ev & OBV_CRASH); backs += !!(ev & OBV_BACK);
                    for (int k = 0; k < 2; k++) CHECK(sp.p[k].x > -20.0f && sp.p[k].x < 260.0f && sp.p[k].y > -20.0f && sp.p[k].y < 236.0f);
                }
                left += sp.win == 1; ties += sp.win == 3; secs += sp.clock;
                ob_new(&sp, 0, 1, lv, 5, sky, s * 2654435761u);  /* and one who does nothing loses */
                while (sp.st != OK_OVER && sp.clock < 900.0f) ob_step(&sp);
                CHECK(sp.win == 2);
                idle += sp.clock;
            }
            printf("ORBIT  %-6s sky %d: %.0f s, %.0f shots, %.1f hits, %.1f crashes, %.1f thrown back; left wins %d of 100, %d draws; one who does nothing lasts %.0f s\n", N[lv], sky, secs / 100, shots / 100.0, hits / 100.0, crashes / 100.0, backs / 100.0, left, ties, idle / 100);
            CHECK(left > 30 && left < 70);
        }
    }
    for (int lv = 0; lv < 3; lv++)                       /* FORGE */
        for (int poor = 0; poor < 2; poor++) {
            static double was[2]; double stars = 0, made = 0; long flaws = 0, sparks = 0, burns = 0; int left = 0, ties = 0; uint32_t by[2];
            for (uint32_t s = 1; s <= 200; s++) {
                fg_new(&sh, 1, 1, lv, 90.0f, poor, s * 2654435761u);
                while (!sh.over) {
                    fg_step(&sh, by);
                    for (int k = 0; k < 2; k++) {
                        flaws += !!(by[k] & FGV_FLAW); sparks += !!(by[k] & FGV_SPARK); burns += !!(by[k] & FGV_BURN);
                        CHECK(sh.p[k].at < FG_N && sh.p[k].t[sh.p[k].at] >= 1 && sh.p[k].t[sh.p[k].at] <= 6 && sh.p[k].heat >= -0.1f && sh.p[k].heat <= 1.0f && sh.p[k].sparks <= FG_SPARKS);
                    }
                }
                left += sh.p[0].points > sh.p[1].points; ties += sh.p[0].points == sh.p[1].points; stars += sh.p[0].points + sh.p[1].points; made += sh.p[0].made + sh.p[1].made;
            }
            printf("FORGE  %-6s %s coal: %.1f stars, %.1f pieces, %.1f flaws, %.1f burns, %.1f showers each; left wins %d of 200, %d draws\n", N[lv], poor ? "poor" : "good", stars / 400, made / 400, flaws / 400.0, burns / 400.0, sparks / 400.0, left, ties);
            CHECK(left + ties / 2 > 72 && left + ties / 2 < 128 && (!lv || stars > was[poor] * 1.15));
            was[poor] = stars;
        }
    { uint32_t by[2];                                    /* how long the hammer is held is how hard it hits; cool iron gives one less, cold none; a perfect piece is three stars */
      static const float HOLD[3] = {0.1f, 0.4f, 0.7f};
      for (int k = 0; k < 3; k++)
          for (int cool = 0; cool < 3; cool++) {
              fg_new(&sh, 0, 0, 1, 90.0f, 0, 9);
              sh.p[0].heat = cool == 2 ? 0.15f : cool ? 0.45f : 0.9f;
              sh.p[0].hammer = 1;
              for (float q = 0.0f; q < HOLD[k]; q += STEP) fg_step(&sh, by);
              sh.p[0].hammer = 0;
              fg_step(&sh, by);
              CHECK(sh.p[0].t[0] == 6 - (cool == 2 ? 0 : k + 1 - cool));
          }
      fg_new(&sh, 0, 0, 1, 90.0f, 0, 9);
      for (int i = 0; i < FG_N; i++) {
          sh.p[0].at = (uint8_t)i;
          while (sh.p[0].t[i] > fg_goal(&sh, 0)[i]) {
              sh.p[0].heat = 0.8f;
              sh.p[0].hammer = 1; for (int q = 0; q < 20; q++) fg_step(&sh, by);
              sh.p[0].hammer = 0; fg_step(&sh, by);
              if (by[0] & FGV_DONE) break;
          }
      }
      CHECK(sh.p[0].made == 1 && sh.p[0].points == 3);
      for (int q = 0; q < 300; q++) fg_step(&sh, by);
      CHECK(sh.p[0].piece == 1 && sh.p[0].t[0] == 6);
      sh.p[0].fire = 1;                                  /* left in the fire it burns */
      for (int q = 0; q < 300; q++) fg_step(&sh, by);
      CHECK(sh.p[0].flaws >= 1); }
    for (int k = 1; k <= 15; k++) {                      /* YARN: every stage can be cleared, on every level, alone or together */
        double secs = 0; int most = 0;
        for (int lv = 0; lv < 3; lv++)
            for (int two = 0; two < 2; two++)
                for (uint32_t s = 1; s <= 8; s++) {
                    yn_new(&yr, 1, two, lv, k, s * 2654435761u);
                    while (yr.st != YK_CLEAR) {
                        int n = 0;
                        yr.lives = 5;
                        yn_step(&yr);
                        CHECK(yr.clock < 600.0f);
                        for (int i = 0; i < YN_BALLS; i++) {
                            const wool_t *b = &yr.b[i];
                            if (!b->size) continue;
                            n++;
                            CHECK(b->x > 0.0f && b->x < YN_W && b->y > 0.0f && b->y < YN_FLOOR);
                        }
                        if (n > most) most = n;
                    }
                    secs += yr.clock;
                }
        printf("YARN   stage %d: %.0f s, %d balls at most\n", k, secs / 48, most);
        CHECK(most <= 24);
    }
    { uint32_t ev = 0; int n = 0;                        /* a needle splits a ball in two; the smallest is gone, or winds up again */
      yn_new(&yr, 0, 0, 1, 1, 3);
      while (yr.st != YK_PLAY) yn_step(&yr);
      yr.b[0].x = 60.0f; yr.b[0].y = 90.0f; yr.b[0].vx = 0.0f; yr.b[0].vy = 0.0f; yr.b[0].size = 2; yr.p[0].x = yr.p[0].want = 60.0f;
      yn_step(&yr);
      yr.p[0].toss = 1;
      for (int i = 0; i < 200 && !(ev & YNV_SPLIT); i++) ev |= yn_step(&yr);
      for (int i = 0; i < YN_BALLS; i++) n += yr.b[i].size == 1;
      CHECK((ev & YNV_SPLIT) && n == 2 && yr.points == 4);
      yr.p[0].x = yr.p[0].want = 200.0f; yr.p[0].safe = 99.0f; yr.b[0].vx = yr.b[1].vx = 0.0f;
      for (ev = 0, n = 0; n < 2150; n++) ev |= yn_step(&yr);
      CHECK((ev & YNV_WOUND) && yr.b[0].size == 2 && yr.b[1].size == 2);
      yr.b[1].size = 0; yr.b[0].size = 1; yr.b[0].t = 0.0f; yr.b[0].x = 200.0f; yr.b[0].y = 120.0f; yr.b[0].vy = 0.0f; yr.p[0].safe = 0.0f; yr.p[0].gap = 0.0f; yr.p[0].toss = 0;
      yn_step(&yr); yr.p[0].toss = 1;
      for (ev = 0, n = 0; n < 200; n++) ev |= yn_step(&yr);
      CHECK((ev & YNV_POP) && (ev & YNV_CLEAR) && yr.lives == 5); }
    for (int lv = 0; lv < 3; lv++) {                     /* HOOPS: even, and better on the harder levels */
        static double was; double pts = 0; int left = 0, ties = 0, shots = 0, made = 0; uint32_t by[2];
        for (uint32_t s = 1; s <= 300; s++) {
            hb_new(&ct, 1, 1, lv, 60.0f, s * 2654435761u);
            while (!ct.over) {
                hb_step(&ct, by);
                CHECK(ct.p[0].x < 104.0f && ct.p[1].x > 136.0f);   /* each in its own half */
                for (int k = 0; k < 2; k++) CHECK(ct.p[k].x > 8.0f && ct.p[k].x < 232.0f && ct.p[k].y > HB_Y && ct.p[k].y < 162.0f);
            }
            left += ct.p[0].points > ct.p[1].points; ties += ct.p[0].points == ct.p[1].points; pts += ct.p[0].points + ct.p[1].points;
            shots += ct.p[0].shots + ct.p[1].shots; made += ct.p[0].made + ct.p[1].made;
        }
        printf("HOOPS  %-6s: %.1f points, %.1f shots, %.0f%% in; left wins %d of 300, %d draws\n", N[lv], pts / 600, shots / 600.0, 100.0 * made / shots, left, ties);
        CHECK(left + ties / 2 > 115 && left + ties / 2 < 185 && (!lv || pts > was * 1.2));
        was = pts;
    }
    { uint32_t by[2]; int in = 0, late = 0, weak = 0;    /* every spot can be hit dead on; a tap falls short of the far ones; nothing goes by itself; both have the same spots */
      hb_new(&ct, 0, 0, 1, 60.0f, 77);
      CHECK(u_abs(ct.p[0].x + ct.p[1].x - 240.0f) < 0.01f && ct.p[0].y == ct.p[1].y && ct.p[0].three == ct.p[1].three);
      for (int n = 0; n < 200; n++) {
          shooter_t *p = &ct.p[0];
          float to, d;
          ct.time = 60.0f;
          to = p->face - p->a;
          while (to > 180.0f) to -= 360.0f;
          while (to < -180.0f) to += 360.0f;
          hb_turn(&ct, 0, (float)(int)(to / HB_CLICK + (to > 0.0f ? 0.5f : -0.5f)));
          d = p->need;
          CHECK(d <= HB_LINE + 2.0f && (d > HB_LINE) == p->three);
          p->key = 0;
          while (!hb_ready(p)) hb_step(&ct, by);
          hb_step(&ct, by);
          p->key = 1;
          if (n % 4 == 3) { for (int q = 0; q < 20; q++) hb_step(&ct, by); }
          else if (n % 4 < 2) while (hb_reach(p->hold) < d) hb_step(&ct, by);
          if (n % 4 == 2) {                              /* held for as long as you like: still there */
              for (int q = 0; q < 2500; q++) hb_step(&ct, by);
              if (p->pose >= HB_DOWN && ct.p[0].shots == (uint16_t)n) late++;
          }
          p->key = 0;
          hb_step(&ct, by);
          CHECK(p->pose < HB_DOWN);
          for (int q = 0; q < 300; q++) {
              hb_step(&ct, by);
              if (by[0] & HBV_IN) { if (n % 4 < 2) in++; else if (n % 4 == 3 && d > 50.0f) weak++; }
          }
          p->key = 0; hb_step(&ct, by);
          while (p->pose < HB_DOWN) hb_step(&ct, by);
      }
      printf("HOOPS  dead on: %d of 100 in; %d held for ten seconds; %d weak ones in\n", in, late, weak);
      CHECK(in >= 99 && late == 50 && weak == 0); }
    for (int n = 2; n <= 3; n++)                         /* PUCK: even, with goals; everything stays on the rink */
        for (int lv = 0; lv < 3; lv++) {
            int left = 0, draws = 0, goals = 0, idle = 0; long shots = 0, saves = 0, hits = 0, passes = 0;
            for (uint32_t s = 1; s <= 300; s++) {
                ih_new(&rk, 1, 1, lv, 90.0f, n, s * 2654435761u);
                for (long q = 0; rk.st != IK2_OVER; q++) {
                    uint32_t ev = ih_step(&rk);
                    CHECK(q < 200000);
                    shots += !!(ev & IHV_SHOT); saves += !!(ev & IHV_SAVE); hits += !!(ev & IHV_HIT); passes += !!(ev & IHV_PASS);
                    CHECK(rk.px > IH_L - 1.0f && rk.px < IH_R + 1.0f && rk.py > IH_T - 1.0f && rk.py < IH_B + 1.0f);
                    for (int k = 0; k < IH_MAX; k++) if (rk.s[k].on) CHECK(rk.s[k].x > IH_L - 4.0f && rk.s[k].x < IH_R + 4.0f && rk.s[k].y > IH_T - 4.0f && rk.s[k].y < IH_B + 4.0f);
                    CHECK(rk.s[rk.me[0]].on && rk.s[rk.me[1]].on && rk.me[0] < 3 && rk.me[1] >= 3);
                }
                left += rk.goals[0] > rk.goals[1]; draws += rk.goals[0] == rk.goals[1]; goals += rk.goals[0] + rk.goals[1];
                if (s <= 100) { ih_new(&rk, 0, 1, lv, 90.0f, n, s * 2654435761u); while (rk.st != IK2_OVER) ih_step(&rk); idle += (rk.goals[1] > rk.goals[0]) - (rk.goals[1] < rk.goals[0]); }
            }
            printf("PUCK   %-6s %d skaters: %.1f goals each, %.1f shots, %.1f saves, %.1f passes, %.1f tackles; left wins %d of 300, %d draws; %+d of 100 against one who does nothing\n", N[lv], n, goals / 600.0, shots / 600.0, saves / 600.0, passes / 600.0, hits / 600.0, left, draws, idle);
            CHECK(left + draws / 2 > 110 && left + draws / 2 < 190 && goals > 500 && (!lv || idle > 20));
        }
    { uint32_t ev = 0;                                   /* the keys: a pass changes who you are, a tackle lays the other down, a shot at an open corner is a goal */
      ih_new(&rk, 0, 0, 1, 90.0f, 2, 5);
      while (rk.st != IK2_PLAY) ih_step(&rk);
      ih_step(&rk);
      ih_take(&rk, 0); rk.s[0].x = 80.0f; rk.s[0].y = 60.0f; rk.s[1].x = 130.0f; rk.s[1].y = 60.0f; rk.s[0].a = rk.s[0].want = 90.0f; rk.s[3].x = rk.s[4].x = 200.0f; rk.s[3].y = 160.0f; rk.s[4].y = 30.0f;
      ih_step(&rk);
      CHECK(ih_will(&rk, 0) == 1);                       /* it points at a mate, the goal is far off: a pass */
      rk.send[0] = 1; for (int i = 0; i < 20; i++) ev |= ih_step(&rk);
      rk.send[0] = 0;
      for (int i = 0; i < 125; i++) ev |= ih_step(&rk);
      CHECK((ev & IHV_PASS) && rk.me[0] == 1 && rk.has == 1);
      ih_face(&rk); while (rk.st != IK2_PLAY) ih_step(&rk);
      ih_step(&rk);
      ih_take(&rk, 3); rk.s[3].x = 100.0f; rk.s[3].y = 122.0f; rk.s[3].a = rk.s[3].want = 270.0f; rk.s[0].x = 70.0f; rk.s[0].y = 122.0f; rk.s[0].a = rk.s[0].want = 90.0f; rk.s[1].x = 60.0f; rk.s[1].y = 20.0f; rk.s[4].x = 200.0f; rk.s[4].y = 20.0f; rk.me[0] = 0;
      ih_step(&rk);
      rk.tackle[0] = 1; ev = 0;
      for (int i = 0; i < 60; i++) ev |= ih_step(&rk);
      CHECK((ev & IHV_HIT) && rk.s[3].down > 0.0f && rk.has != 3);
      rk.tackle[0] = 0;
      ih_face(&rk); while (rk.st != IK2_PLAY) ih_step(&rk);
      ih_step(&rk);
      ih_take(&rk, 0); rk.s[0].x = 335.0f; rk.s[0].y = 122.0f; rk.s[0].a = rk.s[0].want = 70.0f; rk.s[3].x = rk.s[4].x = 60.0f; rk.s[3].y = 30.0f; rk.s[4].y = 150.0f; rk.ky[1] = 133.0f;
      ih_step(&rk); CHECK(ih_will(&rk, 0) == -1);        /* near the goal and at it: a shot */
      rk.send[0] = 1; for (int i = 0; i < 60; i++) ih_step(&rk);
      rk.send[0] = 0; ev = 0;
      for (int i = 0; i < 200; i++) ev |= ih_step(&rk);
      CHECK((ev & IHV_SHOT) && (ev & IHV_GOAL) && rk.goals[0] == 1);
      rk.goals[0] = 0; ih_face(&rk); while (rk.st != IK2_PLAY) ih_step(&rk);
      ih_step(&rk);                                      /* the nearest to a puck the others have is yours */
      ih_take(&rk, 3); rk.s[3].x = 100.0f; rk.s[3].y = 60.0f; rk.s[0].x = 300.0f; rk.s[0].y = 200.0f; rk.s[1].x = 60.0f; rk.s[1].y = 60.0f; rk.me[0] = 0;
      for (int i = 0; i < 20; i++) ih_step(&rk);
      CHECK(rk.me[0] == 1);
      ih_face(&rk); while (rk.st != IK2_PLAY) ih_step(&rk);
      ih_step(&rk);                                      /* a keeper with the puck slides with the knob, and passes */
      rk.keeps = 0; rk.kh = IH_KEEP; rk.kw = rk.ky[0]; rk.px = IH_L + 12.0f; rk.py = rk.ky[0];
      ih_turn(&rk, 0, 60.0f);
      for (int i = 0; i < 150; i++) ih_step(&rk);
      CHECK(rk.keeps == 0 && rk.ky[0] > IH_MID + 18.0f);
      rk.send[0] = 1; ev = ih_step(&rk);
      CHECK((ev & IHV_PASS) && rk.keeps < 0);
      for (int i = 0; i < 250 && rk.has < 0; i++) ih_step(&rk);
      CHECK(rk.has >= 0 && rk.has < 3 && rk.me[0] == rk.has); }
    for (int lv = 0; lv < 3; lv++) {                     /* SLUGGER: even, and better on the harder levels */
        static double was; double pts = 0; int left = 0, ties = 0, hits = 0, rings = 0; uint32_t by[2];
        for (uint32_t s = 1; s <= 500; s++) {
            sg_new(&bp, 1, 1, lv, 10, s * 2654435761u);
            for (long q = 0; bp.st != BSK_OVER; q++) {
                sg_step(&bp, by);
                CHECK(q < 100000 && u_abs(bp.ra) >= SG_CLICK && u_abs(bp.ra) <= SG_WIDE - 2.0f && bp.rd > 50.0f && bp.rd < 130.0f);
                for (int k = 0; k < 2; k++) { hits += !!(by[k] & SGV_HIT); rings += !!(by[k] & SGV_RING); }
            }
            CHECK(bp.n == 10);
            left += bp.p[0].points > bp.p[1].points; ties += bp.p[0].points == bp.p[1].points; pts += bp.p[0].points + bp.p[1].points;
        }
        printf("SLUGGER %-6s: %.0f metres, %.1f hits and %.1f rings of 10; left wins %d of 500, %d draws\n", N[lv], pts / 1000, hits / 1000.0, rings / 1000.0, left, ties);
        CHECK(left + ties / 2 > 200 && left + ties / 2 < 300 && (!lv || pts > was * 1.15));
        was = pts;
    }
    {   /* every ring can be hit, whatever the pitch; the aim goes back to the middle; too much power is short; no swing is a strike; an early key does nothing */
        int in = 0, wild = 0, strikes = 0; uint32_t by[2];
        for (uint32_t s = 1; s <= 30; s++) {
            sg_new(&bp, 0, 0, (int)(s % 3), 10, s * 2654435761u);
            while (bp.st != BSK_OVER) {
                bat_t *p = &bp.p[0], *o = &bp.p[1];
                float pw = (bp.rd - 20.0f) / 150.0f, at = bp.st == BSK_AIM ? bp.t - SG_LOOK : bp.t;
                if (bp.st == BSK_AIM && bp.t < 0.01f) CHECK(p->a == 0.0f && o->a == 0.0f);
                if (bp.st == BSK_AIM && bp.t > 1.0f) while (u_abs(p->a - bp.ra) > 1.0f) sg_turn(&bp, 0, bp.ra > p->a ? 1 : -1);
                p->key = bp.st <= BSK_PITCH && at > bp.len - pw * SG_FULL && at < bp.len;
                o->key = bp.n & 1 ? bp.st <= BSK_PITCH && at > bp.len - 1.0f && at < bp.len : bp.st == BSK_AIM && bp.t > 0.5f && bp.t < 1.0f;
                sg_step(&bp, by);
                in += !!(by[0] & SGV_RING);
                if (by[1] & SGV_WILD) { wild++; CHECK(o->far < 90.0f); }
                strikes += !!(by[1] & SGV_MISS);
            }
        }
        printf("SLUGGER dead on: %d of 300 in the ring; %d wild ones, %d strikes for not swinging\n", in, wild, strikes);
        CHECK(in >= 297 && wild == 150 && strikes == 150);
    }
    for (int m = 0; m < 4; m++) {                        /* TAG: every place is open all over, and can be won from either side */
        static int16_t far[TG_ROWS * TG_COLS];
        int left = 0, tags = 0, it = 0;
        tg_new(&tg, 1, 1, 1, 90.0f, m, 1u);
        tg_flood(&tg, tg_tile(&tg.p[0]), far);
        for (int i = 0; i < TG_ROWS * TG_COLS; i++) CHECK(tg_solid(tg.map[i / TG_COLS][i % TG_COLS]) || far[i] < 900);
        for (uint32_t s = 1; s <= 60; s++) {
            tg_new(&tg, 1, 1, (int)(s % 3), 90.0f, m, s * 2654435761u);
            it += tg.it;
            for (long q = 0; tg.st != TK2_OVER; q++) {
                tg_step(&tg);
                CHECK(q < 30000 && tg_room(&tg, tg.p[0].x, tg.p[0].y) && tg_room(&tg, tg.p[1].x, tg.p[1].y));
            }
            CHECK(u_abs(tg.p[0].free + tg.p[1].free - 900.0f) < 2.0f);
            left += tg.p[0].free > tg.p[1].free; tags += tg.tags;
        }
        printf("TAG place %d: %.1f tags in 90 s; left wins %d of 60, right starts as it in %d\n", m, tags / 60.0, left, it);
        CHECK(left > 18 && left < 42 && it > 18 && it < 42 && tags > 240);
    }
    for (int lv = 0; lv < 2; lv++) {                     /* harder is better */
        int won = 0;
        for (uint32_t s = 1; s <= 80; s++) {
            tg_new(&tg, 1, 1, lv, 90.0f, (int)(s % 4), s * 2654435761u);
            tg.p[1].lv = (uint8_t)(lv + 1);
            while (tg.st != TK2_OVER) tg_step(&tg);
            won += tg.p[1].free > tg.p[0].free;
        }
        printf("TAG %s beats %s %d of 80\n", N[lv + 1], N[lv], won);
        CHECK(won > 48);
    }
    {   /* a tap is a short burst, a key held is all the breath, and then none until it is let go; caught: still, then loose */
        float x;
        uint32_t ev = 0;
        tg_new(&tg, 0, 0, 1, 90.0f, 2, 5u);
        while (tg.st == TK2_READY) tg_step(&tg);
        tg.it = 1; tg.p[0].still = 0.0f; tg.p[1].still = 50.0f;
        tg.p[0].x = 30.0f; tg.p[0].y = 18.0f;
        for (int i = 0; i < 100; i++) tg_step(&tg);
        tg.p[0].key = 1; tg_step(&tg); CHECK(tg.p[0].run);
        tg.p[0].key = 0; for (int i = 0; i < 70; i++) tg_step(&tg);
        CHECK(tg.p[0].run);
        for (int i = 0; i < 30; i++) tg_step(&tg);
        CHECK(!tg.p[0].run && tg.p[0].breath > 0.7f);
        tg.p[0].key = 1; for (int i = 0; i < 1500; i++) ev |= tg_step(&tg);
        CHECK((ev & TGV_PUFFED) && !tg.p[0].run && tg.p[0].breath > 0.9f);
        tg.p[0].key = 0; tg_step(&tg); tg.p[0].key = 1; tg_step(&tg); CHECK(tg.p[0].run);
        tg.p[0].key = 0;
        tg.p[1].still = 0.0f; tg.p[1].x = tg.p[0].x + 8.0f; tg.p[1].y = tg.p[0].y;
        ev = tg_step(&tg); CHECK((ev & TGV_CAUGHT) && tg.it == 0 && tg.p[0].still == TG_STILL);
        x = tg.p[0].x;
        for (int i = 0; i < (int)(TG_STILL / STEP) - 5; i++) CHECK(!(tg_step(&tg) & TGV_CAUGHT) && tg.p[0].x == x);
    }
    for (int r = 0; r < 2; r++) for (int lv = 0; lv < 3; lv++) {       /* TOW: the FM-1's pilot gets every load to every place, and breaks none */
        static double was; double jobs = 0; int broken = 0, soft = 0, least = 99, to[TW_PADS] = {0}; uint32_t by[2];
        for (uint32_t s = 1; s <= 60; s++) {
            tw_new(&tw, 0, 1, 0, lv, 180.0f, r ? 58.0f : 42.0f, s * 2654435761u);
            for (long q = 0; tw.st != TWK_OVER; q++) {
                tw_step(&tw, by);
                CHECK(q < 60000 && tw.p[0].x > 13.0f && tw.p[0].x < TW_W - 13.0f && tw.p[0].y < TW_SEA && tw_len(tw.p[0].lx - tw.p[0].x, tw.p[0].ly - tw.p[0].y) < tw.rope + 17.0f);
                if (by[0] & TWV_PAID) to[tw.p[0].to]++;
                soft += !!(by[0] & TWV_TIP);
                broken += !!(by[0] & (TWV_BREAK | TWV_CRASH));
            }
            jobs += tw.p[0].jobs;
            if (tw.p[0].jobs < least) least = tw.p[0].jobs;
        }
        printf("TOW %-6s %s rope: %.1f deliveries in 3 minutes (%d at least), %d broken\n", N[lv], r ? "long " : "short", jobs / 60.0, least, broken);
        CHECK(!broken && least >= 3 && (!lv || jobs > was * 1.05));
        for (int i = 0; i < TW_PADS; i++) CHECK(to[i] > 0);
        was = jobs;
    }
    {   /* dropped from high up a load breaks, from low down it doesn't; into the sea it is lost; a helicopter flown into a cliff is, too, and comes back; both sides get the same loads */
        uint32_t by[2], ev;
        for (int high = 0; high < 2; high++) {
            tw_new(&tw, 0, 0, 0, 1, 180.0f, 42.0f, 7u);
            while (tw.st == TWK_READY) tw_step(&tw, by);
            tw.p[0].x = tw.p[0].lx = 384.0f; tw.p[0].hooked = 1; tw.p[0].to = 2; tw.p[0].y = high ? 90.0f : 168.0f; tw.p[0].ly = tw.p[0].y + 42.0f; tw.p[0].vy = 0.0f; tw.p[0].drop = 1;
            ev = 0;
            for (int i = 0; i < 400; i++) { tw_step(&tw, by); ev |= by[0]; }
            CHECK(high ? (ev & TWV_BREAK) && !(ev & TWV_PAID) : (ev & TWV_PAID) && !(ev & TWV_BREAK) && !(ev & TWV_TIP) == (tw.p[0].money == 100));
        }
        tw_new(&tw, 1, 0, 0, 1, 180.0f, 42.0f, 7u);
        while (tw.st == TWK_READY) tw_step(&tw, by);
        CHECK(tw.p[0].from == tw.p[1].from && tw.p[0].to == tw.p[1].to);
        tw.p[0].x = tw.p[0].lx = 40.0f; tw.p[0].y = 190.0f; tw.p[0].ly = 232.0f; tw.p[0].hooked = 1;
        tw.p[1].x = tw.p[1].lx = 600.0f; tw.p[1].y = 180.0f; tw.p[1].ly = 200.0f; tw.p[1].lean = TW_LEAN; tw.p[1].vx = TW_FAST;
        { uint32_t a = 0, b = 0; for (int i = 0; i < 500; i++) { tw.p[1].lift = tw.p[1].vy > 0.0f; tw_step(&tw, by); a |= by[0]; b |= by[1]; } CHECK((a & TWV_SPLASH) && (b & TWV_CRASH)); }
        for (int i = 0; i < 700; i++) { tw.p[1].lift = tw.p[1].vy > 0.0f; tw_step(&tw, by); }
        CHECK(tw.p[1].down <= 0.0f);
        tw_tilt(&tw, 1, 99); CHECK(tw.p[1].lean == TW_LEAN);
    }
    for (int lv = 0; lv < 3; lv++) {                     /* GLIDER: flown well it goes far, let alone not; and it always comes down in the end */
        double m = 0, idle = 0, far = 0; int left = 0, stuck = 0; uint32_t by[2];
        for (uint32_t s = 1; s <= 40; s++) {
            float t = 0.0f;
            gl_new(&gl, 0, 1, 0, lv, 1, s * 2654435761u);
            for (; gl.st != GLK_OVER && t < 900.0f; t += STEP) { gl_step(&gl, by); CHECK(gl.p[0].h > -8.0f && gl.p[0].h <= GL_TOP && gl.p[0].v < 220.0f); }
            stuck += t >= 900.0f;
            m += gl_metres(&gl.p[0]); if (gl_metres(&gl.p[0]) > far) far = gl_metres(&gl.p[0]);
            gl_new(&gl, 0, 0, 0, lv, 1, s * 2654435761u);
            for (t = 0.0f; gl.st != GLK_OVER; t += STEP) { gl_step(&gl, by); CHECK(t < 900.0f); }
            idle += gl_metres(&gl.p[0]);
            gl_new(&gl, 1, 1, 1, lv, 3, s * 2654435761u);
            for (t = 0.0f; gl.st != GLK_OVER; t += STEP) { gl_step(&gl, by); CHECK(t < 3000.0f); }
            left += gl.win == 1 ? 2 : !gl.win;
            CHECK(!gl.win || (gl.win == 1) == (gl_metres(&gl.p[0]) > gl_metres(&gl.p[1])));
        }
        printf("GLIDER %-6s: %.0f metres a plane (%.0f the farthest), let alone %.0f; left takes %d of 80 points\n", N[lv], m / 40, far, idle / 40, left);
        CHECK(!stuck && m > idle * 2.0 && idle / 40 > 25 && idle / 40 < 200 && left > 22 && left < 58);
    }
    {   /* a blow is speed, and needs its breath back; a nose held high stalls; the last of the planes ends it */
        uint32_t by[2], ev = 0; float v;
        gl_new(&gl, 0, 0, 0, 1, 1, 9u);
        while (gl.st == GLK_READY) gl_step(&gl, by);
        gl_step(&gl, by);
        v = gl.p[0].v; gl.p[0].key = 1; gl_step(&gl, by); CHECK((by[0] & GLV_BLOW) && gl.p[0].v > v + 30.0f);
        gl.p[0].key = 0; gl_step(&gl, by); gl.p[0].key = 1; gl_step(&gl, by); CHECK(!(by[0] & GLV_BLOW));
        gl_tilt(&gl, 0, 99); CHECK(gl.p[0].nose == GL_UP);
        while (gl.st != GLK_OVER) { gl_step(&gl, by); ev |= by[0]; }
        CHECK((ev & GLV_STALL) && (ev & GLV_DOWN) && gl.p[0].planes == 0);
    }
    for (int lv = 0; lv < 3; lv++) {                     /* DOORS: even; crossings and catches in every game */
        int left = 0, points = 0, caught = 0, least = 99;
        for (uint32_t s = 1; s <= 200; s++) {
            int was = -1;
            do_new(&yd, 1, 1, lv, 120.0f, s * 2654435761u);
            for (long q = 0; yd.st != DOK_OVER; q++) {
                uint32_t ev = do_step(&yd);
                CHECK(q < 60000 && yd.w.y >= DO_FRONT + 13.0f && yd.w.y <= DO_LINE - 13.0f);
                for (int i = 0; i < DO_KIDS; i++) CHECK(yd.k[i].x >= 12.0f && yd.k[i].x <= 228.0f && yd.k[i].y > DO_FRONT - 12.0f && yd.k[i].y < DO_LINE + 14.0f);
                if (ev & (DOV_CAUGHT | DOV_SLOW)) { was = yd.guard; caught += !!(ev & DOV_CAUGHT); }
                if (was >= 0 && yd.st == DOK_READY) { CHECK(yd.guard != was); was = -1; }
            }
            points += yd.score[0] + yd.score[1];
            if (yd.score[0] + yd.score[1] < least) least = yd.score[0] + yd.score[1];
            left += yd.score[0] > yd.score[1] ? 2 : yd.score[0] == yd.score[1];
        }
        printf("DOORS %-6s: %.1f crossings and %.1f caught in 2 minutes; left takes %d of 400 points\n", N[lv], points / 200.0, caught / 200.0, left);
        CHECK(least > 3 && caught > 600 && left > 150 && left < 250);
    }
    {   /* one goes half way and turns back by itself, without a point; the next one crosses, and back: two points; nobody runs: they change */
        int sent, i;
        uint32_t ev;
        do_new(&yd, 0, 0, 1, 120.0f, 3u);
        yd.guard = 1;
        while (yd.st == DOK_READY) do_step(&yd);
        yd.was[0] = yd.wasp[0] = 0;
        sent = yd.mark;
        yd.pick[1] = 1; yd.w.x = 20.0f; yd.w.y = 190.0f;
        yd.run[0] = 1; CHECK(do_step(&yd) & DOV_START); yd.run[0] = 0;
        for (i = 0; i < 200; i++) do_step(&yd);
        CHECK(yd.k[sent].st == DOS_OUT && yd.k[sent].y < 170.0f);
        yd.run[0] = 1; ev = do_step(&yd); yd.run[0] = 0;
        CHECK((ev & DOV_BACK) && yd.mark != sent && yd.k[sent].alone && yd.k[yd.mark].st == DOS_OUT);
        yd.k[yd.mark].x = do_door(1);
        for (i = 0; i < 700 && yd.k[yd.mark].st == DOS_OUT; i++) { yd.w.x = 20.0f; do_step(&yd); }
        CHECK(yd.k[sent].st == DOS_HOME && yd.k[yd.mark].st == DOS_IN && yd.score[0] == 1);
        do_turn(&yd, 0, 2.0f); CHECK(yd.k[yd.mark].x == do_door(2));
        yd.run[0] = 1; do_step(&yd); yd.run[0] = 0;
        for (i = 0; i < 700 && yd.k[yd.mark].st == DOS_OUT; i++) { yd.w.x = 20.0f; do_step(&yd); }
        CHECK(yd.k[yd.mark].st == DOS_HOME && yd.score[0] == 2);
        ev = 0;
        for (i = 0; i < 2000 && yd.st == DOK_RUN; i++) ev |= do_step(&yd);
        CHECK((ev & DOV_SLOW) && yd.score[0] == 2);
    }
    for (int lv = 0; lv < 3; lv++) {                     /* VROOM: every house open all over and without a dead end; rooms can be cleared; two are even */
        static uint8_t far[VR_MAX * VR_MAX];
        uint32_t by[2];
        int rooms = 0, left = 0, jams = 0, caught = 0;
        double coins = 0;
        for (uint32_t s = 1; s <= 40; s++) {
            float t = 0.0f;
            int seen = 0;
            vr_new(&vr, 0, 1, 0, lv, 0.0f, s * 2654435761u);
            for (; vr.st != VRK_OVER && t < 600.0f; t += STEP) {
                uint32_t ev;
                if (vr.room != seen) {
                    seen = vr.room;
                    vr_flood(&vr, 0, far);
                    for (int i = 0; i < vr.n * vr.n; i++) CHECK(far[i] != 255 && vr_ways(vr.way[i]) >= 2);
                    for (int i = 0; i < vr.coins; i++) for (int j = 0; j < i; j++) CHECK(vr_apart(&vr, &vr.coin[i], &vr.coin[j]) > 0.9f);
                }
                ev = vr_step(&vr, by);
                jams += !!(ev & VRV_JAM); caught += !!(by[0] & VRV_CAUGHT);
                CHECK(vr.way[vr.c[0].at] >> vr.c[0].dir & 1);
                for (int i = 0; i < vr.vacs; i++) CHECK(vr.way[vr.v[i].at] >> vr.v[i].dir & 1);
            }
            rooms += vr.room - 1;
        }
        for (uint32_t s = 1; s <= 200; s++) {
            vr_new(&vr, 1, 1, 1, lv, 90.0f, s * 2654435761u);
            while (vr.st != VRK_OVER) vr_step(&vr, by);
            coins += vr.c[0].coins;
            left += vr.c[0].coins > vr.c[1].coins ? 2 : vr.c[0].coins == vr.c[1].coins;
        }
        printf("VROOM %-6s: alone the FM-1 clears %.1f rooms with three cars, %d caught, %d jams; two cars: %.1f coins each, left takes %d of 400\n", N[lv], rooms / 40.0, caught, jams, coins / 200, left);
        CHECK(rooms > 8 && jams > 40 && caught > 40 && left > 155 && left < 245);
    }
    {   /* a twist, long or short, is one turn, at the next crossing open that side; two clicks back take it back; the second key turns round; a sock jams; caught costs a car */
        uint32_t by[2], ev = 0;
        int d;
        for (uint32_t s = 1; s <= 80; s++) {
            int way = s & 1 ? 1 : -1, turned = 0;
            vr_new(&vr, 0, 0, 0, 1, 0.0f, s * 2654435761u);
            vr.vacs = 0; vr.cats = 0;
            while (vr.st == VRK_READY) vr_step(&vr, by);
            for (int i = 0; i < 200; i++) vr_step(&vr, by);
            for (uint32_t k = 0; k <= s % 9; k++) vr_turn(&vr, 0, way);
            for (int i = 0; i < 560 && vr.st == VRK_DRIVE; i++) {
                int at = vr.c[0].at, was = vr.c[0].dir, side = (was + way) & 3, had = vr.c[0].ask != 0;
                vr_step(&vr, by);
                if (vr.c[0].dir != was && vr.c[0].at == at) { CHECK(had && vr.c[0].dir == side); turned++; }      /* it was just past one */
                if (vr.c[0].at == at) continue;
                if (had && vr.way[vr.c[0].at] >> side & 1) { CHECK(vr.c[0].dir == side); turned++; }
                else CHECK((vr.way[vr.c[0].at] >> was & 1) ? vr.c[0].dir == was : 1);        /* else straight on */
            }
            CHECK(turned <= 1);
        }
        vr_new(&vr, 0, 0, 0, 1, 0.0f, 3u);
        while (vr.st == VRK_READY) vr_step(&vr, by);
        for (int i = 0; i < 80; i++) vr_step(&vr, by);
        for (int i = 0; i < 9; i++) vr_turn(&vr, 0, 1);
        vr.c[0].fresh = 0; CHECK(vr.c[0].ask == 2);
        vr_turn(&vr, 0, -1); vr_turn(&vr, 0, -1); CHECK(vr.c[0].ask == 0);
        d = vr.c[0].dir;
        vr.c[0].back = 1; vr_step(&vr, by); CHECK(vr.c[0].dir == ((d + 2) & 3));
        vr_step(&vr, by); vr.c[0].back = 0; vr_step(&vr, by);
        for (int i = 0; i < 300; i++) vr_step(&vr, by);
        vr.vacs = 1; vr.v[0].jam = 0.0f; vr.v[0].at = vr.c[0].at; vr.v[0].dir = vr.c[0].dir; vr.v[0].go = 0.0f;
        vr.c[0].go = 2.0f; vr.c[0].safe = 0.0f; vr.c[0].key = 1; vr.c[0].was = 0;
        vr_step(&vr, by); CHECK(by[0] & VRV_SOCK);
        for (int i = 0; i < 400; i++) ev |= vr_step(&vr, by);
        CHECK((ev & VRV_JAM) && vr.lives == 3);
        vr.v[0].jam = 0.0f; vr.v[0].at = vr.c[0].at; vr.v[0].dir = vr.c[0].dir; vr.v[0].go = vr.c[0].go;
        vr_step(&vr, by); CHECK((by[0] & VRV_CAUGHT) && vr.lives == 2 && vr.st == VRK_CAUGHT);
    }
    for (int lv = 0; lv < 3; lv++) {                     /* BOXING: even; who only mashes the keys loses more than he wins; all of them end */
        int left = 0, mash = 0, clean = 0, counter = 0, block = 0, ko = 0;
        uint32_t by[2];
        for (uint32_t s = 1; s <= 200; s++) for (int m = 0; m < 2; m++) {
            bx_new(&bx, !m, 1, lv, 3, s * 2654435761u);
            for (long q = 0; bx.st != BXK_OVER; q++) {
                if (m) { bx.p[0].key[0] = q / 50 % 2 == 0 && q % 50 < 20; bx.p[0].key[1] = q / 50 % 2 && q % 50 < 20; }
                bx_step(&bx, by);
                CHECK(q < 100000);
                for (int i = 0; i < 2; i++) CHECK(bx.p[i].x >= BX_X0 && bx.p[i].x <= BX_X1 && bx.p[i].y >= BX_Y0 && bx.p[i].y <= BX_Y1 && bx.p[i].health >= 0.0f);
                if (!m) { clean += !!(by[0] & BXV_CLEAN); counter += !!(by[0] & BXV_COUNTER); block += !!(by[0] & BXV_BLOCK); }
            }
            if (m) mash += bx.win == 1;
            else { left += bx.win == 1 ? 2 : !bx.win; ko += bx.how; }
        }
        printf("BOXING %-6s: left takes %d of 400, %d knockouts of 200; %.1f blocked, %.1f clean, %.1f counters a fight; mashing wins %d of 200\n", N[lv], left, ko, block / 200.0, clean / 200.0, counter / 200.0, mash);
        CHECK(left > 155 && left < 245 && mash < 97 && clean > 200 && counter > 1000);
    }
    {   /* gloves stop what comes from the front, not from the side, nor while they punch; the knob goes round clockwise; down, and up again with the keys, or not */
        uint32_t by[2];
        float a, b;
        for (int way = 0; way < 3; way++) {
            uint32_t ev = 0;
            bx_new(&bx, 0, 0, 1, 1, 4u);
            while (bx.st == BXK_READY) bx_step(&bx, by);
            for (int i = 0; i < 300; i++) bx_step(&bx, by);
            if (way == 1) bx.p[1].a = 180.0f;            /* looks away */
            if (way == 2) bx.p[1].arm[0] = 0.13f;  /* just missed */
            bx.p[0].key[1] = 1;
            for (int i = 0; i < 40; i++) { bx_step(&bx, by); ev |= by[0]; }
            CHECK(ev & (way == 0 ? BXV_BLOCK : way == 1 ? BXV_CLEAN : BXV_COUNTER));
        }
        bx_new(&bx, 0, 0, 1, 1, 4u);
        while (bx.st == BXK_READY) bx_step(&bx, by);
        for (int i = 0; i < 300; i++) bx_step(&bx, by);
        a = dr_face(bx.p[0].x - bx.p[1].x, bx.p[0].y - bx.p[1].y);
        bx_turn(&bx, 0, 3);
        for (int i = 0; i < 100; i++) bx_step(&bx, by);
        b = dr_face(bx.p[0].x - bx.p[1].x, bx.p[0].y - bx.p[1].y);
        CHECK(bx_off(b, a) > 20.0f && bx_off(b, a) < 60.0f);
        for (int mash = 0; mash < 2; mash++) {
            bx_new(&bx, 0, 0, 1, 1, 4u);
            while (bx.st == BXK_READY) bx_step(&bx, by);
            bx.p[0].health = 0.0f; bx_step(&bx, by); CHECK(bx.st == BXK_DOWN && bx.p[0].downs == 1);
            for (int i = 0; i < 2600 && bx.st == BXK_DOWN; i++) { if (mash) bx.p[0].key[i / 25 & 1] = i % 25 < 12; bx_step(&bx, by); }
            CHECK(mash ? bx.st == BXK_READY && bx.p[0].health > 50.0f : bx.st == BXK_OVER && bx.win == 2 && bx.how == 1);
        }
    }
    {   /* CRAG: every hill can be climbed; harder is higher; even */
        double was = 0;
        uint32_t by[2];
        for (int lv = 0; lv < 3; lv++) {
            double m = 0;
            int left = 0, least = 9999, ice = 0;
            for (uint32_t s = 1; s <= 120; s++) {
                cg_new(&crg, 1, 1, lv, 90.0f, s * 2654435761u);
                for (int32_t k = 0; k < 200; k++) {      /* good rock at the top of every piece, and nothing too long to get over */
                    float a, b; int kind;
                    cg_band(&crg, k, &a, &b, &kind);
                    CHECK(b - a < 45.0f && b <= (float)((k + 1) * CG_BAND) - 27.0f && cg_kind(&crg, (float)((k + 1) * CG_BAND) - 5.0f) == CGR_ROCK);
                }
                while (crg.st != CGK_OVER) {
                    cg_step(&crg, by);
                    ice += !!(by[0] & CGV_ICE);
                    for (int i = 0; i < 2; i++) CHECK(crg.p[i].h >= 0.0f && crg.p[i].d >= cg_wall(&crg, crg.p[i].h) + 8.9f && crg.p[i].top >= crg.p[i].h - 0.01f);
                }
                m += cg_metres(&crg.p[0]);
                if (cg_metres(&crg.p[0]) < least) least = cg_metres(&crg.p[0]);
                left += cg_metres(&crg.p[0]) > cg_metres(&crg.p[1]) ? 2 : cg_metres(&crg.p[0]) == cg_metres(&crg.p[1]);
            }
            printf("CRAG %-6s: the FM-1 climbs %.0f metres in 90 s (%d at least), %d times ice; left takes %d of 240\n", N[lv], m / 120, least, ice, left);
            CHECK(m > was * 1.2 && least > 120 && left > 90 && left < 150);
            was = m;
        }
        /* jump, swing: it holds; turned on: it is higher than the pick; let be, it stays; not swung: it falls; ice throws the pick back; loose rock lets go */
        cg_new(&crg, 0, 0, 1, 90.0f, 3u);
        while (crg.st == CGK_READY) cg_step(&crg, by);
        cg_step(&crg, by);
        crg.p[0].key = crg.p[1].key = 1; cg_step(&crg, by); CHECK((by[0] & CGV_JUMP) && (by[1] & CGV_JUMP));
        crg.p[0].key = crg.p[1].key = 0;
        for (int i = 0; i < 90; i++) cg_step(&crg, by);
        for (int i = 0; i < 8 && crg.p[0].st == CGS_AIR; i++) { cg_swing(&crg, 0, CG_CLICK); cg_step(&crg, by); }
        CHECK(crg.p[0].st == CGS_HANG);
        for (int i = 0; i < 200; i++) cg_step(&crg, by);
        CHECK(crg.p[1].st == CGS_STAND && crg.p[0].h > 20.0f);
        crg.p[0].on = CGR_ROCK;
        { float h = crg.p[0].h; cg_swing(&crg, 0, 200.0f); for (int i = 0; i < 100; i++) cg_step(&crg, by); CHECK(crg.p[0].h > h + 25.0f && crg.p[0].h > crg.p[0].th + 15.0f && crg.p[0].st == CGS_HANG); }
        crg.p[0].on = CGR_LOOSE; crg.p[0].held = 0.0f;
        { uint32_t ev = 0; for (int i = 0; i < 700; i++) { cg_step(&crg, by); ev |= by[0]; } CHECK((ev & CGV_CRUMBLE) && (ev & CGV_LAND) && crg.p[0].st == CGS_STAND); }
        {
            float a = 0.0f, b = 0.0f; int kind = 0;
            for (int32_t k = 1; kind != CGR_ICE; k++) cg_band(&crg, k, &a, &b, &kind);
            crg.p[0].st = CGS_AIR; crg.p[0].vh = 0.0f; crg.p[0].a = 45.0f; crg.p[0].h = (a + b) * 0.5f - 19.0f; crg.p[0].d = cg_wall(&crg, crg.p[0].h) + CG_BODY;
            cg_step(&crg, by); CHECK((by[0] & CGV_ICE) && crg.p[0].st == CGS_AIR && crg.p[0].a < 0.0f);
        }
    }
    printf("ok\n");
    return 0;
}
