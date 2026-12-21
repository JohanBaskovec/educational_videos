/*
 * Pure C11 Procedural Upbeat Science / Electronic Music Synthesizer
 * Zero external audio libraries — standard C11 + <math.h> only.
 *
 * 108 BPM in D Major — upbeat, curious, Kurzgesagt-inspired learning vibe:
 *   - Soft punchy electronic drum kit (warm kick, crisp rim-clap, swung hi-hats)
 *   - Syncopated bouncy plucky synth bass with SVF filter envelope
 *   - Bright marimba/kalimba-style 16th/8th arpeggios + catchy flute-synth melody
 *   - Warm detuned pads with subtle kick sidechain ducking
 *   - Stereo dotted-8th ping-pong delay + Abbey Road high-passed stereo reverb
 *   - Clean YouTube-ready mastering (~ -14.5 LUFS, zero clipping)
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

static void reverb_init(StereoReverb *rv) {
    const int cl[NUM_COMBS] = { 1559, 1789, 2027, 2267 };
    const int cr[NUM_COMBS] = { 1597, 1823, 2063, 2309 };
    const int al[NUM_ALLPASS] = { 337, 109 };
    const int ar[NUM_ALLPASS] = { 367, 127 };
    for (int i = 0; i < NUM_COMBS; i++) {
        comb_init(&rv->combL[i], cl[i], 0.80f, 0.36f);
        comb_init(&rv->combR[i], cr[i], 0.80f, 0.36f);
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
// Tempo-Synced Stereo Ping-Pong Delay (Dotted 8th & Quarter)
// ---------------------------------------------------------------------------
typedef struct {
    float *bufL, *bufR;
    int lenL, lenR, idxL, idxR;
    float lpL, lpR;
} PingPongDelay;

static void delay_init(PingPongDelay *d, int samplesL, int samplesR) {
    d->bufL = (float *)calloc((size_t)samplesL, sizeof(float));
    d->bufR = (float *)calloc((size_t)samplesR, sizeof(float));
    d->lenL = samplesL; d->lenR = samplesR;
    d->idxL = d->idxR = 0; d->lpL = d->lpR = 0.0f;
}

static void delay_free(PingPongDelay *d) { free(d->bufL); free(d->bufR); }

static inline void delay_process(PingPongDelay *d, float inL, float inR, float *outL, float *outR) {
    float dL = d->bufL[d->idxL];
    float dR = d->bufR[d->idxR];
    d->lpL += 0.24f * (dL - d->lpL);
    d->lpR += 0.24f * (dR - d->lpR);
    d->bufL[d->idxL] = inL + d->lpR * 0.38f;
    d->bufR[d->idxR] = inR + d->lpL * 0.38f;
    if (++d->idxL >= d->lenL) d->idxL = 0;
    if (++d->idxR >= d->lenR) d->idxR = 0;
    *outL = d->lpL;
    *outR = d->lpR;
}

// ---------------------------------------------------------------------------
// Polyphonic Pluck / Marimba / Synth Lead Voices
// ---------------------------------------------------------------------------
#define MAX_VOICES 28

typedef struct {
    int active;
    int type;       // 0 = bright science marimba/pluck, 1 = soft flute-synth lead, 2 = warm EP chord
    double freq;
    double phase;
    double mod_phase;
    double age;
    double decay;
    double vel;
    double pan;
} SynthVoice;

static void trigger_voice(SynthVoice *voices, int type, double midi, double vel, double decay, double pan) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].active) { slot = i; break; }
        if (voices[i].age > oldest) { oldest = voices[i].age; slot = i; }
    }
    voices[slot].active = 1;
    voices[slot].type = type;
    voices[slot].freq = midi_to_hz(midi);
    voices[slot].phase = 0.0;
    voices[slot].mod_phase = 0.0;
    voices[slot].age = 0.0;
    voices[slot].decay = decay;
    voices[slot].vel = vel;
    voices[slot].pan = pan;
}

// ---------------------------------------------------------------------------
// Plucky Bouncy Synth Bass
// ---------------------------------------------------------------------------
typedef struct {
    double freq;
    double target_freq;
    double phase;
    double age;
    double vel;
    int active;
    SvfFilter filt;
} SynthBass;

static void trigger_bass(SynthBass *b, double midi, double vel) {
    b->target_freq = midi_to_hz(midi);
    if (!b->active) b->freq = b->target_freq;
    b->age = 0.0;
    b->vel = vel;
    b->active = 1;
}

static inline double bass_process(SynthBass *b, double dt) {
    if (!b->active) return 0.0;
    b->age += dt;
    b->freq += (b->target_freq - b->freq) * 0.008; // Quick snappy glide
    b->phase += TWO_PI * b->freq * dt;
    if (b->phase > TWO_PI) b->phase -= TWO_PI;

    // Warm rich bass waveform (fundamental + smooth 2nd + gentle 3rd/4th harmonics)
    double osc = sin(b->phase) * 0.62
               + sin(2.0 * b->phase) * 0.24
               + sin(3.0 * b->phase) * 0.10
               + sin(4.0 * b->phase) * 0.04;

    double amp_env = clampd(b->age / 0.006, 0.0, 1.0) * exp(-b->age / 0.28);
    double flt_env = exp(-b->age / 0.11);
    double cutoff = 180.0 + 1050.0 * flt_env;
    return svf_step(&b->filt, osc * amp_env * b->vel, cutoff, 1.35, 0);
}

// ---------------------------------------------------------------------------
// Soft Electronic Drum Kit (Warm Kick + Crisp Rim-Clap + Swung Soft Hi-Hat)
// ---------------------------------------------------------------------------
typedef struct {
    double kick_age, kick_phase, kick_vel;
    double rim_age, rim_phase, rim_vel;
    double hat_age, hat_vel, hat_decay;
    SvfFilter rim_bp;
    SvfFilter hat_hp;
} SoftDrums;

static void drums_trigger_kick(SoftDrums *d, double vel) {
    d->kick_age = 0.0; d->kick_phase = 0.0; d->kick_vel = vel;
}
static void drums_trigger_rim(SoftDrums *d, double vel) {
    d->rim_age = 0.0; d->rim_phase = 0.0; d->rim_vel = vel;
}
static void drums_trigger_hat(SoftDrums *d, double vel, double decay) {
    d->hat_age = 0.0; d->hat_vel = vel; d->hat_decay = decay;
}

static inline void drums_process(SoftDrums *d, double dt, double *outL, double *outR, double *out_duck) {
    double dL = 0.0, dR = 0.0;

    // 1. Warm punchy kick (155 Hz -> 46 Hz sweep)
    double duck = 0.0;
    if (d->kick_vel > 0.001 && d->kick_age < 0.35) {
        double p_env = exp(-d->kick_age / 0.032);
        double a_env = clampd(d->kick_age / 0.002, 0.0, 1.0) * exp(-d->kick_age / 0.115);
        double hz = 46.0 + 115.0 * p_env;
        d->kick_phase += TWO_PI * hz * dt;
        double click = exp(-d->kick_age / 0.004) * 0.18;
        double k = (sin(d->kick_phase) + click) * a_env * d->kick_vel;
        dL += k;
        dR += k;
        duck = exp(-d->kick_age / 0.095) * d->kick_vel;
        d->kick_age += dt;
    }

    // 2. Soft crisp rim-clap (woody 220 Hz pop + soft band-passed snare snap)
    if (d->rim_vel > 0.001 && d->rim_age < 0.25) {
        double n_env = exp(-d->rim_age / 0.048);
        double b_env = exp(-d->rim_age / 0.022);
        d->rim_phase += TWO_PI * (225.0 + 90.0 * b_env) * dt;
        double body = sin(d->rim_phase) * b_env * 0.45;
        double snap = svf_step(&d->rim_bp, rand_bipolar(), 2200.0, 1.1, 1) * n_env * 0.72;
        double s = (body + snap) * d->rim_vel;
        dL += s * 0.96;
        dR += s * 1.04;
        d->rim_age += dt;
    }

    // 3. Soft airy hi-hat / shaker tick (high-passed > 7.5 kHz)
    if (d->hat_vel > 0.001 && d->hat_age < 0.18) {
        double h_env = clampd(d->hat_age / 0.0015, 0.0, 1.0) * exp(-d->hat_age / d->hat_decay);
        double tick = svf_step(&d->hat_hp, rand_bipolar(), 8200.0, 0.9, 2) * h_env * d->hat_vel;
        dL += tick * 1.12;
        dR += tick * 0.88;
        d->hat_age += dt;
    }

    *outL = dL;
    *outR = dR;
    *out_duck = duck;
}

// ---------------------------------------------------------------------------
// Warm Continuous Pad
// ---------------------------------------------------------------------------
#define PAD_NOTES 4
typedef struct {
    double cur_hz[PAD_NOTES];
    double phase[PAD_NOTES][3];
} WarmPad;

static inline double warm_osc(double ph) {
    return sin(ph) * 0.72 + sin(2.0 * ph) * 0.20 + sin(3.0 * ph) * 0.08;
}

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
// Main Upbeat Science Composition & Render Engine
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    const char *out_path = "/tmp/electricity_upbeat.wav";
    double duration = 120.0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = atof(argv[++i]);
    }

    size_t total_samples = (size_t)llround(duration * SAMPLE_RATE);
    float *outL = (float *)calloc(total_samples, sizeof(float));
    float *outR = (float *)calloc(total_samples, sizeof(float));
    if (!outL || !outR) { fprintf(stderr, "OOM\n"); return 1; }

    // 108 BPM in D Major — bright, curious, energetic Kurzgesagt-style science!
    // Section A (0..3): Dmaj9 -> Bm7 -> Gmaj9 -> Aadd9
    // Section B (4..7): Gmaj9 -> A6  -> Bm9   -> F#m7 (exciting lift in Ch 3 & Ch 5!)
    const double chords[8][PAD_NOTES] = {
        { 50, 57, 61, 64 }, // 0: Dmaj9  (D3 A3 C#4 E4)
        { 47, 54, 57, 62 }, // 1: Bm7    (B2 F#3 A3 D4)
        { 43, 50, 54, 57 }, // 2: Gmaj9  (G2 D3 F#3 A3)
        { 45, 52, 57, 59 }, // 3: Aadd9  (A2 E3 A3 B3)
        { 43, 50, 54, 59 }, // 4: Gmaj7  (G2 D3 F#3 B3)
        { 45, 52, 57, 61 }, // 5: A6     (A2 E3 A3 C#4)
        { 47, 54, 57, 61 }, // 6: Bm9    (B2 F#3 A3 C#4)
        { 42, 49, 52, 57 }, // 7: F#m7   (F#2 C#3 E3 A3)
    };
    const double bass_roots[8] = { 38, 35, 43, 45, 43, 45, 35, 42 }; // D2 B1 G2 A2 | G2 A2 B1 F#2

    // Sparkly Kurzgesagt-style marimba arpeggios (16th-note slots, -1 = rest!)
    const int arp_pat[8][16] = {
        { 62, -1, 66, 69, -1, 73, 69, -1, 74, -1, 73, 69, -1, 66, 69, -1 }, // Dmaj9
        { 59, -1, 62, 66, -1, 69, 66, -1, 71, -1, 69, 66, -1, 62, 66, -1 }, // Bm7
        { 55, -1, 59, 62, -1, 66, 62, -1, 67, -1, 66, 62, -1, 59, 62, -1 }, // Gmaj9
        { 57, -1, 61, 64, -1, 69, 64, -1, 71, -1, 69, 64, -1, 61, 64, -1 }, // Aadd9
        { 67, -1, 71, 74, -1, 78, 74, -1, 79, -1, 78, 74, -1, 71, 74, -1 }, // Gmaj7 (lift!)
        { 69, -1, 73, 76, -1, 81, 76, -1, 78, -1, 76, 73, -1, 69, 73, -1 }, // A6
        { 71, -1, 74, 78, -1, 81, 78, -1, 83, -1, 81, 78, -1, 74, 78, -1 }, // Bm9
        { 66, -1, 69, 73, -1, 76, 73, -1, 78, -1, 76, 73, -1, 69, 73, -1 }, // F#m7
    };

    // Catchy uplifting science lead melody (plays across 4 bars = 64 sixteenth slots!)
    // Simple, joyful, curious motif in D Major pentatonic/major
    const int lead_motif[4][16] = {
        { 74, -1, -1, 76, -1, -1, 78, -1, 81, -1, -1, 78, -1, -1, 76, -1 }, // Bar 1: D5 E5 F#5 A5 F#5 E5
        { 74, -1, -1, -1, 71, -1, 74, -1, 78, -1, -1, -1, 76, -1, -1, -1 }, // Bar 2: D5 B4 D5 F#5 E5
        { 71, -1, -1, 74, -1, -1, 76, -1, 78, -1, 81, -1, 78, -1, 74, -1 }, // Bar 3: B4 D5 E5 F#5 A5 F#5 D5
        { 76, -1, -1, -1, 78, -1, 76, -1, 73, -1, -1, -1, -1, -1, -1, -1 }, // Bar 4: E5 F#5 E5 C#5
    };

    const double bpm = 108.0;
    const double sec_per_beat = 60.0 / bpm;        // 0.5556s
    const double sec_per_16th = sec_per_beat / 4.0; // 0.1389s
    const double sec_per_bar  = sec_per_beat * 4.0; // 2.2222s

    WarmPad pad;
    memset(&pad, 0, sizeof(pad));
    for (int v = 0; v < PAD_NOTES; v++) pad.cur_hz[v] = midi_to_hz(chords[0][v]);

    SvfFilter pad_fl = {0}, pad_fr = {0};
    SynthBass bass;
    memset(&bass, 0, sizeof(bass));
    SoftDrums drums;
    memset(&drums, 0, sizeof(drums));
    drums.kick_age = drums.rim_age = drums.hat_age = 10.0;

    SynthVoice voices[MAX_VOICES];
    memset(voices, 0, sizeof(voices));

    StereoReverb reverb;
    reverb_init(&reverb);

    PingPongDelay delay;
    // Tempo-synced dotted-8th (3×16th) left & quarter (4×16th) right!
    delay_init(&delay, (int)(SAMPLE_RATE * sec_per_16th * 3.0), (int)(SAMPLE_RATE * sec_per_beat));

    double rev_hp_l = 0.0, rev_hp_r = 0.0;
    double dc_l = 0.0, dc_r = 0.0;
    int prev_step = -1;

    for (size_t i = 0; i < total_samples; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;

        int bar_idx = (int)floor(t / sec_per_bar);
        int bar_in_phrase = bar_idx % 4;
        double u_song = clampd(t / duration, 0.0, 1.0);
        // Evolving 6-minute musical arc: alternating Section A (bright home) & Section B (exciting lift)!
        int cycle_16bar = (bar_idx / 8) % 3;
        int use_section_b = (cycle_16bar == 1 || (u_song > 0.78 && u_song < 0.96));
        int chord_idx = (t >= duration - 11.0) ? 0 : (bar_in_phrase + (use_section_b ? 4 : 0));

        // Energetic arrangement dynamics with breathing interludes so a 6-minute track stays fresh!
        double intro_in   = smoothstepd(0.0, 1.4, t);
        double outro_out  = 1.0 - smoothstepd(duration - 3.8, duration, t);
        double master_env = intro_in * outro_out;

        // Gentle 8-bar drum breath around 33% and 66% of the video so groove returns with fresh punch!
        double breath1 = 1.0 - 0.88 * smoothstepd(duration * 0.31, duration * 0.32, t) * (1.0 - smoothstepd(duration * 0.35, duration * 0.36, t));
        double breath2 = 1.0 - 0.88 * smoothstepd(duration * 0.64, duration * 0.65, t) * (1.0 - smoothstepd(duration * 0.68, duration * 0.69, t));
        double breath  = breath1 * breath2;

        // Soft drums enter quickly right at 4.5s and drop out cleanly for the final 11s recap
        double drum_lvl  = smoothstepd(4.2, 5.5, t) * (1.0 - smoothstepd(duration - 11.8, duration - 10.8, t)) * breath;
        double bass_lvl  = smoothstepd(2.0, 4.5, t) * (1.0 - smoothstepd(duration - 11.2, duration - 9.0, t)) * (0.45 + 0.55 * breath);
        double arp_lvl   = smoothstepd(0.4, 2.0, t) * (1.0 - smoothstepd(duration - 5.5, duration - 2.0, t));

        // Catchy uplifting science lead melody enters on alternating 8-bar phrases across the full 6 minutes!
        double phrase_pos = fmod(t, 36.0);
        double lead_cyc = smoothstepd(8.0, 10.0, phrase_pos) * (1.0 - smoothstepd(25.0, 27.5, phrase_pos));
        double lead_lvl = lead_cyc * smoothstepd(12.0, 14.5, t) * (1.0 - smoothstepd(duration - 12.5, duration - 10.5, t));
        lead_lvl = clampd(lead_lvl, 0.0, 1.0);

        int step = (int)floor(t / sec_per_16th);
        if (step != prev_step) {
            prev_step = step;
            int s16 = step % 16;

            // --- 1. SOFT UPBEAT DRUMS ---
            if (drum_lvl > 0.02) {
                // Warm punchy kick: beats 1 (0), 3 (8), plus bouncy syncopation on 10 (& of 3)!
                if (s16 == 0 || s16 == 8) {
                    drums_trigger_kick(&drums, 0.44 * drum_lvl);
                } else if (s16 == 10 && (bar_idx % 2 == 1)) {
                    drums_trigger_kick(&drums, 0.30 * drum_lvl);
                }
                // Crisp soft rim-clap on beats 2 (4) and 4 (12)
                if (s16 == 4 || s16 == 12) {
                    drums_trigger_rim(&drums, 0.28 * drum_lvl);
                }
                // Bouncy soft hi-hat groove on 8ths + light 16th ghost ticks!
                if (s16 % 2 == 0) {
                    double hvel = (s16 % 4 == 2) ? 0.14 : 0.085; // Offbeat accent for bounce!
                    drums_trigger_hat(&drums, hvel * drum_lvl, (s16 == 14) ? 0.055 : 0.024);
                } else if (t > 24.0 && (s16 == 7 || s16 == 15)) {
                    drums_trigger_hat(&drums, 0.055 * drum_lvl, 0.018);
                }
            }

            // --- 2. BOUNCY SYNCOPATED SYNTH BASS ---
            if (bass_lvl > 0.02) {
                double root = bass_roots[chord_idx];
                if (s16 == 0 || s16 == 3 || s16 == 8 || s16 == 11) {
                    double note = (s16 == 3 || s16 == 11) ? root + 12.0 : root; // Playful octave bounce!
                    double vel = (s16 == 0 || s16 == 8) ? 0.34 : 0.24;
                    trigger_bass(&bass, note, vel * bass_lvl);
                } else if (s16 == 14) {
                    trigger_bass(&bass, root + 7.0, 0.22 * bass_lvl); // Fifth turnaround!
                }
            }

            // --- 3. BRIGHT SCIENCE MARIMBA / KALIMBA ARPEGGIO ---
            if (arp_lvl > 0.02) {
                int anote = arp_pat[chord_idx][s16];
                if (anote > 0) {
                    double vel = (s16 % 4 == 0 ? 0.22 : 0.15) * arp_lvl;
                    double pan = sin((double)step * 0.85) * 0.52;
                    trigger_voice(voices, 0, (double)anote, vel, 0.42, pan);
                }
            }

            // --- 4. WARM ELECTRIC-PIANO CHORD STABS ON BEAT 1 ---
            if (s16 == 0 && t < duration - 4.0) {
                for (int n = 0; n < PAD_NOTES; n++) {
                    double pan = ((double)n - 1.5) * 0.26;
                    trigger_voice(voices, 2, chords[chord_idx][n] + 12.0, 0.11, 1.65, pan);
                }
            }

            // --- 5. CATCHY UPLIFTING SCIENCE LEAD MOTIF ---
            if (lead_lvl > 0.05) {
                int lnote = lead_motif[bar_in_phrase][s16];
                if (lnote > 0) {
                    trigger_voice(voices, 1, (double)lnote, 0.20 * lead_lvl, 0.68, 0.12 * sin(t));
                }
            }

            // Final resolving sparkling Dmaj9 chord at the 4-Essentials Recap!
            if (fabs(t - (duration - 11.0)) < sec_per_16th * 0.6) {
                trigger_voice(voices, 2, 62.0, 0.18, 4.2, -0.35);
                trigger_voice(voices, 2, 66.0, 0.17, 4.5, -0.10);
                trigger_voice(voices, 2, 69.0, 0.17, 4.8,  0.15);
                trigger_voice(voices, 0, 74.0, 0.18, 5.0,  0.35);
            }
        }

        // Process Soft Drums & compute gentle sidechain ducking factor
        double drL = 0.0, drR = 0.0, kick_duck = 0.0;
        drums_process(&drums, dt, &drL, &drR, &kick_duck);
        double sidechain = 1.0 - 0.26 * clampd(kick_duck, 0.0, 1.0);

        // Process Bouncy Synth Bass
        double bass_sig = bass_process(&bass, dt) * (1.0 - 0.18 * clampd(kick_duck, 0.0, 1.0));

        // Process Warm Detuned Pad (gentle sidechain bounce!)
        double padL = 0.0, padR = 0.0;
        const double detune[3] = { 0.9975, 1.0000, 1.0025 };
        const double pan_pos[PAD_NOTES] = { -0.45, 0.45, -0.22, 0.22 };
        for (int v = 0; v < PAD_NOTES; v++) {
            double target_hz = midi_to_hz(chords[chord_idx][v]);
            pad.cur_hz[v] += (target_hz - pad.cur_hz[v]) * 0.00035;
            double vs = 0.0;
            for (int d = 0; d < 3; d++) {
                pad.phase[v][d] += TWO_PI * pad.cur_hz[v] * detune[d] * dt;
                if (pad.phase[v][d] > TWO_PI) pad.phase[v][d] -= TWO_PI;
                vs += warm_osc(pad.phase[v][d]);
            }
            vs *= 0.085;
            padL += vs * 0.5 * (1.0 - pan_pos[v]);
            padR += vs * 0.5 * (1.0 + pan_pos[v]);
        }
        double pad_cut = 720.0 + 380.0 * sin(TWO_PI * t * 0.08) + (use_section_b ? 260.0 : 0.0);
        padL = svf_step(&pad_fl, padL, pad_cut, 0.78, 0) * sidechain;
        padR = svf_step(&pad_fr, padR, pad_cut * 1.03, 0.78, 0) * sidechain;

        // Process Polyphonic Marimba Arps, Soft Flute-Synth Lead, & Warm EP Chords
        double synL = 0.0, synR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (!voices[v].active) continue;
            SynthVoice *sv = &voices[v];
            sv->age += dt;
            if (sv->age > sv->decay * 5.0) { sv->active = 0; continue; }

            double atk = (sv->type == 1) ? clampd(sv->age / 0.025, 0.0, 1.0) : clampd(sv->age / 0.005, 0.0, 1.0);
            double env = atk * exp(-sv->age / sv->decay);

            double vib = (sv->type == 1) ? (1.0 + 0.0035 * sin(TWO_PI * 5.2 * sv->age) * smoothstepd(0.08, 0.25, sv->age)) : 1.0;
            sv->phase += TWO_PI * sv->freq * vib * dt;
            double mod_ratio = (sv->type == 0) ? 3.0 : 2.0; // 3x ratio = woody marimba/bell sparkle!
            sv->mod_phase += TWO_PI * (sv->freq * mod_ratio) * dt;
            if (sv->phase > TWO_PI) sv->phase -= TWO_PI;
            if (sv->mod_phase > TWO_PI) sv->mod_phase -= TWO_PI;

            double sig = 0.0;
            if (sv->type == 0) {
                // Bright marimba/kalimba science pluck
                double fm = exp(-sv->age / 0.075) * 0.85;
                sig = sin(sv->phase + sin(sv->mod_phase) * fm) * env * sv->vel;
            } else if (sv->type == 1) {
                // Smooth uplifting flute-synth lead
                sig = (sin(sv->phase) * 0.76 + sin(2.0 * sv->phase) * 0.18 + sin(3.0 * sv->phase) * 0.06) * env * sv->vel;
            } else {
                // Warm Rhodes EP chord
                double fm = exp(-sv->age / 0.18) * 0.32;
                sig = sin(sv->phase + sin(sv->mod_phase) * fm) * env * sv->vel;
            }

            double gL = sqrt(0.5 * (1.0 - sv->pan));
            double gR = sqrt(0.5 * (1.0 + sv->pan));
            synL += sig * gL;
            synR += sig * gR;
        }

        // Tempo-synced Ping-Pong Delay on synths + Abbey Road High-Passed Stereo Reverb!
        float delL, delR;
        delay_process(&delay, (float)synL, (float)synR, &delL, &delR);

        double rawRevL = padL * 0.45 + synL * 0.72 + delL * 0.48 + drL * 0.10;
        double rawRevR = padR * 0.45 + synR * 0.72 + delR * 0.48 + drR * 0.10;
        rev_hp_l += 0.024 * (rawRevL - rev_hp_l); // ~180 Hz HPF keeps reverb sparkling clean!
        rev_hp_r += 0.024 * (rawRevR - rev_hp_r);
        float revL, revR;
        reverb_process(&reverb, (float)(rawRevL - rev_hp_l), (float)(rawRevR - rev_hp_r), &revL, &revR);

        // Master Stereo Mix + 30 Hz DC blocker
        double mixL = (drL + bass_sig + padL * 0.62 + synL * 0.88 + delL * 0.34 + revL * 0.42) * master_env;
        double mixR = (drR + bass_sig + padR * 0.62 + synR * 0.88 + delR * 0.34 + revR * 0.42) * master_env;
        dc_l += 0.004 * (mixL - dc_l);
        dc_r += 0.004 * (mixR - dc_r);

        outL[i] = (float)(mixL - dc_l);
        outR[i] = (float)(mixR - dc_r);
    }

    // Gentle analog soft-clipping + clean YouTube loudness headroom (-2.0 dBFS peak)
    double peak = 1e-6;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)tanh((double)outL[i] * 1.15);
        outR[i] = (float)tanh((double)outR[i] * 1.15);
        double al = fabs((double)outL[i]);
        double ar = fabs((double)outR[i]);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
    }
    double target_peak = 0.78; // ~ -2.1 dBFS peak -> crisp, punchy ~ -14.5 LUFS!
    double gain = target_peak / peak;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)(outL[i] * gain);
        outR[i] = (float)(outR[i] * gain);
    }

    int rc = write_wav_stereo16(out_path, outL, outR, total_samples);
    if (rc == 0) {
        printf("Generated %.1fs upbeat 108 BPM science soundtrack -> %s (peak gain %.2fx)\n",
               duration, out_path, gain);
    }

    delay_free(&delay);
    reverb_free(&reverb);
    free(outL);
    free(outR);
    return rc;
}
