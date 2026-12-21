#include "hud_cairo.h"
#include "math3d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void rounded_rect_path(cairo_t *cr, double x, double y, double w, double h, double r) {
    double d = M_PI / 180.0;
    if (r > h * 0.5) r = h * 0.5;
    if (r > w * 0.5) r = w * 0.5;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r,     r, -90 * d,   0 * d);
    cairo_arc(cr, x + w - r, y + h - r, r,   0 * d,  90 * d);
    cairo_arc(cr, x + r,     y + h - r, r,  90 * d, 180 * d);
    cairo_arc(cr, x + r,     y + r,     r, 180 * d, 270 * d);
    cairo_close_path(cr);
}

static void theme_rgb(CalloutTheme th, double *r, double *g, double *b) {
    switch (th) {
        case THEME_CORAL: *r = 0.984; *g = 0.443; *b = 0.522; break;
        case THEME_GOLD:  *r = 0.984; *g = 0.749; *b = 0.141; break;
        case THEME_GREEN: *r = 0.290; *g = 0.871; *b = 0.502; break;
        case THEME_CYAN:
        default:          *r = 0.220; *g = 0.741; *b = 0.973; break;
    }
}

int hud_init(HudCairo *hud, int width, int height) {
    memset(hud, 0, sizeof(*hud));
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);

    // Pre-bake static top/bottom cinematic studio vignette once!
    hud->bg_vignette = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    cairo_t *vc = cairo_create(hud->bg_vignette);
    cairo_pattern_t *vgrad = cairo_pattern_create_linear(0, 0, 0, height);
    cairo_pattern_add_color_stop_rgba(vgrad, 0.00, 0.015, 0.027, 0.055, 0.74);
    cairo_pattern_add_color_stop_rgba(vgrad, 0.18, 0.015, 0.027, 0.055, 0.00);
    cairo_pattern_add_color_stop_rgba(vgrad, 0.72, 0.015, 0.027, 0.055, 0.00);
    cairo_pattern_add_color_stop_rgba(vgrad, 1.00, 0.015, 0.027, 0.055, 0.86);
    cairo_set_source(vc, vgrad);
    cairo_paint(vc);
    cairo_pattern_destroy(vgrad);
    cairo_destroy(vc);
    return 0;
}

void hud_destroy(HudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
    if (hud->bg_vignette) cairo_surface_destroy(hud->bg_vignette);
    memset(hud, 0, sizeof(*hud));
}

static void draw_pango_centered(cairo_t *cr, const char *markup, const char *font_desc,
                                double center_x, double top_y, double max_w,
                                double r, double g, double b, double alpha,
                                double line_spacing, int shadow) {
    if (!markup || !markup[0] || alpha <= 0.01) return;

    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font_desc);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
    pango_layout_set_width(layout, (int)(max_w * PANGO_SCALE));
    pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    if (line_spacing > 0.0) pango_layout_set_line_spacing(layout, (float)line_spacing);
    pango_layout_set_markup(layout, markup, -1);

    int lw, lh;
    pango_layout_get_pixel_size(layout, &lw, &lh);
    double draw_x = center_x - max_w * 0.5;

    if (shadow) {
        cairo_save(cr);
        cairo_move_to(cr, draw_x, top_y + 4.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.55 * alpha);
        pango_cairo_show_layout(cr, layout);
        cairo_restore(cr);
    }

    cairo_save(cr);
    cairo_move_to(cr, draw_x, top_y);
    cairo_set_source_rgba(cr, r, g, b, alpha);
    pango_cairo_show_layout(cr, layout);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
}

void hud_render_and_composite(HudCairo *hud, uint8_t *vk_rgba, const HudState *st) {
    cairo_t *cr = hud->cr;
    int W = hud->width, H = hud->height;

    // Clear transparent + paint pre-baked vignette
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(cr, hud->bg_vignette, 0, 0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // Smooth cinematic beat-to-beat dip veil (eliminates jarring hard 3D cuts!)
    if (st->transition_dim > 0.005f) {
        cairo_set_source_rgba(cr, 0.012, 0.020, 0.042, clampf(st->transition_dim, 0.0f, 1.0f));
        cairo_rectangle(cr, 0, 0, W, H);
        cairo_fill(cr);
    }

    // -----------------------------------------------------------------------
    // 1. SLEEK TOP PROGRESS BAR (No chapter badge!)
    // -----------------------------------------------------------------------
    double bar_x = 84.0;
    double bar_w = (W - 84.0) - bar_x;
    double bar_y = 104.0;
    rounded_rect_path(cr, bar_x, bar_y, bar_w, 6.0, 3.0);
    cairo_set_source_rgba(cr, 0.580, 0.639, 0.722, 0.22);
    cairo_fill(cr);

    double fill_w = bar_w * clampf(st->progress, 0.0f, 1.0f);
    if (fill_w > 2.0) {
        rounded_rect_path(cr, bar_x, bar_y, fill_w, 6.0, 3.0);
        cairo_pattern_t *pg = cairo_pattern_create_linear(bar_x, 0, bar_x + bar_w, 0);
        cairo_pattern_add_color_stop_rgba(pg, 0.0, 0.220, 0.741, 0.973, 1.0);
        cairo_pattern_add_color_stop_rgba(pg, 0.55, 0.506, 0.549, 0.973, 1.0);
        cairo_pattern_add_color_stop_rgba(pg, 1.0, 0.984, 0.749, 0.141, 1.0);
        cairo_set_source(cr, pg);
        cairo_fill(cr);
        cairo_pattern_destroy(pg);
    }

    // -----------------------------------------------------------------------
    // 2. UPPER SAFE BOLD HEADLINE (Clean, no chapter kicker!)
    // -----------------------------------------------------------------------
    if (st->head_opacity > 0.01f && st->headline_markup) {
        draw_pango_centered(cr, st->headline_markup, "Inter Display Heavy 46",
                            W * 0.5, 162.0 + st->head_slide_y, 960.0,
                            1.0, 1.0, 1.0, st->head_opacity, 1.06, 1);
    }

    // -----------------------------------------------------------------------
    // 2B. LIVE ANIMATED FORMULA & V / A / Ω-W METER (Ohm's Law & Watts Beats)
    // -----------------------------------------------------------------------
    if (st->meter.enabled && st->meter.opacity > 0.01f) {
        double mop = st->meter.opacity;
        double mw = 860.0, mh = 148.0;
        double mx = (W - mw) * 0.5;
        double my = 296.0;

        rounded_rect_path(cr, mx, my + 8.0, mw, mh, 24.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.36 * mop);
        cairo_fill(cr);

        rounded_rect_path(cr, mx, my, mw, mh, 24.0);
        cairo_set_source_rgba(cr, 0.035, 0.059, 0.114, 0.88 * mop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.38 * mop);
        cairo_stroke(cr);

        if (st->meter.formula_text) {
            draw_pango_centered(cr, st->meter.formula_text, "Inter Bold 22",
                                W * 0.5, my + 18.0, mw - 40.0,
                                0.96, 0.98, 1.0, mop, 1.0, 0);
        }

        const struct {
            const char *title;
            const char *val;
            float frac;
            CalloutTheme th;
        } bars[3] = {
            { "VOLTS", st->meter.v_label, st->meter.v_frac, THEME_GOLD },
            { "AMPS",  st->meter.a_label, st->meter.a_frac, THEME_CYAN },
            { st->meter.r_title ? st->meter.r_title : "OHMS", st->meter.r_label, st->meter.r_frac, THEME_CORAL },
        };

        double col_w = (mw - 84.0) / 3.0;
        for (int i = 0; i < 3; i++) {
            double bx = mx + 28.0 + i * (col_w + 14.0);
            double by = my + 66.0;
            double tr, tg, tb;
            theme_rgb(bars[i].th, &tr, &tg, &tb);

            // Title & live value
            PangoLayout *tl = pango_cairo_create_layout(cr);
            PangoFontDescription *td = pango_font_description_from_string("Inter Bold 14");
            pango_layout_set_font_description(tl, td);
            pango_layout_set_text(tl, bars[i].title, -1);
            cairo_move_to(cr, bx, by);
            cairo_set_source_rgba(cr, 0.64, 0.72, 0.82, mop);
            pango_cairo_show_layout(cr, tl);
            pango_font_description_free(td);
            g_object_unref(tl);

            if (bars[i].val) {
                PangoLayout *vl = pango_cairo_create_layout(cr);
                PangoFontDescription *vd = pango_font_description_from_string("Inter Display Heavy 20");
                pango_layout_set_font_description(vl, vd);
                pango_layout_set_text(vl, bars[i].val, -1);
                int vw, vh;
                pango_layout_get_pixel_size(vl, &vw, &vh);
                cairo_move_to(cr, bx + col_w - vw, by - 4.0);
                cairo_set_source_rgba(cr, tr, tg, tb, mop);
                pango_cairo_show_layout(cr, vl);
                pango_font_description_free(vd);
                g_object_unref(vl);
            }

            // Gauge track
            double ty = by + 34.0;
            rounded_rect_path(cr, bx, ty, col_w, 14.0, 7.0);
            cairo_set_source_rgba(cr, 0.30, 0.38, 0.50, 0.32 * mop);
            cairo_fill(cr);

            double fw = col_w * clampf(bars[i].frac, 0.04f, 1.0f);
            rounded_rect_path(cr, bx, ty, fw, 14.0, 7.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.92 * mop);
            cairo_fill(cr);
        }
    }

    // -----------------------------------------------------------------------
    // 3. 3D-PROJECTED CALLOUTS + DASHED LEADER LINES (Up to 6 callouts!)
    // -----------------------------------------------------------------------
    for (int i = 0; i < st->callout_count && i < MAX_CALLOUTS; i++) {
        const HudCallout *c = &st->callouts[i];
        if (c->opacity <= 0.01f || !c->label) continue;

        double tr, tg, tb;
        theme_rgb(c->theme, &tr, &tg, &tb);

        // Dashed leader line from 3D projected anchor to label center
        cairo_save(cr);
        double dashes[2] = {6.0, 6.0};
        cairo_set_dash(cr, dashes, 2, 0.0);
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.85 * c->opacity);
        cairo_move_to(cr, c->anchor_x, c->anchor_y);
        cairo_line_to(cr, c->label_x, c->label_y);
        cairo_stroke(cr);
        cairo_restore(cr);

        // Glowing anchor point + ring
        cairo_arc(cr, c->anchor_x, c->anchor_y, 6.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, c->opacity);
        cairo_fill(cr);

        cairo_arc(cr, c->anchor_x, c->anchor_y, 12.5, 0, 2 * M_PI);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.45 * c->opacity);
        cairo_stroke(cr);

        // Measure pill text
        PangoLayout *cl = pango_cairo_create_layout(cr);
        PangoFontDescription *cd = pango_font_description_from_string("Inter Bold 18");
        pango_layout_set_font_description(cl, cd);
        pango_layout_set_text(cl, c->label, -1);
        int cw, ch;
        pango_layout_get_pixel_size(cl, &cw, &ch);

        double pw = cw + 54.0;
        double ph = ch + 22.0;
        double px = c->label_x - pw * 0.5;
        double py = c->label_y - ph * 0.5;

        rounded_rect_path(cr, px, py, pw, ph, 15.0);
        cairo_set_source_rgba(cr, 0.031, 0.055, 0.110, 0.90 * c->opacity);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.68 * c->opacity);
        cairo_stroke(cr);

        // Accent dot inside pill
        cairo_arc(cr, px + 22.0, py + ph * 0.5, 6.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, c->opacity);
        cairo_fill(cr);

        cairo_move_to(cr, px + 36.0, py + (ph - ch) * 0.5);
        cairo_set_source_rgba(cr, 0.973, 0.980, 0.988, c->opacity);
        pango_cairo_show_layout(cr, cl);

        pango_font_description_free(cd);
        g_object_unref(cl);
    }

    // -----------------------------------------------------------------------
    // 3B. MINI "PREDICT WHAT HAPPENS" COUNTDOWN PILL (Reels/TikTok Hook!)
    // -----------------------------------------------------------------------
    if (st->quiz_secs > 0.01f && st->quiz_opacity > 0.01f && st->quiz_prompt) {
        double qop = st->quiz_opacity;
        PangoLayout *ql = pango_cairo_create_layout(cr);
        PangoFontDescription *qd = pango_font_description_from_string("Inter Bold 22");
        pango_layout_set_font_description(ql, qd);
        pango_layout_set_text(ql, st->quiz_prompt, -1);
        int qw, qh;
        pango_layout_get_pixel_size(ql, &qw, &qh);

        double pw = qw + 114.0;
        double ph = 72.0;
        double px = (W - pw) * 0.5;
        double py = 298.0;

        rounded_rect_path(cr, px, py + 8.0, pw, ph, ph * 0.5);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.45 * qop);
        cairo_fill(cr);

        rounded_rect_path(cr, px, py, pw, ph, ph * 0.5);
        cairo_set_source_rgba(cr, 0.055, 0.082, 0.165, 0.94 * qop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.82 * qop);
        cairo_stroke(cr);

        // Circular countdown ring on the left inside the pill
        double rcx = px + 40.0, rcy = py + ph * 0.5;
        double frac = clampf(st->quiz_secs / 3.0f, 0.0f, 1.0f);
        cairo_arc(cr, rcx, rcy, 22.0, 0, 2 * M_PI);
        cairo_set_line_width(cr, 4.0);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.22 * qop);
        cairo_stroke(cr);

        cairo_arc(cr, rcx, rcy, 22.0, -M_PI * 0.5, -M_PI * 0.5 + 2.0 * M_PI * frac);
        cairo_set_line_width(cr, 4.5);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, qop);
        cairo_stroke(cr);

        char nbuf[16];
        int sec_num = (int)ceilf(st->quiz_secs);
        if (sec_num < 1) sec_num = 1;
        snprintf(nbuf, sizeof(nbuf), "%d", sec_num);
        PangoLayout *nl = pango_cairo_create_layout(cr);
        PangoFontDescription *nd = pango_font_description_from_string("Inter Display Heavy 22");
        pango_layout_set_font_description(nl, nd);
        pango_layout_set_text(nl, nbuf, -1);
        int nw, nh;
        pango_layout_get_pixel_size(nl, &nw, &nh);
        cairo_move_to(cr, rcx - nw * 0.5, rcy - nh * 0.5);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, qop);
        pango_cairo_show_layout(cr, nl);
        pango_font_description_free(nd);
        g_object_unref(nl);

        cairo_move_to(cr, px + 80.0, py + (ph - qh) * 0.5);
        cairo_set_source_rgba(cr, 1.0, 0.98, 0.92, qop);
        pango_cairo_show_layout(cr, ql);
        pango_font_description_free(qd);
        g_object_unref(ql);
    }

    // -----------------------------------------------------------------------
    // 3C. STAGGERED 4-KEY SUMMARY CARDS (Finale Recap — No "Thanks for watching"!)
    // -----------------------------------------------------------------------
    if (st->summary_local_t >= 0.0f) {
        const struct {
            const char *sym;
            const char *title;
            const char *desc;
            CalloutTheme theme;
        } items[4] = {
            { "V", "Voltage (Volts)",    "The electrical push driving electrons",  THEME_GOLD  },
            { "A", "Current (Amps)",     "How many electrons flow per second",     THEME_CYAN  },
            { "Ω", "Resistance (Ohms)",  "Slows flow to create heat & light",      THEME_CORAL },
            { "W", "Power (Watts)",      "Total energy delivered: Volts × Amps",   THEME_GREEN },
        };

        double card_w = 860.0;
        double card_h = 126.0;
        double start_y = 355.0;
        double gap = 22.0;
        double cx = (W - card_w) * 0.5;

        for (int i = 0; i < 4; i++) {
            float p = smoothstepf(0.30f + i * 0.65f, 0.90f + i * 0.65f, st->summary_local_t);
            if (p <= 0.01f) continue;
            double slide = (1.0 - ease_out_cubic(p)) * 24.0;
            double cy = start_y + i * (card_h + gap) + slide;

            double tr, tg, tb;
            theme_rgb(items[i].theme, &tr, &tg, &tb);

            // Shadow
            rounded_rect_path(cr, cx, cy + 10.0, card_w, card_h, 26.0);
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.44 * p);
            cairo_fill(cr);

            // Card body
            rounded_rect_path(cr, cx, cy, card_w, card_h, 26.0);
            cairo_set_source_rgba(cr, 0.035, 0.059, 0.114, 0.88 * p);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.6);
            cairo_set_source_rgba(cr, 0.580, 0.639, 0.722, 0.28 * p);
            cairo_stroke(cr);

            // Colored square icon badge
            double bx = cx + 30.0, by = cy + (card_h - 72.0) * 0.5;
            rounded_rect_path(cr, bx, by, 72.0, 72.0, 20.0);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.16 * p);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.6);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.50 * p);
            cairo_stroke(cr);

            // Symbol inside badge
            PangoLayout *sl = pango_cairo_create_layout(cr);
            PangoFontDescription *sd = pango_font_description_from_string("Inter Display Heavy 28");
            pango_layout_set_font_description(sl, sd);
            pango_layout_set_text(sl, items[i].sym, -1);
            int sw, sh;
            pango_layout_get_pixel_size(sl, &sw, &sh);
            cairo_move_to(cr, bx + (72.0 - sw) * 0.5, by + (72.0 - sh) * 0.5);
            cairo_set_source_rgba(cr, tr, tg, tb, p);
            pango_cairo_show_layout(cr, sl);
            pango_font_description_free(sd);
            g_object_unref(sl);

            // Title & description
            PangoLayout *tl = pango_cairo_create_layout(cr);
            PangoFontDescription *td = pango_font_description_from_string("Inter Bold 24");
            pango_layout_set_font_description(tl, td);
            pango_layout_set_text(tl, items[i].title, -1);
            cairo_move_to(cr, bx + 96.0, cy + 25.0);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, p);
            pango_cairo_show_layout(cr, tl);
            pango_font_description_free(td);
            g_object_unref(tl);

            PangoLayout *dl = pango_cairo_create_layout(cr);
            PangoFontDescription *dd = pango_font_description_from_string("Inter Medium 19");
            pango_layout_set_font_description(dl, dd);
            pango_layout_set_text(dl, items[i].desc, -1);
            cairo_move_to(cr, bx + 96.0, cy + 68.0);
            cairo_set_source_rgba(cr, 0.796, 0.835, 0.882, p);
            pango_cairo_show_layout(cr, dl);
            pango_font_description_free(dd);
            g_object_unref(dl);
        }
    }

    // -----------------------------------------------------------------------
    // 4. LOWER-SAFE CAPTION CARD + SUB-PILL (True Instagram Reels / TikTok Safe Zone!)
    //    Keeps caption + sub-pill completely above bottom y = 1525 UI chrome
    // -----------------------------------------------------------------------
    double card_bottom = H - 465.0; // 1455px -> sub-pill sits ~1472..1522px!
    if (st->cap_opacity > 0.01f && st->caption_markup) {
        PangoLayout *cap_lay = pango_cairo_create_layout(cr);
        PangoFontDescription *cap_desc = pango_font_description_from_string("Inter Medium 27");
        pango_layout_set_font_description(cap_lay, cap_desc);
        pango_layout_set_alignment(cap_lay, PANGO_ALIGN_CENTER);
        pango_layout_set_width(cap_lay, (int)(800.0 * PANGO_SCALE));
        pango_layout_set_wrap(cap_lay, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_line_spacing(cap_lay, 1.24f);
        pango_layout_set_markup(cap_lay, st->caption_markup, -1);

        int tw, th;
        pango_layout_get_pixel_size(cap_lay, &tw, &th);
        double card_w = 876.0;
        double card_h = th + 52.0;
        double card_x = (W - card_w) * 0.5;
        double card_y = card_bottom - card_h + st->cap_slide_y;

        // Subtle shadow
        rounded_rect_path(cr, card_x, card_y + 10.0, card_w, card_h, 28.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.42 * st->cap_opacity);
        cairo_fill(cr);

        // Dark frosted card
        rounded_rect_path(cr, card_x, card_y, card_w, card_h, 28.0);
        cairo_set_source_rgba(cr, 0.035, 0.059, 0.114, 0.88 * st->cap_opacity);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.580, 0.639, 0.722, 0.28 * st->cap_opacity);
        cairo_stroke(cr);

        cairo_move_to(cr, card_x + 38.0, card_y + 26.0);
        cairo_set_source_rgba(cr, 0.886, 0.910, 0.941, st->cap_opacity);
        pango_cairo_show_layout(cr, cap_lay);

        pango_font_description_free(cap_desc);
        g_object_unref(cap_lay);
    }

    if (st->sub_opacity > 0.01f && st->sub_pill_text) {
        PangoLayout *sl = pango_cairo_create_layout(cr);
        PangoFontDescription *sd = pango_font_description_from_string("Inter Bold 19");
        pango_layout_set_font_description(sl, sd);
        pango_layout_set_text(sl, st->sub_pill_text, -1);
        int sw, sh;
        pango_layout_get_pixel_size(sl, &sw, &sh);

        double pw = sw + 52.0;
        double ph = sh + 22.0;
        double px = (W - pw) * 0.5;
        double py = card_bottom + 16.0 + st->sub_slide_y;

        rounded_rect_path(cr, px, py, pw, ph, ph * 0.5);
        cairo_set_source_rgba(cr, 0.059, 0.090, 0.165, 0.92 * st->sub_opacity);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.44 * st->sub_opacity);
        cairo_stroke(cr);

        cairo_move_to(cr, px + 29.0, py + (ph - sh) * 0.5);
        cairo_set_source_rgba(cr, 0.878, 0.949, 0.996, st->sub_opacity);
        pango_cairo_show_layout(cr, sl);

        pango_font_description_free(sd);
        g_object_unref(sl);
    }

    cairo_surface_flush(hud->surface);

    // Fast premultiplied BGRA (Cairo) OVER RGBA8 (Vulkan staging buffer)
    const uint8_t *src = cairo_image_surface_get_data(hud->surface);
    size_t pixel_count = (size_t)W * (size_t)H;
    for (size_t i = 0; i < pixel_count; i++) {
        size_t idx = i * 4;
        uint32_t sa = src[idx + 3];
        if (sa == 0) continue;
        if (sa == 255) {
            vk_rgba[idx + 0] = src[idx + 2];
            vk_rgba[idx + 1] = src[idx + 1];
            vk_rgba[idx + 2] = src[idx + 0];
            vk_rgba[idx + 3] = 255;
        } else {
            uint32_t inv_a = 255 - sa;
            uint32_t dr = vk_rgba[idx + 0];
            uint32_t dg = vk_rgba[idx + 1];
            uint32_t db = vk_rgba[idx + 2];
            uint32_t or_ = src[idx + 2] + ((dr * inv_a + 127) >> 8);
            uint32_t og_ = src[idx + 1] + ((dg * inv_a + 127) >> 8);
            uint32_t ob_ = src[idx + 0] + ((db * inv_a + 127) >> 8);
            vk_rgba[idx + 0] = (uint8_t)(or_ > 255 ? 255 : or_);
            vk_rgba[idx + 1] = (uint8_t)(og_ > 255 ? 255 : og_);
            vk_rgba[idx + 2] = (uint8_t)(ob_ > 255 ? 255 : ob_);
            vk_rgba[idx + 3] = 255;
        }
    }
}

int save_rgba_png(const char *path, const uint8_t *rgba, int width, int height) {
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, width, height);
    uint8_t *dst = cairo_image_surface_get_data(s);
    size_t n = (size_t)width * (size_t)height;
    for (size_t i = 0; i < n; i++) {
        dst[i * 4 + 0] = rgba[i * 4 + 2];
        dst[i * 4 + 1] = rgba[i * 4 + 1];
        dst[i * 4 + 2] = rgba[i * 4 + 0];
        dst[i * 4 + 3] = 255;
    }
    cairo_surface_mark_dirty(s);
    cairo_status_t st = cairo_surface_write_to_png(s, path);
    cairo_surface_destroy(s);
    return (st == CAIRO_STATUS_SUCCESS) ? 0 : -1;
}
