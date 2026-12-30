/* SPDX-License-Identifier: MPL-2.0 */
/* MemCard live: mutes, build-ups, the master filter and echo, and the mixer's levels. Included by engine.h after drums.h. */
enum { LM_BREAK, LM_PAD, LM_BASS, LM_DRUM, LM_FX, NLM };
static volatile uint8_t lv_mute, lv_next, lv_wait;       /* a bit a channel: silent; what it becomes at the bar line, and which wait for it */
static volatile uint8_t lv_dnext, lv_dwait;              /* the same for the drums' tracks */
static volatile uint8_t lv_filt = 50, lv_echo, lv_cut;   /* the master's DJ filter, its echo send; CUT is held */
static volatile uint8_t shot_vol = 50, main_vol = 70;    /* the mixer: the one-shots, the whole */
static float lv_g[NLM] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, lv_cg = 1.0f;
static volatile float lv_pk[NLM];                        /* the meters */

enum { BD_ROLL, BD_SWEEP, BD_FULL, NBD };
static volatile uint8_t bd_req, bd_on, bd_bars = 4;      /* kind + 1: asked for (it starts on the bar), going; how long the next one is */
static volatile float bd_p;                              /* 0..1 */
static uint8_t bd_len, bd_done;
static int32_t bd_seen;

static void live_stop(void) { bd_req = bd_on = 0; bd_p = 0.0f; lv_cut = 0; }
static void live_init(void)
{
    live_stop();
    lv_mute = lv_wait = lv_dwait = 0; lv_filt = 50; lv_echo = 0; shot_vol = 50; main_vol = 70;
}
static void live_bar(void)                               /* a bar line has gone by */
{
    for (int e = 0; e < NVE; e++) ver[e] = ver_next[e];
    if (lv_wait) { lv_mute = (uint8_t)((lv_mute & ~lv_wait) | (lv_next & lv_wait)); lv_wait = 0; }
    if (lv_dwait) { dr_mute = (uint8_t)((dr_mute & ~lv_dwait) | (lv_dnext & lv_dwait)); lv_dwait = 0; }
    if (bd_on && ++bd_done >= bd_len) {                  /* the drop: a crash, and all of it back */
        bd_on = 0; bd_p = 0.0f;
        dr_trigger(DR_XCRASH, DR_CY, 1);
        dv[DR_XCRASH].g = 0.7f; dv[DR_XCRASH].ka = 1.0f;
    }
    if (bd_req) { bd_on = bd_req; bd_req = 0; bd_len = bd_bars; bd_done = 0; bd_seen = -1; bd_p = 0.0f; }
}

typedef struct { float z[2][2], pos, k; uint32_t n; } lfilt_t;
static void lf_run(lfilt_t *f, float to, float *l, float *r)     /* the DJ filter: 50 off, below low-pass, above high-pass */
{
    f->pos += (to - f->pos) * 0.003f;
    if (f->pos > 49.5f && f->pos < 50.5f) { f->z[0][0] = f->z[0][1] = f->z[1][0] = f->z[1][1] = 0.0f; f->n = 0; return; }
    const int high = f->pos > 50.0f;
    const float mix = fm_clampf(((high ? f->pos - 50.0f : 50.0f - f->pos) - 0.5f) * 0.25f, 0.0f, 1.0f);
    if (!(f->n++ & 31u)) {
        float w = 6.2831853f * (high ? 40.0f * fm_exp2f((f->pos - 50.0f) * 0.133f) : 150.0f * fm_exp2f(f->pos * 0.12f)) / SR;
        f->k = w / (1.0f + w);
    }
    float *x[2] = {l, r};
    for (int c = 0; c < 2; c++) {
        float v = *x[c];
        for (int n = 0; n < 2; n++) { f->z[c][n] = flush(f->z[c][n] + (v - f->z[c][n]) * f->k); v = high ? v - f->z[c][n] : f->z[c][n]; }
        *x[c] += (v - *x[c]) * mix;
    }
}

static void live_gains(void)                             /* the mutes, without clicks */
{
    for (int i = 0; i < NLM; i++) lv_g[i] = flush(lv_g[i] + ((lv_mute >> i & 1u ? 0.0f : 1.0f) - lv_g[i]) * 0.0472f);      /* (every four samples) */
}
static inline void live_meter(int i, float x)
{
    x = fm_fabsf(x);
    lv_pk[i] = x > lv_pk[i] ? x : lv_pk[i] * 0.9998f;
}

/* a build-up over the mix: a roll that doubles its speed, noise that rises, the lows drawn out; FULL is all of it, with the last
 * beat silent before the drop. It goes on whatever is muted */
static float live_build(float *l, float *r)
{
    static float hz[2][2], hk, nl, nk;
    static uint32_t tick;
    float out = 0.0f, cut = lv_cut ? 0.0f : 1.0f;
    if (!st.playing) { bd_on = bd_req = 0; }
    if (rec_arm && rec_click && st.playing) {
        static int32_t was = -1;
        const int32_t beat = (int32_t)(uint32_t)(song >> 34);
        if (beat != was) { was = beat; dr_trigger(DR_XROLL, DR_PC, 1); dv[DR_XROLL].inc *= beat & 3 ? 1.0f : 1.33f; }
    }
    if (bd_on) {
        const float pos = (float)bd_done * 16.0f + (float)(uint32_t)(song >> 8 & 0xFFFFFFFu) / 16777216.0f, all = (float)bd_len * 16.0f;
        const float p = fm_clampf(pos / all, 0.0f, 1.0f);
        const int kind = bd_on - 1;
        bd_p = p;
        const int gap = kind == BD_FULL && all - pos <= 4.0f;
        if (gap) cut = 0.0f;
        if (kind != BD_SWEEP && !gap) {
            const float div = p < 0.25f ? 4.0f : p < 0.5f ? 2.0f : p < 0.75f ? 1.0f : 0.5f;
            const int32_t at = (int32_t)(pos / div) + (p < 0.25f ? 0 : p < 0.5f ? 1000 : p < 0.75f ? 2000 : 3000);
            if (at != bd_seen) {
                bd_seen = at;
                dr_trigger(DR_XROLL, DR_SD, 1);
                dv[DR_XROLL].g = 0.22f + 0.45f * p;
                dv[DR_XROLL].inc *= 1.0f + 0.7f * p;
            }
        }
        if (kind != BD_ROLL) {
            if (!(tick++ & 31u)) {
                float w = 6.2831853f * 30.0f * fm_exp2f(p * 5.5f) / SR;
                hk = w / (1.0f + w);
                nk = 1.0f - fm_expf(-6.2831853f * 300.0f * fm_exp2f(p * 4.5f) / SR);
            }
            float *x[2] = {l, r};
            for (int c = 0; c < 2; c++)
                for (int n = 0; n < 2; n++) { hz[c][n] = flush(hz[c][n] + (*x[c] - hz[c][n]) * hk); *x[c] -= hz[c][n]; }
            if (!gap) {
                dr_nz ^= dr_nz << 13; dr_nz ^= dr_nz >> 17; dr_nz ^= dr_nz << 5;
                nl += ((float)(int32_t)dr_nz * (1.0f / 2147483648.0f) - nl) * nk;
                out += nl * p * p * 0.32f;
            }
        }
    } else { hz[0][0] = hz[0][1] = hz[1][0] = hz[1][1] = nl = 0.0f; tick = 0; }
    lv_cg = flush(lv_cg + (cut - lv_cg) * 0.02f);
    *l *= lv_cg; *r *= lv_cg;
    return out + dr_extra;
}
