#ifndef HUD_16X9_H
#define HUD_16X9_H

#include <stdint.h>
#include <cairo/cairo.h>
#include "hud_cairo.h"

#define YT_MAX_CALLOUTS 8

// Live Oscilloscope panel (for DC vs AC, Phone Charger PCB, 3-Phase Waves)
typedef struct {
    int enabled;
    float opacity;
    int mode;          // 0=Tall AC, 1=Step-Down AC, 2=Rectified Humps, 3=Smooth 5V DC, 4=3-Phase 3-Wave, 5=DC vs AC Dual
    float phase;
    const char *title;
    const char *badge;
    const char *formula;
} YtScopeState;

// Widescreen Split-Screen header badges (Left vs Right)
typedef struct {
    int enabled;
    float opacity;
    const char *left_title;
    const char *left_sub;
    CalloutTheme left_theme;
    const char *right_title;
    const char *right_sub;
    CalloutTheme right_theme;
} YtSplitState;

typedef struct {
    const char *headline_markup;
    const char *sub_pill_text;
    float head_opacity;
    float head_slide_y;
    float sub_opacity;
    float sub_slide_y;
    float progress;        // 0..1 across full ~13-min YouTube video
    float transition_dim;  // smooth dip-to-dark veil between scenes

    HudCallout callouts[YT_MAX_CALLOUTS];
    int callout_count;

    // Optional Quiz Countdown pill (top-center below headline)
    float quiz_secs;
    float quiz_total_secs;
    float quiz_opacity;
    const char *quiz_prompt;

    // Optional Right-Side Ohm's Law / Formula Dashboard
    HudMeter meter;

    // Optional Right-Side Live Oscilloscope Panel
    YtScopeState scope;

    // Optional 16:9 Split-Screen Divider + Left/Right Header Badges
    YtSplitState split;

    // Optional Big Formula Banner (e.g. "P_loss = I² × R  →  10,000× LESS HEAT!")
    const char *formula_banner;
    float formula_opacity;
    CalloutTheme formula_theme;

    // Finale 2x2 Widescreen Recap Cards (>= 0 activates)
    float summary_local_t;
    float recap_card_t[4];
    int lang_fr;
} YtHudState;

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
} YtHudCairo;

void yt_hud_init(YtHudCairo *hud, int width, int height);
void yt_hud_destroy(YtHudCairo *hud);
void yt_hud_draw_and_composite(YtHudCairo *hud, uint8_t *vk_rgba, const YtHudState *st);

#endif // HUD_16X9_H
