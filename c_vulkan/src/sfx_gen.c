/*
 * Pure C11 Procedural Foley & Sci-Fi Sound Effects Synthesizer
 * Zero external audio libraries — standard C11 + <math.h> only.
 *
 * Frame-accurately synchronized to the 16-beat (120.0s, 7.5s/beat)
 * "How Electricity Works" C11 + Vulkan video:
 *   - Beat 1  (0.0s):  Orbital laser-saber hum & Doppler swishes
 *   - Beat 2  (7.5s):  Bumping glass/ceramic marble collisions (free electrons)
 *   - Beat 3  (15.0s): Power-up swell + fast sci-fi spaceship electron stream
 *   - Beat 4  (22.5s): Spaceship stream + warm crackling incandescent fire
 *   - Beat 5  (30.0s): Dual-speed sci-fi stream (1.5V vs 3.0V turbo)
 *   - Beat 6  (37.5s): Dense crowding marble collisions + resistor heat sizzle
 *   - Beat 7  (45.0s): Smooth conductor flow vs muted locked-insulator taps
 *   - Beat 8  (52.5s): Mechanical knife switch CLACK open -> power-down silence -> CLACK close
 *   - Beat 9  (60.0s): Series bulb POP/ZAP at 63.6s -> instant blackout silence
 *   - Beat 10 (67.5s): Parallel bulb POP/ZAP at 71.0s -> flow & glow keep going!
 *   - Beat 11 (75.0s): Wire drop CLANK + frantic short-circuit arcs & roaring heat
 *   - Beat 12 (82.5s): Steady unbroken DC spaceship glide
 *   - Beat 13 (90.0s): Rhythmic back-and-forth AC oscillating whoosh + 60Hz hum
 *   - Beat 14 (97.5s): Spinning N/S magnet electromagnetic turbine whir
 *   - Beat 15 (105.0s): Wind turbine blade swish + HV crackle + warm home-lit chime
 *   - Beat 16 (112.5s): Subtle orbital hum + 3 staggered glass UI card chimes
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

static uint32_t g_rng = 0x9E3779B9u;
static inline double rand_uni(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return (double)g_rng / 4294967296.0;
}
static inline double rand_bi(void) {
    return rand_uni() * 2.0 - 1.0;
}

// ---------------------------------------------------------------------------
// 2-Pole State-Variable Filter (0=LP, 1=BP, 2=HP)
// ---------------------------------------------------------------------------
typedef struct { double lp, bp; } Svf;

static inline double svf_run(Svf *f, double in, double fc, double q, int mode) {
    fc = clampd(fc, 30.0, SAMPLE_RATE * 0.24);
    double g = 2.0 * sin(M_PI * fc / SAMPLE_RATE);
    double damp = 1.0 / clampd(q, 0.5, 10.0);
    double hp = in - f->lp - damp * f->bp;
    f->bp += g * hp;
    f->lp += g * f->bp;
    if (mode == 0) return f->lp;
    if (mode == 1) return f->bp;
    return hp;
}

// ---------------------------------------------------------------------------
// Compact Stereo Reverb (Spatializes Foley & Sci-Fi Effects Naturally!)
// ---------------------------------------------------------------------------
#define N_COMB 4
#define N_AP 2
typedef struct { float *b; int n, i; float lp, fb, d; } Comb;
typedef struct { float *b; int n, i; float fb; } Allp;
typedef struct { Comb cL[N_COMB], cR[N_COMB]; Allp aL[N_AP], aR[N_AP]; } Reverb;

static void rev_init(Reverb *r) {
    const int cl[N_COMB] = { 1301, 1499, 1697, 1889 };
    const int cr[N_COMB] = { 1327, 1531, 1733, 1931 };
    const int al[N_AP]   = { 277, 97 };
    const int ar[N_AP]   = { 307, 113 };
    for (int k = 0; k < N_COMB; k++) {
        r->cL[k] = (Comb){ (float *)calloc((size_t)cl[k], sizeof(float)), cl[k], 0, 0, 0.72f, 0.40f };
        r->cR[k] = (Comb){ (float *)calloc((size_t)cr[k], sizeof(float)), cr[k], 0, 0, 0.72f, 0.40f };
    }
    for (int k = 0; k < N_AP; k++) {
        r->aL[k] = (Allp){ (float *)calloc((size_t)al[k], sizeof(float)), al[k], 0, 0.5f };
        r->aR[k] = (Allp){ (float *)calloc((size_t)ar[k], sizeof(float)), ar[k], 0, 0.5f };
    }
}

static void rev_free(Reverb *r) {
    for (int k = 0; k < N_COMB; k++) { free(r->cL[k].b); free(r->cR[k].b); }
    for (int k = 0; k < N_AP; k++)   { free(r->aL[k].b); free(r->aR[k].b); }
}

static inline float comb_step(Comb *c, float in) {
    float o = c->b[c->i];
    c->lp = o * (1.0f - c->d) + c->lp * c->d;
    c->b[c->i] = in + c->lp * c->fb;
    if (++c->i >= c->n) c->i = 0;
    return o;
}

static inline float allp_step(Allp *a, float in) {
    float bo = a->b[a->i];
    float o = -in + bo;
    a->b[a->i] = in + bo * a->fb;
    if (++a->i >= a->n) a->i = 0;
    return o;
}

static inline void rev_run(Reverb *r, float inL, float inR, float *oL, float *oR) {
    float m = (inL + inR) * 0.35f;
    float sL = 0, sR = 0;
    for (int k = 0; k < N_COMB; k++) {
        sL += comb_step(&r->cL[k], m + inL * 0.15f);
        sR += comb_step(&r->cR[k], m + inR * 0.15f);
    }
    for (int k = 0; k < N_AP; k++) {
        sL = allp_step(&r->aL[k], sL);
        sR = allp_step(&r->aR[k], sR);
    }
    *oL = sL * 0.24f;
    *oR = sR * 0.24f;
}

// ---------------------------------------------------------------------------
// Transient Event Pool (Marble Clacks, Fire Crackles, Sparks, Switch Clacks,
// Glass Bulb Pops, Power-Up/Down Sweeps, UI Glass Chimes)
// ---------------------------------------------------------------------------
#define MAX_EVENTS 64

typedef enum {
    EV_NONE = 0,
    EV_MARBLE,      // Crisp colliding ceramic/glass ball clack-clink!
    EV_FIRE_CRACK,  // Crisp organic fire ember snap/pop!
    EV_SPARK_ZAP,   // High-voltage electric arc crackle-zap!
    EV_SWITCH_CLACK,// Mechanical brass knife-switch snap!
    EV_BULB_POP,    // Filament burn-out pop + glass ping!
    EV_POWER_SWEEP, // Sci-fi power-up or power-down pitch sweep!
    EV_UI_CHIME,    // Subtle crystalline UI pop-chime (transitions & recap cards)!
    EV_LOCKED_TAP,  // Muted dull rubber/insulator tap!
} EventType;

typedef struct {
    EventType type;
    double age, dur;
    double f1, f2, f3;
    double ph1, ph2, ph3;
    double amp, pan;
    Svf filt;
} SfxEvent;

static SfxEvent *alloc_ev(SfxEvent *pool) {
    int slot = 0;
    double oldest = -1.0;
    for (int i = 0; i < MAX_EVENTS; i++) {
        if (pool[i].type == EV_NONE) { slot = i; break; }
        if (pool[i].age > oldest) { oldest = pool[i].age; slot = i; }
    }
    memset(&pool[slot], 0, sizeof(SfxEvent));
    return &pool[slot];
}

static void spawn_marble(SfxEvent *pool, double amp, double pan, double pitch_mul) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_MARBLE;
    e->dur = 0.09;
    // Modal frequencies of colliding glass/billiard spheres (inharmonic clack!)
    e->f1 = 1650.0 * pitch_mul;
    e->f2 = 2890.0 * pitch_mul;
    e->f3 = 4420.0 * pitch_mul;
    e->amp = amp;
    e->pan = pan;
}

static void spawn_fire_crackle(SfxEvent *pool, double amp, double pan) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_FIRE_CRACK;
    e->dur = 0.018 + rand_uni() * 0.020;
    e->f1 = 1600.0 + rand_uni() * 3600.0;
    e->amp = amp;
    e->pan = pan;
}

static void spawn_spark_zap(SfxEvent *pool, double amp, double pan, double dur) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_SPARK_ZAP;
    e->dur = dur;
    e->f1 = 120.0 + rand_uni() * 220.0; // Buzzing arc rate
    e->f2 = 2400.0 + rand_uni() * 2600.0;
    e->amp = amp;
    e->pan = pan;
}

static void spawn_switch_clack(SfxEvent *pool, double amp, int closing) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_SWITCH_CLACK;
    e->dur = 0.14;
    e->f1 = closing ? 420.0 : 340.0;
    e->f2 = closing ? 1850.0 : 1450.0;
    e->f3 = closing ? 3900.0 : 3100.0;
    e->amp = amp;
    e->pan = 0.0;
}

static void spawn_bulb_pop(SfxEvent *pool, double amp, double pan) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_BULB_POP;
    e->dur = 0.35;
    e->f1 = 180.0;  // Hollow bulb thump
    e->f2 = 2480.0; // Delicate glass ring
    e->f3 = 4120.0; // Filament snap ping
    e->amp = amp;
    e->pan = pan;
}

static void spawn_power_sweep(SfxEvent *pool, double f_start, double f_end, double dur, double amp) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_POWER_SWEEP;
    e->dur = dur;
    e->f1 = f_start;
    e->f2 = f_end;
    e->amp = amp;
    e->pan = 0.0;
}

static void spawn_ui_chime(SfxEvent *pool, double hz, double amp, double pan) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_UI_CHIME;
    e->dur = 0.65;
    e->f1 = hz;
    e->f2 = hz * 2.0;
    e->amp = amp;
    e->pan = pan;
}

static void spawn_locked_tap(SfxEvent *pool, double amp, double pan) {
    SfxEvent *e = alloc_ev(pool);
    e->type = EV_LOCKED_TAP;
    e->dur = 0.045;
    e->f1 = 260.0 + rand_uni() * 90.0;
    e->amp = amp;
    e->pan = pan;
}

static inline void eval_events(SfxEvent *pool, double dt, double *oL, double *oR) {
    double sL = 0.0, sR = 0.0;
    for (int i = 0; i < MAX_EVENTS; i++) {
        SfxEvent *e = &pool[i];
        if (e->type == EV_NONE) continue;
        e->age += dt;
        if (e->age >= e->dur) { e->type = EV_NONE; continue; }

        double sig = 0.0;
        switch (e->type) {
            case EV_MARBLE: {
                // Sharp 1ms contact click + 3 decaying modal ball resonances
                double imp = exp(-e->age / 0.0012) * rand_bi() * 0.45;
                e->ph1 += TWO_PI * e->f1 * dt;
                e->ph2 += TWO_PI * e->f2 * dt;
                e->ph3 += TWO_PI * e->f3 * dt;
                double m1 = sin(e->ph1) * exp(-e->age / 0.016) * 0.55;
                double m2 = sin(e->ph2) * exp(-e->age / 0.011) * 0.35;
                double m3 = sin(e->ph3) * exp(-e->age / 0.007) * 0.22;
                sig = (imp + m1 + m2 + m3) * e->amp;
                break;
            }
            case EV_FIRE_CRACK: {
                double env = clampd(e->age / 0.0005, 0.0, 1.0) * exp(-e->age / (e->dur * 0.28));
                double n = svf_run(&e->filt, rand_bi(), e->f1, 2.2, 1);
                sig = n * env * e->amp;
                break;
            }
            case EV_SPARK_ZAP: {
                double env = clampd(e->age / 0.002, 0.0, 1.0) * exp(-e->age / (e->dur * 0.42));
                e->ph1 += TWO_PI * e->f1 * dt;
                double buzz = (sin(e->ph1) > 0.0 ? 1.0 : -1.0) * 0.35 + rand_bi() * 0.85;
                double arc = svf_run(&e->filt, buzz, e->f2 + 1200.0 * sin(e->ph1), 2.0, 1);
                sig = arc * env * e->amp;
                break;
            }
            case EV_SWITCH_CLACK: {
                // Crisp brass toggle snap: mechanical thud + metallic spring ring
                double thud = exp(-e->age / 0.008) * sin(e->ph1) * 0.65;
                double click = exp(-e->age / 0.0025) * rand_bi() * 0.75;
                double ring = (sin(e->ph2) * exp(-e->age / 0.022) * 0.42 + sin(e->ph3) * exp(-e->age / 0.014) * 0.25);
                e->ph1 += TWO_PI * (e->f1 * exp(-e->age * 18.0) + 90.0) * dt;
                e->ph2 += TWO_PI * e->f2 * dt;
                e->ph3 += TWO_PI * e->f3 * dt;
                sig = (thud + click + ring) * e->amp;
                break;
            }
            case EV_BULB_POP: {
                // Sudden glass filament snap + subtle hollow pop + fragile glass tinkle
                double pop = sin(e->ph1) * exp(-e->age / 0.018) * 0.75;
                double zap = svf_run(&e->filt, rand_bi(), 3400.0, 1.6, 1) * exp(-e->age / 0.012) * 0.85;
                double ring = sin(e->ph2) * exp(-e->age / 0.085) * 0.30 + sin(e->ph3) * exp(-e->age / 0.055) * 0.22;
                e->ph1 += TWO_PI * (e->f1 * exp(-e->age * 22.0) + 60.0) * dt;
                e->ph2 += TWO_PI * e->f2 * dt;
                e->ph3 += TWO_PI * e->f3 * dt;
                sig = (pop + zap + ring) * e->amp;
                break;
            }
            case EV_POWER_SWEEP: {
                double u = e->age / e->dur;
                double hz = e->f1 * pow(e->f2 / e->f1, u);
                double env = sin(u * M_PI);
                e->ph1 += TWO_PI * hz * dt;
                e->ph2 += TWO_PI * (hz * 1.5) * dt;
                double raw = sin(e->ph1) * 0.65 + sin(e->ph2) * 0.30 + rand_bi() * 0.08;
                sig = svf_run(&e->filt, raw, hz * 3.2, 1.4, 0) * env * e->amp;
                break;
            }
            case EV_UI_CHIME: {
                double atk = clampd(e->age / 0.008, 0.0, 1.0);
                double env = atk * exp(-e->age / 0.16);
                e->ph1 += TWO_PI * e->f1 * dt;
                e->ph2 += TWO_PI * e->f2 * dt;
                sig = (sin(e->ph1) * 0.78 + sin(e->ph2) * 0.22 * exp(-e->age / 0.08)) * env * e->amp;
                break;
            }
            case EV_LOCKED_TAP: {
                double env = exp(-e->age / 0.009);
                e->ph1 += TWO_PI * (e->f1 * exp(-e->age * 35.0) + 70.0) * dt;
                sig = sin(e->ph1) * env * e->amp;
                break;
            }
            default: break;
        }

        double gL = sqrt(0.5 * (1.0 - clampd(e->pan, -1.0, 1.0)));
        double gR = sqrt(0.5 * (1.0 + clampd(e->pan, -1.0, 1.0)));
        sL += sig * gL;
        sR += sig * gR;
    }
    *oL = sL;
    *oR = sR;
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
// Main Frame-Synced SFX Timeline Engine (120.0s, 16 Beats × 7.5s)
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    const char *out_path = "/tmp/electricity_sfx.wav";
    double duration = 120.0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = atof(argv[++i]);
    }

    size_t total = (size_t)llround(duration * SAMPLE_RATE);
    float *outL = (float *)calloc(total, sizeof(float));
    float *outR = (float *)calloc(total, sizeof(float));
    if (!outL || !outR) { fprintf(stderr, "OOM\n"); return 1; }

    SfxEvent pool[MAX_EVENTS];
    memset(pool, 0, sizeof(pool));

    Reverb rev;
    rev_init(&rev);

    // Continuous DSP oscillator & filter states
    double saber_ph1 = 0, saber_ph2 = 0, saber_ph3 = 0;
    Svf saber_bp = {0};

    double ship_ph1 = 0, ship_ph2 = 0, ship_ph3 = 0;
    Svf ship_bp_l = {0}, ship_bp_r = {0};

    Svf fire_roar_bp = {0}, fire_hiss_bp = {0};
    double fire_turb = 0.0;

    double ac_hum_ph = 0, mag_ph1 = 0, mag_ph2 = 0;
    Svf wind_bp = {0}, hv_bp = {0};

    double dc_l = 0, dc_r = 0, rev_hp_l = 0, rev_hp_r = 0;

    // One-shot trigger flags (exact visual cue alignment!)
    int prev_beat = -1;
    int trig_batt_on = 0, trig_sw_open = 0, trig_sw_close = 0;
    int trig_ser_pop = 0, trig_par_pop = 0;
    int trig_sh_drop = 0, trig_sh_short = 0;
    int trig_home_lit = 0;
    int trig_recap[3] = {0, 0, 0};

    double next_marble_t = 7.7;
    double next_crackle_t = 21.5;
    double next_spark_t = 77.5;
    double next_locked_t = 45.3;

    const double beat_dur = duration / 16.0; // 7.5s per beat!

    for (size_t i = 0; i < total; i++) {
        double t = (double)i / SAMPLE_RATE;
        double dt = 1.0 / SAMPLE_RATE;

        int b = (int)floor(t / beat_dur);
        if (b < 0) b = 0;
        if (b > 15) b = 15;
        double lt = t - b * beat_dur;

        // Subtle scene-change soft UI micro-chime on beat boundaries
        if (b != prev_beat) {
            prev_beat = b;
            if (b > 0 && b < 15) {
                spawn_ui_chime(pool, 587.33 * (1.0 + (b % 3) * 0.12), 0.075, 0.0);
            }
        }

        // Exact One-Shot Cue Triggers (matched to scene.c / scenes_ch3_5.c!)
        if (!trig_batt_on && t >= 16.55) { // Beat 3 battery turns ON!
            trig_batt_on = 1;
            spawn_switch_clack(pool, 0.30, 1);
            spawn_power_sweep(pool, 95.0, 340.0, 0.85, 0.28);
        }
        if (!trig_sw_open && t >= 52.5 + 2.35) { // Beat 8 knife switch flips OPEN!
            trig_sw_open = 1;
            spawn_switch_clack(pool, 0.62, 0);
            spawn_power_sweep(pool, 330.0, 68.0, 0.42, 0.26);
        }
        if (!trig_sw_close && t >= 52.5 + 5.35) { // Beat 8 knife switch snaps CLOSED!
            trig_sw_close = 1;
            spawn_switch_clack(pool, 0.65, 1);
            spawn_power_sweep(pool, 85.0, 330.0, 0.45, 0.24);
        }
        if (!trig_ser_pop && t >= 60.0 + 3.60) { // Beat 9 Series Bulb 1 breaks!
            trig_ser_pop = 1;
            spawn_bulb_pop(pool, 0.72, 0.05);
            spawn_power_sweep(pool, 290.0, 65.0, 0.38, 0.22);
        }
        if (!trig_par_pop && t >= 67.5 + 3.50) { // Beat 10 Parallel Lane 1 breaks!
            trig_par_pop = 1;
            spawn_bulb_pop(pool, 0.68, 0.15);
        }
        if (!trig_sh_drop && t >= 75.0 + 1.85) { // Beat 11 Short-circuit wire drops!
            trig_sh_drop = 1;
            spawn_switch_clack(pool, 0.55, 1);
        }
        if (!trig_sh_short && t >= 75.0 + 2.45) { // Beat 11 Short-circuit surge!
            trig_sh_short = 1;
            spawn_spark_zap(pool, 0.72, -0.1, 0.22);
            spawn_power_sweep(pool, 180.0, 640.0, 0.55, 0.28);
        }
        if (!trig_home_lit && t >= 105.0 + 1.25) { // Beat 15 House windows light up!
            trig_home_lit = 1;
            spawn_ui_chime(pool, 587.33, 0.24, 0.45);
            spawn_ui_chime(pool, 880.00, 0.20, 0.55);
        }
        if (b == 15) { // Beat 16 Staggered V / A / Ω summary cards!
            const double card_t[3] = { 0.38, 1.13, 1.88 };
            const double card_hz[3] = { 587.33, 739.99, 880.00 }; // D5, F#5, A5 warm triad!
            for (int c = 0; c < 3; c++) {
                if (!trig_recap[c] && lt >= card_t[c]) {
                    trig_recap[c] = 1;
                    spawn_ui_chime(pool, card_hz[c], 0.28, (c - 1) * 0.22);
                }
            }
        }

        // Compute Continuous Bed Levels for Current Beat (silky smooth crossfades!)
        double b_fade = smoothstepd(0.0, 0.35, lt) * (b < 15 ? (1.0 - smoothstepd(beat_dur - 0.35, beat_dur, lt)) : (1.0 - smoothstepd(beat_dur - 1.8, beat_dur, lt)));

        double saber_lvl = 0.0;
        double ship_lvl = 0.0, ship_speed = 1.0, ship_pan = 0.0;
        double fire_lvl = 0.0;
        double mag_lvl = 0.0;
        double ac_lvl = 0.0;
        double grid_lvl = 0.0;

        if (b == 0) {
            // Beat 1: Rotating Electrons -> Laser Saber Orbital Hum & Whoosh!
            saber_lvl = 0.78 * b_fade;
        } else if (b == 1) {
            // Beat 2: Free Electrons -> Bumping Glass/Ceramic Marbles!
            if (t >= next_marble_t && lt < beat_dur - 0.3) {
                next_marble_t = t + 0.065 + rand_uni() * 0.14;
                spawn_marble(pool, 0.26 + rand_uni() * 0.32, rand_bi() * 0.82, 0.82 + rand_uni() * 0.42);
            }
            saber_lvl = 0.18 * b_fade; // Subtle atomic orbital ambience
        } else if (b == 2) {
            // Beat 3: Add Battery -> Fast Sci-Fi Spaceship Stream!
            double p_on = smoothstepd(1.55, 2.6, lt);
            ship_lvl = p_on * 0.68 * (1.0 - smoothstepd(beat_dur - 0.3, beat_dur, lt));
            ship_speed = 0.85 + 0.35 * p_on;
            if (lt < 1.5 && t >= next_marble_t) {
                next_marble_t = t + 0.14 + rand_uni() * 0.18;
                spawn_marble(pool, 0.22, rand_bi() * 0.6, 0.9 + rand_uni() * 0.3);
            }
        } else if (b == 3) {
            // Beat 4: Powering Light Bulb -> Sci-Fi Stream + Crackling Fire!
            double heat = smoothstepd(0.0, 2.2, lt);
            ship_lvl = 0.40 * b_fade;
            ship_speed = 1.15;
            fire_lvl = heat * 0.98 * b_fade;
        } else if (b == 4) {
            // Beat 5: Voltage vs Current (1.5V + 3.0V Turbo Spaceship!)
            ship_lvl = 0.72 * b_fade;
            ship_speed = 1.65;
            fire_lvl = 0.58 * b_fade;
        } else if (b == 5) {
            // Beat 6: Resistance Bottleneck -> Rapid Marble Collisions + Sizzling Heat!
            if (t >= next_marble_t && lt < beat_dur - 0.3) {
                next_marble_t = t + 0.042 + rand_uni() * 0.072; // Crowded dense clacks!
                spawn_marble(pool, 0.24 + rand_uni() * 0.28, rand_bi() * 0.35, 0.75 + rand_uni() * 0.50);
            }
            ship_lvl = 0.26 * b_fade;
            ship_speed = 0.75;
            fire_lvl = 0.76 * b_fade; // Hot ceramic resistor sizzle!
        } else if (b == 6) {
            // Beat 7: Conductors (smooth sci-fi glide) vs Insulators (dull locked rubber taps)
            ship_lvl = 0.54 * b_fade;
            ship_speed = 1.25;
            ship_pan = -0.35;
            if (t >= next_locked_t && lt < beat_dur - 0.3) {
                next_locked_t = t + 0.13 + rand_uni() * 0.16;
                spawn_locked_tap(pool, 0.30 + rand_uni() * 0.18, 0.35 + rand_bi() * 0.35);
            }
        } else if (b == 7) {
            // Beat 8: Switch Open -> TOTAL SILENCE -> Switch Closed!
            double closed = 1.0 - smoothstepd(2.35, 2.75, lt) * (1.0 - smoothstepd(5.35, 5.75, lt));
            ship_lvl = closed * 0.56 * b_fade;
            ship_speed = 1.15;
            fire_lvl = closed * 0.60 * b_fade;
        } else if (b == 8) {
            // Beat 9: Series Circuit -> Breaks at 3.6s -> Silent!
            double alive = (lt < 3.6) ? 1.0 : 0.0;
            ship_lvl = alive * 0.50 * b_fade;
            ship_speed = 1.0;
            fire_lvl = alive * 0.48 * b_fade;
        } else if (b == 9) {
            // Beat 10: Parallel Circuit -> Lane 1 breaks at 3.5s, Lane 2 keeps flowing!
            ship_lvl = (lt < 3.5 ? 0.60 : 0.48) * b_fade;
            ship_speed = 1.15;
            fire_lvl = (lt < 3.5 ? 0.66 : 0.56) * b_fade;
        } else if (b == 10) {
            // Beat 11: Short Circuit -> Frantic Turbo Rush + Sparks + Roaring Heat!
            int is_short = (lt >= 2.45);
            double sh_heat = smoothstepd(2.45, 4.2, lt);
            ship_lvl = (is_short ? 0.80 : 0.48) * b_fade;
            ship_speed = is_short ? 2.35 : 1.05;
            fire_lvl = (is_short ? (0.48 + 0.72 * sh_heat) : 0.48) * b_fade;
            if (is_short && t >= next_spark_t && lt < beat_dur - 0.3) {
                next_spark_t = t + 0.09 + rand_uni() * 0.22;
                spawn_spark_zap(pool, 0.28 + rand_uni() * 0.34, -0.15 + rand_bi() * 0.45, 0.06 + rand_uni() * 0.12);
            }
        } else if (b == 11) {
            // Beat 12: Direct Current -> Clean Steady Spaceship Stream!
            ship_lvl = 0.62 * b_fade;
            ship_speed = 1.20;
            fire_lvl = 0.50 * b_fade;
        } else if (b == 12) {
            // Beat 13: Alternating Current -> Rhythmic Back-and-Forth Oscillating Whoosh!
            ac_lvl = 0.76 * b_fade;
            fire_lvl = 0.48 * b_fade;
        } else if (b == 13) {
            // Beat 14: Spinning N/S Magnet Generator!
            mag_lvl = 0.60 * b_fade;
            fire_lvl = 0.38 * b_fade;
        } else if (b == 14) {
            // Beat 15: Power Grid (Wind Turbine + HV Line + Home Lit!)
            grid_lvl = 1.05 * b_fade;
            fire_lvl = smoothstepd(1.0, 2.4, lt) * 0.34 * b_fade;
        } else if (b == 15) {
            // Beat 16: Recap Finale (Soft Returning Orbital Hum!)
            saber_lvl = 0.52 * b_fade;
        }

        // Spawn Organic Fire Crackles whenever fire_lvl > 0.15!
        if (fire_lvl > 0.15 && t >= next_crackle_t) {
            next_crackle_t = t + (0.032 + rand_uni() * 0.11) / (0.65 + fire_lvl);
            spawn_fire_crackle(pool, (0.24 + rand_uni() * 0.42) * fire_lvl, 0.25 + rand_bi() * 0.45);
        }

        // -------------------------------------------------------------------
        // Continuous Procedural Sound Generators
        // -------------------------------------------------------------------
        double mixL = 0.0, mixR = 0.0;

        // 1. LASER SABER ORBITAL HUM & SWISH (Beat 1 & 16)
        if (saber_lvl > 0.002) {
            double orb_lfo = sin(t * 1.85);             // Synced to orbiting electrons
            double swish   = 0.5 + 0.5 * sin(t * 2.45); // Doppler pass-by swell!
            double hz_base = 108.0 + 12.0 * orb_lfo;
            saber_ph1 += TWO_PI * hz_base * dt;
            saber_ph2 += TWO_PI * (hz_base * 1.503) * dt;
            saber_ph3 += TWO_PI * (hz_base * 2.007) * dt;
            if (saber_ph1 > TWO_PI) saber_ph1 -= TWO_PI;
            if (saber_ph2 > TWO_PI) saber_ph2 -= TWO_PI;
            if (saber_ph3 > TWO_PI) saber_ph3 -= TWO_PI;

            // Warm plasma buzz + airy laser swish
            double plasma = (sin(saber_ph1) * 0.48 + sin(saber_ph2) * 0.32 + sin(saber_ph3) * 0.25 +
                             tanh(sin(saber_ph1) * 2.2) * 0.24);
            double airy = svf_run(&saber_bp, rand_bi() * 0.55 + plasma * 0.42, 420.0 + 1020.0 * swish * swish, 2.8, 1);
            double sig = (plasma * 0.14 + airy * (0.24 + 0.40 * swish)) * saber_lvl;
            double pan = orb_lfo * 0.58;
            mixL += sig * sqrt(0.5 * (1.0 - pan));
            mixR += sig * sqrt(0.5 * (1.0 + pan));
        }

        // 2. FAST SCI-FI SPACESHIP STREAM (Electrons Flowing!)
        if (ship_lvl > 0.002) {
            double f_base = 135.0 * (0.7 + 0.35 * ship_speed);
            ship_ph1 += TWO_PI * f_base * dt;
            ship_ph2 += TWO_PI * (f_base * 1.998) * dt;
            ship_ph3 += TWO_PI * (f_base * 3.005) * dt;
            if (ship_ph1 > TWO_PI) ship_ph1 -= TWO_PI;
            if (ship_ph2 > TWO_PI) ship_ph2 -= TWO_PI;
            if (ship_ph3 > TWO_PI) ship_ph3 -= TWO_PI;

            double engine = (sin(ship_ph1) * 0.50 + sin(ship_ph2) * 0.30 + sin(ship_ph3) * 0.20) * 0.17;
            double sweepL = 420.0 + 780.0 * (0.5 + 0.5 * sin(t * (1.6 * ship_speed)));
            double sweepR = 420.0 + 780.0 * (0.5 + 0.5 * cos(t * (1.6 * ship_speed)));
            double whooshL = svf_run(&ship_bp_l, rand_bi(), sweepL, 2.4, 1) * 0.28;
            double whooshR = svf_run(&ship_bp_r, rand_bi(), sweepR, 2.4, 1) * 0.28;

            double gL = sqrt(0.5 * (1.0 - ship_pan));
            double gR = sqrt(0.5 * (1.0 + ship_pan));
            mixL += (engine + whooshL) * ship_lvl * gL * 1.15;
            mixR += (engine + whooshR) * ship_lvl * gR * 1.15;
        }

        // 3. COZY CRACKLING FIRE / BURNING FILAMENT BED
        if (fire_lvl > 0.002) {
            fire_turb += 0.0008 * (rand_bi() - fire_turb);
            double flame_mod = 0.68 + 0.55 * clampd(fire_turb * 6.0, -0.5, 0.8);
            double roar = svf_run(&fire_roar_bp, rand_bi(), 230.0 + 130.0 * flame_mod, 1.15, 1) * 0.36 * flame_mod;
            double hiss = svf_run(&fire_hiss_bp, rand_bi(), 2800.0 + 950.0 * flame_mod, 1.25, 1) * 0.125 * flame_mod;
            double f_sig = (roar + hiss) * fire_lvl;
            mixL += f_sig * 0.82;
            mixR += f_sig * 1.15; // Slightly right-panned toward the glowing bulb!
        }

        // 4. AC OSCILLATING BACK-AND-FORTH WHOOSH + 60Hz MAINS HUM (Beat 13)
        if (ac_lvl > 0.002) {
            double osc = sin(t * 3.8); // Exact match to scenes_ch3_5.c AC electron oscillation!
            double spd = fabs(cos(t * 3.8));
            ac_hum_ph += TWO_PI * 60.0 * dt;
            if (ac_hum_ph > TWO_PI) ac_hum_ph -= TWO_PI;
            double hum = (sin(ac_hum_ph) * 0.52 + sin(2.0 * ac_hum_ph) * 0.34 + sin(3.0 * ac_hum_ph) * 0.14) * 0.085;
            double sw = svf_run(&ship_bp_l, rand_bi(), 380.0 + 1100.0 * spd, 2.7, 1) * (0.18 + 0.34 * spd);
            double pan = osc * 0.68;
            mixL += (hum + sw * sqrt(0.5 * (1.0 - pan))) * ac_lvl;
            mixR += (hum + sw * sqrt(0.5 * (1.0 + pan))) * ac_lvl;
        }

        // 5. SPINNING MAGNET ELECTROMAGNETIC TURBINE WHIR (Beat 14)
        if (mag_lvl > 0.002) {
            double spin_mod = 0.5 + 0.5 * fabs(sin(lt * 2.6)); // Exact match to magnet spin!
            double f_rot = 115.0 + 95.0 * spin_mod;
            mag_ph1 += TWO_PI * f_rot * dt;
            mag_ph2 += TWO_PI * (f_rot * 2.01) * dt;
            if (mag_ph1 > TWO_PI) mag_ph1 -= TWO_PI;
            if (mag_ph2 > TWO_PI) mag_ph2 -= TWO_PI;
            double hum = (sin(mag_ph1) * 0.52 + sin(mag_ph2) * 0.36 + tanh(sin(mag_ph1) * 2.0) * 0.22) * (0.14 + 0.15 * spin_mod);
            double swish = svf_run(&wind_bp, rand_bi(), 340.0 + 840.0 * spin_mod, 2.5, 1) * (0.12 + 0.26 * spin_mod);
            double pan = cos(lt * 2.6) * 0.45;
            mixL += (hum + swish) * mag_lvl * sqrt(0.5 * (1.0 - pan));
            mixR += (hum + swish) * mag_lvl * sqrt(0.5 * (1.0 + pan));
        }

        // 6. POWER GRID DIORAMA: Wind Turbine Swish + HV Line Buzz (Beat 15)
        if (grid_lvl > 0.002) {
            // 3 blades spinning at 2.2 rad/s -> 3 rhythmic soft whooshes per revolution!
            double blade = pow(0.5 + 0.5 * sin(lt * 2.2 * 3.0), 3.0);
            double w_swish = svf_run(&wind_bp, rand_bi(), 240.0 + 520.0 * blade, 1.8, 1) * (0.10 + 0.34 * blade);
            ac_hum_ph += TWO_PI * 120.0 * dt;
            if (ac_hum_ph > TWO_PI) ac_hum_ph -= TWO_PI;
            double hv = (sin(ac_hum_ph) * 0.065 + svf_run(&hv_bp, rand_bi(), 3800.0, 2.8, 1) * 0.055 * (0.5 + 0.5 * sin(t * 23.0)));
            mixL += (w_swish * 1.15 + hv * 0.7) * grid_lvl; // Wind turbine on left!
            mixR += (w_swish * 0.45 + hv * 1.1) * grid_lvl; // HV lines center-right!
        }

        // 7. Add All Active Transient Foley Events (Marbles, Crackles, Clacks, Pops, Sparks, Chimes!)
        double evL = 0.0, evR = 0.0;
        eval_events(pool, dt, &evL, &evR);

        // 8. Subtle Studio Space Reverb (High-passed > 180 Hz so effects stay crisp & tactile!)
        double rawRL = (mixL * 0.35 + evL * 0.55);
        double rawRR = (mixR * 0.35 + evR * 0.55);
        rev_hp_l += 0.024 * (rawRL - rev_hp_l);
        rev_hp_r += 0.024 * (rawRR - rev_hp_r);
        float revL, revR;
        rev_run(&rev, (float)(rawRL - rev_hp_l), (float)(rawRR - rev_hp_r), &revL, &revR);

        double mL = mixL + evL + revL * 0.34;
        double mR = mixR + evR + revR * 0.34;

        // 30 Hz DC blocker
        dc_l += 0.004 * (mL - dc_l);
        dc_r += 0.004 * (mR - dc_r);
        outL[i] = (float)(mL - dc_l);
        outR[i] = (float)(mR - dc_r);
    }

    // Soft analog limiter + clean normalization (-1.7 dBFS peak, punchy YouTube-ready dynamics!)
    double peak = 1e-6;
    for (size_t i = 0; i < total; i++) {
        outL[i] = (float)tanh((double)outL[i] * 1.35);
        outR[i] = (float)tanh((double)outR[i] * 1.35);
        double al = fabs((double)outL[i]);
        double ar = fabs((double)outR[i]);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
    }
    double gain = 0.82 / peak;
    for (size_t i = 0; i < total; i++) {
        outL[i] = (float)(outL[i] * gain);
        outR[i] = (float)(outR[i] * gain);
    }

    int rc = write_wav_stereo16(out_path, outL, outR, total);
    if (rc == 0) {
        printf("Generated %.1fs frame-synced 48kHz stereo SFX -> %s (peak gain %.2fx)\n",
               duration, out_path, gain);
    }

    rev_free(&rev);
    free(outL);
    free(outR);
    return rc;
}
