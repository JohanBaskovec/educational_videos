#ifndef PLT_HUD_H
#define PLT_HUD_H

#include <stdint.h>
#include <cairo.h>
#include "hud_cairo.h"

#define PLT_MAX_CALLOUTS 6

typedef struct {
    float anchor_x;
    float anchor_y;
    float box_x;
    float box_y;
    const char *text;
    CalloutTheme theme;
    float opacity;
} PltCallout;

typedef enum {
    PLT_WIDGET_NONE = 0,
    PLT_WIDGET_VAN_HELMONT = 1,   // w_val1 = tree mass kg (0..450), w_val2 = soil mass kg (100.0..99.9)
    PLT_WIDGET_AIR_WOOD = 2,      // w_val1 = animated fill progress (0..1)
    PLT_WIDGET_STARCH_BAT = 3,    // w_val1 = battery charge (0..1), w_val2 = discharge pulse
    PLT_WIDGET_GRAVITY_LEVEL = 4, // w_val1 = tilt angle rad, w_val2 = ball roll progress
    PLT_WIDGET_QUIZ = 5,          // w_val1 = countdown remaining sec (3.5..0), w_val2 = quiz id (1 or 2)
    PLT_WIDGET_WATER_HEIGHT = 6,  // w_val1 = water height m (0..30), w_val2 = tension solved (0 or 1)
    PLT_WIDGET_SPECTRUM = 7,      // w_val1 = curve draw progress (0..1)
    PLT_WIDGET_TURGOR_GAUGE = 8,  // w_val1 = pressure in bars (0..8.5)
    PLT_WIDGET_RINGS_CLIMATE = 9, // w_val1 = reveal progress (0..1)
    PLT_WIDGET_FINALE_PILLARS = 10,// w_val1 = active pillars (0..4)
} PltWidgetType;

typedef enum {
    PLT_ANIM_NONE = 0,
    PLT_ANIM_FLOW_UP_BLUE = 1,    // Animated rising sapphire water chevrons (xylem / 30m oak)
    PLT_ANIM_TWO_WAY_SAP = 2,     // Animated two-way xylem (cyan) & phloem (gold) directional arrows
    PLT_ANIM_STOMA_EXCHANGE = 3,  // Animated CO2 inward (emerald) & H2O vapor outward (cyan) arrows
    PLT_ANIM_NAIL_HEIGHT = 4,     // Fixed 1.00 m dashed horizontal height line locked on the nail
    PLT_ANIM_AUXIN_CURVE = 5,     // Animated amber auxin arrows down shaded left + green bend arrow right
    PLT_ANIM_ROOT_BEND = 6,       // Animated downward gravity arrow + curved emerald root growth vector
    PLT_ANIM_CHLORO_DRAIN = 7,    // Animated emerald chlorophyll retreat arrows down leaf midrib
    PLT_ANIM_ATP_SPIN = 8,        // Live spinning ATP synthase golden rotor arcs + rising cyan protons
    PLT_ANIM_CHLORO_ABSORB = 9,   // Blue/red light absorbed inside leaf + emerald green reflected upward
} PltAnimType;

typedef struct {
    const char *act_label;      // Brief chapter pill shown at start of each Act (fades out cleanly)
    float act_alpha;            // 0..1 chapter pill opacity
    const char *headline;       // Main title markup
    float headline_alpha;       // 0..1 fade alpha (<=0 treated as 1.0)
    const char *scale_text;     // Unused (right-side scale bar removed)
    float scale_log10_m;        // Unused
    float progress;             // 0..1 overall timeline progress
    PltWidgetType widget;
    float widget_alpha;
    float w_val1;
    float w_val2;
    PltAnimType anim;
    float anim_alpha;
    float anim_time;
    PltCallout callouts[PLT_MAX_CALLOUTS];
    int callout_count;
} PltHudState;

typedef struct {
    int width;
    int height;
    cairo_surface_t *surface;
    cairo_t *cr;
} PltHudCairo;

void plt_hud_init(PltHudCairo *hud, int width, int height);
void plt_hud_destroy(PltHudCairo *hud);
void plt_hud_draw_and_composite(PltHudCairo *hud, uint8_t *vk_rgba, const PltHudState *st);

#endif // PLT_HUD_H
