#ifndef HUD_CAIRO_H
#define HUD_CAIRO_H

#include <stdint.h>
#include <cairo.h>
#include <pango/pangocairo.h>

#define MAX_CALLOUTS 4

typedef enum {
    THEME_CYAN = 0,
    THEME_CORAL = 1,
    THEME_GOLD = 2,
    THEME_GREEN = 3
} CalloutTheme;

typedef struct {
    float anchor_x, anchor_y;
    float label_x, label_y;
    const char *label;
    CalloutTheme theme;
    float opacity;
} HudCallout;

typedef struct {
    float progress; // 0..1
    const char *series_label;
    const char *kicker;
    const char *headline_markup;
    const char *caption_markup;
    const char *sub_pill_text;
    const char *footer_text;

    float head_opacity;
    float head_slide_y;
    float cap_opacity;
    float cap_slide_y;
    float sub_opacity;
    float sub_slide_y;
    float footer_opacity;
    float summary_local_t; // >= 0 activates the staggered V / A / Ω recap card stack

    HudCallout callouts[MAX_CALLOUTS];
    int callout_count;
} HudState;

typedef struct {
    int width;
    int height;
    cairo_surface_t *surface;
    cairo_t *cr;
    cairo_surface_t *bg_vignette; // Pre-rendered vignette layer for speed!
} HudCairo;

int hud_init(HudCairo *hud, int width, int height);
void hud_destroy(HudCairo *hud);

// Renders HUD onto internal ARGB32 surface and composites cleanly onto Vulkan RGBA8 buffer
void hud_render_and_composite(HudCairo *hud, uint8_t *vk_rgba, const HudState *st);

// Helper to save a Vulkan RGBA8 frame directly as PNG using Cairo
int save_rgba_png(const char *path, const uint8_t *rgba, int width, int height);

#endif // HUD_CAIRO_H
