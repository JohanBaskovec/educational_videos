/*
 * Pure C11 Multi-Genre Studio Synthesizer & Mastering Engine
 * Zero external audio libraries — standard C11 + <math.h> only.
 *
 * Renders 5 radically distinct genres & arrangements (--part 1..5):
 *   Part 1 (73s) — Organic Indie-Pop / Acoustic-Electronic (E Major, 112 BPM)
 *   Part 2 (77s) — Electro-Funk / Nu-Disco                 (D Minor, 120 BPM)
 *   Part 3 (66s) — Jazz-Hop / Shibuya-Kei                  (Bb Major, 98 BPM, 18% swing)
 *   Part 4 (65s) — High-Tech Synthwave / Future Bass       (C Minor / Eb Major, 126 BPM)
 *   Part 5 (79s) — Cinematic Hybrid Orchestral Anthem      (G Major -> A Major, 108 BPM)
 */

#include "synth_dsp.h"
#include "music_tracks.h"

int main(int argc, char **argv) {
    const char *out_path = "/tmp/electricity_music.wav";
    double duration = 73.0;
    int part = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = atof(argv[++i]);
        else if (strcmp(argv[i], "--part") == 0 && i + 1 < argc) part = atoi(argv[++i]);
    }

    if (part < 1 || part > 5) part = 1;
    g_dsp_rng = 0x51A7C0DEu ^ (uint32_t)(part * 0x9E3779B1u);

    size_t nframes = (size_t)llround(duration * SAMPLE_RATE);
    float *outL = (float *)calloc(nframes, sizeof(float));
    float *outR = (float *)calloc(nframes, sizeof(float));
    if (!outL || !outR) { fprintf(stderr, "OOM\n"); return 1; }

    static const char *names[5] = {
        "Organic Indie-Pop / Acoustic Guitar (E Maj, 112 BPM)",
        "Electro-Funk / Nu-Disco Brass & Clav (D Min, 120 BPM)",
        "Jazz-Hop / Rhodes & Walking Upright (Bb Maj, 98 BPM swung)",
        "High-Tech Synthwave / Pumping Supersaws (C Min, 126 BPM)",
        "Cinematic Orchestral / Harp, Strings & Key-Change (G->A Maj, 108 BPM)"
    };

    switch (part) {
        case 1: render_track_1_indie(outL, outR, nframes, duration); break;
        case 2: render_track_2_funk(outL, outR, nframes, duration); break;
        case 3: render_track_3_jazzhop(outL, outR, nframes, duration); break;
        case 4: render_track_4_synthwave(outL, outR, nframes, duration); break;
        case 5: render_track_5_cinematic(outL, outR, nframes, duration); break;
    }

    double gain = master_stereo_buffer(outL, outR, nframes);
    int rc = write_wav_stereo16(out_path, outL, outR, nframes);
    if (rc == 0) {
        printf("Part %d: %s [%.1fs] -> %s (master gain %.2fx)\n",
               part, names[part - 1], duration, out_path, gain);
    }

    free(outL);
    free(outR);
    return rc;
}
