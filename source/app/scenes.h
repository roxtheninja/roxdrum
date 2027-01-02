/* SPDX-License-Identifier: MPL-2.0 */
/* What lives behind ROXDRUM's pages: a track at night that runs with the song, a car, a city whose towers are the levels, a moon and a ring over a sea, and a
 * shape for each drum. Nothing here keeps time by itself: look_tick moves it, once a frame. */

#include "sprites.h"

static void spr(const sprite_t *s, int32_t x, int32_t y, uint16_t to, uint32_t t)      /* a picture, t 0..32 of the way to a colour */
{
    if (dry) { note4(x, y, s->w, (int32_t)t, to); note((uint32_t)(uintptr_t)s->d, 6u); return; }
    uint16_t p[16];
    for (uint32_t i = 0; i < s->n; i++) p[i + 1] = swap16(t ? mixc(s->p[i], to, t) : s->p[i]);
    const uint8_t *d = s->d;
    for (int32_t r = 0; r < s->h && y + r < (int32_t)cv_h; r++) {
        uint16_t *const o = y + r >= 0 ? &cv_px[(uint32_t)(y + r) * 240u] : 0;
        for (int32_t i = 0; i < s->w;) {
            const uint32_t b = *d++;
            int32_t a = x + i, z = a + (int32_t)(b & 15u) + 1;
            i += (int32_t)(b & 15u) + 1;
            if (!(b >> 4) || !o) continue;
            const uint16_t c = p[b >> 4];
            if (a < 0) a = 0;
            if (z > 240) z = 240;
            for (; a < z; a++) o[a] = c;
        }
    }
}

/* the ground in perspective, r rows of it: a chequered floor to a far point. cw: how wide a square is at the near edge; lo..hi: the columns in light (0..16 across the screen) */
static float road_s(int32_t r, int32_t R) { return ((float)r + 3.0f) / ((float)R + 2.0f); }      /* how near a row is, up to 1 */
static float road_c(float s, float curve) { return 120.0f + curve * (1.0f - s) * (1.0f - s) * 80.0f; }
static void road(int32_t y, int32_t R, float curve, float cw, float at, float lo, float hi)
{
    if (dry) { note4(y, R, (int32_t)(curve * 256.0f), (int32_t)(at * 32.0f), (uint32_t)(int32_t)(lo * 8.0f) << 8 | (uint32_t)(int32_t)(hi * 8.0f)); return; }
    const uint16_t far_ = RAW(0, 10, 40), a = RAW(4, 24, 84), b = RAW(20, 66, 176);
    for (int32_t r = 0; r < R; r++) {
        if ((uint32_t)(y + r) >= cv_h) continue;
        const float s = road_s(r, R), w = cw * s, cx = road_c(s, curve), v = 2.2f / s + at;
        const uint32_t odd = (uint32_t)(int32_t)v & 1u, t = (uint32_t)(s * 256.0f);
        uint16_t o[2][4];
        dth(o[0], far_, a, t, y + r); dth(o[1], far_, b, t, y + r);
        uint32_t u = (uint32_t)(int32_t)((64.0f - cx / w) * 65536.0f);
        const uint32_t du = (uint32_t)(65536.0f / w);
        uint16_t *p = &cv_px[(uint32_t)(y + r) * 240u];
        for (int32_t x = 0; x < 240; x++, u += du) p[x] = o[(u >> 16 ^ odd) & 1u][x & 3];
        if (hi > lo) {
            const int32_t xa = (int32_t)(cx + (lo - 8.0f) * w + 0.5f), xb = (int32_t)(cx + (hi - 8.0f) * w + 0.5f);
            dth(o[0], RAW(0, 40, 130), odd ? HI : mixc(HI, ICE, 18), t, y + r);
            row4(xa, y + r, xb > xa ? xb - xa : 1, o[0]);
        }
    }
}
static void beam(int32_t y, int32_t R, float lane, float cw, uint16_t c)      /* a line down one place of it */
{
    const float s0 = road_s(0, R), n = 120.0f + (lane - 8.0f) * cw, f = 120.0f + (lane - 8.0f) * cw * s0;
    line((int32_t)f, y, (int32_t)n, y + R - 1, c); line((int32_t)f, y, (int32_t)n + 1, y + R - 1, c);
}

/* ---- two bodies for the sky: a moon with facets, and a ring ---- */
static void moon(int32_t cx, int32_t cy, float r, float rot)
{
    if (dry) return;
    eye_at(0.0f, 0.05f, r * 6.0f, 6.0f, (float)cx, (float)cy);
    float *p = scr;                          /* 5 rounds of 12 points */
    for (int j = 0; j < 6; j++) {
        const float a = (float)j * 0.1f, y = fm_sin_turns(FRAC(a + 0.25f)), q = fm_sin_turns(a);
        for (int i = 0; i < 12; i++) { const float b = FRAC((float)i / 12.0f + rot + (float)(j & 1) * 0.04167f); see(q * fm_sin_turns(FRAC(b + 0.25f)), y, q * fm_sin_turns(b), &p[(j * 12 + i) * 3]); }
    }
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 12; i++) {
            const int k = (i + 1) % 12;
            const float *a = &p[(j * 12 + i) * 3], *b = &p[(j * 12 + k) * 3], *c = &p[(j * 12 + 12 + k) * 3], *d = &p[(j * 12 + 12 + i) * 3];
            if (turn(a, b, c) + turn(a, c, d) >= 0.0f) continue;
            const float x[4] = {a[0], b[0], c[0], d[0]}, y[4] = {a[1], b[1], c[1], d[1]};
            const float lx = ((x[0] + x[1] + x[2] + x[3]) * 0.25f - (float)cx) / r, ly = ((y[0] + y[1] + y[2] + y[3]) * 0.25f - (float)cy) / r;      /* the light comes from up on the left */
            const int32_t s = (int32_t)(150.0f - 78.0f * lx - 78.0f * ly) + ((i * 5 + j * 3) & 3) * 10;
            facet(4, x, y, (uint32_t)(s < 20 ? 20 : s > 250 ? 250 : s));
        }
}
static void torus(int32_t cx, int32_t cy, float r, float fat, float rot, float roll)
{
    if (dry) return;
    enum { TN_ = 14, TM_ = 6 };
    float *p = scr;
    eye_at(rot, 0.10f, r * 5.0f, 5.0f, (float)cx, (float)cy);
    for (int i = 0; i < TN_; i++) {
        const float a = (float)i / (float)TN_, ca = fm_sin_turns(FRAC(a + 0.25f)), sa = fm_sin_turns(a);
        for (int j = 0; j < TM_; j++) { const float b = FRAC((float)j / (float)TM_ + roll), q = 1.0f + fat * fm_sin_turns(FRAC(b + 0.25f)); see(q * ca, q * sa, fat * fm_sin_turns(b), &p[(i * TM_ + j) * 3]); }
    }
    uint8_t ix[TN_ * TM_];
    int n = 0;
    float *z = &scr[TN_ * TM_ * 3];
#define TQ(i, j) &p[(((i) % TN_) * TM_ + (j) % TM_) * 3]
    for (int i = 0; i < TN_ * TM_; i++) {
        const float *a = TQ(i / TM_, i % TM_), *b = TQ(i / TM_ + 1, i % TM_), *c = TQ(i / TM_ + 1, i % TM_ + 1), *d = TQ(i / TM_, i % TM_ + 1);
        if (turn(a, b, c) + turn(a, c, d) <= 0.0f) continue;
        const float k = a[2] + b[2] + c[2] + d[2];
        int at = n++;
        while (at > 0 && z[at - 1] < k) { z[at] = z[at - 1]; ix[at] = ix[at - 1]; at--; }      /* the far ones first */
        z[at] = k; ix[at] = (uint8_t)i;
    }
    for (int q = 0; q < n; q++) {
        const int i = ix[q];
        const float *a = TQ(i / TM_, i % TM_), *b = TQ(i / TM_ + 1, i % TM_), *c = TQ(i / TM_ + 1, i % TM_ + 1), *d = TQ(i / TM_, i % TM_ + 1);
        const float x[4] = {a[0], b[0], c[0], d[0]}, y[4] = {a[1], b[1], c[1], d[1]};
        const float t = (turn(a, b, c) + turn(a, c, d)) / (r * r * 0.32f);
        const int32_t s = (int32_t)(60.0f + 130.0f * t + 1.6f * ((float)cy - y[0])) + (i & 1) * 14;
        facet(4, x, y, (uint32_t)(s < 24 ? 24 : s > 250 ? 250 : s));
    }
#undef TQ
}

/* ---- the drums: a shape each, round for the 808, sharp for the 909; a hit makes it open up ---- */
static void drum_shape(int t, int32_t cx, int32_t cy, int sharp, int off, uint32_t fl, int me)
{
    static const uint8_t S[NDR][4] = {{3, 6, 100, 12}, {8, 16, 90, 10}, {5, 34, 100, 10}, {2, 8, 34, 11}, {2, 8, 52, 12}, {3, 14, 84, 10}, {4, 34, 100, 9}, {12, 8, 30, 14}};      /* waves, how deep, how flat, how large */
    const float f = (float)fl / 32.0f, k = (float)S[t][1] * 0.01f + (sharp ? 0.09f : 0.0f) + f * 0.08f, r = (float)S[t][3] * (sharp ? 0.88f : 1.0f), q = (float)S[t][2] * 0.01f, ph = lk.rot * (t & 1 ? 1.0f : -1.0f) * (float)(1 + (t & 3));
    const int n = S[t][0] * (sharp ? 2 : 1);
    const uint16_t a = off ? LINE : mixc(me ? HI : RAW(24, 72, 176), ICE, fl), b = off ? DIM0 : mixc(me ? mixc(HI, ICE, 14) : HI, C_WHITE, fl);
    blob(cx, cy, r + 2.0f * f, n, k, ph, q, a);
    blob(cx, cy, r * 0.62f + 1.5f * f, n, k * 0.8f, ph + 0.12f, q, b);
    if (!off) { if (fl > 6u) blob(cx, cy, r * 0.32f, n, k * 0.5f, ph + 0.2f, q, C_WHITE); else star(cx, cy, me ? ICE : HI, me ? 20u : 12u); }
}
static void emblem(int e, int32_t cx, int32_t cy, float r, uint32_t lit, uint16_t c)      /* the engines': a wave with teeth, a moon, a ring, a drum */
{
    static const uint8_t S[NENG][3] = {{11, 22, 100}, {1, 6, 100}, {2, 5, 46}, {4, 18, 100}};
    const float ph = lk.rot * 2.0f;
    blob(cx, cy, r, S[e][0], (float)S[e][1] * 0.01f, ph, (float)S[e][2] * 0.01f, c);
    if (e == E_PAD) blob(cx + (int32_t)(r * 0.3f), cy - (int32_t)(r * 0.2f), r * 0.55f, 1, 0.0f, 0.0f, 1.0f, c);
    else blob(cx, cy, r * 0.5f, S[e][0], (float)S[e][1] * 0.01f, ph + 0.1f, (float)S[e][2] * 0.01f, mixc(c, C_WHITE, lit));
}

/* ---- LIVE: the city is the levels, the track runs with the song, the kick makes the car jump. Flat colours and outlines; the car and the moon are pictures (sprites.h) ---- */
#define L_N RAW(2, 5, 20)
#define L_0 RAW(5, 14, 42)
#define L_1 RAW(10, 28, 78)
#define L_2 RAW(18, 54, 136)
#define L_3 RAW(26, 96, 214)
#define L_4 RAW(46, 156, 255)
#define L_5 RAW(120, 216, 255)
#define L_6 RAW(228, 246, 255)
#define L_ROAD RAW(9, 14, 34)
static void draw_track(void)
{
    enum { SKY_ = 37, FLR_ = 45 };
    const uint32_t kick = (uint32_t)lk.flash[0] >> 3;
    if (dry) { note((uint32_t)(int32_t)(lk.road * 32.0f), kick); note((uint32_t)bd_on << 8 | (uint32_t)lv_cut, (uint32_t)(int32_t)(lk.curve * 128.0f)); note(lv_mute, 3u); for (int i = 0; i < NLM; i++) note((uint32_t)(int32_t)(lk.lv[i] * 26.0f), 9u); return; }
    cv_rect(0, 0, 240, SKY_, L_0);
    for (uint32_t i = 0; i < 26u; i++) { const uint32_t q = (i + 3u) * 2654435761u; cv_pset((int32_t)(q >> 24) * 240 / 256, (int32_t)((q >> 12 & 255u) * 26u >> 8), i & 3u ? L_3 : L_6); }
    spr(&SP_MOON, 186, 3, 0, 0);
    const int32_t lean = (int32_t)(lk.curve * 12.0f + 20.5f) - 20;
    for (int32_t i = -1; i < 21; i++) {      /* four towers an engine, and one more at each end for the bends */
        const int e = i < 0 ? 0 : i > 19 ? 4 : (int)i >> 2, off = lv_mute >> e & 1u;
        const uint32_t q = (uint32_t)(i + 2) * 2654435761u;
        const int32_t h = 5 + (int32_t)(q >> 29) + (off ? 0 : (int32_t)(lk.lv[e] * (14.0f + (float)(q >> 26 & 7u)))), x = i * 12 - lean, y = SKY_ - h;
        cv_rect(x, y, 11, h, L_N);
        cv_rect(x + 1, y + 1, 9, h - 1, off ? L_0 : i & 1 ? L_1 : L_2);
        cv_rect(x + 1, y + 1, 9, 1, off ? L_1 : i & 1 ? L_4 : L_5);
        for (int32_t k = 0, wy = SKY_ - 4; wy > y + 2; k++, wy -= 4)      /* the windows stay where they are: a tower grows over them */
            for (int32_t j = 0; j < 3; j++) { const uint32_t w = (q >> 3) + (uint32_t)(k * 13 + j * 7); if (w % 5u < 3u) cv_rect(x + 2 + j * 3, wy, 1, 2, off ? L_1 : w % 3u ? L_6 : L_4); }
    }
    cv_rect(0, SKY_, 240, 1, L_5);
    for (int32_t r = 0; r < FLR_; r++) {     /* the grass in bands, the asphalt, its kerbs and its line */
        const float s = road_s(r, FLR_), v = 2.2f / s + lk.road;
        const int32_t c = (int32_t)road_c(s, lk.curve), w = (int32_t)(84.0f * s), y = SKY_ + 1 + r, k = 1 + (int32_t)(8.0f * s), odd = (int32_t)(v * 2.0f) & 1;
        const int far_ = s < 0.24f;
        cv_rect(0, y, 240, 1, (int32_t)v & 1 ? L_1 : RAW(7, 20, 60));
        cv_rect(c - w - k, y, 2 * (w + k) + 1, 1, odd && !far_ ? L_6 : L_3);
        cv_rect(c - w, y, 2 * w + 1, 1, L_ROAD);
        if (far_) continue;
        cv_rect(c - w + 1 + k / 3, y, 1 + k / 5, 1, L_5); cv_rect(c + w - 1 - k / 3 - k / 5, y, 1 + k / 5, 1, L_5);
        if (!((int32_t)v & 1)) cv_rect(c - k / 3, y, 1 + 2 * (k / 3), 1, L_6);
    }
    if (bd_on)                               /* a build-up: the speed shows */
        for (uint32_t i = 0; i < 4u + (uint32_t)(bd_p * 14.0f); i++) {
            const uint32_t q = (i + 1u + (plat_ms() / 50u) * 31u) * 2654435761u;
            const float a = (float)(q >> 22) / 1024.0f, dx = fm_sin_turns(FRAC(a + 0.25f)), dy = fm_sin_turns(a), r0 = 46.0f + (float)(q & 63u);
            line(120 + (int32_t)(dx * r0 * 1.5f), 42 + (int32_t)(dy * r0 * 0.5f), 120 + (int32_t)(dx * (r0 + 24.0f) * 1.5f), 42 + (int32_t)(dy * (r0 + 24.0f) * 0.5f), i & 1u ? L_4 : L_5);
        }
    const int32_t x = 120 + (int32_t)(lk.curve * 16.0f + 20.5f) - 20, y = 79 - (int32_t)kick / 10;
    cv_rect(x - 34, 78, 69, 4, L_N); cv_rect(x - 37, 79, 75, 2, L_N);      /* its shadow */
    spr(&SP_CAR, x - 37, y - 37, 0, 0);
    if (lv_cut || kick > 14u) { cv_rect(x - 29, y - 18, 15, 3, C_WHITE); cv_rect(x + 15, y - 18, 15, 3, C_WHITE); }
}
