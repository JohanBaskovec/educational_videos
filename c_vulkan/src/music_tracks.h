#ifndef MUSIC_TRACKS_H
#define MUSIC_TRACKS_H

#include "synth_dsp.h"

// ===========================================================================
// Helper: Polyphonic Rich Multi-Oscillator Voice Pool (for Piano/Rhodes/Brass/Strings/Leads)
// ===========================================================================
#define POLY_MAX 36

enum RichPatch {
    RP_GLOCK_PIANO = 0,   // Bright acoustic-electric hybrid piano + glock transient (Track 1)
    RP_WHISTLE_SYNTH,     // Warm airy indie whistle counter-lead (Track 1)
    RP_FUNK_CLAV,         // Snappy harmonic clavinet chop for auto-wah (Track 2)
    RP_DISCO_BRASS,       // Punchy detuned saw-pulse brass section stab (Track 2)
    RP_FUNK_LEAD,         // Expressive resonant saw/square funk solo lead with glide (Track 2)
    RP_JAZZ_RHODES,       // Warm bell-tine Rhodes / Wurlitzer with stereo tremolo (Track 3)
    RP_VIBRAPHONE,        // Shimmering jazz vibraphone with motor tremolo (Track 3)
    RP_FLUGELHORN,        // Silky muted flugelhorn / trumpet jazz lead (Track 3)
    RP_FM_GLASS,          // Crisp modern FM bell-pluck (Track 4)
    RP_SYNTHWAVE_LEAD,    // Wide detuned synthwave saw-pulse lead (Track 4)
    RP_CONCERT_PIANO,     // Rich resonant concert grand piano (Track 5)
    RP_BOWED_STRING,      // Lush bowed violin/cello voice with attack swell & vibrato (Track 5)
    RP_FRENCH_HORN        // Heroic orchestral French horn with warm brass bloom (Track 5)
};

typedef struct {
    int active, patch;
    double freq, target_freq;
    double ph1, ph2, ph3, mod_ph;
    double age, decay, hold, vel, pan;
    SvfFilter flt;
} PolyVoice;

static void pv_trig(PolyVoice *pool, int patch, double midi, double vel, double decay, double hold, double pan) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < POLY_MAX; i++) {
        if (!pool[i].active) { slot = i; break; }
        if (pool[i].age > oldest) { oldest = pool[i].age; slot = i; }
    }
    PolyVoice *v = &pool[slot];
    memset(v, 0, sizeof(*v));
    v->active = 1;
    v->patch = patch;
    v->freq = midi_to_hz(midi);
    v->target_freq = v->freq;
    v->decay = decay;
    v->hold = hold;
    v->vel = vel;
    v->pan = pan;
}

static inline void pv_pool_process(PolyVoice *pool, double dt, double t_song, double *outL, double *outR) {
    double sL = 0.0, sR = 0.0;
    for (int i = 0; i < POLY_MAX; i++) {
        PolyVoice *v = &pool[i];
        if (!v->active) continue;
        v->age += dt;
        if (v->age > v->hold + v->decay * 4.5) { v->active = 0; continue; }

        double f = v->freq;
        double inc = f * dt;
        double vib = 1.0;
        if (v->patch == RP_WHISTLE_SYNTH || v->patch == RP_FLUGELHORN) {
            vib = 1.0 + 0.0045 * sin(TWO_PI * 5.2 * v->age) * smoothstepd(0.08, 0.25, v->age);
        } else if (v->patch == RP_BOWED_STRING || v->patch == RP_FRENCH_HORN) {
            vib = 1.0 + 0.0038 * sin(TWO_PI * 5.6 * v->age) * smoothstepd(0.18, 0.55, v->age);
        }

        double inc1 = inc * vib;
        double inc2 = inc * 1.0042 * vib;
        double inc3 = inc * 0.9958 * vib;
        v->ph1 += inc1; if (v->ph1 >= 1.0) v->ph1 -= 1.0;
        v->ph2 += inc2; if (v->ph2 >= 1.0) v->ph2 -= 1.0;
        v->ph3 += inc3; if (v->ph3 >= 1.0) v->ph3 -= 1.0;
        v->mod_ph += inc * 2.0; if (v->mod_ph >= 1.0) v->mod_ph -= 1.0;

        double p1 = v->ph1 * TWO_PI, p2 = v->ph2 * TWO_PI;
        double env = 1.0;
        double sig = 0.0;
        double pan = v->pan;

        switch (v->patch) {
            case RP_GLOCK_PIANO: {
                env = clampd(v->age / 0.004, 0.0, 1.0) * exp(-v->age / v->decay);
                double chime = sin(p1 * 4.0) * exp(-v->age / 0.065) * 0.25;
                double body  = sin(p1) * 0.62 + sin(2.0 * p1) * 0.22 * exp(-v->age / 0.35) + sin(3.0 * p1) * 0.11 * exp(-v->age / 0.18);
                sig = (body + chime);
                break;
            }
            case RP_WHISTLE_SYNTH: {
                double atk = clampd(v->age / 0.032, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double air = svf_step(&v->flt, rand_bipolar(), f * 1.1, 3.0, 1) * 0.06;
                sig = sin(p1) * 0.84 + sin(2.0 * p1) * 0.12 + air;
                break;
            }
            case RP_FUNK_CLAV: {
                env = clampd(v->age / 0.002, 0.0, 1.0) * exp(-v->age / v->decay);
                double raw = osc_blep_pulse(v->ph1, inc1, 0.22) * 0.65 + osc_blep_saw(v->ph2, inc2) * 0.35;
                double cut = 950.0 + 3200.0 * exp(-v->age / 0.055);
                sig = svf_step(&v->flt, raw, cut, 1.8, 0);
                break;
            }
            case RP_DISCO_BRASS: {
                double atk = clampd(v->age / 0.022, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = (osc_blep_saw(v->ph1, inc1) + osc_blep_saw(v->ph2, inc2) + osc_blep_saw(v->ph3, inc3)) * 0.34;
                double cut = 750.0 + 2800.0 * smoothstepd(0.0, 0.06, v->age) * exp(-v->age / 0.25);
                sig = svf_step(&v->flt, raw, cut, 1.4, 0);
                break;
            }
            case RP_FUNK_LEAD: {
                double atk = clampd(v->age / 0.012, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = osc_blep_saw(v->ph1, inc1) * 0.55 + osc_blep_pulse(v->ph2, inc2, 0.38) * 0.45;
                double cut = 1100.0 + 2600.0 * exp(-v->age / 0.12);
                sig = svf_step(&v->flt, raw, cut, 2.2, 0);
                break;
            }
            case RP_JAZZ_RHODES: {
                double atk = clampd(v->age / 0.005, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : exp(-v->age / (v->decay * 1.8));
                env = atk * rel;
                double tine = sin(p1 * 7.0) * exp(-v->age / 0.040) * 0.14;
                double fm   = exp(-v->age / 0.24) * 0.42;
                double bark = sin(p1 + sin(v->mod_ph * TWO_PI) * fm);
                // Classic Rhodes stereo autopan tremolo!
                double trem = 0.85 + 0.15 * sin(TWO_PI * 4.6 * t_song);
                pan = clampd(v->pan + 0.28 * sin(TWO_PI * 4.6 * t_song), -0.85, 0.85);
                sig = (bark * 0.88 + tine) * trem;
                break;
            }
            case RP_VIBRAPHONE: {
                env = clampd(v->age / 0.004, 0.0, 1.0) * exp(-v->age / v->decay);
                double motor = 0.86 + 0.14 * sin(TWO_PI * 5.8 * v->age);
                double strike = sin(p1 * 4.0) * exp(-v->age / 0.045) * 0.22;
                sig = (sin(p1) * 0.86 + strike) * motor;
                break;
            }
            case RP_FLUGELHORN: {
                double atk = clampd(v->age / 0.045, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = osc_blep_saw(v->ph1, inc1) * 0.55 + sin(p1) * 0.45;
                double cut = 620.0 + 1350.0 * smoothstepd(0.0, 0.10, v->age);
                sig = svf_step(&v->flt, raw, cut, 1.25, 0);
                break;
            }
            case RP_FM_GLASS: {
                env = clampd(v->age / 0.003, 0.0, 1.0) * exp(-v->age / v->decay);
                double idx = exp(-v->age / 0.085) * 1.4;
                sig = sin(p1 + sin(p1 * 3.0) * idx) * 0.72 + sin(p2 * 2.0) * 0.22 * exp(-v->age / 0.12);
                break;
            }
            case RP_SYNTHWAVE_LEAD: {
                double atk = clampd(v->age / 0.016, 0.0, 1.0);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = (osc_blep_saw(v->ph1, inc1) + osc_blep_saw(v->ph2, inc2) + osc_blep_pulse(v->ph3, inc3, 0.42)) * 0.34;
                double cut = 1400.0 + 2900.0 * exp(-v->age / 0.25);
                sig = svf_step(&v->flt, raw, cut, 1.6, 0);
                break;
            }
            case RP_CONCERT_PIANO: {
                env = clampd(v->age / 0.004, 0.0, 1.0) * exp(-v->age / v->decay);
                double br = exp(-v->age / 0.28);
                double s1 = sin(p1) * 0.52 + sin(2.0 * p1) * (0.24 * br + 0.06) + sin(3.0 * p1) * (0.14 * br) + sin(4.0 * p1) * (0.08 * br * br);
                double s2 = sin(p2) * 0.35 + sin(2.0 * p2) * (0.15 * br);
                sig = (s1 + s2) * 0.72;
                break;
            }
            case RP_BOWED_STRING: {
                double atk = smoothstepd(0.0, 0.28, v->age);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = (osc_blep_saw(v->ph1, inc1) + osc_blep_saw(v->ph2, inc2) + osc_blep_saw(v->ph3, inc3)) * 0.34;
                // Warm wooden string-body lowpass + expressive swell
                double cut = 950.0 + 1400.0 * smoothstepd(0.0, 0.45, v->age);
                sig = svf_step(&v->flt, raw, cut, 1.15, 0);
                break;
            }
            case RP_FRENCH_HORN: {
                double atk = smoothstepd(0.0, 0.095, v->age);
                double rel = (v->age > v->hold) ? exp(-(v->age - v->hold) / v->decay) : 1.0;
                env = atk * rel;
                double raw = (osc_blep_saw(v->ph1, inc1) * 0.50 + osc_blep_saw(v->ph2, inc2) * 0.50);
                double cut = 540.0 + 1650.0 * smoothstepd(0.0, 0.16, v->age) * (0.55 + 0.45 * exp(-v->age / 0.65));
                sig = svf_step(&v->flt, raw, cut, 1.35, 0);
                break;
            }
        }

        double out = sig * env * v->vel;
        sL += out * sqrt(0.5 * (1.0 - pan));
        sR += out * sqrt(0.5 * (1.0 + pan));
    }
    *outL = sL;
    *outR = sR;
}

// ===========================================================================
// Helper: Analog / Moog Mono Bass (Electric / Funk Slap / Synthwave Reese)
// ===========================================================================
typedef struct {
    double freq, target_freq, ph1, ph2, age, vel;
    double decay, cbase, cenv, res, glide, sub_mix, saw_mix;
    int active;
    MoogLadder flt;
} MonoBass;

static void mb_trig(MonoBass *b, double midi, double vel, double decay, double cbase, double cenv, double res, double glide, double sub_mix, double saw_mix) {
    b->target_freq = midi_to_hz(midi);
    if (!b->active) b->freq = b->target_freq;
    b->age = 0.0; b->vel = vel; b->decay = decay;
    b->cbase = cbase; b->cenv = cenv; b->res = res; b->glide = glide;
    b->sub_mix = sub_mix; b->saw_mix = saw_mix; b->active = 1;
}

static inline double mb_step(MonoBass *b, double dt) {
    if (!b->active) return 0.0;
    b->age += dt;
    b->freq += (b->target_freq - b->freq) * b->glide;
    double inc = b->freq * dt;
    b->ph1 += inc; if (b->ph1 >= 1.0) b->ph1 -= 1.0;
    b->ph2 += inc * 1.005; if (b->ph2 >= 1.0) b->ph2 -= 1.0;

    double sub = sin(b->ph1 * TWO_PI) * b->sub_mix;
    double saw = (osc_blep_saw(b->ph1, inc) + osc_blep_saw(b->ph2, inc * 1.005)) * 0.5 * b->saw_mix;
    double env = clampd(b->age / 0.004, 0.0, 1.0) * exp(-b->age / b->decay);
    double cut = b->cbase + b->cenv * exp(-b->age / (b->decay * 0.36));
    double filt_saw = moog_step(&b->flt, saw, cut, b->res);
    return (sub + filt_saw) * env * b->vel;
}

// ===========================================================================
// TRACK 1 (73s): "Organic Indie-Pop / Acoustic-Electronic" — E Major · 112 BPM
// Karplus-Strong strummed acoustic guitar + picked bass + live indie drums +
// shaker + glocken-piano & whistle call-and-response + acoustic breakdown!
// ===========================================================================
static void render_track_1_indie(float *outL, float *outR, size_t nframes, double duration) {
    const double bpm = 112.0;
    const double spb = 60.0 / bpm;
    const double s16_sec = spb * 0.25;
    const double bar_sec = spb * 4.0;

    // Rich 8-bar E Major indie progression:
    // Emaj7 | C#m9 | Asus2 | B6 | G#m7 | C#m9 | F#m9 | B13sus4
    static const int gtr_chords[8][5] = {
        { 52, 59, 64, 68, 71 }, // Emaj7
        { 49, 56, 61, 63, 68 }, // C#m9
        { 45, 52, 57, 59, 64 }, // Asus2
        { 47, 54, 59, 63, 68 }, // B6
        { 44, 51, 56, 59, 66 }, // G#m7
        { 49, 56, 61, 64, 68 }, // C#m7
        { 42, 49, 54, 57, 64 }, // F#m9
        { 47, 52, 57, 61, 66 }, // B13sus4
    };
    static const int bass_root[8] = { 40, 37, 45, 47, 44, 37, 42, 47 };
    // Catchy 8-bar glocken-piano melody (with space for whistle counter-melody!)
    static const int mel_glock[8][16] = {
        { 76, 0, 0, 75, 0, 0, 71, 0, 0, 73, 0, 75, 76, 0, 0, 0 },
        { 73, 0, 0, 71, 0, 0, 68, 0, 0, 0,  0, 71, 73, 0, 75, 0 },
        { 76, 0, 0, 73, 0, 0, 71, 0, 0, 73, 0, 76, 80, 0, 78, 0 },
        { 75, 0, 0, 71, 0, 0, 0,  0, 0, 0,  0, 0,  0,  0, 0,  0 },
        { 80, 0, 0, 78, 0, 0, 75, 0, 0, 76, 0, 78, 80, 0, 0,  0 },
        { 83, 0, 0, 80, 0, 0, 76, 0, 0, 0,  0, 78, 80, 0, 76, 0 },
        { 78, 0, 0, 76, 0, 0, 73, 0, 76, 0, 78, 0, 81, 0, 80, 0 },
        { 78, 0, 0, 75, 0, 0, 71, 0, 0, 0,  0, 0,  0,  0, 0,  0 },
    };
    // Airy whistle counter-melody answering in the gaps!
    static const int mel_whistle[8][16] = {
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 83, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 76, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 78, 0, 80, 0, 83, 0, 80, 0, 78, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 83, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 85, 0, 83, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 76, 0, 78, 0, 80, 0, 83, 0 },
    };

    KsString gtr[KS_MAX_VOICES]; memset(gtr, 0, sizeof(gtr));
    PolyVoice pv[POLY_MAX]; memset(pv, 0, sizeof(pv));
    MonoBass bass; memset(&bass, 0, sizeof(bass));
    StudioDrums dr; memset(&dr, 0, sizeof(dr));
    StereoReverb rev; reverb_init(&rev, 0.74f, 0.42f);
    PingPongDelay del; delay_init(&del, (int)(SAMPLE_RATE * s16_sec * 3.0), (int)(SAMPLE_RATE * spb), 0.30f);
    SvfFilter gtr_bodyL = {0}, gtr_bodyR = {0}, rev_hpL = {0}, rev_hpR = {0}, riser_bp = {0};

    // Pending guitar strum queue (real 14ms string-by-string strum!)
    double strum_t[5] = { -1, -1, -1, -1, -1 };
    int strum_midi[5] = { 0 };
    double strum_vel[5] = { 0 };

    int prev_step = -1;
    int outro_done = 0;

    for (size_t i = 0; i < nframes; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;
        int bar = (int)floor(t / bar_sec);
        int b8 = bar % 8;
        int step = (int)floor(t / s16_sec);
        int s16 = step % 16;

        // Distinct musical sections (Intro -> Verse -> Breakdown -> Big Chorus -> Warm Outro)
        int in_intro     = (bar < 2);
        int in_breakdown = (bar >= 16 && bar < 18); // Acoustic guitar + claps breakdown!
        int in_chorus    = (bar >= 18 && t < duration - 5.5);
        int in_outro     = (t >= duration - 5.5);

        double master_env = smoothstepd(0.0, 0.4, t) * (1.0 - smoothstepd(duration - 2.4, duration, t));

        // Process queued acoustic guitar string plucks
        for (int s = 0; s < 5; s++) {
            if (strum_t[s] >= 0.0 && t >= strum_t[s]) {
                double pan = -0.38 + s * 0.14;
                ks_pluck(gtr, (double)strum_midi[s], strum_vel[s], 0.9968, 0.36, 0.18 + 0.03 * s, pan, 1.55);
                strum_t[s] = -1.0;
            }
        }

        if (step != prev_step) {
            prev_step = step;

            // 1. Acoustic Guitar Syncopated Strum Pattern (D . . U . U D . . U D . U . D .)
            if (!in_outro) {
                int strum_dir = 0; // 1 = down, -1 = up
                double svel = 0.0;
                if (s16 == 0) { strum_dir = 1; svel = 0.36; }
                else if (s16 == 3) { strum_dir = -1; svel = 0.24; }
                else if (s16 == 6) { strum_dir = 1; svel = 0.32; }
                else if (s16 == 10) { strum_dir = -1; svel = 0.27; }
                else if (s16 == 12) { strum_dir = 1; svel = 0.31; }
                else if (s16 == 14) { strum_dir = -1; svel = 0.22; }
                if (strum_dir != 0) {
                    if (in_breakdown) svel *= 0.85;
                    for (int s = 0; s < 5; s++) {
                        int idx = (strum_dir > 0) ? s : (4 - s);
                        strum_t[s] = t + s * 0.0095; // ~38ms realistic acoustic guitar strum!
                        strum_midi[s] = gtr_chords[b8][idx];
                        strum_vel[s] = svel * (0.88 + 0.04 * idx);
                    }
                }
            }

            // 2. Live Indie Drums & Shaker
            if (!in_outro) {
                if (in_breakdown) {
                    // Handclaps on 2 & 4 + crisp snare fill on bar 17!
                    if (s16 == 4 || s16 == 12) sd_snare(&dr, 0.36, 200.0, 0.8, 0.075, 1);
                    if (bar == 17 && s16 >= 12) {
                        sd_snare(&dr, 0.24 + 0.07 * (s16 - 12), 195.0, 0.9, 0.08, 0);
                    }
                } else {
                    // Continuous organic 16th shaker
                    double shv = (s16 % 4 == 0) ? 0.14 : ((s16 % 2 == 0) ? 0.095 : 0.055);
                    sd_shaker(&dr, shv, (s16 % 2 == 0) ? -0.45 : 0.45);
                    if (!in_intro) {
                        if (s16 == 0 || s16 == 6 || (s16 == 10 && (bar % 2 == 1))) {
                            sd_kick(&dr, (s16 == 0) ? 0.56 : 0.42, 48.0, 105.0, 0.11);
                        }
                        if (s16 == 4 || s16 == 12) {
                            sd_snare(&dr, 0.42, 195.0, 0.92, 0.095, 0);
                        } else if (s16 == 15 && (bar % 2 == 1)) {
                            sd_snare(&dr, 0.16, 195.0, 0.70, 0.06, 0); // Ghost snare!
                        }
                        if (in_chorus && (s16 == 2 || s16 == 6 || s16 == 10 || s16 == 14)) {
                            sd_hat(&dr, 0.13, (s16 == 14) ? 0.065 : 0.025);
                        }
                        // Crash cymbal at start of Chorus & bar 8!
                        if ((bar == 18 || bar == 26 || bar == 8) && s16 == 0) {
                            sd_crash(&dr, 0.32, 0.95);
                        }
                    }
                }
            }

            // 3. Picked Warm Electric Bass (enters bar 2, drops during breakdown!)
            if (!in_intro && !in_breakdown && !in_outro) {
                int r = bass_root[b8];
                if (s16 == 0 || s16 == 6 || s16 == 10) {
                    mb_trig(&bass, (double)r, (s16 == 0 ? 0.46 : 0.36), 0.34, 240.0, 920.0, 0.15, 0.015, 0.72, 0.38);
                } else if (s16 == 14) {
                    int walk = (b8 % 2 == 0) ? (r + 7) : (r + 12);
                    mb_trig(&bass, (double)walk, 0.32, 0.22, 260.0, 1050.0, 0.18, 0.02, 0.68, 0.42);
                }
            }

            // 4. Glocken-Piano Lead & Whistle Counter-Melody
            if (bar >= 4 && !in_breakdown && !in_outro) {
                int gn = mel_glock[b8][s16];
                if (gn > 0) {
                    pv_trig(pv, RP_GLOCK_PIANO, (double)gn, in_chorus ? 0.34 : 0.28, 0.48, 0.05, 0.18);
                    if (in_chorus && s16 % 4 == 0) {
                        pv_trig(pv, RP_GLOCK_PIANO, (double)(gn - 12), 0.15, 0.55, 0.05, -0.22);
                    }
                }
                int wn = mel_whistle[b8][s16];
                if (wn > 0 && (bar >= 8 || in_chorus)) {
                    pv_trig(pv, RP_WHISTLE_SYNTH, (double)wn, 0.26, 0.22, 0.24, -0.25);
                }
            }

            // 5. Sparkling Acoustic Outro Chord
            if (in_outro && !outro_done) {
                outro_done = 1;
                for (int s = 0; s < 5; s++) {
                    strum_t[s] = t + s * 0.055;
                    strum_midi[s] = gtr_chords[0][s];
                    strum_vel[s] = 0.42;
                }
                pv_trig(pv, RP_GLOCK_PIANO, 76.0, 0.30, 1.8, 0.2, 0.15);
                pv_trig(pv, RP_GLOCK_PIANO, 83.0, 0.24, 2.2, 0.2, -0.15);
            }
        }

        // Subtle noise swell right before the Chorus drop (bar 17)
        double riser = 0.0;
        if (bar == 17) {
            double u = (t - 17.0 * bar_sec) / bar_sec;
            riser = svf_step(&riser_bp, rand_bipolar(), 600.0 + 4200.0 * u * u, 2.2, 1) * (u * u * 0.22);
        }

        double gL, gR, pL, pR, dL, dR, duck;
        ks_pool_process(gtr, dt, &gL, &gR);
        // Warm acoustic guitar wooden body resonance boost (~240 Hz + bright highs)
        gL += svf_step(&gtr_bodyL, gL, 240.0, 1.4, 1) * 0.35;
        gR += svf_step(&gtr_bodyR, gR, 240.0, 1.4, 1) * 0.35;

        pv_pool_process(pv, dt, t, &pL, &pR);
        sd_process(&dr, dt, &dL, &dR, &duck);
        double bsig = mb_step(&bass, dt) * (1.0 - 0.16 * clampd(duck, 0.0, 1.0));

        float delL, delR, rL, rR;
        delay_process(&del, (float)pL, (float)pR, &delL, &delR);
        double sendL = gL * 0.35 + pL * 0.62 + delL * 0.40 + dL * 0.16;
        double sendR = gR * 0.35 + pR * 0.62 + delR * 0.40 + dR * 0.16;
        double hpL = svf_step(&rev_hpL, sendL, 220.0, 0.75, 2);
        double hpR = svf_step(&rev_hpR, sendR, 220.0, 0.75, 2);
        reverb_process(&rev, (float)hpL, (float)hpR, &rL, &rR);

        outL[i] = (float)((dL + bsig + gL * 1.15 + pL * 0.92 + delL * 0.28 + rL * 0.36 + riser) * master_env);
        outR[i] = (float)((dR + bsig + gR * 1.15 + pR * 0.92 + delR * 0.28 + rR * 0.36 + riser) * master_env);
    }
    delay_free(&del);
    reverb_free(&rev);
}

// ===========================================================================
// TRACK 2 (77s): "Electro-Funk / Nu-Disco" — D Minor / F Major · 120 BPM
// Slap-pop Moog funk bass + auto-wah Clavinet + Nu-Disco Brass Stabs +
// 4-on-the-floor disco drums & congas + expressive funk lead solo!
// ===========================================================================
static void render_track_2_funk(float *outL, float *outR, size_t nframes, double duration) {
    const double bpm = 120.0;
    const double spb = 60.0 / bpm;
    const double s16_sec = spb * 0.25;
    const double bar_sec = spb * 4.0;

    // Funky 8-bar progression: Dm9 | G13 | Bbmaj7 | A7#5 | Dm9 | Fmaj7 | Gm9 | C9
    static const int clav_chords[8][4] = {
        { 57, 60, 64, 69 }, // Dm9 (A3,C4,E4,A4)
        { 55, 59, 64, 65 }, // G13 (G3,B3,E4,F4)
        { 58, 62, 65, 69 }, // Bbmaj7
        { 57, 61, 65, 67 }, // A7#5 (funk turnaround tension!)
        { 57, 60, 64, 69 }, // Dm9
        { 57, 60, 64, 67 }, // Fmaj9
        { 58, 62, 65, 69 }, // Gm9
        { 58, 62, 64, 67 }, // C9
    };
    static const int bass_root[8] = { 38, 43, 34, 33, 38, 41, 43, 36 };
    // Funky slap bass 16th pattern (root / octave pop / 5th / flat-7)
    static const int8_t slap_pat[16] = { 0, -128, 0, 12, -128, 10, 0, -128, -128, 12, 7, -128, 0, -128, 10, 12 };
    // Expressive D Dorian / Blues-Funk lead solo!
    static const int funk_solo[8][16] = {
        { 74, 0, 77, 0, 79, 80, 79, 0, 77, 0, 74, 0, 72, 0, 74, 0 },
        { 76, 0, 0, 79, 0, 0, 81, 0, 79, 0, 76, 0, 74, 0, 0, 0 },
        { 77, 0, 74, 0, 70, 0, 74, 0, 77, 0, 81, 0, 79, 0, 77, 0 },
        { 76, 0, 73, 0, 76, 0, 79, 0, 81, 0, 0, 0, 0, 0, 0, 0 },
        { 86, 0, 84, 0, 81, 0, 79, 80, 81, 0, 77, 0, 74, 0, 0, 0 },
        { 81, 0, 79, 0, 76, 0, 72, 0, 76, 0, 79, 0, 81, 0, 0, 0 },
        { 79, 0, 77, 0, 74, 0, 77, 0, 79, 0, 82, 0, 81, 0, 79, 0 },
        { 76, 0, 79, 0, 84, 0, 0, 82, 0, 79, 0, 76, 74, 0, 0, 0 },
    };

    PolyVoice pv[POLY_MAX]; memset(pv, 0, sizeof(pv));
    MonoBass bass; memset(&bass, 0, sizeof(bass));
    StudioDrums dr; memset(&dr, 0, sizeof(dr));
    StereoReverb rev; reverb_init(&rev, 0.66f, 0.45f);
    PingPongDelay del; delay_init(&del, (int)(SAMPLE_RATE * s16_sec * 3.0), (int)(SAMPLE_RATE * spb * 0.75), 0.28f);
    SvfFilter wahL = {0}, wahR = {0}, rev_hpL = {0}, rev_hpR = {0};

    int prev_step = -1;
    int outro_done = 0;

    for (size_t i = 0; i < nframes; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;
        int bar = (int)floor(t / bar_sec);
        int b8 = bar % 8;
        int step = (int)floor(t / s16_sec);
        int s16 = step % 16;

        int in_intro = (bar < 2);
        int in_break = (bar >= 18 && bar < 20); // Clap & wah-clav breakdown!
        int in_climax = (bar >= 20 && t < duration - 4.5);
        int in_outro = (t >= duration - 4.5);
        double master_env = smoothstepd(0.0, 0.35, t) * (1.0 - smoothstepd(duration - 2.2, duration, t));

        if (step != prev_step) {
            prev_step = step;

            // 1. Wah-Filtered Funk Clavinet 16th Chops
            if (!in_outro) {
                int hit = (s16 == 0 || s16 == 2 || s16 == 6 || s16 == 9 || s16 == 11 || s16 == 14);
                if (hit) {
                    double cv = (s16 == 0 || s16 == 6 || s16 == 11) ? 0.22 : 0.14;
                    double cdec = (s16 == 6 || s16 == 14) ? 0.16 : 0.085;
                    for (int n = 0; n < 4; n++) {
                        pv_trig(pv, RP_FUNK_CLAV, (double)clav_chords[b8][n], cv * 1.12, cdec, 0.02, -0.68 + 0.14 * n);
                    }
                }
            }

            // 2. Nu-Disco Brass Section Stabs (syncopated funk hits!)
            if (!in_intro && !in_break && !in_outro) {
                int stab = (s16 == 0 || s16 == 3 || (s16 == 10 && (b8 % 2 == 0)) || (s16 == 14 && (b8 == 3 || b8 == 7)));
                if (stab) {
                    double bv = in_climax ? 0.26 : 0.21;
                    double bhold = (s16 == 0) ? 0.16 : 0.07;
                    for (int n = 0; n < 4; n++) {
                        pv_trig(pv, RP_DISCO_BRASS, (double)clav_chords[b8][n] + (n == 3 ? 12.0 : 0.0), bv, 0.18, bhold, 0.42 + 0.14 * (n - 1.5));
                    }
                }
            }

            // 3. Slap & Pop Moog Funk Bass + Chromatic Turnaround Walkups!
            if (!in_intro && !in_break && !in_outro) {
                int r = bass_root[b8];
                if ((b8 == 3 || b8 == 7) && s16 >= 12) {
                    // Funky chromatic walk-up right into Dm9 (B -> C -> C# -> D)!
                    int walk_n = 35 + (s16 - 12);
                    mb_trig(&bass, (double)walk_n, 0.56, 0.15, 220.0, 2200.0, 0.42, 0.025, 0.45, 0.72);
                } else {
                    int8_t off = slap_pat[s16];
                    if (off != -128) {
                        int pop = (off == 12);
                        mb_trig(&bass, (double)(r + off), pop ? 0.50 : 0.58, pop ? 0.13 : 0.20,
                                pop ? 340.0 : 190.0, pop ? 2600.0 : 1750.0, 0.48, 0.03, 0.48, 0.74);
                    }
                }
            }

            // 4. Tight Nu-Disco Drums + Handclaps + Congas
            if (!in_outro) {
                if (in_break) {
                    if (s16 % 4 == 0) sd_snare(&dr, 0.34, 220.0, 0.9, 0.075, 1);
                    if (bar == 19 && s16 >= 8 && s16 % 2 == 0) sd_snare(&dr, 0.25 + 0.04 * (s16 - 8), 220.0, 0.9, 0.06, 1);
                } else {
                    // Driving 4-on-the-floor disco kick!
                    if (s16 % 4 == 0 && !in_intro) sd_kick(&dr, 0.62, 50.0, 125.0, 0.12);
                    // Layered Snare + Clap on 2 & 4
                    if ((s16 == 4 || s16 == 12) && !in_intro) sd_snare(&dr, 0.46, 210.0, 0.95, 0.085, (bar % 2 == 0));
                    // Pumping off-beat disco open hi-hat!
                    if (s16 % 4 == 2) sd_hat(&dr, 0.18, 0.095);
                    else if (s16 % 2 == 0) sd_hat(&dr, 0.09, 0.022);
                    // Funky syncopated conga hits!
                    if (!in_intro && (s16 == 3 || s16 == 11 || s16 == 14)) {
                        sd_perc(&dr, 0.24, (s16 == 14) ? 285.0 : 225.0, 0.09, (s16 == 3) ? -0.52 : 0.52);
                    }
                    if ((bar == 20 || bar == 2) && s16 == 0) sd_crash(&dr, 0.32, 0.85);
                }
            }

            // 5. Funk Synth Solo Lead (Bars 6..17 & Climax Bars 22+)
            if (((bar >= 6 && bar < 18) || bar >= 22) && !in_outro) {
                int ln = funk_solo[b8][s16];
                if (ln > 0) {
                    pv_trig(pv, RP_FUNK_LEAD, (double)ln, 0.27, 0.22, 0.12, 0.10 * sin(t * 2.0));
                }
            }

            // 6. Punchy Funk Outro Hit (Dm9 brass + bass sting!)
            if (in_outro && !outro_done) {
                outro_done = 1;
                sd_crash(&dr, 0.34, 1.4);
                sd_kick(&dr, 0.62, 48.0, 115.0, 0.18);
                mb_trig(&bass, 38.0, 0.60, 1.4, 180.0, 1400.0, 0.35, 0.02, 0.55, 0.65);
                for (int n = 0; n < 4; n++) {
                    pv_trig(pv, RP_DISCO_BRASS, (double)clav_chords[0][n] + 12.0, 0.24, 1.2, 0.65, -0.3 + 0.2 * n);
                }
            }
        }

        double pL, pR, dL, dR, duck;
        pv_pool_process(pv, dt, t, &pL, &pR);
        sd_process(&dr, dt, &dL, &dR, &duck);
        double bsig = mb_step(&bass, dt) * (1.0 - 0.22 * clampd(duck, 0.0, 1.0));

        // Subtle rhythmic auto-wah shimmer blended onto poly bus
        double wah_f = 750.0 + 1350.0 * (0.5 + 0.5 * sin(TWO_PI * (bpm / 60.0) * 0.5 * t));
        double wL = svf_step(&wahL, pL, wah_f, 1.4, 1) * 0.24;
        double wR = svf_step(&wahR, pR, wah_f * 1.05, 1.4, 1) * 0.24;

        float delL, delR, rL, rR;
        delay_process(&del, (float)(pL * 0.5), (float)(pR * 0.5), &delL, &delR);
        double hpL = svf_step(&rev_hpL, pL * 0.45 + dL * 0.18, 250.0, 0.75, 2);
        double hpR = svf_step(&rev_hpR, pR * 0.45 + dR * 0.18, 250.0, 0.75, 2);
        reverb_process(&rev, (float)hpL, (float)hpR, &rL, &rR);

        outL[i] = (float)((dL + bsig * 1.12 + (pL + wL) * 0.95 + delL * 0.24 + rL * 0.28) * master_env);
        outR[i] = (float)((dR + bsig * 1.12 + (pR + wR) * 0.95 + delR * 0.24 + rR * 0.28) * master_env);
    }
    delay_free(&del);
    reverb_free(&rev);
}

// ===========================================================================
// TRACK 3 (66s): "Jazz-Hop / Shibuya-Kei Groove" — Bb Major · 98 BPM (18% Swing!)
// Stereo-tremolo Jazz Rhodes (rootless 9th/13th voicings) + real Karplus-Strong
// Walking Upright Bass + Swung Jazz Ride & Ghost Snare + Vibes & Flugelhorn!
// ===========================================================================
static void render_track_3_jazzhop(float *outL, float *outR, size_t nframes, double duration) {
    const double bpm = 98.0;
    const double spb = 60.0 / bpm;
    const double s16_sec = spb * 0.25;
    const double bar_sec = spb * 4.0;
    const double swing = 0.18;

    // Sophisticated 8-bar Jazz-Hop turnaround:
    // Bbmaj9 | G7b9 | Cm11 | F13 | Dm9 | G13 | Cm9 | F9sus4
    static const int rhodes_voicings[8][5] = {
        { 50, 53, 57, 60, 62 }, // Bbmaj9 (D,F,A,C,D)
        { 47, 53, 56, 59, 62 }, // G7b9   (B,F,Ab,B,D) — lush jazz tension!
        { 48, 51, 55, 58, 65 }, // Cm11   (C,Eb,G,Bb,F)
        { 51, 57, 62, 65, 67 }, // F13    (Eb,A,D,F,G)
        { 50, 53, 57, 60, 64 }, // Dm9    (D,F,A,C,E)
        { 53, 59, 64, 67, 69 }, // G13    (F,B,E,G,A)
        { 51, 55, 58, 62, 67 }, // Cm9    (Eb,G,Bb,D,G)
        { 51, 55, 58, 60, 65 }, // F9sus4 (Eb,G,Bb,C,F)
    };
    // Genuine 4-beat Walking Upright Jazz Bassline with chromatic passing tones!
    static const int walk_bass[8][4] = {
        { 46, 50, 53, 44 }, // Bb2 -> D3 -> F3 -> Ab2 (walks into G!)
        { 43, 47, 50, 49 }, // G2  -> B2 -> D3 -> Db3 (chromatic into C!)
        { 48, 51, 55, 54 }, // C3  -> Eb3-> G3 -> Gb3 (chromatic into F!)
        { 41, 45, 48, 49 }, // F2  -> A2 -> C3 -> C#3 (chromatic into D!)
        { 50, 48, 45, 44 }, // D3  -> C3 -> A2 -> Ab2 (walks into G!)
        { 43, 47, 50, 49 }, // G2  -> B2 -> D3 -> Db3 (chromatic into C!)
        { 48, 51, 55, 53 }, // C3  -> Eb3-> G3 -> F3
        { 41, 45, 48, 47 }, // F2  -> A2 -> C3 -> B2  (chromatic into Bb!)
    };
    // Playful Vibraphone motif (Bars 0-7)
    static const int vibe_mel[8][16] = {
        { 74, 0, 0, 77, 0, 0, 81, 0, 0, 79, 0, 77, 74, 0, 0, 0 },
        { 71, 0, 0, 74, 0, 0, 77, 0, 0, 76, 0, 74, 0,  0, 0, 0 },
        { 72, 0, 75, 0, 79, 0, 0, 77, 0, 75, 0, 72, 70, 0, 0, 0 },
        { 74, 0, 0, 77, 0, 0, 79, 0, 0, 74, 0, 0,  0,  0, 0, 0 },
        { 77, 0, 0, 76, 0, 0, 74, 0, 72, 0, 69, 0, 72, 0, 0, 0 },
        { 76, 0, 0, 79, 0, 0, 83, 0, 0, 79, 0, 76, 0,  0, 0, 0 },
        { 79, 0, 77, 0, 75, 0, 72, 0, 74, 0, 75, 0, 79, 0, 0, 0 },
        { 77, 0, 0, 75, 0, 0, 72, 0, 74, 0, 0,  0,  0,  0, 0, 0 },
    };
    // Silky Muted Flugelhorn jazz counter-melody (enters midway!)
    static const int flugel_mel[8][16] = {
        { 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 81, 0, 0, 0, 79, 0 },
        { 77, 0, 74, 0, 71, 0, 0, 0, 0, 0, 0, 0, 74, 0, 75, 0 },
        { 79, 0, 0, 77, 0, 0, 75, 0, 0, 0, 0, 0, 72, 0, 74, 0 },
        { 77, 0, 79, 0, 81, 0, 79, 0, 77, 0, 74, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 76, 0, 77, 0, 81, 0, 0, 0, 77, 0, 74, 0 },
        { 76, 0, 79, 0, 81, 0, 79, 0, 76, 0, 74, 0, 0, 0, 0, 0 },
        { 75, 0, 79, 0, 82, 0, 79, 0, 75, 0, 74, 0, 72, 0, 0, 0 },
        { 74, 0, 0, 77, 0, 0, 81, 0, 79, 0, 77, 0, 0, 0, 0, 0 },
    };

    KsString upright[KS_MAX_VOICES]; memset(upright, 0, sizeof(upright));
    PolyVoice pv[POLY_MAX]; memset(pv, 0, sizeof(pv));
    StudioDrums dr; memset(&dr, 0, sizeof(dr));
    StereoReverb rev; reverb_init(&rev, 0.72f, 0.48f);
    PingPongDelay del; delay_init(&del, (int)(SAMPLE_RATE * s16_sec * 3.0), (int)(SAMPLE_RATE * spb), 0.25f);
    SvfFilter bass_lp = {0}, rev_hpL = {0}, rev_hpR = {0};

    int prev_step = -1;
    int outro_done = 0;

    for (size_t i = 0; i < nframes; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;
        int bar = (int)floor(t / bar_sec);
        int b8 = bar % 8;

        // Swung 16th-note clock (18% jazz-hop groove!)
        double fstep = t / s16_sec;
        int pair = (int)floor(fstep * 0.5);
        double pfrac = fstep - pair * 2.0;
        int step = pair * 2 + (pfrac >= (1.0 + swing) ? 1 : 0);
        int s16 = step % 16;

        int in_intro = (bar < 2);
        int in_outro = (t >= duration - 4.8);
        double master_env = smoothstepd(0.0, 0.45, t) * (1.0 - smoothstepd(duration - 2.4, duration, t));

        if (step != prev_step) {
            prev_step = step;

            // 1. Syncopated Jazz Rhodes Comping (humanized push on "and of 2" / beat 1!)
            if (!in_outro) {
                int comp = (s16 == 0 || s16 == 6 || (s16 == 11 && (b8 % 2 == 1)));
                if (comp) {
                    double cv = (s16 == 0) ? 0.22 : 0.16;
                    double chold = (s16 == 0) ? 0.65 : 0.35;
                    for (int n = 0; n < 5; n++) {
                        pv_trig(pv, RP_JAZZ_RHODES, (double)rhodes_voicings[b8][n], cv, 0.75, chold, -0.32 + 0.16 * n);
                    }
                }
            }

            // 2. Real Walking Upright Jazz Bass (Karplus-Strong plucked acoustic bass!)
            if (!in_outro && (bar >= 1)) {
                if (s16 % 4 == 0) {
                    int beat = s16 / 4;
                    int bn = walk_bass[b8][beat];
                    ks_pluck(upright, (double)bn, 0.92, 0.9962, 0.16, 0.24, -0.05, 0.95);
                } else if (s16 == 15 && (b8 % 2 == 1)) {
                    // Subtle jazz ghost pluck anticipation
                    ks_pluck(upright, (double)walk_bass[b8][3], 0.45, 0.992, 0.14, 0.28, -0.05, 0.22);
                }
            }

            // 3. Swung Jazz-Hop Breakbeat + Ride Cymbal Pattern ("ding, ding-a-ding")
            if (!in_outro) {
                // Classic swung jazz ride pattern!
                if (s16 == 0 || s16 == 4 || s16 == 7 || s16 == 8 || s16 == 12 || s16 == 15) {
                    sd_ride(&dr, (s16 % 4 == 0) ? 0.34 : 0.22);
                }
                if (!in_intro) {
                    if (s16 == 0 || s16 == 7 || s16 == 10) {
                        sd_kick(&dr, (s16 == 0) ? 0.56 : 0.40, 44.0, 92.0, 0.13);
                    }
                    if (s16 == 4 || s16 == 12) {
                        sd_snare(&dr, 0.38, 240.0, 0.80, 0.082, 0);
                    } else if (s16 == 9 || s16 == 15) {
                        sd_snare(&dr, 0.13, 250.0, 0.65, 0.045, 0); // Swung jazz ghost notes!
                    }
                }
            }

            // 4. Shimmering Vibraphone (bars 2+) & Muted Flugelhorn (bars 8+)
            if (bar >= 2 && !in_outro) {
                int vn = vibe_mel[b8][s16];
                if (vn > 0) pv_trig(pv, RP_VIBRAPHONE, (double)vn, 0.29, 0.72, 0.05, 0.34);
            }
            if (bar >= 8 && !in_outro) {
                int fn = flugel_mel[b8][s16];
                if (fn > 0) pv_trig(pv, RP_FLUGELHORN, (double)fn, 0.28, 0.28, 0.28, -0.26);
            }

            // 5. Lush Jazz Bbmaj9#11 Outro Chord!
            if (in_outro && !outro_done) {
                outro_done = 1;
                ks_pluck(upright, 46.0, 0.95, 0.9980, 0.15, 0.24, 0.0, 3.2);
                for (int n = 0; n < 5; n++) {
                    pv_trig(pv, RP_JAZZ_RHODES, (double)rhodes_voicings[0][n], 0.24, 2.2, 1.4, -0.36 + 0.18 * n);
                }
                pv_trig(pv, RP_VIBRAPHONE, 74.0, 0.26, 2.6, 0.1, 0.30);
                pv_trig(pv, RP_VIBRAPHONE, 81.0, 0.22, 2.9, 0.1, -0.30);
            }
        }

        double uL, uR, pL, pR, dL, dR, duck;
        ks_pool_process(upright, dt, &uL, &uR);
        // Warm low-pass on upright bass for woody double-bass punch
        double ub = svf_step(&bass_lp, (uL + uR) * 0.75, 420.0, 1.15, 0) * 1.45;
        pv_pool_process(pv, dt, t, &pL, &pR);
        sd_process(&dr, dt, &dL, &dR, &duck);

        float delL, delR, rL, rR;
        delay_process(&del, (float)(pL * 0.35), (float)(pR * 0.35), &delL, &delR);
        double hpL = svf_step(&rev_hpL, pL * 0.52 + dL * 0.22, 240.0, 0.75, 2);
        double hpR = svf_step(&rev_hpR, pR * 0.52 + dR * 0.22, 240.0, 0.75, 2);
        reverb_process(&rev, (float)hpL, (float)hpR, &rL, &rR);

        outL[i] = (float)((dL + ub + pL * 0.96 + delL * 0.22 + rL * 0.36) * master_env);
        outR[i] = (float)((dR + ub + pR * 0.96 + delR * 0.22 + rR * 0.36) * master_env);
    }
    delay_free(&del);
    reverb_free(&rev);
}

// ===========================================================================
// TRACK 4 (65s): "High-Tech Synthwave / Future Bass" — C Minor / Eb Major · 126 BPM
// 7-Voice Sidechain-Pumping Supersaw Chords + Sweeping 16th Acid/Microchip Arp +
// White-Noise Risers & Half-Time Drop + FM Glass Bell & Wide Synthwave Lead!
// ===========================================================================
static void render_track_4_synthwave(float *outL, float *outR, size_t nframes, double duration) {
    const double bpm = 126.0;
    const double spb = 60.0 / bpm;
    const double s16_sec = spb * 0.25;
    const double bar_sec = spb * 4.0;

    // Epic Electronic 8-bar progression: Abmaj7 | Bb | Cm9 | Gm7 | Fm9 | Gm7 | Abmaj7 | Bb11
    static const int ss_chords[8][4] = {
        { 56, 60, 63, 67 }, // Abmaj7
        { 58, 62, 65, 70 }, // Bb
        { 60, 63, 67, 74 }, // Cm9
        { 55, 58, 62, 65 }, // Gm7
        { 53, 56, 60, 67 }, // Fm9
        { 55, 58, 62, 65 }, // Gm7
        { 56, 60, 63, 67 }, // Abmaj7
        { 58, 63, 65, 70 }, // Bb11
    };
    static const int bass_root[8] = { 32, 34, 36, 43, 41, 43, 32, 34 };
    static const int arp_notes[8][16] = {
        { 56, 60, 63, 67, 68, 67, 63, 60, 56, 60, 63, 67, 72, 67, 63, 60 },
        { 58, 62, 65, 70, 72, 70, 65, 62, 58, 62, 65, 70, 74, 70, 65, 62 },
        { 60, 63, 67, 70, 72, 70, 67, 63, 60, 63, 67, 70, 75, 70, 67, 63 },
        { 55, 58, 62, 65, 67, 65, 62, 58, 55, 58, 62, 65, 70, 65, 62, 58 },
        { 53, 56, 60, 63, 65, 63, 60, 56, 53, 56, 60, 63, 67, 63, 60, 56 },
        { 55, 58, 62, 65, 67, 65, 62, 58, 55, 58, 62, 65, 70, 65, 62, 58 },
        { 56, 60, 63, 67, 68, 67, 63, 60, 56, 60, 63, 67, 72, 68, 67, 63 },
        { 58, 63, 65, 70, 72, 70, 65, 63, 58, 63, 65, 70, 74, 70, 65, 63 },
    };
    static const int sw_lead[8][16] = {
        { 79, 0, 0, 75, 0, 0, 72, 0, 75, 0, 79, 0, 80, 0, 0, 0 },
        { 77, 0, 0, 74, 0, 0, 70, 0, 74, 0, 77, 0, 79, 0, 0, 0 },
        { 75, 0, 79, 0, 82, 0, 0, 79, 0, 0, 75, 0, 72, 0, 0, 0 },
        { 74, 0, 77, 0, 79, 0, 0, 77, 0, 74, 0, 70, 0, 0, 0, 0 },
        { 80, 0, 0, 79, 0, 0, 75, 0, 77, 0, 72, 0, 75, 0, 0, 0 },
        { 79, 0, 0, 77, 0, 0, 74, 0, 77, 0, 79, 0, 82, 0, 0, 0 },
        { 84, 0, 0, 82, 0, 0, 79, 0, 80, 0, 75, 0, 79, 0, 0, 0 },
        { 77, 0, 75, 0, 74, 0, 77, 0, 79, 0, 0, 77, 75, 0, 0, 0 },
    };

    // 4-note x 7-unison Supersaw synth state!
    double ss_ph[4][7]; memset(ss_ph, 0, sizeof(ss_ph));
    double ss_hz[4];
    for (int n = 0; n < 4; n++) ss_hz[n] = midi_to_hz((double)ss_chords[0][n]);
    static const double det7[7] = { 0.986, 0.992, 0.9965, 1.0, 1.0035, 1.008, 1.014 };
    MoogLadder ss_fltL = {{0}}, ss_fltR = {{0}};

    // Acid-Arp mono oscillator + Moog filter
    double arp_ph = 0.0, arp_hz = 220.0, arp_age = 1.0;
    MoogLadder arp_flt = {{0}};

    PolyVoice pv[POLY_MAX]; memset(pv, 0, sizeof(pv));
    MonoBass bass; memset(&bass, 0, sizeof(bass));
    StudioDrums dr; memset(&dr, 0, sizeof(dr));
    StereoReverb rev; reverb_init(&rev, 0.84f, 0.34f);
    PingPongDelay del; delay_init(&del, (int)(SAMPLE_RATE * s16_sec * 3.0), (int)(SAMPLE_RATE * spb), 0.44f);
    SvfFilter riser_bp = {0}, rev_hpL = {0}, rev_hpR = {0};

    int prev_step = -1;
    int outro_done = 0;

    for (size_t i = 0; i < nframes; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;
        int bar = (int)floor(t / bar_sec);
        int b8 = bar % 8;
        int step = (int)floor(t / s16_sec);
        int s16 = step % 16;

        // Distinct electronic structure: Filter Intro (0..3) -> Drop 1 (4..15) -> Half-Time Breakdown/Riser (16..19) -> Big Drop 2 (20..) -> Outro
        int in_intro  = (bar < 4);
        int in_break  = (bar >= 16 && bar < 20);
        int in_drop2  = (bar >= 20 && t < duration - 4.4);
        int in_outro  = (t >= duration - 4.4);
        double master_env = smoothstepd(0.0, 0.35, t) * (1.0 - smoothstepd(duration - 2.2, duration, t));

        if (step != prev_step) {
            prev_step = step;

            // 1. Driving 16th Microchip / Acid Arp
            if (!in_outro) {
                arp_hz = midi_to_hz((double)arp_notes[b8][s16]);
                arp_age = 0.0;
            }

            // 2. Modern Electronic Drums (snare buildup in bar 19, huge EDM drop on bar 4 & bar 20!)
            if (!in_outro) {
                if (in_intro) {
                    if (bar == 3 && (s16 % 2 == 0)) sd_snare(&dr, 0.14 + 0.025 * s16, 200.0, 0.9, 0.06, 1);
                } else if (in_break) {
                    // Half-time dramatic atmosphere + tension clap/snare roll in bar 19!
                    if (s16 == 0 && (bar == 16 || bar == 18)) sd_kick(&dr, 0.52, 42.0, 120.0, 0.22);
                    if (bar == 19) {
                        int roll = (s16 < 8) ? (s16 % 2 == 0) : 1;
                        if (roll) sd_snare(&dr, 0.16 + 0.028 * s16, 210.0, 0.95, 0.055, 1);
                    }
                } else {
                    if (s16 == 0 || s16 == 6 || s16 == 8 || (s16 == 14 && (bar % 2 == 1))) {
                        sd_kick(&dr, (s16 == 0 || s16 == 8) ? 0.54 : 0.40, 44.0, 138.0, 0.13);
                    }
                    if (s16 == 4 || s16 == 12) {
                        sd_snare(&dr, 0.52, 195.0, 1.0, 0.095, 1); // Wide EDM clap!
                    }
                    // Crisp trap/electronic hi-hat with 16th rolls at bar end!
                    if (s16 % 2 == 0 || (s16 >= 12 && (bar % 2 == 1))) {
                        sd_hat(&dr, (s16 == 14) ? 0.18 : 0.12, (s16 == 14) ? 0.075 : 0.018);
                    }
                    if ((bar == 4 || bar == 20) && s16 == 0) sd_crash(&dr, 0.36, 1.35);
                }
            }

            // 3. Deep Synthwave Reese/Sub Bass
            if (!in_outro && !in_break) {
                if (s16 % 2 == 0) {
                    int r = bass_root[b8];
                    double bv = in_intro ? 0.32 : 0.45;
                    mb_trig(&bass, (double)(r + ((s16 == 6 || s16 == 14) ? 12 : 0)), bv, 0.16,
                            210.0, in_intro ? 750.0 : 1650.0, 0.38, 0.02, 0.48, 0.72);
                }
            }

            // 4. Dual Lead: FM Glass Bell (Drop 1) + Wide Synthwave Lead (Drop 2)
            if (!in_intro && !in_break && !in_outro) {
                int ln = sw_lead[b8][s16];
                if (ln > 0) {
                    pv_trig(pv, RP_FM_GLASS, (double)ln, 0.30, 0.36, 0.05, -0.34);
                    if (in_drop2 || bar >= 8) {
                        pv_trig(pv, RP_SYNTHWAVE_LEAD, (double)ln, in_drop2 ? 0.32 : 0.24, 0.35, 0.18, 0.30);
                    }
                }
            }

            if (in_outro && !outro_done) {
                outro_done = 1;
                sd_crash(&dr, 0.32, 1.6);
                pv_trig(pv, RP_FM_GLASS, 75.0, 0.28, 2.2, 0.1, -0.30);
                pv_trig(pv, RP_FM_GLASS, 79.0, 0.26, 2.4, 0.1, 0.30);
                pv_trig(pv, RP_FM_GLASS, 82.0, 0.22, 2.6, 0.1, 0.0);
            }
        }

        double dL, dR, duck;
        sd_process(&dr, dt, &dL, &dR, &duck);
        double sidechain = 1.0 - 0.58 * clampd(duck, 0.0, 1.0); // Real EDM/Future-Bass pumping!

        // 7-Voice Lush Detuned Supersaw Chords through 4-Pole Moog Ladder Filter!
        double ssL = 0.0, ssR = 0.0;
        for (int n = 0; n < 4; n++) {
            double thz = midi_to_hz((double)(in_outro ? (n == 0 ? 51 : (n == 1 ? 55 : (n == 2 ? 58 : 62))) : ss_chords[b8][n]));
            ss_hz[n] += (thz - ss_hz[n]) * 0.0025;
            for (int u = 0; u < 7; u++) {
                double inc = ss_hz[n] * det7[u] * dt;
                ss_ph[n][u] += inc;
                if (ss_ph[n][u] >= 1.0) ss_ph[n][u] -= 1.0;
                double s = osc_blep_saw(ss_ph[n][u], inc) * 0.052;
                double pan = ((double)u - 3.0) * 0.31;
                ssL += s * (0.5 - 0.5 * pan);
                ssR += s * (0.5 + 0.5 * pan);
            }
        }
        double ss_cut = 3200.0;
        if (in_intro) ss_cut = 380.0 + 2800.0 * clampd(t / (4.0 * bar_sec), 0.0, 1.0);
        else if (in_break) ss_cut = 480.0 + 3800.0 * clampd((t - 16.0 * bar_sec) / (4.0 * bar_sec), 0.0, 1.0);
        else if (in_drop2) ss_cut = 4200.0 + 950.0 * sin(TWO_PI * 0.25 * t);
        else if (in_outro) ss_cut = 1600.0 * (1.0 - 0.6 * smoothstepd(duration - 4.4, duration, t));
        double ss_lvl = in_intro ? 0.68 : (in_break ? 0.85 : 1.42);
        ssL = moog_step(&ss_fltL, ssL, ss_cut, 0.24) * sidechain * ss_lvl;
        ssR = moog_step(&ss_fltR, ssR, ss_cut * 1.04, 0.24) * sidechain * ss_lvl;

        // Sweeping Resonant 16th Acid/Microchip Arp
        arp_age += dt;
        double ainc = arp_hz * dt;
        arp_ph += ainc; if (arp_ph >= 1.0) arp_ph -= 1.0;
        double aenv = clampd(arp_age / 0.003, 0.0, 1.0) * exp(-arp_age / 0.095);
        double acut = 850.0 + 3200.0 * exp(-arp_age / 0.065) + 1200.0 * (0.5 + 0.5 * sin(TWO_PI * 0.12 * t));
        double asig = moog_step(&arp_flt, osc_blep_pulse(arp_ph, ainc, 0.30) * aenv, acut, 0.52) * (in_outro ? 0.0 : 0.48);
        double apan = sin(t * 2.8) * 0.56;
        double arpL = asig * sqrt(0.5 * (1.0 - apan));
        double arpR = asig * sqrt(0.5 * (1.0 + apan));

        // White-noise uplifter sweep before Drop 1 (bar 3) and Drop 2 (bar 18-19)!
        double riser = 0.0;
        if (bar == 3) {
            double u = (t - 3.0 * bar_sec) / bar_sec;
            riser = svf_step(&riser_bp, rand_bipolar(), 450.0 + 5200.0 * u * u, 2.5, 1) * (u * u * 0.28);
        } else if (bar == 18 || bar == 19) {
            double u = (t - 18.0 * bar_sec) / (2.0 * bar_sec);
            riser = svf_step(&riser_bp, rand_bipolar(), 350.0 + 6000.0 * u * u, 2.8, 1) * (u * u * 0.32);
        }

        double pL, pR;
        pv_pool_process(pv, dt, t, &pL, &pR);
        double bsig = mb_step(&bass, dt) * (0.55 + 0.45 * sidechain);

        float delL, delR, rL, rR;
        delay_process(&del, (float)(pL + arpL * 0.5), (float)(pR + arpR * 0.5), &delL, &delR);
        double hpL = svf_step(&rev_hpL, ssL * 0.48 + pL * 0.65 + delL * 0.40 + dL * 0.14, 220.0, 0.75, 2);
        double hpR = svf_step(&rev_hpR, ssR * 0.48 + pR * 0.65 + delR * 0.40 + dR * 0.14, 220.0, 0.75, 2);
        reverb_process(&rev, (float)hpL, (float)hpR, &rL, &rR);

        outL[i] = (float)((dL + bsig + ssL + arpL + pL * 0.92 + delL * 0.30 + rL * 0.40 + riser) * master_env);
        outR[i] = (float)((dR + bsig + ssR + arpR + pR * 0.92 + delR * 0.30 + rR * 0.40 + riser) * master_env);
    }
    delay_free(&del);
    reverb_free(&rev);
}

// ===========================================================================
// TRACK 5 (79s): "Cinematic Hybrid Orchestral Anthem" — G Major -> A Major (+2!) · 108 BPM
// Karplus-Strong Concert Harp + Concert Piano + Lush Bowed String Ensemble +
// Deep Orchestral Timpani & Marching Snare + Heroic French Horn + KEY CHANGE FINALE!
// ===========================================================================
static void render_track_5_cinematic(float *outL, float *outR, size_t nframes, double duration) {
    const double bpm = 108.0;
    const double spb = 60.0 / bpm;
    const double s16_sec = spb * 0.25;
    const double bar_sec = spb * 4.0;

    // Sweeping cinematic 8-bar anthem in G Major (modulates +2 semitones to A Major at bar 24!!):
    // Gmaj9 | D/F# | Em9 | Cmaj9 | Am9 | G/B | Cmaj9 | Dsus4->D
    static const int str_chords[8][4] = {
        { 43, 55, 59, 66 }, // Gmaj7 (cello G2, viola G3, vln2 B3, vln1 F#4)
        { 42, 54, 57, 62 }, // D/F#
        { 40, 52, 59, 67 }, // Em9
        { 48, 55, 60, 64 }, // Cmaj7
        { 45, 52, 60, 64 }, // Am9
        { 47, 55, 62, 67 }, // G/B
        { 48, 55, 64, 71 }, // Cmaj9
        { 50, 57, 62, 66 }, // D
    };
    // Cascading Concert Harp 8th-note arpeggio (2 notes per beat = lush orchestral sweep!)
    static const int harp_arp[8][8] = {
        { 55, 59, 62, 66, 67, 71, 74, 71 },
        { 54, 57, 62, 66, 69, 74, 69, 66 },
        { 52, 55, 59, 64, 67, 71, 67, 64 },
        { 48, 55, 60, 64, 67, 71, 72, 67 },
        { 57, 60, 64, 67, 72, 76, 72, 64 },
        { 55, 59, 62, 67, 71, 74, 71, 67 },
        { 60, 64, 67, 71, 72, 76, 79, 76 },
        { 62, 66, 69, 74, 76, 74, 69, 66 },
    };
    // Heroic French Horn & Violin Anthem Melody (soars +2 semitones in the finale!)
    static const int anthem_mel[8][16] = {
        { 74, 0, 0, 0, 79, 0, 81, 0, 83, 0, 0, 0, 79, 0, 74, 0 },
        { 78, 0, 0, 0, 81, 0, 0,  0, 78, 0, 0, 0, 74, 0, 0,  0 },
        { 71, 0, 0, 0, 74, 0, 76, 0, 79, 0, 0, 0, 78, 0, 76, 0 },
        { 76, 0, 0, 0, 79, 0, 0,  0, 76, 0, 74, 0, 72, 0, 0,  0 },
        { 72, 0, 0, 0, 76, 0, 79, 0, 81, 0, 0, 0, 79, 0, 76, 0 },
        { 74, 0, 0, 0, 79, 0, 83, 0, 81, 0, 0, 0, 79, 0, 0,  0 },
        { 79, 0, 0, 0, 83, 0, 86, 0, 84, 0, 83, 0, 79, 0, 76, 0 },
        { 81, 0, 0, 0, 78, 0, 0,  0, 74, 0, 0, 0, 0,  0, 0,  0 },
    };

    KsString harp[KS_MAX_VOICES]; memset(harp, 0, sizeof(harp));
    PolyVoice pv[POLY_MAX]; memset(pv, 0, sizeof(pv));
    StudioDrums dr; memset(&dr, 0, sizeof(dr));
    StereoReverb rev; reverb_init(&rev, 0.87f, 0.32f);
    PingPongDelay del; delay_init(&del, (int)(SAMPLE_RATE * s16_sec * 3.0), (int)(SAMPLE_RATE * spb), 0.34f);
    SvfFilter rev_hpL = {0}, rev_hpR = {0};

    int prev_step = -1;
    int outro_done = 0;

    for (size_t i = 0; i < nframes; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;
        int bar = (int)floor(t / bar_sec);
        int b8 = bar % 8;
        int step = (int)floor(t / s16_sec);
        int s16 = step % 16;

        // Epic 4-Act Orchestral Arc + Key Change Modulation (+2 semitones G->A at bar 24!)
        int act_intimate = (bar < 4);
        int act_build    = (bar >= 4 && bar < 12);
        int act_soar     = (bar >= 12 && bar < 24);
        int act_finale   = (bar >= 24 && t < duration - 8.5);
        int in_outro     = (t >= duration - 8.5);
        int key_mod      = (bar >= 24) ? 2 : 0; // Dramatic modulation to A Major!!

        double master_env = smoothstepd(0.0, 0.7, t) * (1.0 - smoothstepd(duration - 3.2, duration, t));

        if (step != prev_step) {
            prev_step = step;

            // 1. Concert Harp Cascading 8th-Note Arpeggios
            if (!in_outro && (s16 % 2 == 0)) {
                int hnote = harp_arp[b8][s16 / 2] + key_mod;
                double pan = -0.42 + 0.12 * (s16 / 2);
                ks_pluck(harp, (double)hnote, act_intimate ? 0.42 : 0.32, 0.9978, 0.42, 0.22, pan, 2.2);
            }

            // 2. Lush Bowed String Ensemble (Chords + Voice-Leading!)
            if (!in_outro && s16 == 0) {
                double sv = act_intimate ? 0.16 : (act_finale ? 0.27 : 0.22);
                for (int n = 0; n < 4; n++) {
                    double pan = (n == 0) ? 0.32 : ((n == 3) ? -0.35 : -0.10 + 0.20 * n);
                    pv_trig(pv, RP_BOWED_STRING, (double)(str_chords[b8][n] + key_mod), sv, 0.85, bar_sec * 0.92, pan);
                }
            }

            // 3. Concert Grand Piano Resonant Bass & Rhythmic Pulse (enters bar 4!)
            if (!in_outro && !act_intimate) {
                if (s16 == 0 || s16 == 6 || s16 == 10) {
                    int root = str_chords[b8][0] + key_mod;
                    pv_trig(pv, RP_CONCERT_PIANO, (double)root, 0.34, 1.25, 0.1, -0.18);
                    pv_trig(pv, RP_CONCERT_PIANO, (double)(root + 12), 0.22, 1.05, 0.1, 0.18);
                }
                if ((act_soar || act_finale) && (s16 == 4 || s16 == 12)) {
                    for (int n = 1; n < 4; n++) {
                        pv_trig(pv, RP_CONCERT_PIANO, (double)(str_chords[b8][n] + key_mod), 0.14, 0.65, 0.05, -0.25 + 0.25 * n);
                    }
                }
            }

            // 4. Epic Orchestral Percussion (Timpani Booms + Marching Snare + Cymbals!)
            if (!in_outro && !act_intimate) {
                // Deep orchestral timpani tuned to chord root!
                if (s16 == 0 || (s16 == 10 && (act_soar || act_finale))) {
                    double timp_hz = midi_to_hz((double)(str_chords[b8][0] + key_mod));
                    sd_perc(&dr, act_finale ? 0.62 : 0.48, timp_hz, 0.42, -0.22);
                }
                if (act_soar || act_finale) {
                    if (s16 == 0 || s16 == 8) sd_kick(&dr, 0.46, 42.0, 95.0, 0.16);
                    // Crisp cinematic marching snare cadence!
                    if (s16 == 4 || s16 == 12) sd_snare(&dr, 0.34, 185.0, 0.88, 0.10, 0);
                    if (s16 == 11 || s16 == 14 || s16 == 15) sd_snare(&dr, 0.14, 185.0, 0.80, 0.06, 0);
                    sd_shaker(&dr, (s16 % 2 == 0) ? 0.10 : 0.055, (s16 % 4 == 0) ? -0.40 : 0.40);
                }
                // Huge timpani roll into the +2 key-change modulation at bar 24!
                if (bar == 23 && s16 >= 8) {
                    double timp_hz = midi_to_hz((double)(50 + 2)); // Dominant E into A Major!
                    sd_perc(&dr, 0.25 + 0.045 * (s16 - 8), timp_hz, 0.22, 0.0);
                }
                if ((bar == 12 || bar == 24) && s16 == 0) sd_crash(&dr, 0.42, 1.85);
            }

            // 5. Heroic French Horn Anthem + Soaring Violin Octave Double in Finale!
            if (!in_outro && (act_build || act_soar || act_finale)) {
                int mn = anthem_mel[b8][s16];
                if (mn > 0) {
                    int note = mn + key_mod;
                    pv_trig(pv, RP_FRENCH_HORN, (double)(note - 12), act_finale ? 0.36 : 0.28, 0.42, 0.45, 0.14);
                    if (act_soar || act_finale) {
                        pv_trig(pv, RP_BOWED_STRING, (double)note, act_finale ? 0.28 : 0.20, 0.48, 0.42, -0.18);
                    }
                }
            }

            // 6. Grand Glowing A-Major Orchestral Resolution Finale!
            if (in_outro && !outro_done) {
                outro_done = 1;
                sd_crash(&dr, 0.38, 2.1);
                sd_perc(&dr, 0.58, midi_to_hz(45.0), 0.85, 0.0); // Deep A2 timpani boom!
                static const int final_chord[5] = { 45, 52, 57, 61, 64 }; // Lush A Major!
                for (int n = 0; n < 5; n++) {
                    pv_trig(pv, RP_BOWED_STRING, (double)final_chord[n], 0.24, 3.2, 3.6, -0.45 + 0.22 * n);
                    pv_trig(pv, RP_CONCERT_PIANO, (double)(final_chord[n] + 12), 0.20, 3.5, 0.2, 0.35 - 0.16 * n);
                }
                pv_trig(pv, RP_FRENCH_HORN, 69.0, 0.28, 2.8, 2.4, 0.0);
                ks_pluck(harp, 81.0, 0.40, 0.9985, 0.45, 0.20, 0.25, 4.5);
            }
        }

        double hL, hR, pL, pR, dL, dR, duck;
        ks_pool_process(harp, dt, &hL, &hR);
        pv_pool_process(pv, dt, t, &pL, &pR);
        sd_process(&dr, dt, &dL, &dR, &duck);

        float delL, delR, rL, rR;
        delay_process(&del, (float)(hL * 0.45), (float)(hR * 0.45), &delL, &delR);
        double hpL = svf_step(&rev_hpL, hL * 0.55 + pL * 0.72 + dL * 0.30, 180.0, 0.75, 2);
        double hpR = svf_step(&rev_hpR, hR * 0.55 + pR * 0.72 + dR * 0.30, 180.0, 0.75, 2);
        reverb_process(&rev, (float)hpL, (float)hpR, &rL, &rR);

        outL[i] = (float)((dL + hL * 0.95 + pL * 0.98 + delL * 0.24 + rL * 0.52) * master_env);
        outR[i] = (float)((dR + hR * 0.95 + pR * 0.98 + delR * 0.24 + rR * 0.52) * master_env);
    }
    delay_free(&del);
    reverb_free(&rev);
}

#endif // MUSIC_TRACKS_H
