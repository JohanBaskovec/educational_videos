#ifndef SPK_HUD_H
#define SPK_HUD_H

#include <stdint.h>
#include <cairo/cairo.h>
#include "hud_cairo.h"

#define SPK_MAX_CALLOUTS 8

typedef enum {
    LAB_NONE = 0,
    LAB_FOURIER_ADDITIVE,
    LAB_SAMPLING_ALIAS,
    LAB_QUANTIZATION,
    LAB_PCM_HEX,
    LAB_FFT_MASKING,
    LAB_MIXER_CLIPPING,
    LAB_DAC_RECONSTRUCT,
    LAB_CLASS_D_PWM,
    LAB_LORENTZ_SYNC,
    LAB_ANC_CANCEL,
    LAB_HRTF_POLAR
} SpkLabMode;

typedef struct {
    int enabled;
    float opacity;
    SpkLabMode mode;
    float phase;
    float param1;   // scene-specific control (e.g., harmonic count, sample rate, bit depth, ANC mix, azimuth)
    float param2;   // secondary control (e.g., clipping trigger, stage index)
    const char *title;
    const char *badge;
    const char *footer;
} SpkLabPanel;

typedef struct {
    int enabled;
    float opacity;
    const char *left_title;
    const char *left_sub;
    CalloutTheme left_theme;
    const char *right_title;
    const char *right_sub;
    CalloutTheme right_theme;
} SpkSplitPanel;

typedef struct {
    float anchor_x, anchor_y;
    float box_x, box_y;
    const char *text;
    CalloutTheme theme;
    float opacity;
} SpkCallout;

typedef struct {
    const char *headline_markup;
    const char *sub_pill_text;
    const char *act_badge;
    float head_opacity;
    float sub_opacity;
    float progress;
    float transition_dim;

    SpkCallout callouts[SPK_MAX_CALLOUTS];
    int callout_count;

    // Interactive quiz countdown
    float quiz_secs;
    float quiz_opacity;
    const char *quiz_prompt;

    // Live audio demo banner
    int demo_active;
    float demo_opacity;
    float demo_progress; // 0..1 across live demo window
    const char *demo_title;
    const char *demo_stage_label;

    // Formula / Fact banner (bottom-above-sub)
    const char *formula_banner;
    float formula_opacity;
    CalloutTheme formula_theme;

    SpkLabPanel lab;
    SpkSplitPanel split;
} SpkHudState;

#include "hud_common.h"

typedef struct {
    int width;
    int height;
    cairo_surface_t *surface;
    cairo_t *cr;
    uint64_t cached_hash;
    int cached_prog_px;
    int has_cache;
    HudActiveSpans spans;
} SpkHudCairo;

void spk_hud_init(SpkHudCairo *hud, int width, int height);
void spk_hud_destroy(SpkHudCairo *hud);
void spk_hud_draw_and_composite(SpkHudCairo *hud, uint8_t *vk_rgba, const SpkHudState *st);

#endif // SPK_HUD_H
