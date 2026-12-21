#ifndef SYNTH_DSP_H
#define SYNTH_DSP_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SAMPLE_RATE 48000
#define TWO_PI (2.0 * M_PI)

static inline double clampd(double x, double a, double b) {
    return x < a ? a : (x > b ? b : x);
}

static inline double smoothstepd(double e0, double e1, double x) {
    double t = clampd((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

static inline double midi_to_hz(double midi) {
    return 440.0 * pow(2.0, (midi - 69.0) / 12.0);
}

static uint32_t g_dsp_rng = 0x51A7C0DEu;
static inline double rand_bipolar(void) {
    g_dsp_rng = g_dsp_rng * 1664525u + 1013904223u;
    return ((double)(int32_t)g_dsp_rng) / 2147483648.0;
}

// ---------------------------------------------------------------------------
// Alias-Free PolyBLEP Oscillators (phase in [0, 1))
// ---------------------------------------------------------------------------
static inline double poly_blep(double t, double dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0;
    } else if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

static inline double osc_blep_saw(double ph01, double inc) {
    double v = 2.0 * ph01 - 1.0;
    return v - poly_blep(ph01, inc);
}

static inline double osc_blep_pulse(double ph01, double inc, double pw) {
    double v = (ph01 < pw) ? 1.0 : -1.0;
    v += poly_blep(ph01, inc);
    double p2 = ph01 - pw;
    if (p2 < 0.0) p2 += 1.0;
    v -= poly_blep(p2, inc);
    return v;
}

// ---------------------------------------------------------------------------
// 2-Pole Chamberlin SVF Filter (mode: 0=LP, 1=BP, 2=HP)
// ---------------------------------------------------------------------------
typedef struct {
    double lp, bp;
} SvfFilter;

static inline double svf_step(SvfFilter *f, double in, double cutoff_hz, double q, int mode) {
    double fc = clampd(cutoff_hz, 28.0, SAMPLE_RATE * 0.24);
    double g = 2.0 * sin(M_PI * fc / SAMPLE_RATE);
    double damp = 1.0 / clampd(q, 0.5, 6.0);
    double hp = in - f->lp - damp * f->bp;
    f->bp += g * hp;
    f->lp += g * f->bp;
    // Stability clamp
    f->bp = clampd(f->bp, -8.0, 8.0);
    f->lp = clampd(f->lp, -8.0, 8.0);
    if (mode == 0) return f->lp;
    if (mode == 1) return f->bp;
    return hp;
}

// ---------------------------------------------------------------------------
// 4-Pole Moog-Style Analog Ladder Low-Pass Filter (2x oversampled for warmth)
// ---------------------------------------------------------------------------
typedef struct {
    double s[4];
} MoogLadder;

static inline double moog_step(MoogLadder *m, double in, double cutoff_hz, double res01) {
    double fc = clampd(cutoff_hz, 35.0, SAMPLE_RATE * 0.22);
    double g = 1.0 - exp(-TWO_PI * fc / (SAMPLE_RATE * 2.0));
    double k = clampd(res01, 0.0, 0.92) * 3.6;
    double out = 0.0;
    for (int os = 0; os < 2; os++) {
        double fb = in - k * m->s[3];
        double x = tanh(fb * 0.9);
        m->s[0] += g * (x - m->s[0]);
        m->s[1] += g * (m->s[0] - m->s[1]);
        m->s[2] += g * (m->s[1] - m->s[2]);
        m->s[3] += g * (m->s[2] - m->s[3]);
        out = m->s[3];
    }
    return out;
}

// ---------------------------------------------------------------------------
// Karplus-Strong Physical-Modeling Plucked String (Guitar / Harp / Upright)
// ---------------------------------------------------------------------------
#define KS_MAX_LEN 1400
#define KS_MAX_VOICES 20

typedef struct {
    int active;
    float buf[KS_MAX_LEN];
    int len, idx;
    double damp;      // 0.985..0.9992 (sustain)
    double bright;    // 0.10..0.55 (lowpass blend in loop)
    double lp_prev;
    double pan, gain, age, max_age;
} KsString;

static void ks_pluck(KsString *pool, double midi, double vel, double damp, double bright, double pick_pos, double pan, double max_age) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < KS_MAX_VOICES; i++) {
        if (!pool[i].active) { slot = i; break; }
        if (pool[i].age > oldest) { oldest = pool[i].age; slot = i; }
    }
    KsString *s = &pool[slot];
    double hz = midi_to_hz(midi);
    int len = (int)llround((double)SAMPLE_RATE / hz);
    if (len < 16) len = 16;
    if (len >= KS_MAX_LEN) len = KS_MAX_LEN - 1;

    // Shaped pick noise burst + comb notch for realistic pick position
    double prev = 0.0;
    int comb_d = (int)(len * clampd(pick_pos, 0.08, 0.45));
    if (comb_d < 1) comb_d = 1;
    float tmp[KS_MAX_LEN];
    for (int i = 0; i < len; i++) {
        double n = rand_bipolar();
        prev = prev * (1.0 - bright) + n * bright;
        tmp[i] = (float)prev;
    }
    double dc = 0.0;
    for (int i = 0; i < len; i++) {
        double v = tmp[i] - 0.65 * tmp[(i + comb_d) % len];
        s->buf[i] = (float)v;
        dc += v;
    }
    dc /= (double)len;
    for (int i = 0; i < len; i++) s->buf[i] -= (float)dc;

    s->active = 1;
    s->len = len;
    s->idx = 0;
    s->damp = damp;
    s->bright = bright;
    s->lp_prev = 0.0;
    s->pan = pan;
    s->gain = vel;
    s->age = 0.0;
    s->max_age = max_age;
}

static inline void ks_pool_process(KsString *pool, double dt, double *outL, double *outR) {
    double sL = 0.0, sR = 0.0;
    for (int i = 0; i < KS_MAX_VOICES; i++) {
        KsString *s = &pool[i];
        if (!s->active) continue;
        s->age += dt;
        if (s->age > s->max_age) { s->active = 0; continue; }

        double cur = (double)s->buf[s->idx];
        int next_idx = s->idx + 1;
        if (next_idx >= s->len) next_idx = 0;
        double nxt = (double)s->buf[next_idx];

        // Frequency-dependent string damping
        double avg = 0.5 * (cur + nxt);
        double filt = s->lp_prev + s->bright * (avg - s->lp_prev);
        s->lp_prev = filt;
        s->buf[s->idx] = (float)(filt * s->damp);
        s->idx = next_idx;

        double rel = 1.0 - smoothstepd(s->max_age - 0.12, s->max_age, s->age);
        double sig = cur * s->gain * rel;
        sL += sig * sqrt(0.5 * (1.0 - s->pan));
        sR += sig * sqrt(0.5 * (1.0 + s->pan));
    }
    *outL = sL;
    *outR = sR;
}

// ---------------------------------------------------------------------------
// Stereo Algorithmic Reverb (Freeverb 4 Comb + 2 Allpass)
// ---------------------------------------------------------------------------
#define NUM_COMBS 4
#define NUM_ALLPASS 2

typedef struct {
    float *buf;
    int size, idx;
    float damp_state, feedback, damp;
} CombFilter;

typedef struct {
    float *buf;
    int size, idx;
    float feedback;
} AllpassFilter;

typedef struct {
    CombFilter combL[NUM_COMBS], combR[NUM_COMBS];
    AllpassFilter apL[NUM_ALLPASS], apR[NUM_ALLPASS];
} StereoReverb;

static void comb_init(CombFilter *c, int size, float fb, float damp) {
    c->buf = (float *)calloc((size_t)size, sizeof(float));
    c->size = size; c->idx = 0; c->damp_state = 0.0f; c->feedback = fb; c->damp = damp;
}
static inline float comb_process(CombFilter *c, float in) {
    float out = c->buf[c->idx];
    c->damp_state = out * (1.0f - c->damp) + c->damp_state * c->damp;
    c->buf[c->idx] = in + c->damp_state * c->feedback;
    if (++c->idx >= c->size) c->idx = 0;
    return out;
}
static void ap_init(AllpassFilter *a, int size, float fb) {
    a->buf = (float *)calloc((size_t)size, sizeof(float));
    a->size = size; a->idx = 0; a->feedback = fb;
}
static inline float ap_process(AllpassFilter *a, float in) {
    float bufout = a->buf[a->idx];
    float out = -in + bufout;
    a->buf[a->idx] = in + bufout * a->feedback;
    if (++a->idx >= a->size) a->idx = 0;
    return out;
}
static void reverb_init(StereoReverb *rv, float fb, float damp) {
    const int cl[NUM_COMBS] = { 1613, 1871, 2141, 2437 };
    const int cr[NUM_COMBS] = { 1657, 1907, 2179, 2477 };
    const int al[NUM_ALLPASS] = { 347, 113 };
    const int ar[NUM_ALLPASS] = { 379, 131 };
    for (int i = 0; i < NUM_COMBS; i++) {
        comb_init(&rv->combL[i], cl[i], fb, damp);
        comb_init(&rv->combR[i], cr[i], fb, damp);
    }
    for (int i = 0; i < NUM_ALLPASS; i++) {
        ap_init(&rv->apL[i], al[i], 0.5f);
        ap_init(&rv->apR[i], ar[i], 0.5f);
    }
}
static void reverb_free(StereoReverb *rv) {
    for (int i = 0; i < NUM_COMBS; i++) { free(rv->combL[i].buf); free(rv->combR[i].buf); }
    for (int i = 0; i < NUM_ALLPASS; i++) { free(rv->apL[i].buf); free(rv->apR[i].buf); }
}
static inline void reverb_process(StereoReverb *rv, float inL, float inR, float *outL, float *outR) {
    float mono = (inL + inR) * 0.35f;
    float sL = 0.0f, sR = 0.0f;
    for (int i = 0; i < NUM_COMBS; i++) {
        sL += comb_process(&rv->combL[i], mono + inL * 0.16f);
        sR += comb_process(&rv->combR[i], mono + inR * 0.16f);
    }
    for (int i = 0; i < NUM_ALLPASS; i++) {
        sL = ap_process(&rv->apL[i], sL);
        sR = ap_process(&rv->apR[i], sR);
    }
    *outL = sL * 0.25f;
    *outR = sR * 0.25f;
}

// ---------------------------------------------------------------------------
// Stereo Ping-Pong Delay
// ---------------------------------------------------------------------------
typedef struct {
    float *bufL, *bufR;
    int lenL, lenR, idxL, idxR;
    float lpL, lpR, fb;
} PingPongDelay;

static void delay_init(PingPongDelay *d, int samplesL, int samplesR, float fb) {
    d->bufL = (float *)calloc((size_t)samplesL, sizeof(float));
    d->bufR = (float *)calloc((size_t)samplesR, sizeof(float));
    d->lenL = samplesL; d->lenR = samplesR;
    d->idxL = d->idxR = 0; d->lpL = d->lpR = 0.0f; d->fb = fb;
}
static void delay_free(PingPongDelay *d) { free(d->bufL); free(d->bufR); }
static inline void delay_process(PingPongDelay *d, float inL, float inR, float *outL, float *outR) {
    float dL = d->bufL[d->idxL];
    float dR = d->bufR[d->idxR];
    d->lpL += 0.26f * (dL - d->lpL);
    d->lpR += 0.26f * (dR - d->lpR);
    d->bufL[d->idxL] = inL + d->lpR * d->fb;
    d->bufR[d->idxR] = inR + d->lpL * d->fb;
    if (++d->idxL >= d->lenL) d->idxL = 0;
    if (++d->idxR >= d->lenR) d->idxR = 0;
    *outL = d->lpL;
    *outR = d->lpR;
}

// ---------------------------------------------------------------------------
// Multi-Genre Studio Drum & Percussion Kit
// ---------------------------------------------------------------------------
typedef struct {
    // Kick
    double k_age, k_ph, k_vel, k_base_hz, k_sweep_hz, k_dec;
    // Snare / Rim / Clap
    double sn_age, sn_ph, sn_vel, sn_tone_hz, sn_wire_amt, sn_dec;
    int sn_is_clap;
    // Hi-Hat / Ride / Shaker / Tambourine
    double hh_age, hh_vel, hh_dec;
    double rd_age, rd_vel, rd_ph[4];
    double sh_age, sh_vel, sh_pan;
    // Conga / Timpani / Crash
    double pc_age, pc_ph, pc_vel, pc_hz, pc_dec, pc_pan;
    double cr_age, cr_vel, cr_dec;
    // Filters
    SvfFilter sn_bp, hh_hp, rd_bp, sh_bp, cr_hp;
} StudioDrums;

static void sd_kick(StudioDrums *d, double vel, double base_hz, double sweep_hz, double dec) {
    d->k_age = 0.0; d->k_ph = 0.0; d->k_vel = vel;
    d->k_base_hz = base_hz; d->k_sweep_hz = sweep_hz; d->k_dec = dec;
}
static void sd_snare(StudioDrums *d, double vel, double tone_hz, double wire_amt, double dec, int is_clap) {
    d->sn_age = 0.0; d->sn_ph = 0.0; d->sn_vel = vel;
    d->sn_tone_hz = tone_hz; d->sn_wire_amt = wire_amt; d->sn_dec = dec; d->sn_is_clap = is_clap;
}
static void sd_hat(StudioDrums *d, double vel, double dec) {
    d->hh_age = 0.0; d->hh_vel = vel; d->hh_dec = dec;
}
static void sd_ride(StudioDrums *d, double vel) {
    d->rd_age = 0.0; d->rd_vel = vel;
}
static void sd_shaker(StudioDrums *d, double vel, double pan) {
    d->sh_age = 0.0; d->sh_vel = vel; d->sh_pan = pan;
}
static void sd_perc(StudioDrums *d, double vel, double hz, double dec, double pan) {
    d->pc_age = 0.0; d->pc_ph = 0.0; d->pc_vel = vel; d->pc_hz = hz; d->pc_dec = dec; d->pc_pan = pan;
}
static void sd_crash(StudioDrums *d, double vel, double dec) {
    d->cr_age = 0.0; d->cr_vel = vel; d->cr_dec = dec;
}

static inline void sd_process(StudioDrums *d, double dt, double *outL, double *outR, double *out_duck) {
    double L = 0.0, R = 0.0, duck = 0.0;

    if (d->k_vel > 0.001 && d->k_age < 0.45) {
        double penv = exp(-d->k_age / 0.028);
        double aenv = clampd(d->k_age / 0.0018, 0.0, 1.0) * exp(-d->k_age / d->k_dec);
        d->k_ph += TWO_PI * (d->k_base_hz + d->k_sweep_hz * penv) * dt;
        double click = exp(-d->k_age / 0.0035) * 0.22;
        double sig = tanh((sin(d->k_ph) + click) * 1.15) * aenv * d->k_vel;
        L += sig; R += sig;
        duck = exp(-d->k_age / 0.105) * d->k_vel;
        d->k_age += dt;
    }

    if (d->sn_vel > 0.001 && d->sn_age < 0.35) {
        double sigL = 0.0, sigR = 0.0;
        if (d->sn_is_clap) {
            // Multi-burst layered studio handclap!
            double burst = exp(-d->sn_age / 0.011)
                         + (d->sn_age > 0.011 ? exp(-(d->sn_age - 0.011) / 0.011) * 0.85 : 0.0)
                         + (d->sn_age > 0.023 ? exp(-(d->sn_age - 0.023) / d->sn_dec) * 0.95 : 0.0);
            double n1 = svf_step(&d->sn_bp, rand_bipolar(), 1550.0, 1.2, 1);
            double c = n1 * burst * d->sn_vel * 0.85;
            sigL = c * 1.08; sigR = c * 0.92;
        } else {
            double benv = exp(-d->sn_age / 0.032);
            double nenv = exp(-d->sn_age / d->sn_dec);
            d->sn_ph += TWO_PI * (d->sn_tone_hz + 75.0 * benv) * dt;
            double body = sin(d->sn_ph) * benv * 0.55;
            double wire = svf_step(&d->sn_bp, rand_bipolar(), 2800.0, 0.9, 1) * nenv * d->sn_wire_amt;
            double s = (body + wire) * d->sn_vel;
            sigL = s * 0.97; sigR = s * 1.03;
        }
        L += sigL; R += sigR;
        d->sn_age += dt;
    }

    if (d->hh_vel > 0.001 && d->hh_age < 0.32) {
        double env = clampd(d->hh_age / 0.0015, 0.0, 1.0) * exp(-d->hh_age / d->hh_dec);
        double h = svf_step(&d->hh_hp, rand_bipolar(), 7800.0, 0.95, 2) * env * d->hh_vel;
        L += h * 1.14; R += h * 0.86;
        d->hh_age += dt;
    }

    if (d->rd_vel > 0.001 && d->rd_age < 0.65) {
        // Metallic jazz ride cymbal (inharmonic partials + shimmer noise)
        static const double rf[4] = { 3120.0, 4490.0, 6230.0, 8110.0 };
        double ping = 0.0;
        for (int k = 0; k < 4; k++) {
            d->rd_ph[k] += TWO_PI * rf[k] * dt;
            if (d->rd_ph[k] > TWO_PI) d->rd_ph[k] -= TWO_PI;
            ping += sin(d->rd_ph[k]) * 0.25;
        }
        double shimmer = svf_step(&d->rd_bp, rand_bipolar(), 6400.0, 1.6, 1) * 0.55;
        double env = clampd(d->rd_age / 0.002, 0.0, 1.0) * exp(-d->rd_age / 0.16);
        double r = (ping * 0.55 + shimmer * 0.65) * env * d->rd_vel;
        L += r * 0.82; R += r * 1.18;
        d->rd_age += dt;
    }

    if (d->sh_vel > 0.001 && d->sh_age < 0.10) {
        double env = sin(clampd(d->sh_age / 0.045, 0.0, 1.0) * M_PI);
        double sh = svf_step(&d->sh_bp, rand_bipolar(), 5400.0, 1.8, 1) * env * d->sh_vel;
        L += sh * sqrt(0.5 * (1.0 - d->sh_pan));
        R += sh * sqrt(0.5 * (1.0 + d->sh_pan));
        d->sh_age += dt;
    }

    if (d->pc_vel > 0.001 && d->pc_age < 0.85) {
        // Conga / Timpani / Taiko tuned percussion
        double penv = exp(-d->pc_age / 0.045);
        double aenv = clampd(d->pc_age / 0.003, 0.0, 1.0) * exp(-d->pc_age / d->pc_dec);
        d->pc_ph += TWO_PI * (d->pc_hz * (1.0 + 0.32 * penv)) * dt;
        double p = (sin(d->pc_ph) * 0.82 + sin(1.58 * d->pc_ph) * 0.18 * exp(-d->pc_age / 0.09)) * aenv * d->pc_vel;
        L += p * sqrt(0.5 * (1.0 - d->pc_pan));
        R += p * sqrt(0.5 * (1.0 + d->pc_pan));
        d->pc_age += dt;
    }

    if (d->cr_vel > 0.001 && d->cr_age < 2.2) {
        double env = clampd(d->cr_age / 0.016, 0.0, 1.0) * exp(-d->cr_age / d->cr_dec);
        double c = svf_step(&d->cr_hp, rand_bipolar(), 6400.0, 1.15, 1) * env * d->cr_vel * 0.72;
        c = tanh(c * 1.4) * 0.65;
        L += c * 0.90; R += c * 1.10;
        d->cr_age += dt;
    }

    *outL = L; *outR = R; *out_duck = duck;
}

// ---------------------------------------------------------------------------
// WAV Writer (48 kHz 16-bit Stereo PCM) + Studio Loudness Mastering
// ---------------------------------------------------------------------------
static void write_u16_le(FILE *f, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF) };
    fwrite(b, 1, 2, f);
}
static void write_u32_le(FILE *f, uint32_t v) {
    uint8_t b[4] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF), (uint8_t)((v >> 16) & 0xFF), (uint8_t)((v >> 24) & 0xFF) };
    fwrite(b, 1, 4, f);
}

static double master_stereo_buffer(float *L, float *R, size_t nframes) {
    // 1. Remove sub-25 Hz DC offset
    double dcL = 0.0, dcR = 0.0;
    for (size_t i = 0; i < nframes; i++) {
        dcL += 0.003 * ((double)L[i] - dcL);
        dcR += 0.003 * ((double)R[i] - dcR);
        L[i] = (float)((double)L[i] - dcL);
        R[i] = (float)((double)R[i] - dcR);
    }

    // 2. Measure RMS loudness and normalize gently toward punchy -14.5 dB RMS before analog saturation
    double sum_sq = 0.0;
    for (size_t i = 0; i < nframes; i++) {
        sum_sq += (double)L[i] * (double)L[i] + (double)R[i] * (double)R[i];
    }
    double rms = sqrt(sum_sq / (double)(nframes * 2) + 1e-12);
    double pre_gain = clampd(0.20 / rms, 0.45, 3.2);

    // 3. Warm tape-style soft saturation + true-peak cap at -1.8 dBFS (0.81)
    double peak = 1e-6;
    for (size_t i = 0; i < nframes; i++) {
        double xL = tanh((double)L[i] * pre_gain * 1.15);
        double xR = tanh((double)R[i] * pre_gain * 1.15);
        L[i] = (float)xL;
        R[i] = (float)xR;
        double aL = fabs(xL), aR = fabs(xR);
        if (aL > peak) peak = aL;
        if (aR > peak) peak = aR;
    }
    double final_gain = 0.81 / peak;
    for (size_t i = 0; i < nframes; i++) {
        L[i] = (float)((double)L[i] * final_gain);
        R[i] = (float)((double)R[i] * final_gain);
    }
    return pre_gain * final_gain;
}

static int write_wav_stereo16(const char *path, const float *bufL, const float *bufR, size_t nframes) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror("fopen wav"); return -1; }
    uint32_t data_bytes = (uint32_t)(nframes * 4);
    fwrite("RIFF", 1, 4, f); write_u32_le(f, 36 + data_bytes); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); write_u32_le(f, 16); write_u16_le(f, 1); write_u16_le(f, 2);
    write_u32_le(f, SAMPLE_RATE); write_u32_le(f, SAMPLE_RATE * 4);
    write_u16_le(f, 4); write_u16_le(f, 16);
    fwrite("data", 1, 4, f); write_u32_le(f, data_bytes);

    int16_t chunk[2048];
    size_t pos = 0;
    while (pos < nframes) {
        size_t batch = (nframes - pos > 1024) ? 1024 : (nframes - pos);
        for (size_t i = 0; i < batch; i++) {
            chunk[i * 2 + 0] = (int16_t)llround(clampd(bufL[pos + i], -1.0, 1.0) * 32767.0);
            chunk[i * 2 + 1] = (int16_t)llround(clampd(bufR[pos + i], -1.0, 1.0) * 32767.0);
        }
        fwrite(chunk, sizeof(int16_t), batch * 2, f);
        pos += batch;
    }
    fclose(f);
    return 0;
}

#endif // SYNTH_DSP_H
