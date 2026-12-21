/*
 * Pure C11 Procedural Chill/Atmospheric Ambient Music Synthesizer
 * Zero external audio libraries — standard C11 + <math.h> only.
 *
 * Generates a warm, evolving 48 kHz 16-bit stereo WAV soundtrack designed
 * for learning videos:
 *   - Detuned analog warm pads through a breathing 2-pole SVF low-pass filter
 *   - Soft FM/Rhodes electric-piano chords & crystalline plucks
 *   - Round sub-bass & gentle low-passed rhythmic pulse across chapters
 *   - Stereo dotted-eighth ping-pong delay + Schroeder/Freeverb stereo reverb
 *   - Soft analog tanh limiter + peak normalization & smooth fade-in/out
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

static inline double lerpd(double a, double b, double t) {
    return a + (b - a) * t;
}

static inline double smoothstepd(double e0, double e1, double x) {
    double t = clampd((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

static inline double midi_to_hz(double midi) {
    return 440.0 * pow(2.0, (midi - 69.0) / 12.0);
}

static uint32_t g_rng = 0x13579BDFu;
static inline double rand_bipolar(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return ((double)(int32_t)g_rng) / 2147483648.0;
}

// ---------------------------------------------------------------------------
// 2-Pole Chamberlin State-Variable Low-Pass Filter (Warm Analog Resonance)
// ---------------------------------------------------------------------------
typedef struct {
    double lp, bp;
} SvfFilter;

static inline double svf_lowpass(SvfFilter *f, double in, double cutoff_hz, double q) {
    double fc = clampd(cutoff_hz, 40.0, SAMPLE_RATE * 0.22);
    double g = 2.0 * sin(M_PI * fc / SAMPLE_RATE);
    double damp = 1.0 / clampd(q, 0.5, 4.0);
    double hp = in - f->lp - damp * f->bp;
    f->bp += g * hp;
    f->lp += g * f->bp;
    return f->lp;
}

// ---------------------------------------------------------------------------
// Stereo Algorithmic Reverb (4 Comb + 2 Allpass per channel, Freeverb-style)
// ---------------------------------------------------------------------------
#define NUM_COMBS 4
#define NUM_ALLPASS 2

typedef struct {
    float *buf;
    int size;
    int idx;
    float damp_state;
    float feedback;
    float damp;
} CombFilter;

typedef struct {
    float *buf;
    int size;
    int idx;
    float feedback;
} AllpassFilter;

typedef struct {
    CombFilter combL[NUM_COMBS], combR[NUM_COMBS];
    AllpassFilter apL[NUM_ALLPASS], apR[NUM_ALLPASS];
} StereoReverb;

static void comb_init(CombFilter *c, int size, float fb, float damp) {
    c->buf = (float *)calloc((size_t)size, sizeof(float));
    c->size = size;
    c->idx = 0;
    c->damp_state = 0.0f;
    c->feedback = fb;
    c->damp = damp;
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
    a->size = size;
    a->idx = 0;
    a->feedback = fb;
}

static inline float ap_process(AllpassFilter *a, float in) {
    float bufout = a->buf[a->idx];
    float out = -in + bufout;
    a->buf[a->idx] = in + bufout * a->feedback;
    if (++a->idx >= a->size) a->idx = 0;
    return out;
}

static void reverb_init(StereoReverb *rv) {
    // Prime-ish delay lengths scaled for 48 kHz, offset between L and R for lush stereo width!
    const int comb_len_l[NUM_COMBS] = { 1687, 1933, 2179, 2411 };
    const int comb_len_r[NUM_COMBS] = { 1721, 1973, 2213, 2459 };
    const int ap_len_l[NUM_ALLPASS] = { 347, 113 };
    const int ap_len_r[NUM_ALLPASS] = { 379, 131 };

    for (int i = 0; i < NUM_COMBS; i++) {
        comb_init(&rv->combL[i], comb_len_l[i], 0.84f, 0.38f);
        comb_init(&rv->combR[i], comb_len_r[i], 0.84f, 0.38f);
    }
    for (int i = 0; i < NUM_ALLPASS; i++) {
        ap_init(&rv->apL[i], ap_len_l[i], 0.5f);
        ap_init(&rv->apR[i], ap_len_r[i], 0.5f);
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
        sL += comb_process(&rv->combL[i], mono + inL * 0.15f);
        sR += comb_process(&rv->combR[i], mono + inR * 0.15f);
    }
    for (int i = 0; i < NUM_ALLPASS; i++) {
        sL = ap_process(&rv->apL[i], sL);
        sR = ap_process(&rv->apR[i], sR);
    }
    *outL = sL * 0.28f;
    *outR = sR * 0.28f;
}

// ---------------------------------------------------------------------------
// Stereo Ping-Pong Tape Delay (Low-passed feedback for dreamy ambient tails)
// ---------------------------------------------------------------------------
typedef struct {
    float *bufL, *bufR;
    int lenL, lenR;
    int idxL, idxR;
    float lpL, lpR;
} PingPongDelay;

static void delay_init(PingPongDelay *d, int samplesL, int samplesR) {
    d->bufL = (float *)calloc((size_t)samplesL, sizeof(float));
    d->bufR = (float *)calloc((size_t)samplesR, sizeof(float));
    d->lenL = samplesL;
    d->lenR = samplesR;
    d->idxL = 0;
    d->idxR = 0;
    d->lpL = 0.0f;
    d->lpR = 0.0f;
}

static void delay_free(PingPongDelay *d) {
    free(d->bufL);
    free(d->bufR);
}

static inline void delay_process(PingPongDelay *d, float inL, float inR, float *outL, float *outR) {
    float dL = d->bufL[d->idxL];
    float dR = d->bufR[d->idxR];
    // Warm 1-pole low-pass inside feedback loop so echoes mellow out naturally
    d->lpL += 0.18f * (dL - d->lpL);
    d->lpR += 0.18f * (dR - d->lpR);
    d->bufL[d->idxL] = inL + d->lpR * 0.42f;
    d->bufR[d->idxR] = inR + d->lpL * 0.42f;
    if (++d->idxL >= d->lenL) d->idxL = 0;
    if (++d->idxR >= d->lenR) d->idxR = 0;
    *outL = d->lpL;
    *outR = d->lpR;
}

// ---------------------------------------------------------------------------
// Polyphonic Soft FM-Rhodes / Crystalline Pluck Voices
// ---------------------------------------------------------------------------
#define MAX_VOICES 24

typedef struct {
    int active;
    double freq;
    double phase;
    double mod_phase;
    double age;
    double decay;
    double vel;
    double pan;      // -1..+1
    double bell_amt; // FM bell brightness
} PluckVoice;

static void trigger_pluck(PluckVoice *voices, double midi, double vel, double decay, double pan, double bell_amt) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].active) { slot = i; break; }
        if (voices[i].age > oldest) { oldest = voices[i].age; slot = i; }
    }
    voices[slot].active = 1;
    voices[slot].freq = midi_to_hz(midi);
    voices[slot].phase = 0.0;
    voices[slot].mod_phase = 0.0;
    voices[slot].age = 0.0;
    voices[slot].decay = decay;
    voices[slot].vel = vel;
    voices[slot].pan = pan;
    voices[slot].bell_amt = bell_amt;
}

// ---------------------------------------------------------------------------
// Warm Continuous Pad Voice (3 detuned warm oscillators per chord tone)
// ---------------------------------------------------------------------------
#define PAD_NOTES 5
typedef struct {
    double cur_hz[PAD_NOTES];
    double phase[PAD_NOTES][3];
} WarmPad;

static inline double warm_osc(double ph) {
    // Rich mellow analog wave: fundamental + soft 2nd + subtle 3rd harmonic (no harsh aliasing!)
    return sin(ph) * 0.72 + sin(2.0 * ph) * 0.20 + sin(3.0 * ph) * 0.08;
}

// ---------------------------------------------------------------------------
// WAV Writer (Standard 48 kHz, 16-bit PCM Stereo)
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
    fwrite("RIFF", 1, 4, f);
    write_u32_le(f, 36 + data_bytes);
    fwrite("WAVE", 1, 4, f);

    fwrite("fmt ", 1, 4, f);
    write_u32_le(f, 16);
    write_u16_le(f, 1);           // PCM
    write_u16_le(f, 2);           // Stereo
    write_u32_le(f, SAMPLE_RATE); // 48000 Hz
    write_u32_le(f, SAMPLE_RATE * 4);
    write_u16_le(f, 4);           // Block align
    write_u16_le(f, 16);          // 16-bit

    fwrite("data", 1, 4, f);
    write_u32_le(f, data_bytes);

    int16_t chunk[2048];
    size_t pos = 0;
    while (pos < nframes) {
        size_t batch = (nframes - pos > 1024) ? 1024 : (nframes - pos);
        for (size_t i = 0; i < batch; i++) {
            double l = clampd((double)bufL[pos + i], -1.0, 1.0);
            double r = clampd((double)bufR[pos + i], -1.0, 1.0);
            chunk[i * 2 + 0] = (int16_t)llround(l * 32767.0);
            chunk[i * 2 + 1] = (int16_t)llround(r * 32767.0);
        }
        fwrite(chunk, sizeof(int16_t), batch * 2, f);
        pos += batch;
    }

    fclose(f);
    return 0;
}

// ---------------------------------------------------------------------------
// Main Composition & Render Engine
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    const char *out_path = "/tmp/soundtrack.wav";
    double duration = 120.0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = atof(argv[++i]);
    }

    size_t total_samples = (size_t)llround(duration * SAMPLE_RATE);
    float *outL = (float *)calloc(total_samples, sizeof(float));
    float *outR = (float *)calloc(total_samples, sizeof(float));
    if (!outL || !outR) { fprintf(stderr, "OOM\n"); return 1; }

    // Lush F Major / D Minor ambient chord progression (72 BPM -> 1 bar = 3.333s)
    // 0: Fmaj9, 1: Dm9, 2: Bbmaj7, 3: C6/9
    const double chords[4][PAD_NOTES] = {
        { 41, 48, 52, 55, 57 }, // Fmaj9  (F2 C3 E3 G3 A3)
        { 38, 45, 48, 52, 53 }, // Dm9    (D2 A2 C3 E3 F3)
        { 34, 41, 45, 48, 50 }, // Bbmaj7 (Bb1 F2 A2 C3 D3)
        { 36, 43, 45, 50, 52 }, // C6/9   (C2 G2 A2 D3 E3)
    };
    const double bass_roots[4] = { 41, 38, 34, 36 }; // F2, D2, Bb1, C2

    // Gentle floating pentatonic/lydian-tinged arpeggio patterns per chord (MIDI notes)
    const double arp_notes[4][8] = {
        { 65, 69, 72, 76, 72, 69, 74, 72 }, // Fmaj9: F4 A4 C5 E5 C5 A4 D5 C5
        { 62, 65, 69, 72, 76, 72, 69, 65 }, // Dm9:   D4 F4 A4 C5 E5 C5 A4 F4
        { 62, 65, 69, 74, 72, 69, 65, 62 }, // Bbmaj7:D4 F4 A4 D5 C5 A4 F4 D4
        { 64, 67, 72, 74, 76, 74, 72, 67 }, // C6/9:  E4 G4 C5 D5 E5 D5 C5 G4
    };

    const double bpm = 72.0;
    const double sec_per_beat = 60.0 / bpm;       // 0.83333s
    const double sec_per_step = sec_per_beat / 2.0; // 8th note = 0.41667s
    const double sec_per_bar  = sec_per_beat * 4.0; // 3.33333s

    WarmPad pad;
    memset(&pad, 0, sizeof(pad));
    for (int v = 0; v < PAD_NOTES; v++) pad.cur_hz[v] = midi_to_hz(chords[0][v]);

    SvfFilter pad_filt_l = {0}, pad_filt_r = {0};
    SvfFilter bass_filt = {0};
    PluckVoice voices[MAX_VOICES];
    memset(voices, 0, sizeof(voices));

    StereoReverb reverb;
    reverb_init(&reverb);

    PingPongDelay delay;
    // Dotted 8th (0.625s) left, quarter note (0.833s) right -> spacious rhythmic float!
    delay_init(&delay, (int)(SAMPLE_RATE * 0.625), (int)(SAMPLE_RATE * 0.833));

    double bass_phase = 0.0;
    double bass_cur_hz = midi_to_hz(bass_roots[0]);
    double pulse_env = 0.0;
    double pulse_phase = 0.0;
    double air_lp = 0.0;

    // Abbey Road reverb high-pass state (~160 Hz) so reverb stays lush & airy, never muddy!
    double rev_hp_l = 0.0, rev_hp_r = 0.0;
    // Master sub-sonic / DC blocker (~30 Hz)
    double dc_l = 0.0, dc_r = 0.0;

    int prev_step = -1;
    int prev_chord_bar = -1;

    // Synthesize sample-by-sample!
    for (size_t i = 0; i < total_samples; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;

        // Musical timeline
        double bar_f = t / sec_per_bar;
        int bar_idx = (int)floor(bar_f);
        // Resolve gently on Fmaj9 for the final 10 seconds!
        int chord_idx = (t >= duration - 10.0) ? 0 : (bar_idx % 4);

        // Chapter-aware energy & orchestration envelopes (matches our 5 video chapters!)
        double intro_in   = smoothstepd(0.0, 3.2, t);
        double outro_out  = 1.0 - smoothstepd(duration - 4.5, duration, t);
        double master_env = intro_in * outro_out;

        double bass_lvl   = smoothstepd(13.0, 18.0, t) * (1.0 - smoothstepd(duration - 11.0, duration - 6.5, t));
        double rhodes_lvl = smoothstepd(30.0, 38.0, t) * (1.0 - smoothstepd(duration - 9.0, duration - 5.0, t));
        double pulse_lvl  = smoothstepd(56.0, 64.0, t) * (1.0 - smoothstepd(duration - 14.0, duration - 9.0, t));
        double arp_lvl    = smoothstepd(3.5, 9.0, t) * (1.0 - smoothstepd(duration - 7.5, duration - 3.0, t));

        // Trigger chords & crystalline arpeggio notes on 8th-note grid
        int step = (int)floor(t / sec_per_step);
        if (step != prev_step) {
            prev_step = step;
            int step_in_bar = step % 8;

            // Gentle crystalline arpeggio (sparse & breathable — skips occasional beats for space!)
            if (arp_lvl > 0.05 && t < duration - 4.0) {
                int play = (step_in_bar == 0 || step_in_bar == 2 || step_in_bar == 3 ||
                            step_in_bar == 5 || step_in_bar == 6);
                if (play) {
                    double note = arp_notes[chord_idx][step_in_bar];
                    // Occasional gentle upper octave sparkle during Ch 5 (Power Grid & Generators)
                    if (t > 82.0 && t < 112.0 && step_in_bar == 3) note += 12.0;
                    double vel = (step_in_bar == 0 ? 0.25 : 0.17) * arp_lvl;
                    double pan = sin((double)step * 0.9) * 0.55;
                    trigger_pluck(voices, note, vel, 1.45, pan, 0.55);
                }
            }

            // Warm felt Rhodes electric-piano chord swells on beat 1 (step 0) of each bar!
            if (step_in_bar == 0 && bar_idx != prev_chord_bar && t < duration - 5.5) {
                prev_chord_bar = bar_idx;
                if (rhodes_lvl > 0.05 || t < 15.0) {
                    double rvel = (t < 15.0 ? 0.11 : 0.17 * rhodes_lvl);
                    for (int n = 1; n < 4; n++) {
                        double pan = ((double)n - 2.0) * 0.35;
                        trigger_pluck(voices, chords[chord_idx][n] + 12.0, rvel, 2.8, pan, 0.22);
                    }
                }
            }

            // Final resolving bell chord right at Beat 16 recap entrance (112.5s)!
            if (fabs(t - (duration - 7.5)) < sec_per_step * 0.6 && step_in_bar == 0) {
                trigger_pluck(voices, 65.0, 0.22, 4.5, -0.25, 0.45);
                trigger_pluck(voices, 69.0, 0.20, 4.8,  0.00, 0.45);
                trigger_pluck(voices, 72.0, 0.20, 5.0,  0.25, 0.45);
                trigger_pluck(voices, 76.0, 0.16, 5.2,  0.40, 0.50);
            }

            // Soft muted heartbeat/kick pulse on beat 1 and beat 3 (Ch 4 & 5 only — ultra gentle!)
            if (pulse_lvl > 0.02 && (step_in_bar == 0 || step_in_bar == 4)) {
                pulse_env = (step_in_bar == 0) ? 1.0 : 0.62;
                pulse_phase = 0.0;
            }
        }

        // 1. Warm Detuned Analog Pad (smooth portamento glide between chords!)
        double padL = 0.0, padR = 0.0;
        const double detune[3] = { 0.9970, 1.0000, 1.0030 };
        const double pan_pos[PAD_NOTES] = { 0.0, -0.45, 0.45, -0.25, 0.25 };

        for (int v = 0; v < PAD_NOTES; v++) {
            double target_hz = midi_to_hz(chords[chord_idx][v]);
            pad.cur_hz[v] += (target_hz - pad.cur_hz[v]) * 0.00018;
            double voice_sum = 0.0;
            for (int d = 0; d < 3; d++) {
                pad.phase[v][d] += TWO_PI * pad.cur_hz[v] * detune[d] * dt;
                if (pad.phase[v][d] > TWO_PI) pad.phase[v][d] -= TWO_PI;
                voice_sum += warm_osc(pad.phase[v][d]);
            }
            voice_sum *= (v == 0 ? 0.08 : 0.10); // Lighter pad root so sub-bass breathes cleanly!
            double gL = 0.5 * (1.0 - pan_pos[v]);
            double gR = 0.5 * (1.0 + pan_pos[v]);
            padL += voice_sum * gL;
            padR += voice_sum * gR;
        }

        // Slowly breathing SVF low-pass filter on the pad
        double chapter_bright = 1.0 + 0.48 * smoothstepd(25.0, 85.0, t) * (1.0 - smoothstepd(110.0, 118.0, t));
        double cutoff = (520.0 + 300.0 * sin(TWO_PI * t * 0.055)) * chapter_bright;
        padL = svf_lowpass(&pad_filt_l, padL, cutoff, 0.80);
        padR = svf_lowpass(&pad_filt_r, padR, cutoff * 1.03, 0.80);

        // 2. Deep Round Sub-Bass (gliding smoothly on chord roots)
        double target_bass = midi_to_hz(bass_roots[chord_idx]);
        bass_cur_hz += (target_bass - bass_cur_hz) * 0.0005;
        bass_phase += TWO_PI * bass_cur_hz * dt;
        if (bass_phase > TWO_PI) bass_phase -= TWO_PI;
        double bass_sig = (sin(bass_phase) * 0.85 + sin(2.0 * bass_phase) * 0.15) * 0.15 * bass_lvl;
        bass_sig = svf_lowpass(&bass_filt, bass_sig, 200.0, 0.72);

        // 3. Soft Muted Rhythmic Heartbeat Pulse
        double pulse_sig = 0.0;
        if (pulse_env > 0.0005) {
            double p_hz = 48.0 + 48.0 * pulse_env * pulse_env;
            pulse_phase += TWO_PI * p_hz * dt;
            pulse_sig = sin(pulse_phase) * pulse_env * 0.11 * pulse_lvl;
            pulse_env *= 0.99945;
        }

        // 4. Polyphonic Soft FM-Rhodes & Crystalline Plucks
        double dryPluckL = 0.0, dryPluckR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (!voices[v].active) continue;
            PluckVoice *pv = &voices[v];
            pv->age += dt;
            if (pv->age > pv->decay * 5.0) { pv->active = 0; continue; }

            double atk = clampd(pv->age / 0.012, 0.0, 1.0);
            double env = atk * exp(-pv->age / pv->decay);
            double bell_env = exp(-pv->age / 0.22) * pv->bell_amt;

            pv->phase += TWO_PI * pv->freq * dt;
            pv->mod_phase += TWO_PI * (pv->freq * 2.0) * dt;
            if (pv->phase > TWO_PI) pv->phase -= TWO_PI;
            if (pv->mod_phase > TWO_PI) pv->mod_phase -= TWO_PI;

            double sig = sin(pv->phase + sin(pv->mod_phase) * bell_env * 1.15) * env * pv->vel;
            double gL = sqrt(0.5 * (1.0 - pv->pan));
            double gR = sqrt(0.5 * (1.0 + pv->pan));
            dryPluckL += sig * gL;
            dryPluckR += sig * gR;
        }

        // 5. Subtle Analog Studio Air Shimmer
        air_lp += 0.045 * (rand_bipolar() - air_lp);
        double air_sig = air_lp * 0.0035 * (0.65 + 0.35 * sin(t * 0.25));

        // 6. Stereo Ping-Pong Delay + High-Passed Airy Stereo Reverb (Abbey Road trick!)
        float delL, delR;
        delay_process(&delay, (float)dryPluckL, (float)dryPluckR, &delL, &delR);

        double rawRevL = padL * 0.55 + dryPluckL * 0.90 + delL * 0.55;
        double rawRevR = padR * 0.55 + dryPluckR * 0.90 + delR * 0.55;
        // 1-pole high-pass @ ~160 Hz removes low-end buildup inside reverb tail
        rev_hp_l += 0.021 * (rawRevL - rev_hp_l);
        rev_hp_r += 0.021 * (rawRevR - rev_hp_r);
        float revL, revR;
        reverb_process(&reverb, (float)(rawRevL - rev_hp_l), (float)(rawRevR - rev_hp_r), &revL, &revR);

        // Master Stereo Mix + 30 Hz sub-sonic DC blocker
        double mixL = (padL * 0.65 + bass_sig + pulse_sig + dryPluckL * 0.85 + delL * 0.38 + revL * 0.55 + air_sig) * master_env;
        double mixR = (padR * 0.65 + bass_sig + pulse_sig + dryPluckR * 0.85 + delR * 0.38 + revR * 0.55 - air_sig) * master_env;
        dc_l += 0.004 * (mixL - dc_l);
        dc_r += 0.004 * (mixR - dc_r);

        outL[i] = (float)(mixL - dc_l);
        outR[i] = (float)(mixR - dc_r);
    }

    // Gentle analog warmth + cozy YouTube study-music loudness (~ -16 LUFS, -3.5 dBFS peak)
    double peak = 1e-6;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)tanh((double)outL[i] * 0.95);
        outR[i] = (float)tanh((double)outR[i] * 0.95);
        double al = fabs((double)outL[i]);
        double ar = fabs((double)outR[i]);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
    }
    double target_peak = 0.65; // ~ -3.7 dBFS peak -> clean, spacious ~ -15.5 LUFS background music!
    double gain = target_peak / peak;
    for (size_t i = 0; i < total_samples; i++) {
        outL[i] = (float)(outL[i] * gain);
        outR[i] = (float)(outR[i] * gain);
    }

    int rc = write_wav_stereo16(out_path, outL, outR, total_samples);
    if (rc == 0) {
        printf("Generated %.1fs stereo 48kHz atmospheric soundtrack -> %s (peak gain %.2fx)\n",
               duration, out_path, gain);
    }

    delay_free(&delay);
    reverb_free(&reverb);
    free(outL);
    free(outR);
    return rc;
}
