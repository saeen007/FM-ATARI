/* SPDX-License-Identifier: GPL-3.0-or-later
 * What the games' rules share; nothing of the FM-1 in it, so the tests run the rules alone. */
#pragma once
#include <stdint.h>

#define STEP 0.004f                      /* the rules move in steps of 4 ms */

static float u_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float u_abs(float v) { return v < 0.0f ? -v : v; }
static uint32_t u_next(uint32_t *r)
{
    *r ^= *r << 13;
    *r ^= *r >> 17;
    *r ^= *r << 5;
    return *r;
}
static float u_rand(uint32_t *r) { return (float)(u_next(r) & 0xFFFFu) / 32767.5f - 1.0f; }   /* -1 .. 1 */
