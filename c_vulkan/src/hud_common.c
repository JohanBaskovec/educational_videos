#include "hud_common.h"
#include "math3d.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define HUD_FONT_CACHE_MAX 32

typedef struct {
    char key[64];
    PangoFontDescription *desc;
} HudFontEntry;

static HudFontEntry g_font_cache[HUD_FONT_CACHE_MAX];
static int g_font_cache_count = 0;

PangoFontDescription *hud_get_cached_font(const char *font_str) {
    for (int i = 0; i < g_font_cache_count; i++) {
        if (strcmp(g_font_cache[i].key, font_str) == 0) {
            return g_font_cache[i].desc;
        }
    }
    PangoFontDescription *desc = pango_font_description_from_string(font_str);
    if (g_font_cache_count < HUD_FONT_CACHE_MAX) {
        strncpy(g_font_cache[g_font_cache_count].key, font_str, sizeof(g_font_cache[0].key) - 1);
        g_font_cache[g_font_cache_count].key[sizeof(g_font_cache[0].key) - 1] = '\0';
        g_font_cache[g_font_cache_count].desc = desc;
        g_font_cache_count++;
    }
    return desc;
}

void hud_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    if (r > w * 0.5) r = w * 0.5;
    if (r > h * 0.5) r = h * 0.5;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI * 0.5, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, M_PI * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, M_PI * 0.5, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, M_PI * 1.5);
    cairo_close_path(cr);
}

void hud_theme_rgb(CalloutTheme th, double *r, double *g, double *b) {
    switch (th) {
        case THEME_GOLD:  *r = 0.984; *g = 0.749; *b = 0.141; break;
        case THEME_CORAL: *r = 0.984; *g = 0.443; *b = 0.522; break;
        case THEME_GREEN: *r = 0.290; *g = 0.871; *b = 0.502; break;
        case THEME_CYAN:
        default:          *r = 0.220; *g = 0.741; *b = 0.973; break;
    }
}

void hud_draw_text_aligned(cairo_t *cr, const char *font_str, const char *text,
                           double x, double y, PangoAlignment align, double max_w,
                           double r, double g, double b, double a, int is_markup) {
    PangoLayout *lay = pango_cairo_create_layout(cr);
    pango_layout_set_font_description(lay, hud_get_cached_font(font_str));
    pango_layout_set_alignment(lay, align);
    if (max_w > 0) pango_layout_set_width(lay, (int)(max_w * PANGO_SCALE));
    if (is_markup) pango_layout_set_markup(lay, text, -1);
    else pango_layout_set_text(lay, text, -1);
    int tw, th;
    pango_layout_get_pixel_size(lay, &tw, &th);
    double dx = x;
    if (align == PANGO_ALIGN_CENTER && max_w <= 0) dx = x - tw * 0.5;
    else if (align == PANGO_ALIGN_RIGHT && max_w <= 0) dx = x - tw;
    cairo_move_to(cr, dx, y);
    cairo_set_source_rgba(cr, r, g, b, a);
    pango_cairo_show_layout(cr, lay);
    g_object_unref(lay);
}

static cairo_surface_t *g_vig_top_surf = NULL;
static cairo_surface_t *g_vig_bot_surf = NULL;
static cairo_pattern_t *g_prog_pat = NULL;
static int g_vig_w = 0, g_vig_top_h = 0, g_vig_bot_h = 0;

static void hud_ensure_vignette_cache(int iw, int itop, int ibot) {
    if (g_vig_top_surf && g_vig_w == iw && g_vig_top_h == itop && g_vig_bot_h == ibot) return;
    if (g_vig_top_surf) { cairo_surface_destroy(g_vig_top_surf); g_vig_top_surf = NULL; }
    if (g_vig_bot_surf) { cairo_surface_destroy(g_vig_bot_surf); g_vig_bot_surf = NULL; }
    if (g_prog_pat) { cairo_pattern_destroy(g_prog_pat); g_prog_pat = NULL; }

    g_vig_w = iw;
    g_vig_top_h = itop;
    g_vig_bot_h = ibot;

    g_vig_top_surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, iw, itop);
    cairo_t *ct = cairo_create(g_vig_top_surf);
    cairo_pattern_t *top_g = cairo_pattern_create_linear(0, 0, 0, (double)itop);
    cairo_pattern_add_color_stop_rgba(top_g, 0.0, 0.012, 0.024, 0.055, 0.72);
    cairo_pattern_add_color_stop_rgba(top_g, 1.0, 0.012, 0.024, 0.055, 0.0);
    cairo_set_source(ct, top_g);
    cairo_rectangle(ct, 0, 0, (double)iw, (double)itop);
    cairo_fill(ct);
    cairo_pattern_destroy(top_g);
    cairo_destroy(ct);

    g_vig_bot_surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, iw, ibot);
    cairo_t *cb = cairo_create(g_vig_bot_surf);
    cairo_pattern_t *bot_g = cairo_pattern_create_linear(0, 0, 0, (double)ibot);
    cairo_pattern_add_color_stop_rgba(bot_g, 0.0, 0.012, 0.024, 0.055, 0.0);
    cairo_pattern_add_color_stop_rgba(bot_g, 1.0, 0.012, 0.024, 0.055, 0.78);
    cairo_set_source(cb, bot_g);
    cairo_rectangle(cb, 0, 0, (double)iw, (double)ibot);
    cairo_fill(cb);
    cairo_pattern_destroy(bot_g);
    cairo_destroy(cb);

    g_prog_pat = cairo_pattern_create_linear(0, 0, (double)iw, 0);
    cairo_pattern_add_color_stop_rgba(g_prog_pat, 0.0, 0.220, 0.741, 0.973, 0.95);
    cairo_pattern_add_color_stop_rgba(g_prog_pat, 0.5, 0.506, 0.549, 0.973, 0.95);
    cairo_pattern_add_color_stop_rgba(g_prog_pat, 1.0, 0.984, 0.749, 0.141, 0.95);
}

void hud_draw_vignette_and_progress(cairo_t *cr, double W, double H, float progress,
                                    double top_h, double bot_h, double bar_h) {
    int iw = (int)W, itop = (int)top_h, ibot = (int)bot_h;
    hud_ensure_vignette_cache(iw, itop, ibot);

    cairo_set_source_surface(cr, g_vig_top_surf, 0, 0);
    cairo_rectangle(cr, 0, 0, W, top_h);
    cairo_fill(cr);

    cairo_set_source_surface(cr, g_vig_bot_surf, 0, H - bot_h);
    cairo_rectangle(cr, 0, H - bot_h, W, bot_h);
    cairo_fill(cr);

    cairo_set_source_rgba(cr, 0.58, 0.64, 0.72, 0.16);
    cairo_rectangle(cr, 0, 0, W, bar_h);
    cairo_fill(cr);

    double prog_w = W * clampf(progress, 0.0f, 1.0f);
    if (prog_w > 1.0) {
        cairo_set_source(cr, g_prog_pat);
        cairo_rectangle(cr, 0, 0, prog_w, bar_h);
        cairo_fill(cr);
    }
}

void hud_update_progress_bar_only(cairo_t *cr, double W, double top_h, double bot_h,
                                  double bar_h, float progress) {
    hud_ensure_vignette_cache((int)W, (int)top_h, (int)bot_h);
    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, W, bar_h);
    cairo_clip(cr);

    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(cr, g_vig_top_surf, 0, 0);
    cairo_rectangle(cr, 0, 0, W, bar_h);
    cairo_fill(cr);

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_source_rgba(cr, 0.58, 0.64, 0.72, 0.16);
    cairo_rectangle(cr, 0, 0, W, bar_h);
    cairo_fill(cr);

    double prog_w = W * clampf(progress, 0.0f, 1.0f);
    if (prog_w > 1.0) {
        cairo_set_source(cr, g_prog_pat);
        cairo_rectangle(cr, 0, 0, prog_w, bar_h);
        cairo_fill(cr);
    }
    cairo_restore(cr);
}

void hud_draw_headline(cairo_t *cr, double W, const char *font_str, const char *markup,
                       double y, double side_pad, float opacity) {
    if (opacity <= 0.01f || !markup) return;
    PangoFontDescription *fd = hud_get_cached_font(font_str);
    int wrap_w = (int)((W - side_pad * 2.0) * PANGO_SCALE);
    int use_group = (opacity < 0.995f);

    if (use_group) cairo_push_group(cr);

    char *plain = NULL;
    if (pango_parse_markup(markup, -1, 0, NULL, &plain, NULL, NULL) && plain) {
        PangoLayout *sh = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(sh, fd);
        pango_layout_set_alignment(sh, PANGO_ALIGN_CENTER);
        pango_layout_set_width(sh, wrap_w);
        pango_layout_set_text(sh, plain, -1);

        static const double ox[4] = { -1.6, 1.6, 0.0, 0.0 };
        static const double oy[4] = {  0.0, 0.0, -1.4, 1.6 };
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.46);
        for (int i = 0; i < 4; i++) {
            cairo_move_to(cr, side_pad + ox[i], y + oy[i]);
            pango_cairo_show_layout(cr, sh);
        }
        cairo_move_to(cr, side_pad, y + 3.2);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.78);
        pango_cairo_show_layout(cr, sh);

        g_object_unref(sh);
        g_free(plain);
    }

    PangoLayout *hl = pango_cairo_create_layout(cr);
    pango_layout_set_font_description(hl, fd);
    pango_layout_set_alignment(hl, PANGO_ALIGN_CENTER);
    pango_layout_set_width(hl, wrap_w);
    pango_layout_set_markup(hl, markup, -1);

    cairo_move_to(cr, side_pad, y);
    cairo_set_source_rgba(cr, 0.973, 0.980, 0.988, 1.0);
    pango_cairo_show_layout(cr, hl);

    g_object_unref(hl);

    if (use_group) {
        cairo_pop_group_to_source(cr);
        cairo_paint_with_alpha(cr, opacity);
    }
}

void hud_draw_split_banner(cairo_t *cr, double W, double H, float opacity,
                           const char *title_font, const char *sub_font,
                           double card_w, double card_y,
                           const char *lt, const char *ls, CalloutTheme lth,
                           const char *rt, const char *rs, CalloutTheme rth) {
    if (opacity <= 0.01f) return;
    double sop = opacity;

    cairo_pattern_t *dv = cairo_pattern_create_linear(W * 0.5, 125.0, W * 0.5, H - 115.0);
    cairo_pattern_add_color_stop_rgba(dv, 0.0,  0.58, 0.68, 0.85, 0.0);
    cairo_pattern_add_color_stop_rgba(dv, 0.15, 0.58, 0.68, 0.85, 0.38 * sop);
    cairo_pattern_add_color_stop_rgba(dv, 0.85, 0.58, 0.68, 0.85, 0.38 * sop);
    cairo_pattern_add_color_stop_rgba(dv, 1.0,  0.58, 0.68, 0.85, 0.0);
    cairo_set_source(cr, dv);
    cairo_rectangle(cr, W * 0.5 - 1.5, 125.0, 3.0, H - 240.0);
    cairo_fill(cr);
    cairo_pattern_destroy(dv);

    const struct {
        const char *t;
        const char *s;
        CalloutTheme th;
        double cx;
    } sides[2] = {
        { lt, ls, lth, W * 0.25 },
        { rt, rs, rth, W * 0.75 },
    };
    for (int i = 0; i < 2; i++) {
        if (!sides[i].t) continue;
        double tr, tg, tb;
        hud_theme_rgb(sides[i].th, &tr, &tg, &tb);
        double bh = sides[i].s ? 76.0 : 50.0;
        double bx = sides[i].cx - card_w * 0.5;
        hud_rounded_rect(cr, bx, card_y, card_w, bh, 18.0);
        cairo_set_source_rgba(cr, 0.030, 0.054, 0.109, 0.85 * sop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.65 * sop);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, title_font, sides[i].t, sides[i].cx, card_y + 11.0,
                              PANGO_ALIGN_CENTER, 0, tr, tg, tb, sop, 0);
        if (sides[i].s) {
            hud_draw_text_aligned(cr, sub_font, sides[i].s, sides[i].cx, card_y + 43.0,
                                  PANGO_ALIGN_CENTER, 0, 0.85, 0.90, 0.96, 0.94 * sop, 0);
        }
    }
}

void hud_draw_callout_box(cairo_t *cr, double W, double H, const char *font_str,
                          float anchor_x, float anchor_y, float box_x, float box_y,
                          const char *text, CalloutTheme theme, float opacity,
                          double min_y, double max_y_pad) {
    if (!text || opacity <= 0.01f) return;
    double tr, tg, tb;
    hud_theme_rgb(theme, &tr, &tg, &tb);
    double op = opacity;

    PangoLayout *cl = pango_cairo_create_layout(cr);
    pango_layout_set_font_description(cl, hud_get_cached_font(font_str));
    pango_layout_set_text(cl, text, -1);
    int tw, th;
    pango_layout_get_pixel_size(cl, &tw, &th);
    double bw = tw + 34.0, bh = th + 18.0;
    double bx = clampf(box_x - (float)(bw * 0.5), 24.0f, (float)(W - bw - 24.0));
    double by = clampf(box_y - (float)(bh * 0.5), (float)min_y, (float)(H - bh - max_y_pad));

    cairo_set_line_width(cr, 2.0);
    cairo_set_source_rgba(cr, tr, tg, tb, 0.72 * op);
    cairo_move_to(cr, bx + bw * 0.5, by + bh * 0.5);
    cairo_line_to(cr, anchor_x, anchor_y);
    cairo_stroke(cr);

    cairo_arc(cr, anchor_x, anchor_y, 5.5, 0, 2.0 * M_PI);
    cairo_set_source_rgba(cr, tr, tg, tb, op);
    cairo_fill(cr);

    hud_rounded_rect(cr, bx, by, bw, bh, 12.0);
    cairo_set_source_rgba(cr, 0.025, 0.048, 0.098, 0.90 * op);
    cairo_fill_preserve(cr);
    cairo_set_line_width(cr, 1.8);
    cairo_set_source_rgba(cr, tr, tg, tb, 0.78 * op);
    cairo_stroke(cr);

    cairo_move_to(cr, bx + 17.0, by + 9.0);
    cairo_set_source_rgba(cr, 0.96, 0.98, 1.0, op);
    pango_cairo_show_layout(cr, cl);
    g_object_unref(cl);
}

void hud_draw_transition_veil(cairo_t *cr, double W, double H, float dim,
                              double r, double g, double b, float max_alpha) {
    if (dim <= 0.005f) return;
    cairo_set_source_rgba(cr, r, g, b, clampf(dim, 0.0f, max_alpha));
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_fill(cr);
}

static inline void blend_pixel_bgra_over_rgba(const uint8_t *s, uint8_t *d) {
    uint32_t sa = s[3];
    if (sa == 0) return;
    if (sa == 255) {
        d[0] = s[2];
        d[1] = s[1];
        d[2] = s[0];
        d[3] = 255;
        return;
    }
    uint32_t inv = 255u - sa;
    // Fast exact /255 rounding without division: (v + 1 + (v >> 8)) >> 8
    uint32_t vr = d[0] * inv + 127u;
    uint32_t vg = d[1] * inv + 127u;
    uint32_t vb = d[2] * inv + 127u;
    uint32_t or_ = s[2] + ((vr + 1u + (vr >> 8)) >> 8);
    uint32_t og_ = s[1] + ((vg + 1u + (vg >> 8)) >> 8);
    uint32_t ob_ = s[0] + ((vb + 1u + (vb >> 8)) >> 8);
    d[0] = (uint8_t)(or_ > 255u ? 255u : or_);
    d[1] = (uint8_t)(og_ > 255u ? 255u : og_);
    d[2] = (uint8_t)(ob_ > 255u ? 255u : ob_);
    d[3] = 255;
}

void hud_build_active_spans(cairo_surface_t *surface, int width, int height, HudActiveSpans *sp) {
    cairo_surface_flush(surface);
    const uint8_t *src = cairo_image_surface_get_data(surface);
    int stride = cairo_image_surface_get_stride(surface);
    int h = height < HUD_MAX_HEIGHT ? height : HUD_MAX_HEIGHT;
    sp->height = h;

    for (int y = 0; y < h; y++) {
        const uint8_t *srow = src + (size_t)y * (size_t)stride;
        int x0 = 0;
        while (x0 + 1 < width) {
            uint64_t pair;
            memcpy(&pair, srow + (size_t)x0 * 4, sizeof(pair));
            if (pair != 0) break;
            x0 += 2;
        }
        if (x0 >= width || (x0 + 1 == width && srow[(size_t)x0 * 4 + 3] == 0)) {
            sp->x0[y] = 0;
            sp->x1[y] = 0;
            continue;
        }
        int x1 = width;
        while (x1 - 2 >= x0) {
            uint64_t pair;
            memcpy(&pair, srow + (size_t)(x1 - 2) * 4, sizeof(pair));
            if (pair != 0) break;
            x1 -= 2;
        }
        sp->x0[y] = (uint16_t)x0;
        sp->x1[y] = (uint16_t)x1;
    }
}

static inline void composite_row_span(const uint8_t *srow, uint8_t *drow, int x0, int x1) {
    int x = x0;
    for (; x + 1 < x1; x += 2) {
        uint64_t pair;
        memcpy(&pair, srow + (size_t)x * 4, sizeof(pair));
        if (pair == 0) continue;
        blend_pixel_bgra_over_rgba(srow + (size_t)x * 4,       drow + (size_t)x * 4);
        blend_pixel_bgra_over_rgba(srow + (size_t)(x + 1) * 4, drow + (size_t)(x + 1) * 4);
    }
    if (x < x1) {
        blend_pixel_bgra_over_rgba(srow + (size_t)x * 4, drow + (size_t)x * 4);
    }
}

void hud_composite_argb32_over_rgba8(cairo_surface_t *surface, uint8_t *vk_rgba, int width, int height) {
    cairo_surface_flush(surface);
    const uint8_t *src = cairo_image_surface_get_data(surface);
    int stride = cairo_image_surface_get_stride(surface);

    for (int y = 0; y < height; y++) {
        composite_row_span(src + (size_t)y * (size_t)stride,
                           vk_rgba + (size_t)y * (size_t)width * 4,
                           0, width);
    }
}

void hud_composite_argb32_over_rgba8_spans(cairo_surface_t *surface, uint8_t *vk_rgba,
                                           int width, int height, const HudActiveSpans *sp) {
    if (!sp || sp->height < height) {
        hud_composite_argb32_over_rgba8(surface, vk_rgba, width, height);
        return;
    }
    cairo_surface_flush(surface);
    const uint8_t *src = cairo_image_surface_get_data(surface);
    int stride = cairo_image_surface_get_stride(surface);

    for (int y = 0; y < height; y++) {
        int x0 = sp->x0[y], x1 = sp->x1[y];
        if (x0 >= x1) continue;
        composite_row_span(src + (size_t)y * (size_t)stride,
                           vk_rgba + (size_t)y * (size_t)width * 4,
                           x0, x1);
    }
}
