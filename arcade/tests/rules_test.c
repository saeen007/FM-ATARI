/* The games' rules alone: cc -O2 -Wall arcade/tests/rules_test.c -o /tmp/rules_test && /tmp/rules_test */
#include <stdio.h>
#include "../games/comet_rules.h"
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
static const char *const N[] = {"EASY", "NORMAL", "HARD"};

int main(void)
{
    comet_t c;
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
    printf("ok\n");
    return 0;
}
