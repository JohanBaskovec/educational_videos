/*
 * Pure C11 Procedural Multi-Track Upbeat Science Music Synthesizer
 * Zero external audio libraries — standard C11 + <math.h> only.
 *
 * 5 genuinely distinct compositions (--part 1..5), each with its own key,
 * tempo, chord progression, bassline, drum groove, arpeggio, original A/B
 * melodies, and custom synth patches:
 *   Part 1 (73s) — "Spark of Curiosity"   (D Major, 108 BPM) — Marimba + Flute-Synth + Rhodes EP
 *   Part 2 (77s) — "Power & Momentum"     (A Mixolydian, 114 BPM) — Analog Poly-Pluck + Bell-Square + Funk Bass
 *   Part 3 (66s) — "Logic & Discovery"    (F Major, 104 BPM, 15% swing) — Kalimba + Ocarina Lead + Neo-Soul Groove
 *   Part 4 (65s) — "Silicon Pulse"        (C Minor / Eb Major, 116 BPM) — 16th Pulse Arp + Synthwave Brass-Bell
 *   Part 5 (79s) — "High Voltage Finale"  (G Major, 110 BPM) — Crystal Harp + Soaring Horn-Flute + Anthemic Drums
 */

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
#define PAD_NOTES 4
#define MAX_VOICES 32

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

static uint32_t g_rng = 0x2468ACE1u;
static inline double rand_bipolar(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return ((double)(int32_t)g_rng) / 2147483648.0;
}

// ---------------------------------------------------------------------------
// 2-Pole Chamberlin State-Variable Filter (Low-Pass / Band-Pass / High-Pass)
// ---------------------------------------------------------------------------
typedef struct {
    double lp, bp;
} SvfFilter;

static inline double svf_step(SvfFilter *f, double in, double cutoff_hz, double q, int mode) {
    double fc = clampd(cutoff_hz, 35.0, SAMPLE_RATE * 0.24);
    double g = 2.0 * sin(M_PI * fc / SAMPLE_RATE);
    double damp = 1.0 / clampd(q, 0.5, 5.0);
    double hp = in - f->lp - damp * f->bp;
    f->bp += g * hp;
    f->lp += g * f->bp;
    if (mode == 0) return f->lp;
    if (mode == 1) return f->bp;
    return hp;
}

// ---------------------------------------------------------------------------
// Stereo Algorithmic Reverb (Freeverb-style 4 Comb + 2 Allpass per channel)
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
    const int cl[NUM_COMBS] = { 1559, 1789, 2027, 2267 };
    const int cr[NUM_COMBS] = { 1597, 1823, 2063, 2309 };
    const int al[NUM_ALLPASS] = { 337, 109 };
    const int ar[NUM_ALLPASS] = { 367, 127 };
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
// Tempo-Synced Stereo Ping-Pong Delay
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
    d->idxL = d->idxR = 0; d->lpL = d->lpR = 0.0f;
    d->fb = fb;
}

static void delay_free(PingPongDelay *d) { free(d->bufL); free(d->bufR); }

static inline void delay_process(PingPongDelay *d, float inL, float inR, float *outL, float *outR) {
    float dL = d->bufL[d->idxL];
    float dR = d->bufR[d->idxR];
    d->lpL += 0.24f * (dL - d->lpL);
    d->lpR += 0.24f * (dR - d->lpR);
    d->bufL[d->idxL] = inL + d->lpR * d->fb;
    d->bufR[d->idxR] = inR + d->lpL * d->fb;
    if (++d->idxL >= d->lenL) d->idxL = 0;
    if (++d->idxR >= d->lenR) d->idxR = 0;
    *outL = d->lpL;
    *outR = d->lpR;
}

// ---------------------------------------------------------------------------
// Polyphonic Multi-Patch Synth Voices (10 Distinct Alias-Free Patches!)
// ---------------------------------------------------------------------------
enum VoicePatch {
    PATCH_MARIMBA = 0,     // Woody FM 3:1 science marimba pluck
    PATCH_FLUTE_LEAD = 1,  // Smooth uplifting flute-synth lead
    PATCH_RHODES_EP = 2,   // Warm bell-like Rhodes electric piano
    PATCH_POLY_PLUCK = 3,  // Bright analog poly-synth pluck stab
    PATCH_BELL_SQUARE = 4, // Glassy odd-harmonic bell-square lead
    PATCH_OCARINA = 5,     // Playful soft breathy ocarina lead
    PATCH_PULSE_ARP = 6,   // Sleek microchip electro-pulse 16th arp
    PATCH_BRASS_BELL = 7,  // Detuned synthwave brass-bell lead
    PATCH_CRYSTAL_HARP = 8,// Sparkling cascading crystal harp pluck
    PATCH_HORN_FLUTE = 9   // Soaring warm anthemic horn-flute lead
};

typedef struct {
    int active;
    int patch;
    double freq;
    double phase;
    double phase2;
    double mod_phase;
    double age;
    double decay;
    double vel;
    double pan;
} SynthVoice;

static void trigger_voice(SynthVoice *voices, int patch, double midi, double vel, double decay, double pan) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].active) { slot = i; break; }
        if (voices[i].age > oldest) { oldest = voices[i].age; slot = i; }
    }
    voices[slot].active = 1;
    voices[slot].patch = patch;
    voices[slot].freq = midi_to_hz(midi);
    voices[slot].phase = 0.0;
    voices[slot].phase2 = 0.0;
    voices[slot].mod_phase = 0.0;
    voices[slot].age = 0.0;
    voices[slot].decay = decay;
    voices[slot].vel = vel;
    voices[slot].pan = pan;
}

static inline double voice_step(SynthVoice *sv, double dt) {
    sv->age += dt;
    if (sv->age > sv->decay * 5.2) { sv->active = 0; return 0.0; }

    double atk_t = 0.005;
    if (sv->patch == PATCH_FLUTE_LEAD || sv->patch == PATCH_OCARINA) atk_t = 0.024;
    else if (sv->patch == PATCH_BRASS_BELL || sv->patch == PATCH_HORN_FLUTE) atk_t = 0.018;

    double atk = clampd(sv->age / atk_t, 0.0, 1.0);
    double env = atk * exp(-sv->age / sv->decay);

    double vib = 1.0;
    if (sv->patch == PATCH_FLUTE_LEAD || sv->patch == PATCH_OCARINA || sv->patch == PATCH_HORN_FLUTE) {
        double vrate = (sv->patch == PATCH_OCARINA) ? 5.8 : 5.0;
        double vamt  = (sv->patch == PATCH_HORN_FLUTE) ? 0.0028 : 0.0038;
        vib = 1.0 + vamt * sin(TWO_PI * vrate * sv->age) * smoothstepd(0.08, 0.24, sv->age);
    }

    sv->phase  += TWO_PI * sv->freq * vib * dt;
    sv->phase2 += TWO_PI * sv->freq * 1.0045 * vib * dt;
    double mod_ratio = (sv->patch == PATCH_MARIMBA || sv->patch == PATCH_CRYSTAL_HARP) ? 3.0 : 2.0;
    if (sv->patch == PATCH_BELL_SQUARE) mod_ratio = 2.0;
    sv->mod_phase += TWO_PI * (sv->freq * mod_ratio) * dt;
    if (sv->phase > TWO_PI) sv->phase -= TWO_PI;
    if (sv->phase2 > TWO_PI) sv->phase2 -= TWO_PI;
    if (sv->mod_phase > TWO_PI) sv->mod_phase -= TWO_PI;

    double sig = 0.0;
    switch (sv->patch) {
        case PATCH_MARIMBA: {
            double fm = exp(-sv->age / 0.072) * 0.85;
            sig = sin(sv->phase + sin(sv->mod_phase) * fm);
            break;
        }
        case PATCH_FLUTE_LEAD: {
            sig = sin(sv->phase) * 0.76 + sin(2.0 * sv->phase) * 0.18 + sin(3.0 * sv->phase) * 0.06;
            break;
        }
        case PATCH_RHODES_EP: {
            double fm = exp(-sv->age / 0.18) * 0.34;
            sig = sin(sv->phase + sin(sv->mod_phase) * fm);
            break;
        }
        case PATCH_POLY_PLUCK: {
            // Warm band-limited analog saw-tri harmonic stack with fast bright pluck envelope
            double br = exp(-sv->age / 0.095);
            sig = sin(sv->phase) * 0.56
                + sin(2.0 * sv->phase) * (0.24 * br + 0.06)
                + sin(3.0 * sv->phase) * (0.16 * br)
                + sin(4.0 * sv->phase) * (0.10 * br * br)
                + sin(5.0 * sv->phase) * (0.06 * br * br);
            break;
        }
        case PATCH_BELL_SQUARE: {
            // Hollow glassy odd-harmonic lead with sparkling transient
            double br = exp(-sv->age / 0.14);
            sig = sin(sv->phase) * 0.64
                + sin(3.0 * sv->phase) * (0.22 + 0.10 * br)
                + sin(5.0 * sv->phase) * (0.11 * br)
                + sin(sv->mod_phase) * (0.12 * exp(-sv->age / 0.055));
            break;
        }
        case PATCH_OCARINA: {
            // Sweet warm breathy woodwind/ocarina (pure sine + 2nd + whisper puff)
            double puff = exp(-sv->age / 0.032) * rand_bipolar() * 0.06;
            sig = sin(sv->phase) * 0.82 + sin(2.0 * sv->phase) * 0.14 + sin(3.0 * sv->phase) * 0.04 + puff;
            break;
        }
        case PATCH_PULSE_ARP: {
            // Crisp modern silicon synth-pop pulse pluck (detuned dual-osc)
            double br = exp(-sv->age / 0.065);
            double o1 = sin(sv->phase) * 0.52 + sin(2.0 * sv->phase) * 0.20 * br + sin(3.0 * sv->phase) * (0.22 * br + 0.05) + sin(5.0 * sv->phase) * 0.11 * br;
            double o2 = sin(sv->phase2) * 0.45 + sin(3.0 * sv->phase2) * 0.16 * br;
            sig = (o1 + o2) * 0.68;
            break;
        }
        case PATCH_BRASS_BELL: {
            // Warm detuned synthwave lead with golden shimmer
            double br = 0.45 + 0.55 * exp(-sv->age / 0.22);
            double o1 = sin(sv->phase) * 0.54 + sin(2.0 * sv->phase) * 0.26 * br + sin(3.0 * sv->phase) * 0.15 * br + sin(4.0 * sv->phase) * 0.08 * br;
            double o2 = sin(sv->phase2) * 0.54 + sin(2.0 * sv->phase2) * 0.24 * br + sin(3.0 * sv->phase2) * 0.12 * br;
            sig = (o1 + o2) * 0.62;
            break;
        }
        case PATCH_CRYSTAL_HARP: {
            // Bright airy crystal harp pluck (bell chime + warm body)
            double fm = exp(-sv->age / 0.11) * 0.68;
            double shimmer = sin(4.0 * sv->phase) * exp(-sv->age / 0.09) * 0.18;
            sig = sin(sv->phase + sin(sv->mod_phase) * fm) * 0.85 + shimmer;
            break;
        }
        case PATCH_HORN_FLUTE: {
            // Soaring triumphant grand-finale horn-flute hybrid (wide lush chorus)
            double br = 0.50 + 0.50 * smoothstepd(0.0, 0.09, sv->age) * exp(-sv->age / 0.55);
            double o1 = sin(sv->phase) * 0.62 + sin(2.0 * sv->phase) * 0.26 * br + sin(3.0 * sv->phase) * 0.12 * br;
            double o2 = sin(sv->phase2) * 0.58 + sin(2.0 * sv->phase2) * 0.22 * br;
            sig = (o1 + o2) * 0.60;
            break;
        }
    }
    return sig * env * sv->vel;
}

// ---------------------------------------------------------------------------
// Expressive Multi-Style Synth Bass
// ---------------------------------------------------------------------------
typedef struct {
    double freq, target_freq, phase, age, vel;
    double decay_s, cutoff_base, cutoff_env, res_q;
    int active;
    SvfFilter filt;
} SynthBass;

static void trigger_bass(SynthBass *b, double midi, double vel, double decay_s, double cbase, double cenv, double q) {
    b->target_freq = midi_to_hz(midi);
    if (!b->active) b->freq = b->target_freq;
    b->age = 0.0;
    b->vel = vel;
    b->decay_s = decay_s;
    b->cutoff_base = cbase;
    b->cutoff_env = cenv;
    b->res_q = q;
    b->active = 1;
}

static inline double bass_process(SynthBass *b, double dt) {
    if (!b->active) return 0.0;
    b->age += dt;
    b->freq += (b->target_freq - b->freq) * 0.010;
    b->phase += TWO_PI * b->freq * dt;
    if (b->phase > TWO_PI) b->phase -= TWO_PI;

    double osc = sin(b->phase) * 0.58
               + sin(2.0 * b->phase) * 0.26
               + sin(3.0 * b->phase) * 0.11
               + sin(4.0 * b->phase) * 0.05;

    double amp_env = clampd(b->age / 0.005, 0.0, 1.0) * exp(-b->age / b->decay_s);
    double flt_env = exp(-b->age / (b->decay_s * 0.42));
    double cutoff = b->cutoff_base + b->cutoff_env * flt_env;
    return svf_step(&b->filt, osc * amp_env * b->vel, cutoff, b->res_q, 0);
}

// ---------------------------------------------------------------------------
// Soft Electronic Drum Kit (Kick + Rim/Clap + Hi-Hat + Melodic Tom/Pop)
// ---------------------------------------------------------------------------
typedef struct {
    double kick_age, kick_phase, kick_vel, kick_pitch;
    double rim_age, rim_phase, rim_vel, rim_tone;
    double hat_age, hat_vel, hat_decay;
    double tom_age, tom_phase, tom_vel, tom_hz, tom_pan;
    SvfFilter rim_bp;
    SvfFilter hat_hp;
} SoftDrums;

static void drums_trigger_kick(SoftDrums *d, double vel, double pitch_hz) {
    d->kick_age = 0.0; d->kick_phase = 0.0; d->kick_vel = vel; d->kick_pitch = pitch_hz;
}
static void drums_trigger_rim(SoftDrums *d, double vel, double tone_hz) {
    d->rim_age = 0.0; d->rim_phase = 0.0; d->rim_vel = vel; d->rim_tone = tone_hz;
}
static void drums_trigger_hat(SoftDrums *d, double vel, double decay) {
    d->hat_age = 0.0; d->hat_vel = vel; d->hat_decay = decay;
}
static void drums_trigger_tom(SoftDrums *d, double vel, double hz, double pan) {
    d->tom_age = 0.0; d->tom_phase = 0.0; d->tom_vel = vel; d->tom_hz = hz; d->tom_pan = pan;
}

static inline void drums_process(SoftDrums *d, double dt, double *outL, double *outR, double *out_duck) {
    double dL = 0.0, dR = 0.0;
    double duck = 0.0;

    if (d->kick_vel > 0.001 && d->kick_age < 0.35) {
        double p_env = exp(-d->kick_age / 0.032);
        double a_env = clampd(d->kick_age / 0.002, 0.0, 1.0) * exp(-d->kick_age / 0.115);
        double hz = d->kick_pitch + 112.0 * p_env;
        d->kick_phase += TWO_PI * hz * dt;
        double click = exp(-d->kick_age / 0.004) * 0.18;
        double k = (sin(d->kick_phase) + click) * a_env * d->kick_vel;
        dL += k; dR += k;
        duck = exp(-d->kick_age / 0.095) * d->kick_vel;
        d->kick_age += dt;
    }

    if (d->rim_vel > 0.001 && d->rim_age < 0.25) {
        double n_env = exp(-d->rim_age / 0.048);
        double b_env = exp(-d->rim_age / 0.022);
        d->rim_phase += TWO_PI * (d->rim_tone + 85.0 * b_env) * dt;
        double body = sin(d->rim_phase) * b_env * 0.45;
        double snap = svf_step(&d->rim_bp, rand_bipolar(), 2250.0, 1.1, 1) * n_env * 0.72;
        double s = (body + snap) * d->rim_vel;
        dL += s * 0.96; dR += s * 1.04;
        d->rim_age += dt;
    }

    if (d->hat_vel > 0.001 && d->hat_age < 0.20) {
        double h_env = clampd(d->hat_age / 0.0015, 0.0, 1.0) * exp(-d->hat_age / d->hat_decay);
        double tick = svf_step(&d->hat_hp, rand_bipolar(), 8200.0, 0.9, 2) * h_env * d->hat_vel;
        dL += tick * 1.12; dR += tick * 0.88;
        d->hat_age += dt;
    }

    if (d->tom_vel > 0.001 && d->tom_age < 0.30) {
        double p_env = exp(-d->tom_age / 0.055);
        double a_env = clampd(d->tom_age / 0.003, 0.0, 1.0) * exp(-d->tom_age / 0.13);
        d->tom_phase += TWO_PI * (d->tom_hz * (1.0 + 0.42 * p_env)) * dt;
        double tsig = sin(d->tom_phase) * a_env * d->tom_vel;
        dL += tsig * sqrt(0.5 * (1.0 - d->tom_pan));
        dR += tsig * sqrt(0.5 * (1.0 + d->tom_pan));
        d->tom_age += dt;
    }

    *outL = dL; *outR = dR; *out_duck = duck;
}

// ---------------------------------------------------------------------------
// Warm Continuous Pad
// ---------------------------------------------------------------------------
typedef struct {
    double cur_hz[PAD_NOTES];
    double phase[PAD_NOTES][3];
} WarmPad;

static inline double warm_osc(double ph) {
    return sin(ph) * 0.72 + sin(2.0 * ph) * 0.20 + sin(3.0 * ph) * 0.08;
}

// ---------------------------------------------------------------------------
// Complete Per-Episode Musical Composition Specification
// ---------------------------------------------------------------------------
typedef struct {
    const char *title;
    const char *key_name;
    double bpm;
    double swing;             // 0.0 = straight 16ths, 0.15 = playful neo-soul swing
    double outro_hold;
    int arp_patch;
    int lead_patch;
    int chord_patch;
    double arp_decay;
    double lead_decay;
    double kick_pitch;
    double rim_tone;
    double pad_base_cut;
    float reverb_fb;
    float delay_fb;
    double chords[8][PAD_NOTES];
    double bass_roots[8];
    double outro_chord[4];
    int arp_pat[8][16];
    int lead_a[4][16];
    int lead_b[4][16];
    // Per-16th groove tables: 0=rest, >0=velocity scale (1..3)
    uint8_t kick_pat[16];
    uint8_t rim_pat[16];
    uint8_t hat_pat[16];      // 1=soft closed, 2=accent closed, 3=open airy hat
    int8_t  bass_steps[16];   // -128 = rest, otherwise semitone offset from chord bass_root!
    double  bass_decay;
    double  bass_cbase;
    double  bass_cenv;
    double  bass_q;
} SongSpec;

#define R (-128) // Bass rest sentinel

static const SongSpec SONGS[5] = {
    // =========================================================================
    // PART 1: "Spark of Curiosity" — D Major · 108 BPM
    // Bright marimba arps + flute-synth lead + warm Rhodes EP + bouncy octave bass
    // =========================================================================
    {
        .title = "Spark of Curiosity",
        .key_name = "D Major",
        .bpm = 108.0, .swing = 0.0, .outro_hold = 5.2,
        .arp_patch = PATCH_MARIMBA, .lead_patch = PATCH_FLUTE_LEAD, .chord_patch = PATCH_RHODES_EP,
        .arp_decay = 0.42, .lead_decay = 0.68,
        .kick_pitch = 46.0, .rim_tone = 225.0, .pad_base_cut = 720.0,
        .reverb_fb = 0.80f, .delay_fb = 0.38f,
        .chords = {
            { 50, 57, 61, 64 }, // Dmaj9
            { 47, 54, 57, 62 }, // Bm7
            { 43, 50, 54, 57 }, // Gmaj9
            { 45, 52, 57, 59 }, // Aadd9
            { 43, 50, 54, 59 }, // Gmaj7 (Section B)
            { 45, 52, 57, 61 }, // A6
            { 47, 54, 57, 61 }, // Bm9
            { 42, 49, 52, 57 }, // F#m7
        },
        .bass_roots = { 38, 35, 43, 45, 43, 45, 35, 42 },
        .outro_chord = { 62, 66, 69, 74 },
        .arp_pat = {
            { 62, 0, 66, 69, 0, 74, 69, 0, 66, 0, 69, 73, 0, 69, 66, 0 },
            { 59, 0, 62, 66, 0, 71, 66, 0, 62, 0, 66, 69, 0, 66, 62, 0 },
            { 55, 0, 59, 62, 0, 66, 69, 0, 62, 0, 66, 71, 0, 69, 62, 0 },
            { 57, 0, 61, 64, 0, 69, 64, 0, 61, 0, 64, 69, 0, 64, 61, 0 },
            { 55, 0, 62, 66, 0, 71, 69, 0, 66, 0, 71, 74, 0, 71, 66, 0 },
            { 57, 0, 64, 69, 0, 73, 69, 0, 64, 0, 69, 73, 0, 69, 64, 0 },
            { 59, 0, 66, 69, 0, 73, 74, 0, 69, 0, 73, 74, 0, 73, 66, 0 },
            { 54, 0, 61, 64, 0, 69, 64, 0, 61, 0, 64, 69, 0, 64, 61, 0 },
        },
        .lead_a = {
            { 74, 0, 0, 76, 0, 0, 78, 0, 0, 81, 0, 78, 76, 0, 74, 0 },
            { 71, 0, 0, 74, 0, 0, 78, 0, 0, 76, 0, 74, 71, 0, 0,  0 },
            { 71, 0, 0, 74, 0, 0, 78, 0, 81, 0, 78, 0, 74, 0, 71, 0 },
            { 73, 0, 0, 76, 0, 0, 81, 0, 0, 76, 0, 73, 69, 0, 0,  0 },
        },
        .lead_b = {
            { 78, 0, 0, 79, 0, 0, 81, 0, 0, 83, 0, 81, 78, 0, 74, 0 },
            { 76, 0, 0, 78, 0, 0, 81, 0, 85, 0, 81, 0, 76, 0, 0,  0 },
            { 78, 0, 0, 76, 0, 0, 74, 0, 78, 0, 76, 0, 74, 0, 71, 0 },
            { 73, 0, 0, 74, 0, 0, 76, 0, 0, 73, 0, 69, 73, 0, 0,  0 },
        },
        .kick_pat   = { 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 2, 0, 0, 0, 0, 0 },
        .rim_pat    = { 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0 },
        .hat_pat    = { 1, 0, 2, 0, 1, 0, 2, 1, 1, 0, 2, 0, 1, 0, 3, 1 },
        .bass_steps = { 0, R, R, 12, R, R, R, R, 0, R, R, 12, R, R, 7, R },
        .bass_decay = 0.28, .bass_cbase = 180.0, .bass_cenv = 1050.0, .bass_q = 1.35,
    },

    // =========================================================================
    // PART 2: "Power & Momentum" — A Mixolydian · 114 BPM
    // Driving analog poly-pluck + bell-square lead + 4-on-the-floor funk bass!
    // =========================================================================
    {
        .title = "Power & Momentum",
        .key_name = "A Mixolydian",
        .bpm = 114.0, .swing = 0.0, .outro_hold = 5.0,
        .arp_patch = PATCH_POLY_PLUCK, .lead_patch = PATCH_BELL_SQUARE, .chord_patch = PATCH_POLY_PLUCK,
        .arp_decay = 0.24, .lead_decay = 0.52,
        .kick_pitch = 48.0, .rim_tone = 255.0, .pad_base_cut = 840.0,
        .reverb_fb = 0.74f, .delay_fb = 0.34f,
        .chords = {
            { 45, 52, 59, 61 }, // Aadd9
            { 43, 50, 57, 59 }, // Gmaj9 (Mixolydian lift!)
            { 50, 54, 57, 64 }, // Dmaj9
            { 47, 52, 57, 62 }, // E7sus4
            { 42, 52, 57, 61 }, // F#m9 (Section B)
            { 50, 54, 57, 64 }, // Dmaj9
            { 47, 50, 54, 57 }, // Bm7
            { 40, 50, 54, 57 }, // E9sus4
        },
        .bass_roots = { 45, 43, 38, 40, 42, 38, 35, 40 },
        .outro_chord = { 57, 61, 64, 69 },
        .arp_pat = {
            // Energetic syncopated chord-pluck rhythm!
            { 69, 0, 73, 0, 76, 0, 73, 71, 0, 73, 0, 76, 0, 81, 76, 0 },
            { 67, 0, 71, 0, 74, 0, 71, 69, 0, 71, 0, 74, 0, 78, 74, 0 },
            { 66, 0, 69, 0, 74, 0, 76, 74, 0, 69, 0, 74, 0, 78, 76, 0 },
            { 64, 0, 69, 0, 71, 0, 74, 71, 0, 69, 0, 71, 0, 76, 74, 0 },
            { 66, 0, 69, 0, 73, 0, 76, 73, 0, 69, 0, 73, 0, 78, 76, 0 },
            { 62, 0, 66, 0, 69, 0, 74, 69, 0, 66, 0, 74, 0, 76, 74, 0 },
            { 59, 0, 62, 0, 66, 0, 69, 66, 0, 62, 0, 66, 0, 74, 71, 0 },
            { 64, 0, 69, 0, 71, 0, 74, 71, 0, 69, 0, 74, 0, 76, 74, 0 },
        },
        .lead_a = {
            { 76, 0, 73, 76, 0, 81, 0, 0, 78, 0, 76, 0, 73, 0, 0, 0 },
            { 74, 0, 71, 74, 0, 79, 0, 0, 78, 0, 74, 0, 71, 0, 0, 0 },
            { 74, 0, 76, 0, 78, 0, 81, 0, 0, 78, 76, 0, 74, 0, 0, 0 },
            { 76, 0, 74, 71, 0, 74, 0, 76, 0, 0, 71, 0, 69, 0, 0, 0 },
        },
        .lead_b = {
            { 78, 0, 0, 81, 0, 0, 76, 0, 78, 0, 73, 0, 76, 0, 0, 0 },
            { 74, 0, 76, 0, 78, 0, 81, 0, 83, 0, 81, 0, 78, 0, 0, 0 },
            { 74, 0, 71, 0, 74, 0, 78, 0, 0, 76, 0, 74, 71, 0, 0, 0 },
            { 76, 0, 0, 78, 0, 0, 74, 0, 76, 0, 71, 0, 74, 0, 0, 0 },
        },
        // Four-on-the-floor punchy drive + offbeat open hats + funky 8th-note bass!
        .kick_pat   = { 3, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 2, 0, 0, 0 },
        .rim_pat    = { 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 1 },
        .hat_pat    = { 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 1 },
        .bass_steps = { 0, R, 0, R, 12, R, 7, R, 0, R, 12, R, 7, R, 10, R },
        .bass_decay = 0.18, .bass_cbase = 220.0, .bass_cenv = 1450.0, .bass_q = 1.65,
    },

    // =========================================================================
    // PART 3: "Logic & Discovery" — F Major · 104 BPM (15% Swing!)
    // Playful puzzle-solving kalimba + ocarina lead + groovy neo-soul shuffle!
    // =========================================================================
    {
        .title = "Logic & Discovery",
        .key_name = "F Major (Swung)",
        .bpm = 104.0, .swing = 0.15, .outro_hold = 4.8,
        .arp_patch = PATCH_MARIMBA, .lead_patch = PATCH_OCARINA, .chord_patch = PATCH_RHODES_EP,
        .arp_decay = 0.34, .lead_decay = 0.58,
        .kick_pitch = 44.0, .rim_tone = 310.0, .pad_base_cut = 640.0,
        .reverb_fb = 0.76f, .delay_fb = 0.32f,
        .chords = {
            { 41, 48, 52, 57 }, // Fmaj9
            { 43, 48, 52, 55 }, // Cadd9/E
            { 50, 53, 57, 60 }, // Dm9
            { 46, 50, 53, 57 }, // Bbmaj7
            { 43, 50, 53, 58 }, // Gm9 (Section B)
            { 48, 52, 55, 58 }, // C9
            { 45, 52, 55, 60 }, // Am7
            { 50, 53, 57, 64 }, // Dm9
        },
        .bass_roots = { 41, 40, 38, 46, 43, 36, 45, 38 },
        .outro_chord = { 53, 60, 64, 69 },
        .arp_pat = {
            // Quirky bouncy off-beat puzzle-box kalimba!
            { 65, 0, 0, 69, 0, 72, 0, 69, 0, 0, 72, 0, 76, 0, 72, 0 },
            { 64, 0, 0, 67, 0, 72, 0, 67, 0, 0, 72, 0, 74, 0, 67, 0 },
            { 62, 0, 0, 65, 0, 69, 0, 72, 0, 0, 69, 0, 65, 0, 69, 0 },
            { 58, 0, 0, 62, 0, 65, 0, 69, 0, 0, 65, 0, 69, 0, 65, 0 },
            { 58, 0, 0, 62, 0, 67, 0, 70, 0, 0, 67, 0, 65, 0, 62, 0 },
            { 60, 0, 0, 64, 0, 67, 0, 70, 0, 0, 67, 0, 64, 0, 67, 0 },
            { 60, 0, 0, 64, 0, 69, 0, 72, 0, 0, 69, 0, 67, 0, 64, 0 },
            { 62, 0, 0, 65, 0, 69, 0, 72, 0, 0, 76, 0, 72, 0, 69, 0 },
        },
        .lead_a = {
            { 77, 0, 72, 0, 74, 76, 77, 0, 0, 0, 72, 0, 69, 0, 0, 0 },
            { 79, 0, 76, 0, 72, 0, 74, 0, 76, 0, 0, 0, 0, 0, 0, 0 },
            { 74, 0, 72, 0, 69, 72, 74, 0, 77, 0, 74, 0, 72, 0, 0, 0 },
            { 70, 0, 72, 0, 74, 0, 77, 0, 0, 74, 0, 72, 69, 0, 0, 0 },
        },
        .lead_b = {
            { 79, 0, 77, 0, 74, 0, 70, 0, 72, 0, 74, 0, 77, 0, 0, 0 },
            { 76, 0, 79, 0, 76, 0, 72, 0, 74, 0, 76, 0, 72, 0, 0, 0 },
            { 81, 0, 79, 0, 76, 0, 72, 0, 76, 0, 79, 0, 0, 0, 0, 0 },
            { 77, 0, 76, 0, 74, 0, 72, 0, 74, 0, 69, 0, 72, 0, 0, 0 },
        },
        // Swung head-nodding neo-soul/lo-fi science beat with syncopated ghost kicks!
        .kick_pat   = { 3, 0, 0, 0, 0, 0, 0, 2, 0, 0, 3, 0, 0, 0, 0, 0 },
        .rim_pat    = { 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 2 },
        .hat_pat    = { 2, 0, 1, 1, 2, 0, 1, 0, 2, 0, 1, 1, 2, 0, 3, 0 },
        .bass_steps = { 0, R, R, 7, R, R, R, 0, R, R, 12, R, R, 7, R, 5 },
        .bass_decay = 0.24, .bass_cbase = 170.0, .bass_cenv = 900.0, .bass_q = 1.25,
    },

    // =========================================================================
    // PART 4: "Silicon Pulse" — C Minor / Eb Major · 116 BPM
    // Sleek 16th-note microchip pulse arp + shimmering synthwave brass-bell lead!
    // =========================================================================
    {
        .title = "Silicon Pulse",
        .key_name = "C Minor / Eb Major",
        .bpm = 116.0, .swing = 0.0, .outro_hold = 4.6,
        .arp_patch = PATCH_PULSE_ARP, .lead_patch = PATCH_BRASS_BELL, .chord_patch = PATCH_RHODES_EP,
        .arp_decay = 0.20, .lead_decay = 0.62,
        .kick_pitch = 45.0, .rim_tone = 200.0, .pad_base_cut = 880.0,
        .reverb_fb = 0.82f, .delay_fb = 0.42f,
        .chords = {
            { 44, 51, 55, 60 }, // Abmaj9
            { 46, 50, 53, 60 }, // Bbadd9
            { 48, 51, 55, 58 }, // Cm9
            { 43, 50, 53, 58 }, // Gm7
            { 41, 48, 51, 55 }, // Fm9 (Section B)
            { 43, 50, 53, 58 }, // Gm7
            { 44, 51, 55, 60 }, // Abmaj9
            { 46, 51, 53, 60 }, // Bb11
        },
        .bass_roots = { 44, 46, 36, 43, 41, 43, 44, 46 },
        .outro_chord = { 63, 67, 70, 74 }, // Luminous Ebmaj9 resolution!
        .arp_pat = {
            // Hypnotic running 16th-note circuit-board arpeggiator!
            { 56, 60, 63, 67, 68, 67, 63, 60, 56, 60, 63, 67, 72, 67, 63, 60 },
            { 58, 62, 65, 70, 72, 70, 65, 62, 58, 62, 65, 70, 74, 70, 65, 62 },
            { 60, 63, 67, 70, 72, 70, 67, 63, 60, 63, 67, 70, 75, 70, 67, 63 },
            { 55, 58, 62, 65, 67, 65, 62, 58, 55, 58, 62, 65, 70, 65, 62, 58 },
            { 53, 56, 60, 63, 65, 63, 60, 56, 53, 56, 60, 63, 67, 63, 60, 56 },
            { 55, 58, 62, 65, 67, 65, 62, 58, 55, 58, 62, 65, 70, 65, 62, 58 },
            { 56, 60, 63, 67, 68, 67, 63, 60, 56, 60, 63, 67, 72, 68, 67, 63 },
            { 58, 63, 65, 70, 72, 70, 65, 63, 58, 63, 65, 70, 74, 70, 65, 63 },
        },
        .lead_a = {
            { 79, 0, 0, 75, 0, 0, 72, 0, 75, 0, 79, 0, 80, 0, 0, 0 },
            { 77, 0, 0, 74, 0, 0, 70, 0, 74, 0, 77, 0, 79, 0, 0, 0 },
            { 75, 0, 79, 0, 82, 0, 0, 79, 0, 0, 75, 0, 72, 0, 0, 0 },
            { 74, 0, 77, 0, 79, 0, 0, 77, 0, 74, 0, 70, 0, 0, 0, 0 },
        },
        .lead_b = {
            { 80, 0, 0, 79, 0, 0, 75, 0, 77, 0, 72, 0, 75, 0, 0, 0 },
            { 79, 0, 0, 77, 0, 0, 74, 0, 77, 0, 79, 0, 82, 0, 0, 0 },
            { 84, 0, 0, 82, 0, 0, 79, 0, 80, 0, 75, 0, 79, 0, 0, 0 },
            { 77, 0, 75, 0, 74, 0, 77, 0, 79, 0, 0, 77, 75, 0, 0, 0 },
        },
        // Tight electro-pop pulse drums + pulsing 8th-note synthwave bass!
        .kick_pat   = { 3, 0, 0, 0, 0, 0, 2, 0, 3, 0, 0, 0, 0, 0, 2, 0 },
        .rim_pat    = { 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0 },
        .hat_pat    = { 1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 3, 2 },
        .bass_steps = { 0, R, 0, R, 0, R, 12, R, 0, R, 0, R, 7, R, 0, R },
        .bass_decay = 0.21, .bass_cbase = 200.0, .bass_cenv = 1300.0, .bass_q = 1.80,
    },

    // =========================================================================
    // PART 5: "High Voltage Finale" — G Major · 110 BPM
    // Cascading crystal harp + soaring horn-flute anthem + celebratory drums!
    // =========================================================================
    {
        .title = "High Voltage Finale",
        .key_name = "G Major",
        .bpm = 110.0, .swing = 0.0, .outro_hold = 9.5,
        .arp_patch = PATCH_CRYSTAL_HARP, .lead_patch = PATCH_HORN_FLUTE, .chord_patch = PATCH_RHODES_EP,
        .arp_decay = 0.56, .lead_decay = 0.78,
        .kick_pitch = 46.0, .rim_tone = 235.0, .pad_base_cut = 780.0,
        .reverb_fb = 0.84f, .delay_fb = 0.40f,
        .chords = {
            { 43, 50, 54, 59 }, // Gmaj9
            { 42, 50, 52, 57 }, // Dadd9/F#
            { 40, 47, 55, 59 }, // Em9
            { 48, 52, 55, 59 }, // Cmaj9
            { 48, 52, 55, 62 }, // Cmaj9 (Section B)
            { 50, 54, 57, 64 }, // D6/9
            { 47, 50, 54, 57 }, // Bm7
            { 40, 50, 54, 59 }, // Em9
        },
        .bass_roots = { 43, 42, 40, 36, 36, 38, 35, 40 },
        .outro_chord = { 55, 62, 66, 71 }, // Soaring Gmaj9 finale!
        .arp_pat = {
            // Sweeping upward harp cascades!
            { 55, 59, 62, 66, 67, 0, 71, 74, 0, 71, 67, 66, 62, 0, 67, 0 },
            { 54, 57, 62, 64, 66, 0, 69, 74, 0, 69, 66, 62, 57, 0, 66, 0 },
            { 52, 55, 59, 62, 64, 0, 67, 71, 0, 67, 64, 59, 55, 0, 64, 0 },
            { 60, 64, 67, 71, 72, 0, 74, 71, 0, 67, 64, 60, 64, 0, 67, 0 },
            { 60, 64, 67, 71, 74, 0, 76, 74, 0, 71, 67, 64, 67, 0, 71, 0 },
            { 62, 66, 69, 74, 76, 0, 78, 74, 0, 69, 66, 62, 66, 0, 69, 0 },
            { 59, 62, 66, 69, 71, 0, 74, 71, 0, 69, 66, 62, 66, 0, 69, 0 },
            { 52, 59, 62, 66, 67, 0, 71, 74, 0, 71, 67, 62, 59, 0, 67, 0 },
        },
        .lead_a = {
            { 74, 0, 79, 0, 81, 0, 83, 0, 0, 79, 0, 74, 76, 0, 0, 0 },
            { 78, 0, 81, 0, 78, 0, 74, 0, 76, 0, 0, 0, 74, 0, 0, 0 },
            { 71, 0, 74, 0, 76, 0, 79, 0, 0, 78, 0, 76, 74, 0, 0, 0 },
            { 76, 0, 0, 79, 0, 0, 76, 0, 74, 0, 72, 0, 71, 0, 0, 0 },
        },
        .lead_b = {
            { 79, 0, 76, 0, 79, 0, 83, 0, 0, 81, 0, 79, 76, 0, 0, 0 },
            { 81, 0, 78, 0, 81, 0, 86, 0, 0, 83, 0, 81, 78, 0, 0, 0 },
            { 83, 0, 0, 81, 0, 0, 78, 0, 79, 0, 74, 0, 78, 0, 0, 0 },
            { 76, 0, 79, 0, 83, 0, 81, 0, 79, 0, 0, 0, 74, 0, 0, 0 },
        },
        // Anthemic cinematic-pop groove (punchy syncopated kicks + lush sustained bass!)
        .kick_pat   = { 3, 0, 0, 2, 0, 0, 0, 0, 3, 0, 2, 0, 0, 0, 0, 0 },
        .rim_pat    = { 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0 },
        .hat_pat    = { 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 3, 1 },
        .bass_steps = { 0, R, R, 0, R, R, 7, R, 0, R, R, 12, R, R, 7, R },
        .bass_decay = 0.36, .bass_cbase = 175.0, .bass_cenv = 960.0, .bass_q = 1.20,
    },
};

// ---------------------------------------------------------------------------
// WAV Writer (48 kHz 16-bit Stereo PCM)
// ---------------------------------------------------------------------------
static void write_u16_le(FILE *f, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF) };
    fwrite(b, 1, 2, f);
}
static void write_u32_le(FILE *f, uint32_t v) {
    uint8_t b[4] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF), (uint8_t)((v >> 16) & 0xFF), (uint8_t)((v >> 24) & 0xFF) };
    fwrite(b, 1, 4, f);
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

// ---------------------------------------------------------------------------
// Main Multi-Track Science Composition & Render Engine
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    const char *out_path = "/tmp/electricity_upbeat.wav";
    double duration = 73.0;
    int part = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = atof(argv[++i]);
        else if (strcmp(argv[i], "--part") == 0 && i + 1 < argc) part = atoi(argv[++i]);
    }

    int pidx = (part >= 1 && part <= 5) ? (part - 1) : 0;
    const SongSpec *song = &SONGS[pidx];
    g_rng = 0x2468ACE1u ^ (uint32_t)(part * 0x9E3779B1u);

    size_t total_samples = (size_t)llround(duration * SAMPLE_RATE);
    float *outL = (float *)calloc(total_samples, sizeof(float));
    float *outR = (float *)calloc(total_samples, sizeof(float));
    if (!outL || !outR) { fprintf(stderr, "OOM\n"); return 1; }

    double sec_per_beat = 60.0 / song->bpm;
    double sec_per_bar  = sec_per_beat * 4.0;
    double sec_per_16th = sec_per_beat * 0.25;

    WarmPad pad;
    memset(&pad, 0, sizeof(pad));
    for (int i = 0; i < PAD_NOTES; i++) pad.cur_hz[i] = midi_to_hz(song->chords[0][i]);

    SvfFilter pad_fl = {0}, pad_fr = {0};
    SynthVoice voices[MAX_VOICES];
    memset(voices, 0, sizeof(voices));
    SynthBass bass;
    memset(&bass, 0, sizeof(bass));
    SoftDrums drums;
    memset(&drums, 0, sizeof(drums));

    StereoReverb reverb;
    reverb_init(&reverb, song->reverb_fb, 0.36f);
    PingPongDelay delay;
    delay_init(&delay, (int)(SAMPLE_RATE * sec_per_16th * 3.0), (int)(SAMPLE_RATE * sec_per_beat), song->delay_fb);

    double rev_hp_l = 0.0, rev_hp_r = 0.0;
    double dc_l = 0.0, dc_r = 0.0;
    int prev_step = -1;
    int outro_chord_triggered = 0;

    for (size_t i = 0; i < total_samples; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;

        int bar_idx = (int)floor(t / sec_per_bar);
        int bar_in_phrase = bar_idx % 4;
        double u_song = clampd(t / duration, 0.0, 1.0);
        int use_section_b = (u_song >= 0.42 && u_song < 0.78);
        int chord_idx = (t >= duration - song->outro_hold) ? 0 : (bar_in_phrase + (use_section_b ? 4 : 0));

        double intro_in   = smoothstepd(0.0, 0.9, t);
        double outro_out  = 1.0 - smoothstepd(duration - 2.6, duration, t);
        double master_env = intro_in * outro_out;

        double drum_lvl = smoothstepd(3.2, 4.2, t) * (1.0 - smoothstepd(duration - song->outro_hold - 0.6, duration - song->outro_hold + 0.2, t));
        double bass_lvl = smoothstepd(1.5, 3.2, t) * (1.0 - smoothstepd(duration - song->outro_hold, duration - song->outro_hold + 1.8, t));
        double arp_lvl  = smoothstepd(0.25, 1.4, t) * (1.0 - smoothstepd(duration - 3.4, duration - 1.2, t));

        // Catchy Section A & Section B melodies!
        double lead_lvl = smoothstepd(duration * 0.14, duration * 0.17, t) * (1.0 - smoothstepd(duration * 0.37, duration * 0.40, t))
                        + smoothstepd(duration * 0.50, duration * 0.53, t) * (1.0 - smoothstepd(duration * 0.85, duration * 0.89, t));
        lead_lvl = clampd(lead_lvl, 0.0, 1.0);

        // Compute 16th-note step with optional playful swing on odd 16ths!
        double fstep = t / sec_per_16th;
        int pair_idx = (int)floor(fstep * 0.5);
        double pair_frac = fstep - (double)pair_idx * 2.0;
        double swing_split = 1.0 + song->swing; // 1.00 = straight, 1.15 = swung
        int step = pair_idx * 2 + (pair_frac >= swing_split ? 1 : 0);

        if (step != prev_step) {
            prev_step = step;
            int s16 = step % 16;

            // --- Drums ---
            if (drum_lvl > 0.02) {
                uint8_t kv = song->kick_pat[s16];
                if (kv > 0) {
                    double v = (kv == 3 ? 0.44 : (kv == 2 ? 0.31 : 0.20)) * drum_lvl;
                    drums_trigger_kick(&drums, v, song->kick_pitch);
                }
                uint8_t rv = song->rim_pat[s16];
                if (rv > 0) {
                    double v = (rv == 3 ? 0.28 : (rv == 2 ? 0.19 : 0.13)) * drum_lvl;
                    drums_trigger_rim(&drums, v, song->rim_tone);
                }
                uint8_t hv = song->hat_pat[s16];
                if (hv > 0) {
                    double v = (hv == 3 ? 0.15 : (hv == 2 ? 0.125 : 0.075)) * drum_lvl;
                    double dec = (hv == 3) ? 0.062 : 0.022;
                    drums_trigger_hat(&drums, v, dec);
                }
                // Subtle melodic tom turnaround fill at the end of every 4th bar (Parts 3 & 5!)
                if ((part == 3 || part == 5) && bar_in_phrase == 3) {
                    if (s16 == 13) drums_trigger_tom(&drums, 0.22 * drum_lvl, (part == 5) ? 165.0 : 195.0, -0.35);
                    if (s16 == 15) drums_trigger_tom(&drums, 0.25 * drum_lvl, (part == 5) ? 128.0 : 150.0,  0.35);
                }
            }

            // --- Bass ---
            if (bass_lvl > 0.02) {
                int8_t boff = song->bass_steps[s16];
                if (boff != R) {
                    double note = song->bass_roots[chord_idx] + (double)boff;
                    double vel = (s16 == 0 || s16 == 8) ? 0.35 : 0.25;
                    trigger_bass(&bass, note, vel * bass_lvl, song->bass_decay, song->bass_cbase, song->bass_cenv, song->bass_q);
                }
            }

            // --- Arpeggio / Pluck ---
            if (arp_lvl > 0.02) {
                int anote = song->arp_pat[chord_idx][s16];
                if (anote > 0) {
                    double base_v = (song->arp_patch == PATCH_PULSE_ARP) ? 0.155 : 0.21;
                    double vel = (s16 % 4 == 0 ? base_v : base_v * 0.72) * arp_lvl;
                    double pan = sin((double)step * (part == 4 ? 0.55 : 0.85)) * 0.50;
                    trigger_voice(voices, song->arp_patch, (double)anote, vel, song->arp_decay, pan);
                }
            }

            // --- Electric Piano / Chord Accent on downbeat (plus syncopated beat 3 in Part 2!) ---
            if ((s16 == 0 || (part == 2 && s16 == 6)) && t < duration - 3.0) {
                double cvel = (s16 == 0) ? 0.105 : 0.075;
                double cdec = (part == 2) ? 0.55 : 1.65;
                for (int n = 0; n < PAD_NOTES; n++) {
                    double pan = ((double)n - 1.5) * 0.26;
                    trigger_voice(voices, song->chord_patch, song->chords[chord_idx][n] + 12.0, cvel, cdec, pan);
                }
            }

            // --- Distinct Section A and Section B Melodies ---
            if (lead_lvl > 0.05) {
                int lnote = use_section_b ? song->lead_b[bar_in_phrase][s16] : song->lead_a[bar_in_phrase][s16];
                if (lnote > 0) {
                    double lpan = 0.14 * sin(t * 0.9);
                    trigger_voice(voices, song->lead_patch, (double)lnote, 0.21 * lead_lvl, song->lead_decay, lpan);
                }
            }

            // --- Sparkling Tonic Resolution Chord on Outro Hold ---
            if (!outro_chord_triggered && t >= (duration - song->outro_hold)) {
                outro_chord_triggered = 1;
                for (int n = 0; n < 4; n++) {
                    double pan = ((double)n - 1.5) * 0.26;
                    int opatch = (n == 3) ? song->arp_patch : PATCH_RHODES_EP;
                    trigger_voice(voices, opatch, song->outro_chord[n], 0.18, 4.2 + 0.2 * n, pan);
                }
            }
        }

        double drL = 0.0, drR = 0.0, kick_duck = 0.0;
        drums_process(&drums, dt, &drL, &drR, &kick_duck);
        double sidechain = 1.0 - 0.26 * clampd(kick_duck, 0.0, 1.0);

        double bass_sig = bass_process(&bass, dt) * (1.0 - 0.18 * clampd(kick_duck, 0.0, 1.0));

        double padL = 0.0, padR = 0.0;
        const double detune[3] = { 0.9975, 1.0000, 1.0025 };
        const double pan_pos[PAD_NOTES] = { -0.46, 0.46, -0.22, 0.22 };
        for (int v = 0; v < PAD_NOTES; v++) {
            double target_hz = midi_to_hz(song->chords[chord_idx][v]);
            pad.cur_hz[v] += (target_hz - pad.cur_hz[v]) * 0.00038;
            double vs = 0.0;
            for (int d = 0; d < 3; d++) {
                pad.phase[v][d] += TWO_PI * pad.cur_hz[v] * detune[d] * dt;
                if (pad.phase[v][d] > TWO_PI) pad.phase[v][d] -= TWO_PI;
                vs += warm_osc(pad.phase[v][d]);
            }
            vs *= 0.082;
            padL += vs * 0.5 * (1.0 - pan_pos[v]);
            padR += vs * 0.5 * (1.0 + pan_pos[v]);
        }
        double pad_cut = song->pad_base_cut + 340.0 * sin(TWO_PI * t * 0.08) + (use_section_b ? 280.0 : 0.0);
        padL = svf_step(&pad_fl, padL, pad_cut, 0.78, 0) * sidechain;
        padR = svf_step(&pad_fr, padR, pad_cut * 1.03, 0.78, 0) * sidechain;

        double synL = 0.0, synR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (!voices[v].active) continue;
            double sig = voice_step(&voices[v], dt);
            double gL = sqrt(0.5 * (1.0 - voices[v].pan));
            double gR = sqrt(0.5 * (1.0 + voices[v].pan));
            synL += sig * gL;
            synR += sig * gR;
        }

        float delL, delR;
        delay_process(&delay, (float)synL, (float)synR, &delL, &delR);

        double rawRevL = padL * 0.45 + synL * 0.72 + delL * 0.46 + drL * 0.10;
        double rawRevR = padR * 0.45 + synR * 0.72 + delR * 0.46 + drR * 0.10;
        rev_hp_l += 0.024 * (rawRevL - rev_hp_l);
        rev_hp_r += 0.024 * (rawRevR - rev_hp_r);
        float revL, revR;
        reverb_process(&reverb, (float)(rawRevL - rev_hp_l), (float)(rawRevR - rev_hp_r), &revL, &revR);

        double mixL = (drL + bass_sig + padL * 0.60 + synL * 0.88 + delL * 0.34 + revL * 0.42) * master_env;
        double mixR = (drR + bass_sig + padR * 0.60 + synR * 0.88 + delR * 0.34 + revR * 0.42) * master_env;
        dc_l += 0.004 * (mixL - dc_l);
        dc_r += 0.004 * (mixR - dc_r);

        outL[i] = (float)(mixL - dc_l);
        outR[i] = (float)(mixR - dc_r);
    }

    // Gentle analog soft-clipping + clean Reels/TikTok loudness headroom (-2.1 dBFS peak)
    double peak = 1e-6;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)tanh((double)outL[i] * 1.15);
        outR[i] = (float)tanh((double)outR[i] * 1.15);
        double al = fabs((double)outL[i]);
        double ar = fabs((double)outR[i]);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
    }
    double target_peak = 0.78;
    double gain = target_peak / peak;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)(outL[i] * gain);
        outR[i] = (float)(outR[i] * gain);
    }

    int rc = write_wav_stereo16(out_path, outL, outR, total_samples);
    if (rc == 0) {
        printf("Part %d: \"%s\" (%s, %.0f BPM, %.1fs) -> %s (peak gain %.2fx)\n",
               part, song->title, song->key_name, song->bpm, duration, out_path, gain);
    }

    delay_free(&delay);
    reverb_free(&reverb);
    free(outL);
    free(outR);
    return rc;
}
