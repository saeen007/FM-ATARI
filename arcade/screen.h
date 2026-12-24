/* SPDX-License-Identifier: GPL-3.0-or-later
 * The big screen: a page on a computer (docs/screen) plays the games and shows them large; this FM-1, on its USB cable,
 * is the controller. Plain MIDI both ways, control changes on channel 16 (nothing here plays on MIDI otherwise):
 *   page to FM-1   102  1: the page is there (every half second), 0: it has gone
 *                  103..106  the lit keys, 7 bits each, the lowest first      107, 108  the lit buttons
 *   FM-1 to page   20..23  the held keys      24, 25  the held buttons      26..32  a knob's clicks (EN_*), counted round
 *                  0..127 (a lost message is made good by the next)         33  MASTER, 0..127
 * A change goes at once; all of it goes again, one message every 15 ms: that also tells the page the FM-1 is there. */
#pragma once
#define BS_N 14
#define BS_GONE 2500u                    /* ms without the page's word */
static volatile uint32_t bs_heard, bs_in[6];     /* bs_heard: when, 0: no page. Written in the audio interrupt */
static struct {
    uint32_t next, sent;                 /* the next to go again, when the last went */
    uint8_t on, was[BS_N], turns[NE];
} bs;

static void bs_midi(uint32_t pkt)        /* where plat_midi_in is called */
{
    uint32_t cc = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu;
    if ((pkt >> 8 & 0xFFu) != 0xBFu || plat_midi_in_from() != TO_USB) return;
    if (cc == 102u) bs_heard = v ? plat_ms() | 1u : 0u;
    else if (cc >= 103u && cc <= 108u) bs_in[cc - 103u] = v;
}

static int bs_live(uint32_t now) { uint32_t at = bs_heard; return at && (int32_t)(now - at) < (int32_t)BS_GONE; }

static int bs_send(int i, uint8_t v)
{
    if (!plat_midi_out_room(TO_USB)) return 0;
    plat_midi_send(0x0Bu | 0xBFu << 8 | (uint32_t)(20 + i) << 16 | (uint32_t)v << 24, TO_USB);
    bs.was[i] = v;
    return 1;
}

static void bs_controls(uint32_t now, int first)
{
    uint8_t v[BS_N];
    uint32_t keys = plat_keys(), btn = plat_buttons(), m = plat_master() >> 5;
    for (int i = 0; i < 4; i++) v[i] = (uint8_t)(keys >> (7 * i) & 0x7Fu);
    for (int i = 0; i < 2; i++) v[4 + i] = (uint8_t)(btn >> (7 * i) & 0x7Fu);
    for (int i = 0; i < NE; i++) {
        int32_t d = plat_enc(i);
        if (first) d = 0;                /* (turned before the page came) */
        bs.turns[i] = (uint8_t)((bs.turns[i] + (uint32_t)d) & 0x7Fu);
        v[6 + i] = bs.turns[i];
    }
    v[13] = (uint8_t)(m > 127u ? 127u : m);
    if (v[13] + 1 == bs.was[13] || v[13] == bs.was[13] + 1) v[13] = bs.was[13];   /* the pot's own jitter */
    for (int i = 0; i < BS_N; i++) if (v[i] != bs.was[i]) bs_send(i, v[i]);
    if (now - bs.sent >= 15u && bs_send((int)bs.next, v[bs.next])) {
        bs.sent = now;
        bs.next = (bs.next + 1u) % BS_N;
    }
}
