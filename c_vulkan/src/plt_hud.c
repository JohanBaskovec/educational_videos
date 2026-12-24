#include "plt_hud.h"
#include "hud_common.h"
#include "math3d.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void plt_hud_init(PltHudCairo *hud, int width, int height) {
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);
}

void plt_hud_destroy(PltHudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
    memset(hud, 0, sizeof(*hud));
}

static void draw_chevron_arrow(cairo_t *cr, double x, double y, double ang, double sz,
                               double r, double g, double b, double a) {
    if (a <= 0.02) return;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, ang);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_width(cr, 7.0);
    cairo_set_source_rgba(cr, 0.02, 0.05, 0.04, 0.55 * a);
    cairo_move_to(cr, -sz * 0.65, -sz * 0.55);
    cairo_line_to(cr,  sz * 0.45,  0.0);
    cairo_line_to(cr, -sz * 0.65,  sz * 0.55);
    cairo_stroke(cr);
    cairo_set_line_width(cr, 3.6);
    cairo_set_source_rgba(cr, r, g, b, 0.96 * a);
    cairo_move_to(cr, -sz * 0.65, -sz * 0.55);
    cairo_line_to(cr,  sz * 0.45,  0.0);
    cairo_line_to(cr, -sz * 0.65,  sz * 0.55);
    cairo_stroke(cr);
    cairo_restore(cr);
}

static void fmt_fr_decimal(char *buf) {
    for (char *p = buf; *p; p++) {
        if (*p == '.') *p = ',';
    }
}

static void draw_anim_overlay(cairo_t *cr, double W, double H, const PltHudState *st) {
    if (st->anim == PLT_ANIM_NONE || st->anim_alpha <= 0.02f) return;
    double a = clampf(st->anim_alpha, 0.0f, 1.0f);
    double t = (double)st->anim_time;

    if (st->anim == PLT_ANIM_FLOW_UP_BLUE) {
        for (int i = 0; i < 6; i++) {
            double p = fmod(t * 0.52 + i / 6.0, 1.0);
            double y = H * (0.84 - p * 0.64);
            double env = sin(p * M_PI);
            draw_chevron_arrow(cr, W * 0.47, y, -M_PI * 0.5, 16.0, 0.45, 0.94, 1.0, a * env * 0.90);
            draw_chevron_arrow(cr, W * 0.53, y - 22.0, -M_PI * 0.5, 16.0, 0.45, 0.94, 1.0, a * env * 0.90);
        }
    } else if (st->anim == PLT_ANIM_TWO_WAY_SAP) {
        // Concentric woody branch: sapphire-blue xylem inside central core (v=0.508),
        // golden-amber phloem flowing opposite direction along BOTH top & bottom outer rims (v=0.450 & 0.568)
        for (int i = 0; i < 5; i++) {
            double p = fmod(t * 0.55 + i / 5.0, 1.0);
            double env = sin(p * M_PI);
            double x_up = W * (0.71 - p * 0.42);
            double x_dn = W * (0.29 + p * 0.42);
            draw_chevron_arrow(cr, x_up, H * 0.508, M_PI, 15.0, 0.38, 0.92, 1.0, a * env);
            draw_chevron_arrow(cr, x_dn, H * 0.450, 0.0,  11.5, 1.0, 0.86, 0.28, a * env * 0.92);
            draw_chevron_arrow(cr, x_dn, H * 0.568, 0.0,  11.5, 1.0, 0.86, 0.28, a * env * 0.92);
        }
    } else if (st->anim == PLT_ANIM_STOMA_EXCHANGE) {
        for (int i = 0; i < 4; i++) {
            double p = fmod(t * 0.48 + i / 4.0, 1.0);
            double env = sin(p * M_PI);
            draw_chevron_arrow(cr, W * 0.45, H * (0.74 - p * 0.46), -M_PI * 0.5, 15.0, 0.38, 0.96, 0.52, a * env);
            draw_chevron_arrow(cr, W * 0.55, H * (0.28 + p * 0.46),  M_PI * 0.5, 15.0, 0.42, 0.90, 1.0,  a * env);
        }
    } else if (st->anim == PLT_ANIM_NAIL_HEIGHT) {
        double y_nail = H * 0.515;
        double dashes[2] = { 10.0, 7.0 };
        cairo_save(cr);
        cairo_set_dash(cr, dashes, 2, -t * 28.0);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, 1.0, 0.88, 0.32, 0.92 * a);
        cairo_move_to(cr, 110.0, y_nail);
        cairo_line_to(cr, W - 110.0, y_nail);
        cairo_stroke(cr);
        cairo_restore(cr);

        double bx = 110.0;
        cairo_set_line_width(cr, 2.8);
        cairo_set_source_rgba(cr, 1.0, 0.88, 0.32, 0.92 * a);
        cairo_move_to(cr, bx, H - 55.0);
        cairo_line_to(cr, bx, y_nail);
        cairo_stroke(cr);
        hud_rounded_rect(cr, bx - 58.0, y_nail - 22.0, 116.0, 38.0, 19.0);
        cairo_set_source_rgba(cr, 0.04, 0.09, 0.06, 0.88 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 1.0, 0.88, 0.32, 0.92 * a);
        cairo_stroke(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 13.5", "1,00 m", bx, y_nail - 13.0,
                              PANGO_ALIGN_CENTER, 0, 1.0, 0.92, 0.42, a, 0);
    } else if (st->anim == PLT_ANIM_AUXIN_CURVE) {
        for (int i = 0; i < 4; i++) {
            double p = fmod(t * 0.50 + i / 4.0, 1.0);
            double env = sin(p * M_PI);
            double x = W * (0.435 - p * 0.055);
            double y = H * (0.34 + p * 0.44);
            draw_chevron_arrow(cr, x, y, M_PI * 0.58, 15.0, 1.0, 0.84, 0.24, a * env);
        }
        double p2 = fmod(t * 0.45, 1.0);
        double env2 = sin(p2 * M_PI);
        draw_chevron_arrow(cr, W * (0.56 + p2 * 0.10), H * (0.34 - p2 * 0.05), -0.42, 18.0, 0.42, 0.98, 0.52, a * env2);
    } else if (st->anim == PLT_ANIM_ROOT_BEND) {
        for (int i = 0; i < 4; i++) {
            double p = fmod(t * 0.48 + i / 4.0, 1.0);
            double env = sin(p * M_PI);
            double x = W * (0.52 + 0.11 * sin(p * M_PI * 0.5));
            double y = H * (0.36 + p * 0.48);
            double ang = 0.25 + p * 1.25;
            draw_chevron_arrow(cr, x, y, ang, 15.0, 0.42, 0.96, 0.58, a * env);
        }
    } else if (st->anim == PLT_ANIM_CHLORO_DRAIN) {
        for (int i = 0; i < 5; i++) {
            double p = fmod(t * 0.48 + i / 5.0, 1.0);
            double env = sin(p * M_PI);
            double x = W * (0.78 - p * 0.56);
            draw_chevron_arrow(cr, x, H * 0.515, M_PI, 16.0, 0.36, 0.96, 0.48, a * env);
        }
    } else if (st->anim == PLT_ANIM_ATP_SPIN) {
        // Live spinning ATP synthase molecular rotor: 3 tilted elliptical golden speed-arcs + rising cyan protons
        double cx = W * 0.515, cy = H * 0.365;
        double rx = 250.0, ry = 82.0;
        double spin = t * 5.2;
        cairo_save(cr);
        cairo_translate(cr, cx, cy);
        cairo_rotate(cr, 0.14);
        for (int k = 0; k < 3; k++) {
            double base_ang = spin + k * (2.0 * M_PI / 3.0);
            // Tapered glowing orbital trail (14 segments)
            for (int s = 0; s < 14; s++) {
                double f0 = (double)s / 14.0;
                double f1 = (double)(s + 1) / 14.0;
                double a0 = base_ang - f0 * 1.15;
                double a1 = base_ang - f1 * 1.15;
                double fade = (1.0 - f0) * (1.0 - f0) * a;
                // Slightly dimmer on back half (sin < 0) for 3D depth around crown
                double depth = (sin(a0) > 0.0) ? 0.92 : 0.34;
                cairo_set_line_width(cr, 2.0 + 4.5 * (1.0 - f0));
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                cairo_set_source_rgba(cr, 1.0, 0.88, 0.36, fade * depth * 0.85);
                cairo_move_to(cr, cos(a0) * rx, sin(a0) * ry);
                cairo_line_to(cr, cos(a1) * rx, sin(a1) * ry);
                cairo_stroke(cr);
            }
            // Bright arrowhead tip on front side
            double hx = cos(base_ang) * rx, hy = sin(base_ang) * ry;
            double tx = -sin(base_ang) * rx, ty = cos(base_ang) * ry;
            double tang = atan2(ty, tx);
            double h_depth = (sin(base_ang) > 0.0) ? 0.96 : 0.38;
            draw_chevron_arrow(cr, hx, hy, tang, 12.0, 1.0, 0.93, 0.48, a * h_depth);
        }
        cairo_restore(cr);

        // Rising cyan proton stream up the stalk
        for (int i = 0; i < 4; i++) {
            double p = fmod(t * 0.85 + i / 4.0, 1.0);
            double env = sin(p * M_PI);
            double px = W * (0.48 + 0.025 * sin(p * M_PI * 2.5 + i));
            double py = H * (0.86 - p * 0.34);
            draw_chevron_arrow(cr, px, py, -M_PI * 0.5, 13.0, 0.38, 0.92, 1.0, a * env * 0.88);
        }
    } else if (st->anim == PLT_ANIM_CHLORO_ABSORB) {
        // Emerald green reflected pulses bouncing cleanly up-right off leaf surface
        for (int i = 0; i < 3; i++) {
            double p = fmod(t * 0.55 + i / 3.0, 1.0);
            double env = sin(p * M_PI);
            double rx = W * (0.49 + p * 0.25);
            double ry = H * (0.48 - p * 0.30);
            draw_chevron_arrow(cr, rx, ry, -0.68, 15.0, 0.34, 0.98, 0.48, a * env * 0.88);
        }
    }
}

static void draw_plt_widget(cairo_t *cr, double W, double H, const PltHudState *st) {
    if (st->widget == PLT_WIDGET_NONE || st->widget_alpha <= 0.02f) return;
    double a = clampf(st->widget_alpha, 0.0f, 1.0f);

    if (st->widget == PLT_WIDGET_VAN_HELMONT) {
        // Sleek bottom-left Van Helmont Live Mass Comparator!
        double pw = 420.0, ph = 138.0;
        double px = 42.0, py = H - ph - 44.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.03, 0.08, 0.05, 0.85 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.96, 0.82, 0.30, 0.72 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11", "EXPÉRIENCE TYPE VAN HELMONT (1648)", px + 18.0, py + 12.0,
                              PANGO_ALIGN_LEFT, 388.0, 0.98, 0.88, 0.45, 0.96 * a, 0);

        char buf_tree[64], buf_soil[64];
        if (st->w_val1 < 1.0f) snprintf(buf_tree, sizeof(buf_tree), "Chêne : %.0f g", st->w_val1 * 1000.0f);
        else snprintf(buf_tree, sizeof(buf_tree), "Chêne : %.0f kg", st->w_val1);
        snprintf(buf_soil, sizeof(buf_soil), "Terre du bac : %.1f kg", st->w_val2);
        fmt_fr_decimal(buf_soil);

        // Tree mass bar (climbs dramatically!)
        double tree_frac = clampf(st->w_val1 / 450.0f, 0.02f, 1.0f);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 13", buf_tree, px + 18.0, py + 40.0,
                              PANGO_ALIGN_LEFT, 380.0, 0.56, 0.96, 0.58, a, 0);
        hud_rounded_rect(cr, px + 18.0, py + 64.0, pw - 36.0, 12.0, 6.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14 * a);
        cairo_fill(cr);
        hud_rounded_rect(cr, px + 18.0, py + 64.0, (pw - 36.0) * tree_frac, 12.0, 6.0);
        cairo_set_source_rgba(cr, 0.32, 0.88, 0.44, 0.95 * a);
        cairo_fill(cr);

        // Soil mass bar (barely budges: 100,0 -> 99,9 kg!)
        double soil_frac = clampf(st->w_val2 / 100.0f, 0.0f, 1.0f);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 13", buf_soil, px + 18.0, py + 86.0,
                              PANGO_ALIGN_LEFT, 380.0, 0.45, 0.86, 1.0, a, 0);
        hud_rounded_rect(cr, px + 18.0, py + 110.0, pw - 36.0, 12.0, 6.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14 * a);
        cairo_fill(cr);
        hud_rounded_rect(cr, px + 18.0, py + 110.0, (pw - 36.0) * soil_frac, 12.0, 6.0);
        cairo_set_source_rgba(cr, 0.24, 0.76, 0.98, 0.95 * a);
        cairo_fill(cr);

    } else if (st->widget == PLT_WIDGET_AIR_WOOD) {
        // Bottom-center animated Air + Water (welded by light) vs Soil dry-mass bar!
        double pw = 760.0, ph = 104.0;
        double px = (W - pw) * 0.5, py = H - ph - 40.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.03, 0.08, 0.05, 0.86 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.98, 0.86, 0.34, 0.75 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 12.5", "ORIGINE DE LA MATIÈRE SÈCHE DU CHÊNE", px + pw * 0.5, py + 11.0,
                              PANGO_ALIGN_CENTER, 0, 0.96, 0.98, 0.90, 0.96 * a, 0);

        double f = clampf(st->w_val1, 0.0f, 1.0f);
        double bx = px + 26.0, by = py + 42.0, bw = pw - 52.0, bh = 22.0;
        hud_rounded_rect(cr, bx, by, bw, bh, 11.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.12 * a);
        cairo_fill(cr);
        // 95% Air (CO2) + Water (emerald -> gold gradient)
        double air_w = bw * 0.945 * f;
        if (air_w > 4.0) {
            hud_rounded_rect(cr, bx, by, air_w, bh, 11.0);
            cairo_pattern_t *g = cairo_pattern_create_linear(bx, 0, bx + bw, 0);
            cairo_pattern_add_color_stop_rgba(g, 0.0, 0.24, 0.84, 0.45, 0.96 * a);
            cairo_pattern_add_color_stop_rgba(g, 1.0, 0.98, 0.82, 0.26, 0.96 * a);
            cairo_set_source(cr, g);
            cairo_fill(cr);
            cairo_pattern_destroy(g);
        }
        // 5% Minerals from soil
        if (f > 0.75) {
            double sw = bw * 0.05 * ((f - 0.75) / 0.25);
            hud_rounded_rect(cr, bx + bw - sw, by, sw, bh, 6.0);
            cairo_set_source_rgba(cr, 0.76, 0.48, 0.24, 0.95 * a);
            cairo_fill(cr);
        }
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "~95 % Air (CO₂) + Eau  (soudés par la lumière)", bx + 4.0, py + 72.0,
                              PANGO_ALIGN_LEFT, 480.0, 0.98, 0.92, 0.48, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "~5 % Minéraux du sol", bx + bw - 224.0, py + 72.0,
                              PANGO_ALIGN_RIGHT, 220.0, 0.90, 0.68, 0.44, a, 0);

    } else if (st->widget == PLT_WIDGET_STARCH_BAT) {
        // Sleek bottom-left Golden Starch Battery Gauge!
        double pw = 345.0, ph = 96.0;
        double px = 42.0, py = H - ph - 44.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.06, 0.05, 0.02, 0.86 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.98, 0.80, 0.24, 0.78 * a);
        cairo_stroke(cr);

        char lbl[64];
        snprintf(lbl, sizeof(lbl), "BATTERIE D'AMIDON · %.0f %%", clampf(st->w_val1, 0.0f, 1.0f) * 100.0f);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 12.5", lbl, px + 18.0, py + 14.0,
                              PANGO_ALIGN_LEFT, 310.0, 1.0, 0.92, 0.46, a, 0);

        // Battery outline + terminal nub
        double bx = px + 18.0, by = py + 46.0, bw = pw - 48.0, bh = 32.0;
        hud_rounded_rect(cr, bx, by, bw, bh, 7.0);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 1.0, 0.88, 0.42, 0.80 * a);
        cairo_stroke(cr);
        hud_rounded_rect(cr, bx + bw + 2.0, by + 9.0, 7.0, 14.0, 3.0);
        cairo_set_source_rgba(cr, 1.0, 0.88, 0.42, 0.80 * a);
        cairo_fill(cr);

        double fill_w = (bw - 8.0) * clampf(st->w_val1, 0.0f, 1.0f);
        if (fill_w > 2.0) {
            hud_rounded_rect(cr, bx + 4.0, by + 4.0, fill_w, bh - 8.0, 4.0);
            cairo_set_source_rgba(cr, 0.98, 0.78, 0.18, 0.95 * a);
            cairo_fill(cr);
        }

    } else if (st->widget == PLT_WIDGET_GRAVITY_LEVEL) {
        // Interactive Living Marble-Level Cell Inset showing golden statoliths visibly tumbling under gravity!
        double pw = 310.0, ph = 216.0;
        double px = 42.0, py = 205.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.03, 0.07, 0.05, 0.86 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.98, 0.84, 0.30, 0.76 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "NIVEAU À BILLES CELLULAIRE", px + pw * 0.5, py + 12.0,
                              PANGO_ALIGN_CENTER, 0, 1.0, 0.92, 0.50, 0.96 * a, 0);

        // Tilted translucent plant cell chamber centered inside the widget
        double cx = px + pw * 0.43, cy = py + 116.0;
        double tilt = (double)st->w_val1 * 3.2; // crisp ~52 deg tilt so the tumble is unmistakable!
        double cw = 96.0, ch = 108.0;

        cairo_save(cr);
        cairo_translate(cr, cx, cy);
        cairo_rotate(cr, tilt);
        hud_rounded_rect(cr, -cw * 0.5, -ch * 0.5, cw, ch, 16.0);
        cairo_set_source_rgba(cr, 0.18, 0.45, 0.24, 0.42 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 3.0);
        cairo_set_source_rgba(cr, 0.55, 0.94, 0.48, 0.88 * a);
        cairo_stroke(cr);

        // 7 heavy golden statolith marbles physically rolling toward the true gravity-down wall/corner!
        double roll_x = clampf((float)(sin(tilt) * 44.0), -30.0f, 30.0f);
        static const double ox[7] = { -18, -6, 6, 18, -12, 0, 12 };
        static const double oy[7] = {  36, 38, 38, 36,  22, 23, 22 };
        for (int i = 0; i < 7; i++) {
            double bx = clampf((float)(ox[i] + roll_x), (float)(-cw * 0.5 + 12.0), (float)(cw * 0.5 - 12.0));
            double by = oy[i] - fabs(roll_x) * 0.18 * ((ox[i] * roll_x < 0) ? 1.0 : -0.25);
            cairo_pattern_t *bg = cairo_pattern_create_radial(bx - 2.5, by - 2.5, 1.0, bx, by, 8.8);
            cairo_pattern_add_color_stop_rgba(bg, 0.0, 1.0, 0.98, 0.72, a);
            cairo_pattern_add_color_stop_rgba(bg, 0.6, 0.96, 0.74, 0.14, a);
            cairo_pattern_add_color_stop_rgba(bg, 1.0, 0.62, 0.38, 0.04, a);
            cairo_set_source(cr, bg);
            cairo_arc(cr, bx, by, 8.5, 0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(bg);
        }
        cairo_restore(cr);

        // Crisp vertical downward GRAVITY arrow on the right side of the inset
        double gx = px + pw - 52.0;
        cairo_set_line_width(cr, 3.2);
        cairo_set_source_rgba(cr, 0.38, 0.88, 1.0, 0.95 * a);
        cairo_move_to(cr, gx, py + 58.0);
        cairo_line_to(cr, gx, py + 150.0);
        cairo_stroke(cr);
        cairo_move_to(cr, gx - 9.0, py + 138.0);
        cairo_line_to(cr, gx, py + 154.0);
        cairo_line_to(cr, gx + 9.0, py + 138.0);
        cairo_stroke(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 9.5", "GRAVITÉ", gx, py + 162.0,
                              PANGO_ALIGN_CENTER, 0, 0.52, 0.92, 1.0, a, 0);

    } else if (st->widget == PLT_WIDGET_QUIZ) {
        // Non-spoiler interactive 3.5s Quiz Countdown Banner!
        double rem = clampf(st->w_val1, 0.0f, 3.5f);
        int qid = (st->w_val2 > 1.5f) ? 2 : 1;
        double pw = 900.0, ph = 126.0;
        double px = (W - pw) * 0.5, py = H - ph - 36.0;

        hud_rounded_rect(cr, px, py, pw, ph, 18.0);
        cairo_set_source_rgba(cr, 0.03, 0.07, 0.09, 0.88 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.98, 0.82, 0.28, 0.85 * a);
        cairo_stroke(cr);

        // Left pill badge
        hud_rounded_rect(cr, px + 24.0, py + 15.0, 146.0, 28.0, 14.0);
        cairo_set_source_rgba(cr, 0.98, 0.78, 0.18, 0.92 * a);
        cairo_fill(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11", (qid == 1) ? "ÉNIGME 1 / 2" : "ÉNIGME 2 / 2",
                              px + 97.0, py + 20.0, PANGO_ALIGN_CENTER, 0, 0.04, 0.08, 0.05, a, 0);

        // Prompt question text (strictly non-spoiler, guaranteed single crisp line!)
        const char *qtxt = (qid == 1)
            ? "Pompe max : 10 m  ·  Chêne : 30 m — Comment l'eau monte-t-elle ?"
            : "Pour pencher vers la droite : quel côté grandit le plus vite ?";
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 12.5", qtxt, px + 26.0, py + 54.0,
                              PANGO_ALIGN_LEFT, 720.0, 0.96, 0.98, 0.94, a, 0);

        const char *subtxt = (qid == 1)
            ? "Poussée par les racines ?   ou   Tirée d'en haut ?"
            : "Côté au soleil (droite) ?   ou   Côté à l'ombre (gauche) ?";
        hud_draw_text_aligned(cr, "DejaVu Sans 11.5", subtxt, px + 26.0, py + 88.0,
                              PANGO_ALIGN_LEFT, 720.0, 0.65, 0.90, 1.0, 0.92 * a, 0);

        // Animated circular countdown dial on the right
        double cx = px + pw - 74.0, cy = py + ph * 0.5, rad = 38.0;
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, rad, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14 * a);
        cairo_set_line_width(cr, 6.0);
        cairo_stroke(cr);

        double frac = clampf((float)(rem / 3.5), 0.0f, 1.0f);
        if (frac > 0.01) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, rad, -M_PI * 0.5, -M_PI * 0.5 + 2.0 * M_PI * frac);
            cairo_set_source_rgba(cr, 0.98, 0.84, 0.28, 0.96 * a);
            cairo_set_line_width(cr, 6.5);
            cairo_stroke(cr);
        }
        char nbuf[16];
        int sec_i = (int)ceil(rem - 0.15);
        if (sec_i < 1) sec_i = 1;
        if (sec_i > 3) sec_i = 3;
        snprintf(nbuf, sizeof(nbuf), "%d", sec_i);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 22", nbuf, cx, cy - 17.0,
                              PANGO_ALIGN_CENTER, 0, 1.0, 0.94, 0.52, a, 0);

    } else if (st->widget == PLT_WIDGET_WATER_HEIGHT) {
        // Vertical 30-meter Xylem Water Column Gauge (left side)
        double pw = 235.0, ph = 370.0;
        double px = 42.0, py = 205.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.02, 0.06, 0.09, 0.84 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.34, 0.82, 1.0, 0.72 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10.5", "HAUTEUR D'ASPIRATION", px + pw * 0.5, py + 12.0,
                              PANGO_ALIGN_CENTER, 0, 0.78, 0.95, 1.0, a, 0);

        double gx = px + 34.0, gy = py + 48.0, gw = 26.0, gh = 282.0;
        hud_rounded_rect(cr, gx, gy, gw, gh, 13.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.12 * a);
        cairo_fill(cr);

        double h_m = clampf(st->w_val1, 0.0f, 30.0f);
        double fill_h = gh * (h_m / 30.0);
        if (fill_h > 4.0) {
            hud_rounded_rect(cr, gx, gy + gh - fill_h, gw, fill_h, 13.0);
            cairo_pattern_t *wg = cairo_pattern_create_linear(0, gy + gh, 0, gy);
            cairo_pattern_add_color_stop_rgba(wg, 0.0, 0.12, 0.52, 0.96, 0.95 * a);
            cairo_pattern_add_color_stop_rgba(wg, 1.0, 0.42, 0.94, 1.0, 0.98 * a);
            cairo_set_source(cr, wg);
            cairo_fill(cr);
            cairo_pattern_destroy(wg);
        }

        // 10m physical suction pump limit dashed line!
        double y10 = gy + gh * (1.0 - 10.0 / 30.0);
        double dashes[2] = { 6.0, 4.0 };
        cairo_save(cr);
        cairo_set_dash(cr, dashes, 2, 0);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 1.0, 0.42, 0.36, 0.95 * a);
        cairo_move_to(cr, gx - 6.0, y10);
        cairo_line_to(cr, px + pw - 14.0, y10);
        cairo_stroke(cr);
        cairo_restore(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10", "30 m · Cime du chêne", gx + gw + 12.0, gy - 2.0,
                              PANGO_ALIGN_LEFT, 155.0, 0.48, 0.94, 1.0, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10", "10 m · Limite pompe", gx + gw + 12.0, y10 - 18.0,
                              PANGO_ALIGN_LEFT, 155.0, 1.0, 0.56, 0.48, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans 9.5", "0 m · Racines", gx + gw + 12.0, gy + gh - 14.0,
                              PANGO_ALIGN_LEFT, 155.0, 0.80, 0.88, 0.84, 0.85 * a, 0);

        char hbuf[32];
        snprintf(hbuf, sizeof(hbuf), "%.0f m%s", h_m, (st->w_val2 > 0.5f) ? " · Câble tendu !" : "");
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11", hbuf, px + pw * 0.5, py + ph - 30.0,
                              PANGO_ALIGN_CENTER, 0, 1.0, 0.92, 0.48, a, 0);

    } else if (st->widget == PLT_WIDGET_SPECTRUM) {
        // Chlorophyll Light Absorption Spectrum (Blue & Red absorbed, Green reflected!)
        double pw = 620.0, ph = 152.0;
        double px = (W - pw) * 0.5, py = H - ph - 38.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.02, 0.06, 0.04, 0.86 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.44, 0.92, 0.48, 0.72 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11", "ABSORPTION DE LA LUMIÈRE PAR LA CHLOROPHYLLE",
                              px + pw * 0.5, py + 10.0, PANGO_ALIGN_CENTER, 0, 0.92, 0.98, 0.90, a, 0);

        // Rainbow bar at bottom of graph
        double gx = px + 36.0, gy = py + 38.0, gw = pw - 72.0, gh = 72.0;
        cairo_pattern_t *rb = cairo_pattern_create_linear(gx, 0, gx + gw, 0);
        cairo_pattern_add_color_stop_rgba(rb, 0.00, 0.36, 0.22, 0.98, 0.92 * a); // 400nm violet-blue
        cairo_pattern_add_color_stop_rgba(rb, 0.22, 0.16, 0.56, 1.00, 0.92 * a); // 460nm blue
        cairo_pattern_add_color_stop_rgba(rb, 0.48, 0.22, 0.88, 0.38, 0.92 * a); // 540nm green
        cairo_pattern_add_color_stop_rgba(rb, 0.72, 0.98, 0.84, 0.20, 0.92 * a); // 600nm yellow
        cairo_pattern_add_color_stop_rgba(rb, 1.00, 0.96, 0.22, 0.20, 0.92 * a); // 680nm red
        hud_rounded_rect(cr, gx, gy + gh + 4.0, gw, 12.0, 6.0);
        cairo_set_source(cr, rb);
        cairo_fill(cr);
        cairo_pattern_destroy(rb);

        // Animated twin-peaked absorption curve (high in blue ~0.16 and red ~0.88, low valley in green ~0.48!)
        double prog = clampf(st->w_val1, 0.0f, 1.0f);
        int steps = (int)(80 * prog);
        if (steps >= 2) {
            cairo_move_to(cr, gx, gy + gh);
            for (int i = 0; i <= steps; i++) {
                double u = (double)i / 80.0;
                double b_pk = 0.94 * exp(-pow((u - 0.16) / 0.11, 2.0));
                double r_pk = 0.88 * exp(-pow((u - 0.86) / 0.10, 2.0));
                double g_base = 0.12;
                double yv = clampf((float)(g_base + b_pk + r_pk), 0.0f, 0.98f);
                cairo_line_to(cr, gx + u * gw, gy + gh * (1.0 - yv));
            }
            cairo_set_line_width(cr, 3.2);
            cairo_set_source_rgba(cr, 1.0, 0.96, 0.62, 0.96 * a);
            cairo_stroke(cr);
        }

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10", "Bleu absorbé", gx + gw * 0.16, gy + gh + 19.0,
                              PANGO_ALIGN_CENTER, 0, 0.45, 0.80, 1.0, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10", "Vert renvoyé → nos yeux !", gx + gw * 0.50, gy + 24.0,
                              PANGO_ALIGN_CENTER, 0, 0.42, 0.98, 0.52, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10", "Rouge absorbé", gx + gw * 0.86, gy + gh + 19.0,
                              PANGO_ALIGN_CENTER, 0, 1.0, 0.48, 0.42, a, 0);

    } else if (st->widget == PLT_WIDGET_TURGOR_GAUGE) {
        // Animated Hydraulic Pressure Dial (0 -> 8 bars!)
        double pw = 376.0, ph = 192.0;
        double px = 42.0, py = H - ph - 40.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.02, 0.07, 0.09, 0.86 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.36, 0.88, 1.0, 0.78 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 10.5", "PRESSION HYDRAULIQUE (TURGESCENCE)",
                              px + pw * 0.5, py + 12.0, PANGO_ALIGN_CENTER, 0, 0.82, 0.96, 1.0, a, 0);

        double cx = px + pw * 0.5, cy = py + 124.0, rad = 68.0;
        // Background semi-circle arc (pi to 2*pi)
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, rad, M_PI, 2.0 * M_PI);
        cairo_set_line_width(cr, 12.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14 * a);
        cairo_stroke(cr);

        double bars = clampf(st->w_val1, 0.0f, 8.5f);
        double frac = bars / 9.0;
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, rad, M_PI, M_PI + M_PI * frac);
        cairo_set_line_width(cr, 12.0);
        cairo_set_source_rgba(cr, 0.22, 0.86, 1.0, 0.96 * a);
        cairo_stroke(cr);

        // Bike tire reference tick at 4 bars
        double ang4 = M_PI + M_PI * (4.0 / 9.0);
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, 1.0, 0.84, 0.30, 0.92 * a);
        cairo_move_to(cr, cx + cos(ang4) * (rad - 10.0), cy + sin(ang4) * (rad - 10.0));
        cairo_line_to(cr, cx + cos(ang4) * (rad + 10.0), cy + sin(ang4) * (rad + 10.0));
        cairo_stroke(cr);

        // Animated dial needle
        double ang = M_PI + M_PI * frac;
        cairo_set_line_width(cr, 3.5);
        cairo_set_source_rgba(cr, 1.0, 0.95, 0.65, a);
        cairo_move_to(cr, cx, cy);
        cairo_line_to(cr, cx + cos(ang) * (rad - 8.0), cy + sin(ang) * (rad - 8.0));
        cairo_stroke(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, 6.0, 0, 2.0 * M_PI);
        cairo_fill(cr);

        char bbuf[32];
        snprintf(bbuf, sizeof(bbuf), "%.1f bars", bars);
        fmt_fr_decimal(bbuf);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 16.5", bbuf, cx, cy + 10.0,
                              PANGO_ALIGN_CENTER, 0, 0.48, 0.95, 1.0, a, 0);
        hud_draw_text_aligned(cr, "DejaVu Sans 10", "Pneu de vélo ≈ 4 bars  ·  Cellule : jusqu'à 8 bars !",
                              cx, py + ph - 26.0, PANGO_ALIGN_CENTER, 0, 1.0, 0.90, 0.52, 0.94 * a, 0);

    } else if (st->widget == PLT_WIDGET_RINGS_CLIMATE) {
        // Dendrochronology Ring Key (bottom-left)
        double pw = 395.0, ph = 136.0;
        double px = 42.0, py = H - ph - 44.0;
        hud_rounded_rect(cr, px, py, pw, ph, 16.0);
        cairo_set_source_rgba(cr, 0.06, 0.04, 0.02, 0.88 * a);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.92, 0.72, 0.36, 0.80 * a);
        cairo_stroke(cr);

        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "ARCHIVES DU CLIMAT DANS LE BOIS",
                              px + 18.0, py + 11.0, PANGO_ALIGN_LEFT, 360.0, 1.0, 0.90, 0.58, a, 0);
        // 3 clear color-coded key rows
        cairo_set_source_rgba(cr, 0.92, 0.78, 0.52, a);
        hud_rounded_rect(cr, px + 18.0, py + 44.0, 28.0, 10.0, 4.0); cairo_fill(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "Cerne large → année pluvieuse", px + 56.0, py + 39.0,
                              PANGO_ALIGN_LEFT, 325.0, 0.96, 0.94, 0.88, a, 0);

        cairo_set_source_rgba(cr, 0.56, 0.36, 0.18, a);
        hud_rounded_rect(cr, px + 18.0, py + 74.0, 12.0, 10.0, 4.0); cairo_fill(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "Cerne étroit → année sèche", px + 56.0, py + 69.0,
                              PANGO_ALIGN_LEFT, 325.0, 0.92, 0.82, 0.70, a, 0);

        cairo_set_source_rgba(cr, 0.32, 0.92, 0.45, a);
        hud_rounded_rect(cr, px + 18.0, py + 104.0, 28.0, 10.0, 4.0); cairo_fill(cr);
        hud_draw_text_aligned(cr, "DejaVu Sans Bold 11.5", "Cambium vivant · Cœur = bois mort", px + 56.0, py + 99.0,
                              PANGO_ALIGN_LEFT, 325.0, 0.56, 0.98, 0.62, a, 0);

    } else if (st->widget == PLT_WIDGET_FINALE_PILLARS) {
        // Grand Finale 4-Pillar Synthesis Strip across bottom (enlarged for crisp mobile readability!)
        static const char *titles[4] = {
            "1 · AIR, EAU & LUMIÈRE",
            "2 · CHAÎNE D'EAU (30 m)",
            "3 · FORCE HYDRAULIQUE",
            "4 · LANGAGE CHIMIQUE"
        };
        static const char *subs[4] = {
            "Chloroplastes → sucre & bois",
            "Stomates, xylème & mycorhizes",
            "Turgescence (8 bars) & cernes",
            "Auxine, soleil & saisons"
        };
        static const double rgb[4][3] = {
            { 0.98, 0.84, 0.28 },
            { 0.34, 0.86, 1.00 },
            { 0.36, 0.92, 0.50 },
            { 0.98, 0.64, 0.26 }
        };
        double gap = 18.0;
        double cw = (W - 76.0 - gap * 3.0) / 4.0;
        double ch = 112.0;
        double py = H - ch - 38.0;
        double active = st->w_val1; // smoothly climbs 0..4
        for (int i = 0; i < 4; i++) {
            double ca = clampf((float)(active - (double)i), 0.0f, 1.0f) * a;
            if (ca <= 0.02) continue;
            double cx = 38.0 + i * (cw + gap);
            hud_rounded_rect(cr, cx, py, cw, ch, 15.0);
            cairo_set_source_rgba(cr, 0.02, 0.06, 0.04, 0.88 * ca);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 2.0);
            cairo_set_source_rgba(cr, rgb[i][0], rgb[i][1], rgb[i][2], 0.88 * ca);
            cairo_stroke(cr);

            hud_draw_text_aligned(cr, "DejaVu Sans Bold 14", titles[i], cx + cw * 0.5, py + 20.0,
                                  PANGO_ALIGN_CENTER, 0, rgb[i][0], rgb[i][1], rgb[i][2], ca, 0);
            hud_draw_text_aligned(cr, "DejaVu Sans 12.5", subs[i], cx + cw * 0.5, py + 60.0,
                                  PANGO_ALIGN_CENTER, 0, 0.94, 0.98, 0.92, 0.96 * ca, 0);
        }
    }
}

void plt_hud_draw_and_composite(PltHudCairo *hud, uint8_t *vk_rgba, const PltHudState *st) {
    cairo_t *cr = hud->cr;
    double W = (double)hud->width;
    double H = (double)hud->height;

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);

    // Stronger top vignette so headlines stay effortless to read over bright skies & sunlit foliage
    cairo_pattern_t *top_g = cairo_pattern_create_linear(0, 0, 0, 148.0);
    cairo_pattern_add_color_stop_rgba(top_g, 0.0, 0.012, 0.036, 0.028, 0.78);
    cairo_pattern_add_color_stop_rgba(top_g, 0.52, 0.012, 0.036, 0.028, 0.36);
    cairo_pattern_add_color_stop_rgba(top_g, 1.0, 0.012, 0.036, 0.028, 0.0);
    cairo_set_source(cr, top_g);
    cairo_rectangle(cr, 0, 0, W, 148.0);
    cairo_fill(cr);
    cairo_pattern_destroy(top_g);

    // Subtle bottom bar & emerald-gold progress line (6 px for clear visibility on mobile)
    cairo_pattern_t *bot_g = cairo_pattern_create_linear(0, H - 62.0, 0, H);
    cairo_pattern_add_color_stop_rgba(bot_g, 0.0, 0.02, 0.05, 0.03, 0.0);
    cairo_pattern_add_color_stop_rgba(bot_g, 1.0, 0.02, 0.05, 0.03, 0.48);
    cairo_set_source(cr, bot_g);
    cairo_rectangle(cr, 0, H - 62.0, W, 62.0);
    cairo_fill(cr);
    cairo_pattern_destroy(bot_g);

    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.38);
    cairo_rectangle(cr, 0, H - 6.0, W, 6.0);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16);
    cairo_rectangle(cr, 0, H - 6.0, W, 6.0);
    cairo_fill(cr);
    cairo_pattern_t *pg = cairo_pattern_create_linear(0, 0, W, 0);
    cairo_pattern_add_color_stop_rgba(pg, 0.0, 0.30, 0.88, 0.45, 0.96);
    cairo_pattern_add_color_stop_rgba(pg, 1.0, 0.98, 0.84, 0.28, 0.96);
    cairo_set_source(cr, pg);
    cairo_rectangle(cr, 0, H - 6.0, W * clampf(st->progress, 0.0f, 1.0f), 6.0);
    cairo_fill(cr);
    cairo_pattern_destroy(pg);

    // Meaningful animated scientific vector overlays (sap flow, stoma exchange, ATP spin, 1m nail line...)
    draw_anim_overlay(cr, W, H, st);

    // Center-top headline with smooth animated alpha
    if (st->headline) {
        float ha = (st->headline_alpha > 0.001f) ? clampf(st->headline_alpha, 0.0f, 1.0f) : 1.0f;
        hud_draw_headline(cr, W, "DejaVu Sans Bold 23.5", st->headline, 36.0, 120.0, ha);
    }

    // Discreet, brief chapter landmark pill shown ONLY for ~4.2s at the start of each Act
    if (st->act_label && st->act_alpha > 0.01f) {
        double aa = clampf(st->act_alpha, 0.0f, 1.0f);
        PangoLayout *al = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(al, hud_get_cached_font("DejaVu Sans Bold 12.5"));
        pango_layout_set_text(al, st->act_label, -1);
        int aw = 0, ah = 0;
        pango_layout_get_pixel_size(al, &aw, &ah);
        double bx = 42.0, by = 112.0, bw = aw + 34.0, bh = ah + 16.0;
        hud_rounded_rect(cr, bx, by, bw, bh, bh * 0.5);
        cairo_set_source_rgba(cr, 0.025, 0.070, 0.045, 0.86 * aa);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.44, 0.92, 0.52, 0.82 * aa);
        cairo_stroke(cr);
        cairo_move_to(cr, bx + 17.0, by + 8.0);
        cairo_set_source_rgba(cr, 0.92, 0.98, 0.92, aa);
        pango_cairo_show_layout(cr, al);
        g_object_unref(al);
    }

    // Essential anatomy callout annotations (enlarged ~20% for crisp mobile legibility)
    for (int i = 0; i < st->callout_count && i < PLT_MAX_CALLOUTS; i++) {
        const PltCallout *c = &st->callouts[i];
        if (c->opacity > 0.01f && c->text) {
            hud_draw_callout_box(cr, W, H, "DejaVu Sans Bold 15.5",
                                 c->anchor_x, c->anchor_y, c->box_x, c->box_y,
                                 c->text, c->theme, c->opacity, 118.0, 76.0);
        }
    }

    // Animated Scientific Motion-Graphics Widget
    draw_plt_widget(cr, W, H, st);

    hud_composite_argb32_over_rgba8(hud->surface, vk_rgba, hud->width, hud->height);
}
