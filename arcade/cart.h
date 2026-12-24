/* SPDX-License-Identifier: GPL-3.0-or-later
 * What a game is to the shell, and what the shell gives a game. To add one: write games/NAME.c with a
 * `static const cart_t NAME_CART`, then include it and list it in app.c (CARTS). See the README. */
#pragma once
#include <stdint.h>

#define DEMO_H 172                       /* on the title page a game plays itself above this row; the menu is below */
/* the keys the games use: the two lowest white ones, and the two highest */
#define KEY_L1 (1u << 0)
#define KEY_L2 (1u << 2)
#define KEY_R1 (1u << 24)
#define KEY_R2 (1u << 26)

#define KNOB_SEL 4
#define KEYS_LIVE 0xFFFFFFFFu

typedef struct {                         /* a setting on the title page, on knob K1..K4; no name: that knob has none */
    const char *name;                    /* 7 letters at most, as are its values */
    uint8_t n, def;                      /* how many values, and the first one chosen */
    const char *val[4];
} opt_t;

typedef struct {
    const char *name;                    /* 6 letters are big, 10 the most */
    uint16_t ink;                        /* its colour on the title page */
    opt_t opt[4];
    void (*start)(int demo);             /* a new game; demo: the title page's, which plays itself */
    void (*step)(float dt);              /* dt seconds go by (50 ms at most) */
    void (*knob)(int k, int32_t d, int fast);   /* K1..K4 (0..3) or SELECT (KNOB_SEL) turned d detents, + clockwise */
    void (*changes)(void);               /* note what the screen should show now, and dirty() what differs */
    void (*scene)(void);                 /* draw all of it, as noted by the last changes() */
    int (*expect)(const char *what, int *got);   /* the simulator's checks */
    uint32_t keys;                       /* the keys it uses, lit while playing; 0: all four; KEYS_LIVE: as light() says */
} cart_t;

/* the simulator's checks are left out of the FM-1's build (it has no strcmp): expect goes inside #ifdef PLAT_HOST */
#ifdef PLAT_HOST
#define CART_EXPECT(fn) fn
#else
#define CART_EXPECT(fn) 0
#endif

/* the shell's side */
static int opt(int k);                                          /* the value chosen for setting k */
static uint32_t keys_down(void);                                /* the keys down: bit 0 is the lowest */
static uint32_t seed(void);
static void beep(uint32_t hz, uint32_t ms);                     /* a square wave (silent on the title page) */
static void note(uint32_t hz10, int voice);                     /* a bell that fades: tenths of a hertz; voice 0 soft, 1 bright */
static void light(uint32_t keys);                               /* the keys lit now (KEYS_LIVE) */
static uint32_t ui_lit(void);
static void say(const char *a, const char *b);                  /* to a screen reader */
static void game_over(const char *line, const char *under, int won);   /* the end: 14 letters, 28 letters, the tune */
static uint32_t best(uint32_t score);                           /* keeps the best score, and returns it */
static void dirty(int32_t x, int32_t y, int32_t w, int32_t h);  /* this part of the screen changed */
static int32_t ox, oy;                                          /* the part being drawn: its corner (cv_w, cv_h its size) */
/* drawing, in scene() only: screen coordinates, clipped to the part being drawn */
static void bar(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
static void sprite(int32_t x, int32_t y, int32_t s, const uint16_t *rows, int32_t w, int32_t h, int flip, uint16_t c);
static int32_t blocks(int32_t x, int32_t y, int32_t s, const char *t, uint16_t c);   /* text: 3 x 5 blocks of s pixels a letter */
static int32_t blocks_w(const char *t, int32_t s);
static void centred(int32_t cx, int32_t y, int32_t s, const char *t, uint16_t c);
static void put(char *d, uint32_t room, const char *s);         /* append */
static void num(char *d, uint32_t v);                           /* 0 .. 999999 */
#define GREY RGB(120, 120, 135)
#define C_CY RGB(70, 220, 235)           /* the left player */
#define C_OR RGB(255, 150, 50)           /* the right player */
