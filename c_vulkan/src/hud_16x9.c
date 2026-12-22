#include "hud_16x9.h"
#include "math3d.h"
#include <pango/pangocairo.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void yt_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    if (r > w * 0.5) r = w * 0.5;
    if (r > h * 0.5) r = h * 0.5;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI * 0.5, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, M_PI * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, M_PI * 0.5, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, M_PI * 1.5);
    cairo_close_path(cr);
}

static void yt_theme_rgb(CalloutTheme th, double *r, double *g, double *b) {
    switch (th) {
        case THEME_GOLD:  *r = 0.984; *g = 0.749; *b = 0.141; break;
        case THEME_CORAL: *r = 0.984; *g = 0.443; *b = 0.522; break;
        case THEME_GREEN: *r = 0.290; *g = 0.871; *b = 0.502; break;
        case THEME_CYAN:
        default:          *r = 0.220; *g = 0.741; *b = 0.973; break;
    }
}

void yt_hud_init(YtHudCairo *hud, int width, int height) {
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);
    hud->rgba_buf = (uint8_t *)malloc((size_t)width * (size_t)height * 4);
}

void yt_hud_destroy(YtHudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
    free(hud->rgba_buf);
    memset(hud, 0, sizeof(*hud));
}

static void draw_centered_text(cairo_t *cr, const char *font_str, const char *text, double cx, double y,
                               double r, double g, double b, double a, int is_markup) {
    PangoLayout *lay = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(lay, desc);
    pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
    if (is_markup) pango_layout_set_markup(lay, text, -1);
    else pango_layout_set_text(lay, text, -1);
    int tw, th;
    pango_layout_get_pixel_size(lay, &tw, &th);
    cairo_move_to(cr, cx - tw * 0.5, y);
    cairo_set_source_rgba(cr, r, g, b, a);
    pango_cairo_show_layout(cr, lay);
    pango_font_description_free(desc);
    g_object_unref(lay);
}

void yt_hud_draw_and_composite(YtHudCairo *hud, uint8_t *vk_rgba, const YtHudState *st) {
    cairo_t *cr = hud->cr;
    double W = (double)hud->width;
    double H = (double)hud->height;

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);

    // -----------------------------------------------------------------------
    // 1. CINEMATIC WIDESCREEN VIGNETTE (Subtle top & bottom readability scrim)
    // -----------------------------------------------------------------------
    cairo_pattern_t *top_g = cairo_pattern_create_linear(0, 0, 0, 180.0);
    cairo_pattern_add_color_stop_rgba(top_g, 0.0, 0.012, 0.024, 0.055, 0.72);
    cairo_pattern_add_color_stop_rgba(top_g, 1.0, 0.012, 0.024, 0.055, 0.0);
    cairo_set_source(cr, top_g);
    cairo_rectangle(cr, 0, 0, W, 180.0);
    cairo_fill(cr);
    cairo_pattern_destroy(top_g);

    cairo_pattern_t *bot_g = cairo_pattern_create_linear(0, H - 155.0, 0, H);
    cairo_pattern_add_color_stop_rgba(bot_g, 0.0, 0.012, 0.024, 0.055, 0.0);
    cairo_pattern_add_color_stop_rgba(bot_g, 1.0, 0.012, 0.024, 0.055, 0.78);
    cairo_set_source(cr, bot_g);
    cairo_rectangle(cr, 0, H - 155.0, W, 155.0);
    cairo_fill(cr);
    cairo_pattern_destroy(bot_g);

    // Top-edge progress hairline
    cairo_set_source_rgba(cr, 0.58, 0.64, 0.72, 0.16);
    cairo_rectangle(cr, 0, 0, W, 5.0);
    cairo_fill(cr);

    double prog_w = W * clampf(st->progress, 0.0f, 1.0f);
    if (prog_w > 1.0) {
        cairo_pattern_t *pg = cairo_pattern_create_linear(0, 0, W, 0);
        cairo_pattern_add_color_stop_rgba(pg, 0.0, 0.220, 0.741, 0.973, 0.95);
        cairo_pattern_add_color_stop_rgba(pg, 0.5, 0.506, 0.549, 0.973, 0.95);
        cairo_pattern_add_color_stop_rgba(pg, 1.0, 0.984, 0.749, 0.141, 0.95);
        cairo_set_source(cr, pg);
        cairo_rectangle(cr, 0, 0, prog_w, 5.0);
        cairo_fill(cr);
        cairo_pattern_destroy(pg);
    }

    // -----------------------------------------------------------------------
    // 2. SLEEK YOUTUBE TOP HEADLINE
    // -----------------------------------------------------------------------
    if (st->head_opacity > 0.01f && st->headline_markup) {
        double hy = 34.0 + st->head_slide_y;
        // Soft drop shadow
        PangoLayout *hl = pango_cairo_create_layout(cr);
        PangoFontDescription *hd = pango_font_description_from_string("Inter Display Heavy 38");
        pango_layout_set_font_description(hl, hd);
        pango_layout_set_alignment(hl, PANGO_ALIGN_CENTER);
        pango_layout_set_width(hl, (int)((W - 160.0) * PANGO_SCALE));
        pango_layout_set_markup(hl, st->headline_markup, -1);

        int hw, hh;
        pango_layout_get_pixel_size(hl, &hw, &hh);
        double hx = 80.0;

        cairo_move_to(cr, hx, hy + 4.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.62 * st->head_opacity);
        pango_cairo_show_layout(cr, hl);

        cairo_move_to(cr, hx, hy);
        cairo_set_source_rgba(cr, 0.973, 0.980, 0.988, st->head_opacity);
        pango_cairo_show_layout(cr, hl);

        pango_font_description_free(hd);
        g_object_unref(hl);
    }

    // -----------------------------------------------------------------------
    // 3. 16:9 SPLIT-SCREEN DIVIDER & LEFT / RIGHT HEADER BADGES
    // -----------------------------------------------------------------------
    if (st->split.enabled && st->split.opacity > 0.01f) {
        double sop = st->split.opacity;
        // Center vertical glowing glass divider
        cairo_pattern_t *dv = cairo_pattern_create_linear(W * 0.5, 130.0, W * 0.5, H - 120.0);
        cairo_pattern_add_color_stop_rgba(dv, 0.0, 0.58, 0.68, 0.85, 0.0);
        cairo_pattern_add_color_stop_rgba(dv, 0.15, 0.58, 0.68, 0.85, 0.35 * sop);
        cairo_pattern_add_color_stop_rgba(dv, 0.85, 0.58, 0.68, 0.85, 0.35 * sop);
        cairo_pattern_add_color_stop_rgba(dv, 1.0, 0.58, 0.68, 0.85, 0.0);
        cairo_set_source(cr, dv);
        cairo_rectangle(cr, W * 0.5 - 1.5, 130.0, 3.0, H - 250.0);
        cairo_fill(cr);
        cairo_pattern_destroy(dv);

        const struct {
            const char *t;
            const char *s;
            CalloutTheme th;
            double cx;
        } sides[2] = {
            { st->split.left_title,  st->split.left_sub,  st->split.left_theme,  W * 0.25 },
            { st->split.right_title, st->split.right_sub, st->split.right_theme, W * 0.75 },
        };
        for (int i = 0; i < 2; i++) {
            if (!sides[i].t) continue;
            double tr, tg, tb;
            yt_theme_rgb(sides[i].th, &tr, &tg, &tb);
            double bw = 545.0, bh = sides[i].s ? 78.0 : 52.0;
            double bx = sides[i].cx - bw * 0.5, by = 122.0;
            yt_rounded_rect(cr, bx, by, bw, bh, 18.0);
            cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.84 * sop);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.8);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.62 * sop);
            cairo_stroke(cr);

            draw_centered_text(cr, "Inter Display Heavy 20", sides[i].t, sides[i].cx, by + 11.0, tr, tg, tb, sop, 0);
            if (sides[i].s) {
                draw_centered_text(cr, "Inter Medium 14", sides[i].s, sides[i].cx, by + 44.0, 0.84, 0.88, 0.94, 0.92 * sop, 0);
            }
        }
    }

    // -----------------------------------------------------------------------
    // 4. RIGHT-SIDE LIVE OSCILLOSCOPE PANEL (True 16:9 Split-Screen Feature!)
    // -----------------------------------------------------------------------
    if (st->scope.enabled && st->scope.opacity > 0.01f) {
        double op = st->scope.opacity;
        double sx = 1070.0, sy = 175.0, sw = 770.0, sh = 660.0;

        // Shadow + outer chassis
        yt_rounded_rect(cr, sx, sy + 14.0, sw, sh, 26.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.52 * op);
        cairo_fill(cr);

        yt_rounded_rect(cr, sx, sy, sw, sh, 26.0);
        cairo_set_source_rgba(cr, 0.024, 0.047, 0.095, 0.92 * op);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.45 * op);
        cairo_stroke(cr);

        // Header bar
        if (st->scope.title) {
            PangoLayout *tl = pango_cairo_create_layout(cr);
            PangoFontDescription *td = pango_font_description_from_string("Inter Display Heavy 18");
            pango_layout_set_font_description(tl, td);
            pango_layout_set_text(tl, st->scope.title, -1);
            cairo_move_to(cr, sx + 28.0, sy + 20.0);
            cairo_set_source_rgba(cr, 0.94, 0.97, 1.0, op);
            pango_cairo_show_layout(cr, tl);
            pango_font_description_free(td);
            g_object_unref(tl);
        }
        if (st->scope.badge) {
            double bw = 290.0, bh = 36.0;
            yt_rounded_rect(cr, sx + sw - bw - 24.0, sy + 16.0, bw, bh, 18.0);
            cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.16 * op);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.65 * op);
            cairo_stroke(cr);
            draw_centered_text(cr, "Inter Bold 13", st->scope.badge, sx + sw - bw * 0.5 - 24.0, sy + 24.0, 0.40, 0.95, 0.62, op, 0);
        }

        // CRT plot screen inner box
        double gx = sx + 30.0, gy = sy + 76.0, gw = sw - 60.0, gh = sh - 165.0;
        yt_rounded_rect(cr, gx, gy, gw, gh, 16.0);
        cairo_set_source_rgba(cr, 0.012, 0.028, 0.055, 0.96 * op);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.20, 0.45, 0.65, 0.35 * op);
        cairo_stroke(cr);

        // Oscilloscope graticule grid
        cairo_save(cr);
        yt_rounded_rect(cr, gx, gy, gw, gh, 16.0);
        cairo_clip(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.18, 0.44, 0.58, 0.22 * op);
        for (int ix = 1; ix < 10; ix++) {
            double x = gx + gw * ((double)ix / 10.0);
            cairo_move_to(cr, x, gy); cairo_line_to(cr, x, gy + gh);
        }
        for (int iy = 1; iy < 6; iy++) {
            double y = gy + gh * ((double)iy / 6.0);
            cairo_move_to(cr, gx, y); cairo_line_to(cr, gx + gw, y);
        }
        cairo_stroke(cr);

        // Zero-volt center axis
        double y0 = gy + gh * 0.5;
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.45, 0.62, 0.78, 0.45 * op);
        cairo_move_to(cr, gx, y0); cairo_line_to(cr, gx + gw, y0);
        cairo_stroke(cr);

        // Draw live glowing waveform(s)!
        double ph = st->scope.phase;
        int samples = 240;
        if (st->scope.mode == 4) {
            // 3-Phase overlapping colored sine waves (120 deg apart!)
            const double cols[3][3] = {
                {0.984, 0.443, 0.522}, // Phase A Coral
                {0.984, 0.749, 0.141}, // Phase B Gold
                {0.220, 0.741, 0.973}, // Phase C Cyan
            };
            for (int p = 0; p < 3; p++) {
                double off = p * (2.0 * M_PI / 3.0);
                for (int pass = 0; pass < 2; pass++) {
                    cairo_new_path(cr);
                    for (int k = 0; k <= samples; k++) {
                        double u = (double)k / samples;
                        double x = gx + u * gw;
                        double v = sin(u * 4.0 * M_PI - ph + off);
                        double y = y0 - v * (gh * 0.36);
                        if (k == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
                    }
                    cairo_set_line_width(cr, pass == 0 ? 11.0 : 4.0);
                    cairo_set_source_rgba(cr, cols[p][0], cols[p][1], cols[p][2], (pass == 0 ? 0.24 : 0.96) * op);
                    cairo_stroke(cr);
                }
            }
        } else if (st->scope.mode == 5) {
            // Dual DC (top green flat) + AC (bottom cyan sine)
            double y_dc = gy + gh * 0.26;
            for (int pass = 0; pass < 2; pass++) {
                cairo_move_to(cr, gx + 12.0, y_dc);
                cairo_line_to(cr, gx + gw - 12.0, y_dc);
                cairo_set_line_width(cr, pass == 0 ? 12.0 : 4.2);
                cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, (pass == 0 ? 0.28 : 0.96) * op);
                cairo_stroke(cr);
            }
            for (int pass = 0; pass < 2; pass++) {
                cairo_new_path(cr);
                for (int k = 0; k <= samples; k++) {
                    double u = (double)k / samples;
                    double x = gx + u * gw;
                    double y = gy + gh * 0.72 - sin(u * 4.5 * M_PI - ph) * (gh * 0.18);
                    if (k == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
                }
                cairo_set_line_width(cr, pass == 0 ? 12.0 : 4.2);
                cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, (pass == 0 ? 0.28 : 0.96) * op);
                cairo_stroke(cr);
            }
        } else {
            // Phone charger 4-stage transformation!
            // 0 = Tall AC, 1 = Step-Down AC, 2 = Full-Wave Rectified Humps, 3 = Smooth Flat 5V DC
            double r = 0.290, g = 0.871, b = 0.502;
            if (st->scope.mode == 0) { r = 0.984; g = 0.443; b = 0.522; }
            else if (st->scope.mode == 1) { r = 0.984; g = 0.749; b = 0.141; }
            else if (st->scope.mode == 2) { r = 0.220; g = 0.741; b = 0.973; }
            for (int pass = 0; pass < 2; pass++) {
                cairo_new_path(cr);
                for (int k = 0; k <= samples; k++) {
                    double u = (double)k / samples;
                    double x = gx + u * gw;
                    double s = sin(u * 5.0 * M_PI - ph);
                    double val = 0.0;
                    if (st->scope.mode == 0) val = s * 0.86;
                    else if (st->scope.mode == 1) val = s * 0.46;
                    else if (st->scope.mode == 2) val = fabs(s) * 0.52;
                    else val = 0.50 + 0.025 * fabs(s); // Smooth flat 5V DC with tiny realistic ripple!
                    double y = y0 - val * (gh * 0.44);
                    if (k == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
                }
                cairo_set_line_width(cr, pass == 0 ? 14.0 : 4.5);
                cairo_set_source_rgba(cr, r, g, b, (pass == 0 ? 0.30 : 0.98) * op);
                cairo_stroke(cr);
            }
        }
        cairo_restore(cr);

        // Footer formula / caption inside scope chassis
        if (st->scope.formula) {
            draw_centered_text(cr, "Inter Bold 17", st->scope.formula, sx + sw * 0.5, sy + sh - 58.0, 0.88, 0.94, 1.0, op, 0);
        }
    }

    // -----------------------------------------------------------------------
    // 5. RIGHT-SIDE LIVE OHM'S LAW / V-A-Ω DASHBOARD
    // -----------------------------------------------------------------------
    if (st->meter.enabled && st->meter.opacity > 0.01f) {
        double mop = st->meter.opacity;
        double mw = 640.0, mh = 340.0;
        double mx = W - mw - 72.0, my = 260.0;

        yt_rounded_rect(cr, mx, my + 12.0, mw, mh, 24.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.48 * mop);
        cairo_fill(cr);

        yt_rounded_rect(cr, mx, my, mw, mh, 24.0);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.90 * mop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.46 * mop);
        cairo_stroke(cr);

        if (st->meter.formula_text) {
            draw_centered_text(cr, "Inter Display Heavy 26", st->meter.formula_text, mx + mw * 0.5, my + 22.0, 0.98, 0.99, 1.0, mop, 0);
        }

        const struct { const char *t; const char *v; float f; CalloutTheme th; } rows[3] = {
            { st->lang_fr ? "VOLTS (Poussée)"   : "VOLTS (Push)",    st->meter.v_label, st->meter.v_frac, THEME_GOLD  },
            { st->lang_fr ? "AMPÈRES (Courant)" : "AMPS (Current)",  st->meter.a_label, st->meter.a_frac, THEME_CYAN  },
            { st->meter.r_title ? st->meter.r_title : (st->lang_fr ? "OHMS (Frein)" : "OHMS (Squeeze)"), st->meter.r_label, st->meter.r_frac, THEME_CORAL },
        };
        for (int i = 0; i < 3; i++) {
            double ry = my + 90.0 + i * 76.0;
            double tr, tg, tb;
            yt_theme_rgb(rows[i].th, &tr, &tg, &tb);

            PangoLayout *tl = pango_cairo_create_layout(cr);
            PangoFontDescription *td = pango_font_description_from_string("Inter Bold 16");
            pango_layout_set_font_description(tl, td);
            pango_layout_set_text(tl, rows[i].t, -1);
            cairo_move_to(cr, mx + 34.0, ry);
            cairo_set_source_rgba(cr, 0.74, 0.80, 0.88, mop);
            pango_cairo_show_layout(cr, tl);
            pango_font_description_free(td);
            g_object_unref(tl);

            if (rows[i].v) {
                PangoLayout *vl = pango_cairo_create_layout(cr);
                PangoFontDescription *vd = pango_font_description_from_string("Inter Display Heavy 20");
                pango_layout_set_font_description(vl, vd);
                pango_layout_set_text(vl, rows[i].v, -1);
                int vw, vh;
                pango_layout_get_pixel_size(vl, &vw, &vh);
                cairo_move_to(cr, mx + mw - 34.0 - vw, ry - 4.0);
                cairo_set_source_rgba(cr, tr, tg, tb, mop);
                pango_cairo_show_layout(cr, vl);
                pango_font_description_free(vd);
                g_object_unref(vl);
            }

            double bx = mx + 34.0, bw = mw - 68.0, by = ry + 34.0;
            yt_rounded_rect(cr, bx, by, bw, 16.0, 8.0);
            cairo_set_source_rgba(cr, 0.30, 0.38, 0.50, 0.30 * mop);
            cairo_fill(cr);
            yt_rounded_rect(cr, bx, by, bw * clampf(rows[i].f, 0.04f, 1.0f), 16.0, 8.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.94 * mop);
            cairo_fill(cr);
        }
    }

    // -----------------------------------------------------------------------
    // 6. 3D-PROJECTED CALLOUTS + DASHED LEADER LINES (Up to 8 callouts!)
    // -----------------------------------------------------------------------
    for (int i = 0; i < st->callout_count && i < YT_MAX_CALLOUTS; i++) {
        const HudCallout *c = &st->callouts[i];
        if (c->opacity <= 0.01f || !c->label) continue;
        double tr, tg, tb;
        yt_theme_rgb(c->theme, &tr, &tg, &tb);

        cairo_save(cr);
        double dashes[2] = {6.0, 6.0};
        cairo_set_dash(cr, dashes, 2, 0.0);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.85 * c->opacity);
        cairo_move_to(cr, c->anchor_x, c->anchor_y);
        cairo_line_to(cr, c->label_x, c->label_y);
        cairo_stroke(cr);
        cairo_restore(cr);

        cairo_arc(cr, c->anchor_x, c->anchor_y, 6.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, c->opacity);
        cairo_fill(cr);
        cairo_arc(cr, c->anchor_x, c->anchor_y, 12.0, 0, 2 * M_PI);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.45 * c->opacity);
        cairo_stroke(cr);

        PangoLayout *cl = pango_cairo_create_layout(cr);
        PangoFontDescription *cd = pango_font_description_from_string("Inter Bold 17");
        pango_layout_set_font_description(cl, cd);
        pango_layout_set_text(cl, c->label, -1);
        int cw, ch;
        pango_layout_get_pixel_size(cl, &cw, &ch);

        double pw = cw + 48.0, ph = ch + 20.0;
        double px = c->label_x - pw * 0.5, py = c->label_y - ph * 0.5;
        yt_rounded_rect(cr, px, py, pw, ph, 14.0);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.90 * c->opacity);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.68 * c->opacity);
        cairo_stroke(cr);

        cairo_arc(cr, px + 20.0, py + ph * 0.5, 5.5, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, c->opacity);
        cairo_fill(cr);

        cairo_move_to(cr, px + 34.0, py + (ph - ch) * 0.5);
        cairo_set_source_rgba(cr, 0.973, 0.980, 0.988, c->opacity);
        pango_cairo_show_layout(cr, cl);
        pango_font_description_free(cd);
        g_object_unref(cl);
    }

    // -----------------------------------------------------------------------
    // 7. QUIZ COUNTDOWN PILL (Exact 3-2-1 visual timer synced to 3.2s gap!)
    // -----------------------------------------------------------------------
    if (st->quiz_secs > 0.01f && st->quiz_opacity > 0.01f && st->quiz_prompt) {
        double qop = st->quiz_opacity;
        PangoLayout *ql = pango_cairo_create_layout(cr);
        PangoFontDescription *qd = pango_font_description_from_string("Inter Bold 21");
        pango_layout_set_font_description(ql, qd);
        pango_layout_set_text(ql, st->quiz_prompt, -1);
        int qw, qh;
        pango_layout_get_pixel_size(ql, &qw, &qh);

        double pw = qw + 114.0, ph = 68.0;
        double px = (W - pw) * 0.5, py = 126.0;
        yt_rounded_rect(cr, px, py, pw, ph, 34.0);
        cairo_set_source_rgba(cr, 0.08, 0.06, 0.02, 0.94 * qop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.6);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.92 * qop);
        cairo_stroke(cr);

        double cx = px + 38.0, cy = py + ph * 0.5;
        cairo_arc(cr, cx, cy, 21.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.22 * qop);
        cairo_fill(cr);

        double frac = clampf(st->quiz_secs / 3.2f, 0.0f, 1.0f);
        cairo_arc(cr, cx, cy, 21.0, -M_PI * 0.5, -M_PI * 0.5 + 2.0 * M_PI * frac);
        cairo_set_line_width(cr, 4.0);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, qop);
        cairo_stroke(cr);

        char nbuf[16];
        int sec_i = (int)ceilf(st->quiz_secs);
        if (sec_i < 1) sec_i = 1;
        if (sec_i > 3) sec_i = 3;
        snprintf(nbuf, sizeof(nbuf), "%d", sec_i);
        draw_centered_text(cr, "Inter Display Heavy 19", nbuf, cx, cy - 15.0, 1.0, 0.95, 0.78, qop, 0);

        cairo_move_to(cr, px + 76.0, py + (ph - qh) * 0.5);
        cairo_set_source_rgba(cr, 1.0, 0.98, 0.92, qop);
        pango_cairo_show_layout(cr, ql);
        pango_font_description_free(qd);
        g_object_unref(ql);
    }

    // -----------------------------------------------------------------------
    // 8. OPTIONAL FORMULA BANNER (e.g., "P_loss = I² × R  →  10,000× LESS HEAT")
    // -----------------------------------------------------------------------
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        double fop = st->formula_opacity;
        double tr, tg, tb;
        yt_theme_rgb(st->formula_theme, &tr, &tg, &tb);

        PangoLayout *fl = pango_cairo_create_layout(cr);
        PangoFontDescription *fd = pango_font_description_from_string("Inter Display Heavy 22");
        pango_layout_set_font_description(fl, fd);
        pango_layout_set_text(fl, st->formula_banner, -1);
        int fw, fh;
        pango_layout_get_pixel_size(fl, &fw, &fh);

        double pw = fw + 60.0, ph = fh + 26.0;
        double px = (W - pw) * 0.5, py = H - 182.0;
        yt_rounded_rect(cr, px, py, pw, ph, 20.0);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.92 * fop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.82 * fop);
        cairo_stroke(cr);

        cairo_move_to(cr, px + 30.0, py + 13.0);
        cairo_set_source_rgba(cr, tr, tg, tb, fop);
        pango_cairo_show_layout(cr, fl);
        pango_font_description_free(fd);
        g_object_unref(fl);
    }

    // -----------------------------------------------------------------------
    // 9. WIDESCREEN 2×2 FINALE SUMMARY CARDS (Act 6 Recap — Clean!)
    // -----------------------------------------------------------------------
    if (st->summary_local_t >= 0.0f) {
        const struct {
            const char *sym;
            const char *title;
            const char *desc;
            CalloutTheme th;
        } items[4] = {
            { "V", st->lang_fr ? "Volts (Tension)"    : "Volts (Voltage)",    st->lang_fr ? "La poussée électrique qui entraîne les électrons" : "The electrical push driving electrons",    THEME_GOLD  },
            { "A", st->lang_fr ? "Ampères (Courant)"  : "Amps (Current)",     st->lang_fr ? "Le débit d'électrons qui passe chaque seconde"    : "How many electrons flow past per second",  THEME_CYAN  },
            { "Ω", st->lang_fr ? "Ohms (Résistance)"  : "Ohms (Resistance)",  st->lang_fr ? "Freine le flux et libère de la chaleur"           : "Squeezes flow, turning energy into heat",  THEME_CORAL },
            { "W", st->lang_fr ? "Watts (Puissance)"  : "Watts (Power)",      st->lang_fr ? "Le travail total par seconde : Volts × Ampères"   : "Total work per second: Volts × Amps",      THEME_GREEN },
        };

        double cw = 720.0, ch = 175.0, gap_x = 46.0, gap_y = 38.0;
        double x0 = (W - (2.0 * cw + gap_x)) * 0.5;
        double y0 = 265.0;

        for (int i = 0; i < 4; i++) {
            float p = smoothstepf(3.0f + i * 2.2f, 3.8f + i * 2.2f, st->summary_local_t);
            if (p <= 0.01f) continue;
            int col = i % 2, row = i / 2;
            double slide = (1.0 - ease_out_cubic(p)) * 28.0;
            double cx = x0 + col * (cw + gap_x);
            double cy = y0 + row * (ch + gap_y) + slide;
            double tr, tg, tb;
            yt_theme_rgb(items[i].th, &tr, &tg, &tb);

            yt_rounded_rect(cr, cx, cy + 12.0, cw, ch, 26.0);
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.48 * p);
            cairo_fill(cr);

            yt_rounded_rect(cr, cx, cy, cw, ch, 26.0);
            cairo_set_source_rgba(cr, 0.035, 0.059, 0.114, 0.90 * p);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 2.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.42 * p);
            cairo_stroke(cr);

            double bx = cx + 32.0, by = cy + (ch - 92.0) * 0.5;
            yt_rounded_rect(cr, bx, by, 92.0, 92.0, 22.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.18 * p);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 2.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.62 * p);
            cairo_stroke(cr);

            draw_centered_text(cr, "Inter Display Heavy 38", items[i].sym, bx + 46.0, by + 18.0, tr, tg, tb, p, 0);

            PangoLayout *tl = pango_cairo_create_layout(cr);
            PangoFontDescription *td = pango_font_description_from_string("Inter Display Heavy 26");
            pango_layout_set_font_description(tl, td);
            pango_layout_set_text(tl, items[i].title, -1);
            cairo_move_to(cr, bx + 118.0, cy + 40.0);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, p);
            pango_cairo_show_layout(cr, tl);
            pango_font_description_free(td);
            g_object_unref(tl);

            PangoLayout *dl = pango_cairo_create_layout(cr);
            PangoFontDescription *dd = pango_font_description_from_string("Inter Medium 18");
            pango_layout_set_font_description(dl, dd);
            pango_layout_set_text(dl, items[i].desc, -1);
            cairo_move_to(cr, bx + 118.0, cy + 94.0);
            cairo_set_source_rgba(cr, 0.80, 0.85, 0.91, p);
            pango_cairo_show_layout(cr, dl);
            pango_font_description_free(dd);
            g_object_unref(dl);
        }
    }

    // -----------------------------------------------------------------------
    // 10. CONCISE BOTTOM TAKEAWAY PILL (Clean YouTube Minimalist — No Text Wall!)
    // -----------------------------------------------------------------------
    if (st->sub_opacity > 0.01f && st->sub_pill_text) {
        double sop = st->sub_opacity;
        PangoLayout *pl = pango_cairo_create_layout(cr);
        PangoFontDescription *pd = pango_font_description_from_string("Inter Bold 18");
        pango_layout_set_font_description(pl, pd);
        pango_layout_set_text(pl, st->sub_pill_text, -1);
        int pw_t, ph_t;
        pango_layout_get_pixel_size(pl, &pw_t, &ph_t);

        double pw = pw_t + 56.0, ph = ph_t + 22.0;
        double px = (W - pw) * 0.5;
        double py = H - 88.0 + st->sub_slide_y;

        yt_rounded_rect(cr, px, py, pw, ph, ph * 0.5);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.88 * sop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.55 * sop);
        cairo_stroke(cr);

        cairo_move_to(cr, px + 28.0, py + (ph - ph_t) * 0.5);
        cairo_set_source_rgba(cr, 0.88, 0.96, 1.0, sop);
        pango_cairo_show_layout(cr, pl);
        pango_font_description_free(pd);
        g_object_unref(pl);
    }

    // -----------------------------------------------------------------------
    // 11. SMOOTH DIP-TO-DARK CINEMATIC SCENE TRANSITION VEIL
    // -----------------------------------------------------------------------
    if (st->transition_dim > 0.005f) {
        cairo_set_source_rgba(cr, 0.012, 0.024, 0.055, clampf(st->transition_dim, 0.0f, 0.92f));
        cairo_rectangle(cr, 0, 0, W, H);
        cairo_fill(cr);
    }

    // Premultiplied BGRA (Cairo) -> Straight RGBA over Vulkan frame
    cairo_surface_flush(hud->surface);
    const uint8_t *src = cairo_image_surface_get_data(hud->surface);
    int stride = cairo_image_surface_get_stride(hud->surface);
    int w = hud->width, h = hud->height;

    for (int y = 0; y < h; y++) {
        const uint8_t *srow = src + y * stride;
        uint8_t *drow = vk_rgba + (size_t)y * (size_t)w * 4;
        for (int x = 0; x < w; x++) {
            uint32_t a = srow[x * 4 + 3];
            if (a == 0) continue;
            uint32_t inv_a = 255 - a;
            uint32_t sr = srow[x * 4 + 2];
            uint32_t sg = srow[x * 4 + 1];
            uint32_t sb = srow[x * 4 + 0];
            drow[x * 4 + 0] = (uint8_t)(sr + (drow[x * 4 + 0] * inv_a + 127) / 255);
            drow[x * 4 + 1] = (uint8_t)(sg + (drow[x * 4 + 1] * inv_a + 127) / 255);
            drow[x * 4 + 2] = (uint8_t)(sb + (drow[x * 4 + 2] * inv_a + 127) / 255);
            drow[x * 4 + 3] = 255;
        }
    }
}
