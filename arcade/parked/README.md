# Parked

Games that are not in the build. To bring one back: move its two files to `../games/`, include the `.c` file last in `../app.c`,
add its cart (`&FOOTY_CART`, `&CRICKET_CART`) at the end of `CARTS`, add its name to `../words.tsv`, and put the parts below back.
CRICKET draws with FOOTY's helpers (`ft_bar`, `ft_egg`), so it needs `footy.c` before it, or those two copied.
The pictures are in the history, in commit c7a9e99.

## FOOTY

![FOOTY's title page](arcade/docs/img/footy.png) ![Both take aim](arcade/docs/img/footy_play.png)

From an idea of Junaid Syed's: set shots at an Australian rules goal. A koala and an emu kick at the same time, each in a half of the screen, from the same spot and in the same wind. For two players, or one against the FM-1.

| Control | On the title page | In the game |
|---|---|---|
| SELECT | Change game | Two players: the **left** one aims. Against the FM-1: you do |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** one aims. Against the FM-1: you do |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also aims |
| K3 | KICKS: 5, 10, 15 | Against the FM-1: also aims |
| Two lowest white keys | | The left one: hold for power, let go to kick |
| Two highest white keys | | The right one, the same. Against the FM-1: also yours |

- Between the two tall posts is a goal, 6 points. Between a tall one and a short one, or off a tall one, is a behind, 1 point.
- Nothing tells you the wind: look at the flags on the tall posts, the leaves and the clouds, and trust your gut. A limp flag is a breeze, one that stands straight out is a gale. Aim against it. The harder the kick, the less it is blown about.
- The green part of the bar is far enough, the red part is too hard: the ball goes anywhere. On HARD there is no green, the wind is stronger, and it comes from all sides.
- **NORMAL:** the aim shakes, more from far off and while the power builds: let go when it is where you want it. Some kicks are from the side, where the gaps look narrower.
- **HARD:** more of both, and the wind comes in gusts: watch the flags for a lull.
- You have 12 seconds for a kick, 8 on HARD.
- The score at the end is as they write it: goals, behinds, points.


## FOOTY's rules test

```c
    for (int lv = 0; lv < 3; lv++) {                     /* FOOTY: even; the wind matters, and can always be beaten */
        static double was;
        double cpu = 0, plain = 0, good = 0;
        int left = 0;
        uint32_t by[2];
        for (uint32_t s = 1; s <= 300; s++) {
            ft_new(&ft, 1, 1, lv, 10, s * 2654435761u);
            for (long q = 0; ft.st != FTK_OVER; q++) { ft_step(&ft, by); CHECK(q < 60000); }
            for (int i = 0; i < 2; i++) CHECK(ft.p[i].points == 6 * ft.p[i].goals + ft.p[i].behinds);
            cpu += ft.p[0].points;
            left += ft.p[0].points > ft.p[1].points ? 2 : ft.p[0].points == ft.p[1].points;
            for (int m = 0; m < 2; m++) {
                ft_new(&ft, 0, 1, lv, 10, s * 2654435761u);
                while (ft.st != FTK_OVER) {
                    boot_t *p = &ft.p[0];
                    if (ft.st == FTK_AIM && p->st == FTP_AIM) {
                        float w = u_clamp(ft_need(&ft) + 0.08f, 0.0f, 0.84f);
                        if (m && p->hold == 0.0f) { p->a = 0.0f; ft_turn(&ft, 0, (int)ft_against(&ft, ft_speed(w))); }
                        p->key = ft.t < ft_limit(&ft) - 1.0f && p->hold < w * FT_FULL;
                    }
                    ft_step(&ft, by);
                }
                *(m ? &good : &plain) += ft.p[0].points;
            }
        }
        printf("FOOTY %-6s: the FM-1 kicks %.1f of 60; straight at it %.1f, against the wind %.1f; left takes %d of 600\n", N[lv], cpu / 300, plain / 300, good / 300, left);
        CHECK(lv ? good < was * 0.92 && good / 300 > 33 : good / 300 > 56);      /* EASY can be kicked without a miss; then it gets harder */
        CHECK(good > plain * 1.15 && cpu / 300 > 25 && left > 240 && left < 370);
        was = good;
    }
    {   /* between the tall ones 6, beside them 1, off a tall one 1, else nothing; too soft falls short; too late is nothing */
        static const struct { float side; int how, points; } WAY[5] = {{0.0f, FTR_GOAL, 6}, {-5.0f, FTR_BEHIND, 1}, {3.2f, FTR_POST, 1}, {12.0f, FTR_WIDE, 0}, {9.6f, FTR_WIDE, 0}};
        uint32_t by[2];
        for (int i = 0; i < 7; i++) {
            ft_new(&ft, 0, 0, 0, 1, 5u);
            ft.wind = 0.0f; ft.far = 30.0f;
            ft_step(&ft, by);
            ft.p[0].a = i < 5 ? WAY[i].side / 30.0f * 57.3f : 0.0f;
            if (i < 6) { ft.p[0].key = 1; while (ft.p[0].hold < (i == 5 ? 0.1f : 0.5f) * FT_FULL) ft_step(&ft, by); }
            ft.p[0].key = 0;
            while (ft.st != FTK_OVER) ft_step(&ft, by);
            CHECK(ft.p[0].how == (i < 5 ? WAY[i].how : i == 5 ? FTR_SHORT : FTR_LATE) && ft.p[0].points == (i < 5 ? WAY[i].points : 0));
        }
        for (int e = -1; e <= 1; e += 2)                 /* from the side the gaps are narrower: aimed 3 metres off the middle it was still a goal or the post, now it is a behind */
            for (int i = 0; i < 3; i++) {
                ft_new(&ft, 0, 0, 0, 1, 5u);
                ft.wind = 0.0f; ft.far = 30.0f; ft.slant = 60.0f * (float)e;
                ft_step(&ft, by);
                ft.p[0].a = (i == 0 ? 0.0f : i == 1 ? 3.0f : 9.0f) / 30.0f * 57.3f;
                ft.p[0].key = 1; while (ft.p[0].hold < 0.7f * FT_FULL) ft_step(&ft, by);
                ft.p[0].key = 0;
                while (ft.st != FTK_OVER) ft_step(&ft, by);
                CHECK(ft.p[0].points == (i == 0 ? 6 : i == 1 ? 1 : 0));
            }
        {   /* gusts only on HARD, and up to that */
            float lo = 99.0f, hi = 0.0f;
            ft_new(&ft, 0, 0, 2, 5, 8u);
            for (int i = 0; i < 1800; i++) { ft_step(&ft, by); if (ft.wind < lo) lo = ft.wind; if (ft.wind > hi) hi = ft.wind; }
            CHECK(hi > lo * 1.8f && hi <= ft.base * 1.66f && lo > 0.0f);
        }
        ft_new(&ft, 0, 0, 1, 1, 5u);
        ft_turn(&ft, 0, 99); CHECK(ft.p[0].a == FT_AIM);
        ft.p[0].key = 1;                                 /* held all the way: it goes by itself, and wild */
        ft_step(&ft, by); ft.p[0].key = 0; ft_step(&ft, by); ft.p[0].key = 1;
        for (int i = 0; i < 500; i++) ft_step(&ft, by);
        CHECK(ft.p[0].st != FTP_AIM && ft.p[0].wild);

    }
```

## FOOTY's part of the simulator script

```
# FOOTY, two players: a knob each to aim, a key each held for power
turn SELECT 1
wait 7000
expect cart 26
shot footy.png
turn K1 1
tap PLAY
wait 600
expect intro 2
expect phase 0
expect n 1
wait 1000
turn SELECT 3
turn K1 -4
wait 60
expect aim0 53
expect aim1 46
key 0 down
key 24 down
wait 700
expect st0 0
shot footy_two.png
key 0 up
wait 60
expect st0 1
expect st1 0
wait 100
key 24 up
wait 60
expect st1 1
wait 800
shot footy_a.png
wait 6000
expect n 2
tap HOME
wait 50
# against the FM-1, doing nothing: it wins
turn K1 -1
turn K3 -1
tap PLAY
wait 90000
expect state 3
expect points0 0
expect points1 >5
shot footy_over.png
tap HOME
wait 50
turn K3 1
```

## CRICKET

![CRICKET's title page](arcade/docs/img/cricket.png) ![The bowler runs in](arcade/docs/img/cricket_play.png)

From an idea of Junaid Syed's. A kangaroo and a crocodile bat, each in a half of the screen, seen from behind; a dingo bowls the same balls to both. For two players, or one against the FM-1. The most runs win.

| Control | On the title page | In the game |
|---|---|---|
| SELECT | Change game | Two players: the **left** one aims. Against the FM-1: you do |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** one aims. Against the FM-1: you do |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also aims |
| K3 | BALLS: 6, 12, 18 | Against the FM-1: also aims |
| Two lowest white keys | | The left one: hold for power, let go to hit |
| Two highest white keys | | The right one, the same. Against the FM-1: also yours |

- The balls are fast, medium, swinging, off spin (it turns to the left) and leg spin (to the right). Watch the bowler: the longer the run, the faster the ball.
- The small map shows the fielders and where you aim. The field changes with every ball.
- Let go when the ball reaches the bat. Too early pulls it to the left, too late sends it to the right, and much too early or late misses.
- Hit it the way it comes: a ball on the left goes best to the left.
- The power bar: green stays on the grass, where nobody can catch it; amber flies, over the rope for six or to a fielder; red is a slog and goes anywhere.
- Bowled or caught costs 5 runs, and you bat on.
- On EASY there are fewer fielders, and the ball flashes when it is time to hit.


## Its rules test

```c
    for (int lv = 0; lv < 3; lv++) {                     /* CRICKET: even; big hits by feel are caught, the grass is safe, reading the ball is best */
        static double was;
        double cpu = 0, soft = 0, good = 0;
        int left = 0, kinds[KTB_KINDS] = {0}, how[7] = {0}, softout = 0;
        uint32_t by[2];
        for (uint32_t s = 1; s <= 300; s++) {
            int n = 0;
            kt_new(&kt, 1, 1, lv, 12, s * 2654435761u);
            for (long q = 0; kt.st != KTK_OVER; q++) {
                if (kt.n != n) { n = kt.n; kinds[kt.kind]++; if (n > 1) CHECK(kt.st == KTK_RUN); }
                kt_step(&kt, by);
                if (by[0] & (KTV_SIX | KTV_FOUR | KTV_OUT | KTV_RUNS | KTV_MISS) && kt.p[0].told) how[kt.p[0].how]++;
                CHECK(q < 60000 && kt.p[0].runs >= 0 && kt.p[1].runs >= 0);
            }
            cpu += kt.p[0].runs;
            left += kt.p[0].runs > kt.p[1].runs ? 2 : kt.p[0].runs == kt.p[1].runs;
            for (int m = 0; m < 2; m++) {
                kt_new(&kt, 1, 1, lv, 12, s * 2654435761u);
                n = 0;
                while (kt.st != KTK_OVER) {
                    if (kt.n != n) { bats_t *p = &kt.p[0]; n = kt.n; p->press = m ? 0.76f : 0.47f; p->off = 0.01f; p->to = m ? kt_own(&kt) : 0.0f; }
                    kt_step(&kt, by);
                    if (!m && (by[0] & KTV_OUT)) softout++;
                }
                *(m ? &good : &soft) += kt.p[0].runs;
            }
        }
        printf("CRICKET %-6s: the FM-1 makes %.1f off 12 balls (%d fours, %d sixes, %d out of 3600); softly %.1f, with the ball %.1f; left takes %d of 600\n", N[lv], cpu / 300, how[KTR_FOUR], how[KTR_SIX], how[KTR_CAUGHT] + how[KTR_BOWLED], soft / 300, good / 300, left);
        CHECK(!softout && good > soft * 1.8 && soft / 300 > 10 && cpu > was && left > 240 && left < 370 && how[KTR_CAUGHT] > 20);
        for (int i = 0; i < KTB_KINDS; i++) CHECK(kinds[i] > 300);
        was = cpu;
    }
    {   /* off spin turns to the left, leg spin to the right, swing comes back to its line; a ball on the stumps bowls who leaves it, a wide one doesn't */
        uint32_t by[2];
        int seen = 0;
        for (uint32_t s = 1; s < 400; s++) {
            float x, y, z, x1;
            int bowled;
            kt_new(&kt, 0, 0, 1, 2, s * 2654435761u);
            for (int b = 0; b < 2; b++) {
                kt_ball(&kt, kt.len * kt.at, &x, &y, &z); kt_ball(&kt, kt.len, &x1, &y, &z);
                if (kt.kind == KTB_OFF) CHECK(x1 < x - 0.2f);
                if (kt.kind == KTB_LEG) CHECK(x1 > x + 0.2f);
                CHECK(u_abs(x1 - kt.line) < 0.01f && u_abs(y) < 0.01f);
                kt.p[0].runs = 9; bowled = u_abs(kt.line) < 0.17f;
                while (kt.st < KTK_SHOW) kt_step(&kt, by);
                CHECK((kt.p[0].how == KTR_BOWLED) == bowled && kt.p[0].runs == (bowled ? 4 : 9));
                seen += bowled;
                while (kt.st == KTK_SHOW) kt_step(&kt, by);
            }
        }
        CHECK(seen > 150 && seen < 600);
        kt_new(&kt, 0, 0, 1, 1, 5u);
        kt_turn(&kt, 0, 99); CHECK(kt.p[0].a == KT_AIM);
        kt_step(&kt, by); kt.p[0].key = 1; for (int i = 0; i < 100; i++) kt_step(&kt, by); kt.p[0].key = 0; kt_step(&kt, by);
        CHECK(kt.p[0].swung && !kt.p[0].hit);            /* far too early */
    }
```

## Its part of the simulator script

```
# CRICKET, two players: a knob each to aim, a key each held for power
turn SELECT 1
wait 7000
expect cart 27
shot cricket.png
turn K1 1
tap PLAY
wait 600
expect intro 2
expect phase 0
expect n 1
wait 1000
turn SELECT -3
turn K1 5
wait 60
expect aim0 88
expect aim1 120
key 0 down
key 24 down
wait 300
expect swung0 0
shot cricket_two.png
key 0 up
wait 60
expect swung0 1
expect swung1 0
key 24 up
wait 60
expect swung1 1
wait 4500
expect n 2
tap HOME
wait 50
# against the FM-1, doing nothing: it wins
turn K1 -1
turn K3 -1
tap PLAY
wait 7200
shot cricket_a.png
wait 53000
expect state 3
expect runs0 0
expect runs1 >3
shot cricket_over.png
tap HOME
wait 50
turn K3 1
```
