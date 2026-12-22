#include "spk_hud.h"
#include "math3d.h"
#include <pango/pangocairo.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    if (r > w * 0.5) r = w * 0.5;
    if (r > h * 0.5) r = h * 0.5;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI * 0.5, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, M_PI * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, M_PI * 0.5, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, M_PI * 1.5);
    cairo_close_path(cr);
}

static void theme_rgb(CalloutTheme th, double *r, double *g, double *b) {
    switch (th) {
        case THEME_GOLD:  *r = 0.984; *g = 0.749; *b = 0.141; break;
        case THEME_CORAL: *r = 0.984; *g = 0.443; *b = 0.522; break;
        case THEME_GREEN: *r = 0.290; *g = 0.871; *b = 0.502; break;
        case THEME_CYAN:
        default:          *r = 0.220; *g = 0.741; *b = 0.973; break;
    }
}

static void draw_text_aligned(cairo_t *cr, const char *font_str, const char *text,
                              double x, double y, PangoAlignment align, double max_w,
                              double r, double g, double b, double a, int is_markup) {
    PangoLayout *lay = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(lay, desc);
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
    pango_font_description_free(desc);
    g_object_unref(lay);
}

void spk_hud_init(SpkHudCairo *hud, int width, int height) {
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);
    hud->rgba_buf = (uint8_t *)malloc((size_t)width * (size_t)height * 4);
}

void spk_hud_destroy(SpkHudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
    free(hud->rgba_buf);
    memset(hud, 0, sizeof(*hud));
}

static void draw_signal_lab(cairo_t *cr, double W, double H, const SpkLabPanel *lab) {
    if (!lab->enabled || lab->opacity <= 0.01f || lab->mode == LAB_NONE) return;
    double op = lab->opacity;
    double pw = 560.0, ph = 350.0;
    double px = W - pw - 38.0;
    double py = H * 0.5 - ph * 0.5 + 18.0;

    // Glass panel background
    rounded_rect(cr, px, py, pw, ph, 22.0);
    cairo_set_source_rgba(cr, 0.028, 0.048, 0.098, 0.88 * op);
    cairo_fill_preserve(cr);
    cairo_set_line_width(cr, 1.8);
    cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.45 * op);
    cairo_stroke(cr);

    // Header title + badge (clean non-overlapping layout)
    if (lab->title) {
        draw_text_aligned(cr, "DejaVu Sans Bold 12.5", lab->title, px + 22.0, py + 20.0,
                          PANGO_ALIGN_LEFT, 360.0, 0.94, 0.97, 1.0, op, 0);
    }
    if (lab->badge) {
        rounded_rect(cr, px + pw - 168.0, py + 14.0, 148.0, 28.0, 14.0);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.20 * op);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.65 * op);
        cairo_stroke(cr);
        draw_text_aligned(cr, "DejaVu Sans Bold 10.5", lab->badge, px + pw - 94.0, py + 21.0,
                          PANGO_ALIGN_CENTER, 0, 0.40, 0.86, 1.0, op, 0);
    }

    // Plot area
    double gx = px + 22.0, gy = py + 58.0, gw = pw - 44.0, gh = ph - 110.0;
    rounded_rect(cr, gx, gy, gw, gh, 12.0);
    cairo_set_source_rgba(cr, 0.012, 0.022, 0.052, 0.94 * op);
    cairo_fill_preserve(cr);
    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.35, 0.48, 0.68, 0.28 * op);
    cairo_stroke(cr);

    // Subtle oscilloscope grid
    cairo_save(cr);
    rounded_rect(cr, gx, gy, gw, gh, 12.0);
    cairo_clip(cr);

    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.35, 0.50, 0.70, 0.14 * op);
    for (int i = 1; i < 4; i++) {
        double ly = gy + gh * (i / 4.0);
        cairo_move_to(cr, gx, ly);
        cairo_line_to(cr, gx + gw, ly);
    }
    for (int i = 1; i < 8; i++) {
        double lx = gx + gw * (i / 8.0);
        cairo_move_to(cr, lx, gy);
        cairo_line_to(cr, lx, gy + gh);
    }
    cairo_stroke(cr);

    // Center zero axis
    double cy = gy + gh * 0.5;
    cairo_set_source_rgba(cr, 0.55, 0.68, 0.85, 0.28 * op);
    cairo_move_to(cr, gx, cy);
    cairo_line_to(cr, gx + gw, cy);
    cairo_stroke(cr);

    double phs = lab->phase;
    int N = 160;

    if (lab->mode == LAB_FOURIER_ADDITIVE) {
        // param1 = number of active harmonics (1..5)
        float nh = clampf(lab->param1, 1.0f, 5.0f);
        // Individual faded harmonics
        const double cols[4][3] = {
            {0.22, 0.74, 0.97}, {0.98, 0.75, 0.14}, {0.98, 0.44, 0.52}, {0.29, 0.87, 0.50}
        };
        for (int h = 1; h <= 4; h++) {
            float g = clampf(nh - (float)(h - 1), 0.0f, 1.0f);
            if (g <= 0.01f) continue;
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, cols[h - 1][0], cols[h - 1][1], cols[h - 1][2], 0.38 * g * op);
            for (int i = 0; i <= N; i++) {
                double u = i / (double)N;
                double y = cy - (gh * 0.32 / h) * g * sin(2.0 * M_PI * 2.0 * h * u + phs * h);
                if (i == 0) cairo_move_to(cr, gx + u * gw, y);
                else cairo_line_to(cr, gx + u * gw, y);
            }
            cairo_stroke(cr);
        }
        // Bold golden-white Sum wave!
        cairo_set_line_width(cr, 3.2);
        cairo_set_source_rgba(cr, 0.99, 0.92, 0.65, 0.98 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = 0.0;
            for (int h = 1; h <= 5; h++) {
                float g = clampf(nh - (float)(h - 1), 0.0f, 1.0f);
                v += (g / (double)h) * sin(2.0 * M_PI * 2.0 * h * u + phs * h);
            }
            double y = cy - (gh * 0.28) * v;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_SAMPLING_ALIAS) {
        // param1 = samples across plot (e.g. 24 = good Nyquist, 5 = severe aliasing!)
        double ns = clampf(lab->param1, 4.0f, 32.0f);
        // True high-freq continuous wave (subtle cyan)
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.55 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double y = cy - gh * 0.36 * sin(2.0 * M_PI * 4.0 * u + phs);
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        // Sample dots + stems + reconstructed polyline (coral if aliased, green if Nyquist OK)
        int aliased = (ns < 9.0);
        double rr = aliased ? 0.98 : 0.29, rg = aliased ? 0.44 : 0.87, rb = aliased ? 0.52 : 0.50;
        int n_int = (int)round(ns);
        cairo_set_line_width(cr, 2.8);
        cairo_set_source_rgba(cr, rr, rg, rb, 0.92 * op);
        for (int k = 0; k <= n_int; k++) {
            double u = k / (double)n_int;
            double y = cy - gh * 0.36 * sin(2.0 * M_PI * 4.0 * u + phs);
            if (k == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        for (int k = 0; k <= n_int; k++) {
            double u = k / (double)n_int;
            double sx = gx + u * gw;
            double sy = cy - gh * 0.36 * sin(2.0 * M_PI * 4.0 * u + phs);
            cairo_set_line_width(cr, 1.3);
            cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.55 * op);
            cairo_move_to(cr, sx, cy);
            cairo_line_to(cr, sx, sy);
            cairo_stroke(cr);
            cairo_arc(cr, sx, sy, 4.5, 0, 2.0 * M_PI);
            cairo_set_source_rgba(cr, 0.99, 0.85, 0.30, op);
            cairo_fill(cr);
        }
    } else if (lab->mode == LAB_QUANTIZATION) {
        // param1 = bit depth level steps (e.g. 4, 8, 32)
        double steps = clampf(lab->param1, 3.0f, 32.0f);
        // Horizontal quantization grid lines
        int n_lines = (int)fmin(steps, 16.0);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.22 * op);
        for (int j = 0; j <= n_lines; j++) {
            double ly = gy + gh * 0.12 + gh * 0.76 * (j / (double)n_lines);
            cairo_move_to(cr, gx, ly);
            cairo_line_to(cr, gx + gw, ly);
        }
        cairo_stroke(cr);
        // Original smooth wave
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.50 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double y = cy - gh * 0.36 * sin(2.0 * M_PI * 2.0 * u + phs);
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        // Quantized staircase
        cairo_set_line_width(cr, 3.0);
        cairo_set_source_rgba(cr, 0.98, 0.44, 0.52, 0.95 * op);
        double half_s = steps * 0.5;
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = sin(2.0 * M_PI * 2.0 * u + phs);
            double q = round(v * half_s) / half_s;
            double y = cy - gh * 0.36 * q;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_PCM_HEX) {
        // Live scrolling int16_t [G, D] RAM memory rows!
        int base_idx = (int)(phs * 8.0);
        for (int r = 0; r < 7; r++) {
            int idx = base_idx + r;
            int16_t vl = (int16_t)(28000.0 * sin(idx * 0.38) + 4200.0 * sin(idx * 1.1));
            int16_t vr = (int16_t)(28000.0 * sin(idx * 0.38 + 0.45) + 3800.0 * cos(idx * 0.9));
            char line[128];
            snprintf(line, sizeof(line), "0x%04X  G: %+6d (0x%04X)   D: %+6d (0x%04X)",
                     (idx * 4) & 0xFFFF, (int)vl, (uint16_t)vl, (int)vr, (uint16_t)vr);
            double ry = gy + 14.0 + r * 30.0;
            if (r == 3) {
                cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.18 * op);
                cairo_rectangle(cr, gx + 6.0, ry - 4.0, gw - 12.0, 26.0);
                cairo_fill(cr);
            }
            draw_text_aligned(cr, "DejaVu Sans Mono Bold 11.5", line, gx + 14.0, ry,
                              PANGO_ALIGN_LEFT, 0,
                              r == 3 ? 0.98 : 0.76, r == 3 ? 0.88 : 0.88, r == 3 ? 0.45 : 0.98, op, 0);
        }
    } else if (lab->mode == LAB_FFT_MASKING) {
        // 28 FFT frequency bars + red psychoacoustic masking shadow curve!
        int nb = 28;
        double bw = (gw - 24.0) / nb;
        float mask_prog = clampf(lab->param1, 0.0f, 1.0f);
        for (int i = 0; i < nb; i++) {
            double x = gx + 12.0 + i * bw;
            // Big loud peak at bin 9, smaller quiet peaks around bins 6..15
            double h_raw = 0.14 + 0.10 * fabs(sin(i * 1.7 + phs * 1.2));
            if (i == 9) h_raw = 0.88;
            else if (i == 8 || i == 10) h_raw = 0.42;
            else if (i == 20) h_raw = 0.56;
            // Masking threshold from loud bin 9
            double dist = fabs((double)(i - 9));
            double mask_h = 0.84 * exp(-dist * 0.28);
            int masked = (i != 9 && h_raw < mask_h * 0.88);
            double draw_h = masked ? h_raw * (1.0 - 0.85 * mask_prog) : h_raw;
            double bh = draw_h * (gh - 28.0);
            if (masked) cairo_set_source_rgba(cr, 0.98, 0.44, 0.52, (0.70 - 0.50 * mask_prog) * op);
            else cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.92 * op);
            rounded_rect(cr, x + 2.0, gy + gh - 12.0 - bh, bw - 4.0, bh, 3.0);
            cairo_fill(cr);
        }
        // Psychoacoustic masking threshold curve (gold dashed)
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.92 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double bin = u * nb;
            double m1 = 0.84 * exp(-fabs(bin - 9.5) * 0.28);
            double m2 = 0.52 * exp(-fabs(bin - 20.5) * 0.35);
            double mh = fmax(m1, m2);
            double y = gy + gh - 12.0 - mh * (gh - 28.0);
            if (i == 0) cairo_move_to(cr, gx + 12.0 + u * (gw - 24.0), y);
            else cairo_line_to(cr, gx + 12.0 + u * (gw - 24.0), y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_MIXER_CLIPPING) {
        // param1 = gain (0.7 -> 1.55), param2 = clip_reveal (0 or 1)
        float gain = lab->param1;
        int reveal = (lab->param2 > 0.5f);
        double lim_y_top = cy - gh * 0.30;
        double lim_y_bot = cy + gh * 0.30;
        // +1.0 / -1.0 ceiling lines
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.98, 0.34, 0.42, 0.78 * op);
        cairo_move_to(cr, gx, lim_y_top); cairo_line_to(cr, gx + gw, lim_y_top);
        cairo_move_to(cr, gx, lim_y_bot); cairo_line_to(cr, gx + gw, lim_y_bot);
        cairo_stroke(cr);
        draw_text_aligned(cr, "DejaVu Sans Bold 10", "+1.0 MAX", gx + gw - 10, lim_y_top - 16,
                          PANGO_ALIGN_RIGHT, 0, 0.98, 0.44, 0.52, op, 0);
        // Unclipped dashed ghost
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.42 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = gain * sin(2.0 * M_PI * 2.5 * u + phs);
            double y = cy - gh * 0.30 * v;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        // Clipped output wave!
        cairo_set_line_width(cr, 3.2);
        cairo_set_source_rgba(cr, reveal ? 0.98 : 0.29, reveal ? 0.44 : 0.87, reveal ? 0.52 : 0.50, 0.95 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = gain * sin(2.0 * M_PI * 2.5 * u + phs);
            if (reveal) v = clampf((float)v, -1.0f, 1.0f);
            double y = cy - gh * 0.30 * v;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_DAC_RECONSTRUCT) {
        // param1 = filter blend 0 (staircase) -> 1 (smooth reconstructed analog curve)
        float smooth = clampf(lab->param1, 0.0f, 1.0f);
        // Faded staircase
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.98, 0.44, 0.52, (0.85 - 0.55 * smooth) * op);
        int ns = 18;
        for (int k = 0; k < ns; k++) {
            double u0 = k / (double)ns, u1 = (k + 1) / (double)ns;
            double v = sin(2.0 * M_PI * 2.0 * u0 + phs);
            double y = cy - gh * 0.35 * v;
            if (k == 0) cairo_move_to(cr, gx + u0 * gw, y);
            else cairo_line_to(cr, gx + u0 * gw, y);
            cairo_line_to(cr, gx + u1 * gw, y);
        }
        cairo_stroke(cr);
        // Smooth reconstructed analog curve
        cairo_set_line_width(cr, 3.4);
        cairo_set_source_rgba(cr, 0.29, 0.87, 0.50, (0.25 + 0.75 * smooth) * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double y = cy - gh * 0.35 * sin(2.0 * M_PI * 2.0 * u + phs);
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_CLASS_D_PWM) {
        // High-frequency PWM pulses (gold) + smooth LC-filtered output sine (cyan)!
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.75 * op);
        int n_pwm = 26;
        for (int k = 0; k < n_pwm; k++) {
            double u0 = k / (double)n_pwm;
            double u1 = (k + 1) / (double)n_pwm;
            double duty = 0.5 + 0.42 * sin(2.0 * M_PI * 1.5 * u0 + phs);
            double um = u0 + (u1 - u0) * duty;
            double y_hi = cy - gh * 0.38;
            double y_lo = cy + gh * 0.38;
            if (k == 0) cairo_move_to(cr, gx + u0 * gw, y_lo);
            cairo_line_to(cr, gx + u0 * gw, y_hi);
            cairo_line_to(cr, gx + um * gw, y_hi);
            cairo_line_to(cr, gx + um * gw, y_lo);
            cairo_line_to(cr, gx + u1 * gw, y_lo);
        }
        cairo_stroke(cr);
        cairo_set_line_width(cr, 3.5);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.98 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double y = cy - gh * 0.34 * sin(2.0 * M_PI * 1.5 * u + phs);
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_LORENTZ_SYNC) {
        // Current I(t) (gold) & Cone position x(t) (cyan) synced!
        cairo_set_line_width(cr, 2.8);
        cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, 0.90 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = 0.72 * sin(2.0 * M_PI * 2.0 * u + phs) + 0.28 * sin(2.0 * M_PI * 5.0 * u + phs * 1.4);
            double y = cy - gh * 0.34 * v;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        // Live marker dot at right edge
        double v_now = 0.72 * sin(2.0 * M_PI * 2.0 + phs) + 0.28 * sin(2.0 * M_PI * 5.0 + phs * 1.4);
        double y_now = cy - gh * 0.34 * v_now;
        cairo_arc(cr, gx + gw - 6.0, y_now, 6.5, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 0.29, 0.87, 0.50, op);
        cairo_fill(cr);
    } else if (lab->mode == LAB_ANC_CANCEL) {
        // param1 = ANC anti-wave phase alignment 0..1 (1.0 => exact 180 deg cancellation!)
        float anc = clampf(lab->param1, 0.0f, 1.0f);
        // Noise wave (cyan)
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.75 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double y = cy - gh * 0.32 * sin(2.0 * M_PI * 2.5 * u + phs);
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
        // Anti-wave (coral, 180 deg inverted)
        if (anc > 0.02f) {
            cairo_set_line_width(cr, 2.2);
            cairo_set_source_rgba(cr, 0.98, 0.44, 0.52, 0.78 * anc * op);
            for (int i = 0; i <= N; i++) {
                double u = i / (double)N;
                double y = cy - gh * 0.32 * (-anc * sin(2.0 * M_PI * 2.5 * u + phs));
                if (i == 0) cairo_move_to(cr, gx + u * gw, y);
                else cairo_line_to(cr, gx + u * gw, y);
            }
            cairo_stroke(cr);
        }
        // Sum at eardrum (bright emerald green -> flattens to 0!)
        cairo_set_line_width(cr, 3.4);
        cairo_set_source_rgba(cr, 0.29, 0.87, 0.50, 0.98 * op);
        for (int i = 0; i <= N; i++) {
            double u = i / (double)N;
            double v = (1.0 - 0.95 * anc) * sin(2.0 * M_PI * 2.5 * u + phs);
            double y = cy - gh * 0.32 * v;
            if (i == 0) cairo_move_to(cr, gx + u * gw, y);
            else cairo_line_to(cr, gx + u * gw, y);
        }
        cairo_stroke(cr);
    } else if (lab->mode == LAB_HRTF_POLAR) {
        // Polar radar showing sound angle around head + ITD us + L/R bars!
        double cx = gx + gw * 0.5, cy2 = gy + gh * 0.5;
        double rr = gh * 0.38;
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.35, 0.55, 0.78, 0.40 * op);
        cairo_arc(cr, cx, cy2, rr, 0, 2.0 * M_PI); cairo_stroke(cr);
        cairo_arc(cr, cx, cy2, rr * 0.45, 0, 2.0 * M_PI); cairo_stroke(cr);
        // Center head icon
        cairo_arc(cr, cx, cy2, 16.0, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.75 * op);
        cairo_fill(cr);
        // Orbiting source at azimuth = param1 (0=top/front, pi/2=right)
        double az = lab->param1;
        double sx = cx + rr * sin(az);
        double sy = cy2 - rr * cos(az);
        cairo_arc(cr, sx, sy, 10.0, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 0.98, 0.75, 0.14, op);
        cairo_fill(cr);
        char itd_txt[64];
        int itd_us = (int)round(sin(az) * 680.0);
        snprintf(itd_txt, sizeof(itd_txt), "ITD: %+d µs", itd_us);
        draw_text_aligned(cr, "DejaVu Sans Mono Bold 12", itd_txt, gx + 14.0, gy + gh - 26.0,
                          PANGO_ALIGN_LEFT, 0, 0.98, 0.85, 0.35, op, 0);
    }

    cairo_restore(cr);

    if (lab->footer) {
        draw_text_aligned(cr, "DejaVu Sans Bold 12.5", lab->footer, px + pw * 0.5, py + ph - 36.0,
                          PANGO_ALIGN_CENTER, 0, 0.82, 0.89, 0.98, op, 0);
    }
}

void spk_hud_draw_and_composite(SpkHudCairo *hud, uint8_t *vk_rgba, const SpkHudState *st) {
    cairo_t *cr = hud->cr;
    double W = (double)hud->width;
    double H = (double)hud->height;

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);

    // 1. Subtle cinematic top & bottom readability scrims
    cairo_pattern_t *top_g = cairo_pattern_create_linear(0, 0, 0, 175.0);
    cairo_pattern_add_color_stop_rgba(top_g, 0.0, 0.010, 0.020, 0.048, 0.78);
    cairo_pattern_add_color_stop_rgba(top_g, 1.0, 0.010, 0.020, 0.048, 0.0);
    cairo_set_source(cr, top_g);
    cairo_rectangle(cr, 0, 0, W, 175.0);
    cairo_fill(cr);
    cairo_pattern_destroy(top_g);

    cairo_pattern_t *bot_g = cairo_pattern_create_linear(0, H - 150.0, 0, H);
    cairo_pattern_add_color_stop_rgba(bot_g, 0.0, 0.010, 0.020, 0.048, 0.0);
    cairo_pattern_add_color_stop_rgba(bot_g, 1.0, 0.010, 0.020, 0.048, 0.80);
    cairo_set_source(cr, bot_g);
    cairo_rectangle(cr, 0, H - 150.0, W, 150.0);
    cairo_fill(cr);
    cairo_pattern_destroy(bot_g);

    // Top progress bar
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

    // Top-left Act badge pill
    if (st->act_badge && st->head_opacity > 0.01f) {
        rounded_rect(cr, 36.0, 26.0, 265.0, 36.0, 18.0);
        cairo_set_source_rgba(cr, 0.035, 0.062, 0.125, 0.80 * st->head_opacity);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.4);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.55 * st->head_opacity);
        cairo_stroke(cr);
        draw_text_aligned(cr, "DejaVu Sans Bold 12", st->act_badge, 168.5, 34.5,
                          PANGO_ALIGN_CENTER, 0, 0.40, 0.86, 1.0, st->head_opacity, 0);
    }

    // 2. Main Top Headline
    if (st->head_opacity > 0.01f && st->headline_markup) {
        PangoLayout *hl = pango_cairo_create_layout(cr);
        PangoFontDescription *hd = pango_font_description_from_string("DejaVu Sans Bold 34");
        pango_layout_set_font_description(hl, hd);
        pango_layout_set_alignment(hl, PANGO_ALIGN_CENTER);
        pango_layout_set_width(hl, (int)((W - 580.0) * PANGO_SCALE));
        pango_layout_set_markup(hl, st->headline_markup, -1);

        cairo_move_to(cr, 290.0, 26.0 + 3.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.65 * st->head_opacity);
        pango_cairo_show_layout(cr, hl);

        cairo_move_to(cr, 290.0, 26.0);
        cairo_set_source_rgba(cr, 0.97, 0.98, 0.99, st->head_opacity);
        pango_cairo_show_layout(cr, hl);

        pango_font_description_free(hd);
        g_object_unref(hl);
    }

    // 3. Split-screen header badges & center divider
    if (st->split.enabled && st->split.opacity > 0.01f) {
        double sop = st->split.opacity;
        cairo_pattern_t *dv = cairo_pattern_create_linear(W * 0.5, 115.0, W * 0.5, H - 115.0);
        cairo_pattern_add_color_stop_rgba(dv, 0.0, 0.58, 0.68, 0.85, 0.0);
        cairo_pattern_add_color_stop_rgba(dv, 0.15, 0.58, 0.68, 0.85, 0.38 * sop);
        cairo_pattern_add_color_stop_rgba(dv, 0.85, 0.58, 0.68, 0.85, 0.38 * sop);
        cairo_pattern_add_color_stop_rgba(dv, 1.0, 0.58, 0.68, 0.85, 0.0);
        cairo_set_source(cr, dv);
        cairo_rectangle(cr, W * 0.5 - 1.5, 115.0, 3.0, H - 230.0);
        cairo_fill(cr);
        cairo_pattern_destroy(dv);

        const struct { const char *t; const char *s; CalloutTheme th; double cx; } sides[2] = {
            { st->split.left_title,  st->split.left_sub,  st->split.left_theme,  W * 0.25 },
            { st->split.right_title, st->split.right_sub, st->split.right_theme, W * 0.75 },
        };
        for (int i = 0; i < 2; i++) {
            if (!sides[i].t) continue;
            double tr, tg, tb;
            theme_rgb(sides[i].th, &tr, &tg, &tb);
            double bw = 490.0, bh = sides[i].s ? 74.0 : 48.0;
            double bx = sides[i].cx - bw * 0.5, by = 112.0;
            rounded_rect(cr, bx, by, bw, bh, 18.0);
            cairo_set_source_rgba(cr, 0.028, 0.052, 0.108, 0.86 * sop);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.8);
            cairo_set_source_rgba(cr, tr, tg, tb, 0.68 * sop);
            cairo_stroke(cr);
            draw_text_aligned(cr, "DejaVu Sans Bold 18", sides[i].t, sides[i].cx, by + 11.0,
                              PANGO_ALIGN_CENTER, 0, tr, tg, tb, sop, 0);
            if (sides[i].s) {
                draw_text_aligned(cr, "DejaVu Sans 13", sides[i].s, sides[i].cx, by + 42.0,
                                  PANGO_ALIGN_CENTER, 0, 0.86, 0.91, 0.98, sop, 0);
            }
        }
    }

    // 4. Right-Side Live Signal Lab Panel
    draw_signal_lab(cr, W, H, &st->lab);

    // 5. Floating 3D-Projected Callouts
    for (int i = 0; i < st->callout_count && i < SPK_MAX_CALLOUTS; i++) {
        const SpkCallout *c = &st->callouts[i];
        if (!c->text || c->opacity <= 0.01f) continue;
        double tr, tg, tb;
        theme_rgb(c->theme, &tr, &tg, &tb);
        double op = c->opacity;

        PangoLayout *cl = pango_cairo_create_layout(cr);
        PangoFontDescription *cd = pango_font_description_from_string("DejaVu Sans Bold 15");
        pango_layout_set_font_description(cl, cd);
        pango_layout_set_text(cl, c->text, -1);
        int tw, th;
        pango_layout_get_pixel_size(cl, &tw, &th);
        double bw = tw + 34.0, bh = th + 18.0;
        double bx = clampf(c->box_x - bw * 0.5f, 24.0f, (float)(W - bw - 24.0));
        double by = clampf(c->box_y - bh * 0.5f, 96.0f, (float)(H - bh - 92.0));

        // Leader line to 3D anchor
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.72 * op);
        cairo_move_to(cr, bx + bw * 0.5, by + bh * 0.5);
        cairo_line_to(cr, c->anchor_x, c->anchor_y);
        cairo_stroke(cr);

        cairo_arc(cr, c->anchor_x, c->anchor_y, 5.5, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, tr, tg, tb, op);
        cairo_fill(cr);

        // Label box
        rounded_rect(cr, bx, by, bw, bh, 12.0);
        cairo_set_source_rgba(cr, 0.025, 0.048, 0.098, 0.90 * op);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.78 * op);
        cairo_stroke(cr);

        cairo_move_to(cr, bx + 17.0, by + 9.0);
        cairo_set_source_rgba(cr, 0.96, 0.98, 1.0, op);
        pango_cairo_show_layout(cr, cl);

        pango_font_description_free(cd);
        g_object_unref(cl);
    }

    // 6. Interactive Quiz Countdown Banner
    if (st->quiz_opacity > 0.01f && st->quiz_secs > 0.0f) {
        double qop = st->quiz_opacity;
        double bw = 640.0, bh = 74.0;
        double bx = W * 0.5 - bw * 0.5, by = 112.0;
        rounded_rect(cr, bx, by, bw, bh, 20.0);
        cairo_set_source_rgba(cr, 0.075, 0.048, 0.015, 0.92 * qop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, 0.984, 0.749, 0.141, 0.92 * qop);
        cairo_stroke(cr);
        char qbuf[160];
        snprintf(qbuf, sizeof(qbuf), "ÉNIGME : %s  (%.1fs)",
                 st->quiz_prompt ? st->quiz_prompt : "Devinez !", st->quiz_secs);
        draw_text_aligned(cr, "DejaVu Sans Bold 19", qbuf, W * 0.5, by + 22.0,
                          PANGO_ALIGN_CENTER, 0, 0.99, 0.85, 0.30, qop, 0);
    }

    // 7. Live Audio Demo Banner (Glowing Cyan/Emerald Pill!)
    if (st->demo_active && st->demo_opacity > 0.01f) {
        double dop = st->demo_opacity;
        double bw = 720.0, bh = 86.0;
        double bx = W * 0.5 - bw * 0.5, by = 108.0;
        rounded_rect(cr, bx, by, bw, bh, 20.0);
        cairo_set_source_rgba(cr, 0.020, 0.085, 0.095, 0.92 * dop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 2.4);
        cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.92 * dop);
        cairo_stroke(cr);

        draw_text_aligned(cr, "DejaVu Sans Bold 16", st->demo_title ? st->demo_title : "DÉMO AUDIO EN DIRECT",
                          W * 0.5, by + 12.0, PANGO_ALIGN_CENTER, 0, 0.35, 0.95, 0.60, dop, 0);
        if (st->demo_stage_label) {
            draw_text_aligned(cr, "DejaVu Sans Bold 14", st->demo_stage_label,
                              W * 0.5, by + 40.0, PANGO_ALIGN_CENTER, 0, 0.96, 0.98, 1.0, dop, 0);
        }
        // Live demo mini progress bar
        double bar_x = bx + 28.0, bar_y = by + bh - 14.0, bar_w = bw - 56.0;
        rounded_rect(cr, bar_x, bar_y, bar_w, 6.0, 3.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16 * dop);
        cairo_fill(cr);
        rounded_rect(cr, bar_x, bar_y, bar_w * clampf(st->demo_progress, 0.0f, 1.0f), 6.0, 3.0);
        cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.95 * dop);
        cairo_fill(cr);
    }

    // 8. Formula Banner (auto-sized to text width)
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        double fop = st->formula_opacity;
        double tr, tg, tb;
        theme_rgb(st->formula_theme, &tr, &tg, &tb);
        PangoLayout *fl = pango_cairo_create_layout(cr);
        PangoFontDescription *fd = pango_font_description_from_string("DejaVu Sans Bold 16.5");
        pango_layout_set_font_description(fl, fd);
        pango_layout_set_text(fl, st->formula_banner, -1);
        int tw, th;
        pango_layout_get_pixel_size(fl, &tw, &th);
        double bw = fmax(500.0, tw + 64.0), bh = th + 24.0;
        double bx = W * 0.5 - bw * 0.5, by = H - bh - 92.0;
        rounded_rect(cr, bx, by, bw, bh, 16.0);
        cairo_set_source_rgba(cr, 0.025, 0.048, 0.098, 0.90 * fop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, tr, tg, tb, 0.72 * fop);
        cairo_stroke(cr);
        cairo_move_to(cr, W * 0.5 - tw * 0.5, by + 12.0);
        cairo_set_source_rgba(cr, tr, tg, tb, fop);
        pango_cairo_show_layout(cr, fl);
        pango_font_description_free(fd);
        g_object_unref(fl);
    }

    // 9. Bottom Subtitle Pill
    if (st->sub_pill_text && st->sub_opacity > 0.01f) {
        double sop = st->sub_opacity;
        PangoLayout *sl = pango_cairo_create_layout(cr);
        PangoFontDescription *sd = pango_font_description_from_string("DejaVu Sans Bold 17");
        pango_layout_set_font_description(sl, sd);
        pango_layout_set_text(sl, st->sub_pill_text, -1);
        int tw, th;
        pango_layout_get_pixel_size(sl, &tw, &th);
        double bw = tw + 56.0, bh = th + 24.0;
        double bx = W * 0.5 - bw * 0.5, by = H - bh - 26.0;
        rounded_rect(cr, bx, by, bw, bh, bh * 0.5);
        cairo_set_source_rgba(cr, 0.022, 0.042, 0.088, 0.86 * sop);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.40, 0.62, 0.88, 0.42 * sop);
        cairo_stroke(cr);
        cairo_move_to(cr, bx + 28.0, by + 12.0);
        cairo_set_source_rgba(cr, 0.94, 0.97, 1.0, sop);
        pango_cairo_show_layout(cr, sl);
        pango_font_description_free(sd);
        g_object_unref(sl);
    }

    // 10. Smooth scene transition dip-to-dark veil
    if (st->transition_dim > 0.005f) {
        cairo_set_source_rgba(cr, 0.008, 0.014, 0.032, clampf(st->transition_dim, 0.0f, 1.0f));
        cairo_rectangle(cr, 0, 0, W, H);
        cairo_fill(cr);
    }

    // Alpha-composite Cairo ARGB32 (premultiplied BGRA on little-endian) onto Vulkan RGBA8 buffer
    cairo_surface_flush(hud->surface);
    const uint8_t *src = cairo_image_surface_get_data(hud->surface);
    size_t npix = (size_t)hud->width * (size_t)hud->height;
    for (size_t i = 0; i < npix; i++) {
        uint32_t sa = src[i * 4 + 3];
        if (sa == 0) continue;
        uint32_t sr = src[i * 4 + 2];
        uint32_t sg = src[i * 4 + 1];
        uint32_t sb = src[i * 4 + 0];
        if (sa == 255) {
            vk_rgba[i * 4 + 0] = (uint8_t)sr;
            vk_rgba[i * 4 + 1] = (uint8_t)sg;
            vk_rgba[i * 4 + 2] = (uint8_t)sb;
            vk_rgba[i * 4 + 3] = 255;
        } else {
            uint32_t inv = 255 - sa;
            vk_rgba[i * 4 + 0] = (uint8_t)(sr + ((vk_rgba[i * 4 + 0] * inv + 127) / 255));
            vk_rgba[i * 4 + 1] = (uint8_t)(sg + ((vk_rgba[i * 4 + 1] * inv + 127) / 255));
            vk_rgba[i * 4 + 2] = (uint8_t)(sb + ((vk_rgba[i * 4 + 2] * inv + 127) / 255));
            vk_rgba[i * 4 + 3] = 255;
        }
    }
}
