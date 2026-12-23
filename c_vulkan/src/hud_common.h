#ifndef HUD_COMMON_H
#define HUD_COMMON_H

#include <stdint.h>
#include <cairo.h>
#include <pango/pangocairo.h>
#include "hud_cairo.h"

// Shared Cairo rounded rectangle & theme color palette
void hud_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r);
void hud_theme_rgb(CalloutTheme th, double *r, double *g, double *b);

// Cached Pango font lookup (avoids reparsing font strings every frame)
PangoFontDescription *hud_get_cached_font(const char *font_str);

// Shared Pango/Cairo text drawing helper
void hud_draw_text_aligned(cairo_t *cr, const char *font_str, const char *text,
                           double x, double y, PangoAlignment align, double max_w,
                           double r, double g, double b, double a, int is_markup);

// Shared 16:9 Widescreen HUD chrome elements
void hud_draw_vignette_and_progress(cairo_t *cr, double W, double H, float progress,
                                    double top_h, double bot_h, double bar_h);

void hud_draw_headline(cairo_t *cr, double W, const char *font_str, const char *markup,
                       double y, double side_pad, float opacity);

void hud_draw_split_banner(cairo_t *cr, double W, double H, float opacity,
                           const char *title_font, const char *sub_font,
                           double card_w, double card_y,
                           const char *lt, const char *ls, CalloutTheme lth,
                           const char *rt, const char *rs, CalloutTheme rth);

void hud_draw_callout_box(cairo_t *cr, double W, double H, const char *font_str,
                          float anchor_x, float anchor_y, float box_x, float box_y,
                          const char *text, CalloutTheme theme, float opacity,
                          double min_y, double max_y_pad);

void hud_draw_transition_veil(cairo_t *cr, double W, double H, float dim,
                              double r, double g, double b, float max_alpha);

// Fast 64-bit word-skipping Cairo premultiplied ARGB32 (BGRA) OVER Vulkan RGBA8 compositing
void hud_composite_argb32_over_rgba8(cairo_surface_t *surface, uint8_t *vk_rgba, int width, int height);

#endif // HUD_COMMON_H
