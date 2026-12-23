#include "hud_16x9.h"
#include "hud_common.h"
#include "math3d.h"
#include <pango/pangocairo.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define yt_rounded_rect hud_rounded_rect
#define yt_theme_rgb    hud_theme_rgb

void yt_hud_init(YtHudCairo *hud, int width, int height) {
    memset(hud, 0, sizeof(*hud));
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);
    hud->cached_prog_px = -1;
}

void yt_hud_destroy(YtHudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
    memset(hud, 0, sizeof(*hud));
}

static void draw_centered_text(cairo_t *cr, const char *font_str, const char *text, double cx, double y,
                               double r, double g, double b, double a, int is_markup) {
    hud_draw_text_aligned(cr, font_str, text, cx, y, PANGO_ALIGN_CENTER, 0.0, r, g, b, a, is_markup);
}

static uint64_t yt_hud_state_hash(const YtHudState *st) {
    uint64_t h = hud_hash_init();
    h = hud_hash_i32(h, st->lang_fr);
    h = hud_hash_str(h, st->headline_markup);
    h = hud_hash_str(h, st->sub_pill_text);
    h = hud_hash_qf(h, st->head_opacity, 256.0f);
    h = hud_hash_qf(h, st->head_slide_y, 4.0f);
    h = hud_hash_qf(h, st->sub_opacity, 256.0f);
    h = hud_hash_qf(h, st->sub_slide_y, 4.0f);
    h = hud_hash_qf(h, st->transition_dim, 256.0f);

    h = hud_hash_i32(h, st->callout_count);
    for (int i = 0; i < st->callout_count && i < YT_MAX_CALLOUTS; i++) {
        const HudCallout *c = &st->callouts[i];
        h = hud_hash_qf(h, c->opacity, 256.0f);
        if (c->opacity > 0.01f && c->label) {
            h = hud_hash_qf(h, c->anchor_x, 2.0f);
            h = hud_hash_qf(h, c->anchor_y, 2.0f);
            h = hud_hash_qf(h, c->label_x, 2.0f);
            h = hud_hash_qf(h, c->label_y, 2.0f);
            h = hud_hash_i32(h, (int32_t)c->theme);
            h = hud_hash_str(h, c->label);
        }
    }

    h = hud_hash_qf(h, st->quiz_opacity, 256.0f);
    if (st->quiz_secs > 0.01f && st->quiz_opacity > 0.01f && st->quiz_prompt) {
        h = hud_hash_qf(h, st->quiz_secs, 10.0f);
        h = hud_hash_qf(h, st->quiz_total_secs, 10.0f);
        h = hud_hash_str(h, st->quiz_prompt);
    }

    h = hud_hash_i32(h, st->meter.enabled);
    if (st->meter.enabled && st->meter.opacity > 0.01f) {
        h = hud_hash_qf(h, st->meter.opacity, 256.0f);
        h = hud_hash_qf(h, st->meter.v_frac, 256.0f);
        h = hud_hash_qf(h, st->meter.a_frac, 256.0f);
        h = hud_hash_qf(h, st->meter.r_frac, 256.0f);
        h = hud_hash_str(h, st->meter.formula_text);
        h = hud_hash_str(h, st->meter.v_label);
        h = hud_hash_str(h, st->meter.a_label);
        h = hud_hash_str(h, st->meter.r_label);
        h = hud_hash_str(h, st->meter.r_title);
    }

    h = hud_hash_i32(h, st->scope.enabled);
    if (st->scope.enabled && st->scope.opacity > 0.01f) {
        h = hud_hash_qf(h, st->scope.opacity, 256.0f);
        h = hud_hash_i32(h, st->scope.mode);
        h = hud_hash_qf(h, st->scope.phase, 256.0f);
        h = hud_hash_str(h, st->scope.title);
        h = hud_hash_str(h, st->scope.badge);
        h = hud_hash_str(h, st->scope.formula);
    }

    h = hud_hash_i32(h, st->split.enabled);
    if (st->split.enabled && st->split.opacity > 0.01f) {
        h = hud_hash_qf(h, st->split.opacity, 256.0f);
        h = hud_hash_str(h, st->split.left_title);
        h = hud_hash_str(h, st->split.left_sub);
        h = hud_hash_i32(h, (int32_t)st->split.left_theme);
        h = hud_hash_str(h, st->split.right_title);
        h = hud_hash_str(h, st->split.right_sub);
        h = hud_hash_i32(h, (int32_t)st->split.right_theme);
    }

    h = hud_hash_qf(h, st->formula_opacity, 256.0f);
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        h = hud_hash_str(h, st->formula_banner);
        h = hud_hash_i32(h, (int32_t)st->formula_theme);
    }

    h = hud_hash_i32(h, st->summary_local_t >= 0.0f ? (int32_t)lroundf(st->summary_local_t * 60.0f) : -1);
    return h;
}

void yt_hud_draw_and_composite(YtHudCairo *hud, uint8_t *vk_rgba, const YtHudState *st) {
    cairo_t *cr = hud->cr;
    double W = (double)hud->width;
    double H = (double)hud->height;
    int prog_px = (int)lround(W * (double)clampf(st->progress, 0.0f, 1.0f));
    uint64_t h = yt_hud_state_hash(st);

    if (hud->has_cache && hud->cached_hash == h && st->transition_dim <= 0.005f) {
        if (hud->cached_prog_px != prog_px) {
            hud_update_progress_bar_only(cr, W, 180.0, 155.0, 5.0, st->progress);
            hud->cached_prog_px = prog_px;
        }
        hud_composite_argb32_over_rgba8_spans(hud->surface, vk_rgba, hud->width, hud->height, &hud->spans);
        return;
    }

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);

    // 1. Cinematic widescreen vignette + top progress bar
    hud_draw_vignette_and_progress(cr, W, H, st->progress, 180.0, 155.0, 5.0);

    // 2. Sleek YouTube top headline
    hud_draw_headline(cr, W, "Inter Display Heavy 38", st->headline_markup,
                      34.0 + st->head_slide_y, 80.0, st->head_opacity);

    // 3. 16:9 Split-screen divider & left/right header badges
    if (st->split.enabled) {
        hud_draw_split_banner(cr, W, H, st->split.opacity,
                              "Inter Display Heavy 20", "Inter Medium 14", 545.0, 122.0,
                              st->split.left_title, st->split.left_sub, st->split.left_theme,
                              st->split.right_title, st->split.right_sub, st->split.right_theme);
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

        // Header bar (dynamically measure badge & auto-fit title so they NEVER overlap!)
        double bw_used = 0.0;
        if (st->scope.badge) {
            PangoLayout *bl = pango_cairo_create_layout(cr);
            pango_layout_set_font_description(bl, hud_get_cached_font("Inter Bold 13"));
            pango_layout_set_text(bl, st->scope.badge, -1);
            int btw, bth;
            pango_layout_get_pixel_size(bl, &btw, &bth);
            double bw = fmax(220.0, btw + 36.0);
            double bh = 36.0;
            double bx = sx + sw - bw - 22.0;
            double by = sy + 16.0;
            yt_rounded_rect(cr, bx, by, bw, bh, 18.0);
            cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.16 * op);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.65 * op);
            cairo_stroke(cr);
            cairo_move_to(cr, bx + (bw - btw) * 0.5, by + (bh - bth) * 0.5);
            cairo_set_source_rgba(cr, 0.40, 0.95, 0.62, op);
            pango_cairo_show_layout(cr, bl);
            g_object_unref(bl);
            bw_used = bw + 36.0;
        }
        if (st->scope.title) {
            double max_tw = sw - 52.0 - bw_used;
            PangoLayout *tl = pango_cairo_create_layout(cr);
            pango_layout_set_font_description(tl, hud_get_cached_font("Inter Display Heavy 18"));
            pango_layout_set_text(tl, st->scope.title, -1);
            int tw, th;
            pango_layout_get_pixel_size(tl, &tw, &th);
            if ((double)tw > max_tw) {
                pango_layout_set_font_description(tl, hud_get_cached_font("Inter Display Heavy 14"));
                pango_layout_get_pixel_size(tl, &tw, &th);
            }
            cairo_move_to(cr, sx + 26.0, sy + 34.0 - th * 0.5);
            cairo_set_source_rgba(cr, 0.94, 0.97, 1.0, op);
            pango_cairo_show_layout(cr, tl);
            g_object_unref(tl);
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

        // Measure text FIRST so pill is strictly clamped inside the 1920x1080 frame (zero edge clipping!)
        PangoLayout *cl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(cl, hud_get_cached_font("Inter Bold 17"));
        pango_layout_set_text(cl, c->label, -1);
        int cw, ch;
        pango_layout_get_pixel_size(cl, &cw, &ch);

        double pw = cw + 48.0, ph = ch + 20.0;
        double px = clampf((float)(c->label_x - pw * 0.5), 28.0f, (float)(W - pw - 28.0));
        double py = clampf((float)(c->label_y - ph * 0.5), 116.0f, (float)(H - ph - 108.0));
        double lcx = px + pw * 0.5, lcy = py + ph * 0.5;

        cairo_save(cr);
        double dashes[2] = {6.0, 6.0};
        cairo_set_dash(cr, dashes, 2, 0.0);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.85 * c->opacity);
        cairo_move_to(cr, c->anchor_x, c->anchor_y);
        cairo_line_to(cr, lcx, lcy);
        cairo_stroke(cr);
        cairo_restore(cr);

        cairo_arc(cr, c->anchor_x, c->anchor_y, 6.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, c->opacity);
        cairo_fill(cr);
        cairo_arc(cr, c->anchor_x, c->anchor_y, 12.0, 0, 2 * M_PI);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.45 * c->opacity);
        cairo_stroke(cr);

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
        g_object_unref(cl);
    }

    // -----------------------------------------------------------------------
    // 7. QUIZ COUNTDOWN PILL (Exact visual timer synced to silent gap!)
    // -----------------------------------------------------------------------
    if (st->quiz_secs > 0.01f && st->quiz_opacity > 0.01f && st->quiz_prompt) {
        double qop = st->quiz_opacity;
        PangoLayout *ql = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(ql, hud_get_cached_font("Inter Bold 20"));
        pango_layout_set_text(ql, st->quiz_prompt, -1);
        int qw, qh;
        pango_layout_get_pixel_size(ql, &qw, &qh);

        double pw = qw + 108.0, ph = 60.0;
        double px = (W - pw) * 0.5, py = 104.0;
        yt_rounded_rect(cr, px, py, pw, ph, 30.0);
        cairo_set_source_rgba(cr, 0.08, 0.06, 0.02, 0.94 * qop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.92 * qop);
        cairo_stroke(cr);

        double cx = px + 34.0, cy = py + ph * 0.5;
        cairo_arc(cr, cx, cy, 19.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.22 * qop);
        cairo_fill(cr);

        float q_tot = (st->quiz_total_secs > 0.1f) ? st->quiz_total_secs : 3.2f;
        double frac = clampf(st->quiz_secs / q_tot, 0.0f, 1.0f);
        cairo_arc(cr, cx, cy, 19.0, -M_PI * 0.5, -M_PI * 0.5 + 2.0 * M_PI * frac);
        cairo_set_line_width(cr, 3.8);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, qop);
        cairo_stroke(cr);

        char nbuf[16];
        int max_i = (int)ceilf(q_tot);
        if (max_i < 1) max_i = 1;
        int sec_i = (int)ceilf(st->quiz_secs);
        if (sec_i < 1) sec_i = 1;
        if (sec_i > max_i) sec_i = max_i;
        snprintf(nbuf, sizeof(nbuf), "%d", sec_i);
        draw_centered_text(cr, "Inter Display Heavy 18", nbuf, cx, cy - 14.0, 1.0, 0.95, 0.78, qop, 0);

        cairo_move_to(cr, px + 70.0, py + (ph - qh) * 0.5);
        cairo_set_source_rgba(cr, 1.0, 0.98, 0.92, qop);
        pango_cairo_show_layout(cr, ql);
        g_object_unref(ql);
    }

    // -----------------------------------------------------------------------
    // 8. OPTIONAL FORMULA BANNER (e.g., "Pertes = I² × R  →  10 000× MOINS DE CHALEUR !")
    // -----------------------------------------------------------------------
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        double fop = st->formula_opacity;
        double tr, tg, tb;
        yt_theme_rgb(st->formula_theme, &tr, &tg, &tb);

        PangoLayout *fl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(fl, hud_get_cached_font("Inter Display Heavy 21"));
        pango_layout_set_text(fl, st->formula_banner, -1);
        int fw, fh;
        pango_layout_get_pixel_size(fl, &fw, &fh);

        double pw = fw + 60.0, ph = fh + 24.0;
        double px = (W - pw) * 0.5, py = H - 178.0;
        yt_rounded_rect(cr, px, py, pw, ph, 20.0);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.92 * fop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.82 * fop);
        cairo_stroke(cr);

        cairo_move_to(cr, px + 30.0, py + 12.0);
        cairo_set_source_rgba(cr, tr, tg, tb, fop);
        pango_cairo_show_layout(cr, fl);
        g_object_unref(fl);
    }

    // -----------------------------------------------------------------------
    // 9. WIDESCREEN 2×2 FINALE SUMMARY CARDS (Act 6 Recap — Audio-Synced & Clean!)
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

        double cw = 770.0, ch = 182.0, gap_x = 44.0, gap_y = 38.0;
        double x0 = (W - (2.0 * cw + gap_x)) * 0.5;
        double y0 = 262.0;

        for (int i = 0; i < 4; i++) {
            float t_in = (st->recap_card_t[i] > 0.1f) ? st->recap_card_t[i] : (3.0f + i * 2.2f);
            float p = smoothstepf(t_in, t_in + 0.65f, st->summary_local_t);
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
            pango_layout_set_font_description(tl, hud_get_cached_font("Inter Display Heavy 25"));
            pango_layout_set_text(tl, items[i].title, -1);
            cairo_move_to(cr, bx + 116.0, cy + 38.0);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, p);
            pango_cairo_show_layout(cr, tl);
            g_object_unref(tl);

            PangoLayout *dl = pango_cairo_create_layout(cr);
            pango_layout_set_font_description(dl, hud_get_cached_font("Inter Medium 16"));
            pango_layout_set_width(dl, (int)((cw - 176.0) * PANGO_SCALE));
            pango_layout_set_wrap(dl, PANGO_WRAP_WORD);
            pango_layout_set_text(dl, items[i].desc, -1);
            cairo_move_to(cr, bx + 116.0, cy + 92.0);
            cairo_set_source_rgba(cr, 0.80, 0.85, 0.91, p);
            pango_cairo_show_layout(cr, dl);
            g_object_unref(dl);
        }
    }

    // -----------------------------------------------------------------------
    // 10. CONCISE BOTTOM TAKEAWAY PILL (Clean YouTube Minimalist — No Text Wall!)
    // -----------------------------------------------------------------------
    if (st->sub_opacity > 0.01f && st->sub_pill_text) {
        double sop = st->sub_opacity;
        PangoLayout *pl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(pl, hud_get_cached_font("Inter Bold 18"));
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
        g_object_unref(pl);
    }

    // 11. Smooth dip-to-dark cinematic scene transition veil
    hud_draw_transition_veil(cr, W, H, st->transition_dim, 0.012, 0.024, 0.055, 0.92f);

    hud->cached_hash = h;
    hud->cached_prog_px = prog_px;
    hud->has_cache = 1;
    hud_build_active_spans(hud->surface, hud->width, hud->height, &hud->spans);

    // Fast span-accelerated 64-bit word-skipping premultiplied BGRA -> straight RGBA over Vulkan frame
    hud_composite_argb32_over_rgba8_spans(hud->surface, vk_rgba, hud->width, hud->height, &hud->spans);
}
