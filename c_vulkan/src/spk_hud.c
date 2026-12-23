#include "spk_hud.h"
#include "hud_common.h"
#include "math3d.h"
#include <pango/pangocairo.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define rounded_rect      hud_rounded_rect
#define theme_rgb         hud_theme_rgb
#define draw_text_aligned hud_draw_text_aligned

void spk_hud_init(SpkHudCairo *hud, int width, int height) {
    memset(hud, 0, sizeof(*hud));
    hud->width = width;
    hud->height = height;
    hud->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    hud->cr = cairo_create(hud->surface);
    hud->cached_prog_px = -1;
}

void spk_hud_destroy(SpkHudCairo *hud) {
    if (hud->cr) cairo_destroy(hud->cr);
    if (hud->surface) cairo_surface_destroy(hud->surface);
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

    // Header title + auto-sized badge (never overflows pill border!)
    double badge_w = 0.0;
    if (lab->badge) {
        PangoLayout *bl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(bl, hud_get_cached_font("DejaVu Sans Bold 10.5"));
        pango_layout_set_text(bl, lab->badge, -1);
        int btw = 0, bth = 0;
        pango_layout_get_pixel_size(bl, &btw, &bth);
        badge_w = fmax(122.0, (double)btw + 26.0);
        double bx = px + pw - 20.0 - badge_w;
        rounded_rect(cr, bx, py + 14.0, badge_w, 28.0, 14.0);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.20 * op);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.220, 0.741, 0.973, 0.65 * op);
        cairo_stroke(cr);
        cairo_move_to(cr, bx + (badge_w - btw) * 0.5, py + 14.0 + (28.0 - bth) * 0.5);
        cairo_set_source_rgba(cr, 0.40, 0.86, 1.0, op);
        pango_cairo_show_layout(cr, bl);
        g_object_unref(bl);
    }
    if (lab->title) {
        double title_max_w = pw - 52.0 - badge_w;
        draw_text_aligned(cr, "DejaVu Sans Bold 12.5", lab->title, px + 22.0, py + 20.0,
                          PANGO_ALIGN_LEFT, fmax(180.0, title_max_w), 0.94, 0.97, 1.0, op, 0);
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
        // Center head icon with forward nose notch
        cairo_arc(cr, cx, cy2, 16.0, 0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 0.22, 0.74, 0.97, 0.75 * op);
        cairo_fill(cr);
        cairo_move_to(cr, cx - 5.0, cy2 - 14.0);
        cairo_line_to(cr, cx, cy2 - 22.0);
        cairo_line_to(cr, cx + 5.0, cy2 - 14.0);
        cairo_close_path(cr);
        cairo_fill(cr);
        // Compass labels matching listener perspective (top=DEVANT, right=D, bottom=DERRIÈRE, left=G)
        draw_text_aligned(cr, "DejaVu Sans Bold 9.5", "DEVANT", cx, cy2 - rr - 17.0, PANGO_ALIGN_CENTER, 0, 0.72, 0.84, 0.96, 0.82 * op, 0);
        draw_text_aligned(cr, "DejaVu Sans Bold 9.5", "DERRIÈRE", cx, cy2 + rr + 4.0, PANGO_ALIGN_CENTER, 0, 0.72, 0.84, 0.96, 0.82 * op, 0);
        draw_text_aligned(cr, "DejaVu Sans Bold 10", "G", cx - rr - 16.0, cy2 - 7.0, PANGO_ALIGN_CENTER, 0, 0.40, 0.86, 1.0, 0.88 * op, 0);
        draw_text_aligned(cr, "DejaVu Sans Bold 10", "D", cx + rr + 16.0, cy2 - 7.0, PANGO_ALIGN_CENTER, 0, 0.98, 0.48, 0.56, 0.88 * op, 0);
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

static uint64_t spk_hud_state_hash(const SpkHudState *st) {
    uint64_t h = hud_hash_init();
    h = hud_hash_str(h, st->headline_markup);
    h = hud_hash_str(h, st->sub_pill_text);
    h = hud_hash_str(h, st->act_badge);
    h = hud_hash_qf(h, st->head_opacity, 256.0f);
    h = hud_hash_qf(h, st->sub_opacity, 256.0f);
    h = hud_hash_qf(h, st->transition_dim, 256.0f);

    h = hud_hash_i32(h, st->callout_count);
    for (int i = 0; i < st->callout_count && i < SPK_MAX_CALLOUTS; i++) {
        const SpkCallout *c = &st->callouts[i];
        h = hud_hash_qf(h, c->opacity, 256.0f);
        if (c->opacity > 0.01f) {
            h = hud_hash_qf(h, c->anchor_x, 2.0f);
            h = hud_hash_qf(h, c->anchor_y, 2.0f);
            h = hud_hash_qf(h, c->box_x, 2.0f);
            h = hud_hash_qf(h, c->box_y, 2.0f);
            h = hud_hash_i32(h, (int32_t)c->theme);
            h = hud_hash_str(h, c->text);
        }
    }

    h = hud_hash_qf(h, st->quiz_opacity, 256.0f);
    if (st->quiz_opacity > 0.01f && st->quiz_secs > 0.0f) {
        h = hud_hash_qf(h, st->quiz_secs, 10.0f);
        h = hud_hash_str(h, st->quiz_prompt);
    }

    h = hud_hash_i32(h, st->demo_active);
    if (st->demo_active && st->demo_opacity > 0.01f) {
        h = hud_hash_qf(h, st->demo_opacity, 256.0f);
        h = hud_hash_qf(h, st->demo_progress, 500.0f);
        h = hud_hash_str(h, st->demo_title);
        h = hud_hash_str(h, st->demo_stage_label);
    }

    h = hud_hash_qf(h, st->formula_opacity, 256.0f);
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        h = hud_hash_str(h, st->formula_banner);
        h = hud_hash_i32(h, (int32_t)st->formula_theme);
    }

    h = hud_hash_i32(h, st->lab.enabled);
    if (st->lab.enabled && st->lab.opacity > 0.01f && st->lab.mode != LAB_NONE) {
        h = hud_hash_qf(h, st->lab.opacity, 256.0f);
        h = hud_hash_i32(h, (int32_t)st->lab.mode);
        h = hud_hash_qf(h, st->lab.phase, 256.0f);
        h = hud_hash_qf(h, st->lab.param1, 256.0f);
        h = hud_hash_qf(h, st->lab.param2, 256.0f);
        h = hud_hash_str(h, st->lab.title);
        h = hud_hash_str(h, st->lab.badge);
        h = hud_hash_str(h, st->lab.footer);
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
    return h;
}

void spk_hud_draw_and_composite(SpkHudCairo *hud, uint8_t *vk_rgba, const SpkHudState *st) {
    cairo_t *cr = hud->cr;
    double W = (double)hud->width;
    double H = (double)hud->height;
    int prog_px = (int)lround(W * (double)clampf(st->progress, 0.0f, 1.0f));
    uint64_t h = spk_hud_state_hash(st);

    if (hud->has_cache && hud->cached_hash == h && st->transition_dim <= 0.005f) {
        if (hud->cached_prog_px != prog_px) {
            hud_update_progress_bar_only(cr, W, 175.0, 150.0, 5.0, st->progress);
            hud->cached_prog_px = prog_px;
        }
        hud_composite_argb32_over_rgba8_spans(hud->surface, vk_rgba, hud->width, hud->height, &hud->spans);
        return;
    }

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);

    // 1. Subtle cinematic top & bottom readability scrims + top progress bar
    hud_draw_vignette_and_progress(cr, W, H, st->progress, 175.0, 150.0, 5.0);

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

    // 2. Main Top Headline (clears Act badge at x=36..301 and stays on 1 clean line above Demo/Quiz banner)
    hud_draw_headline(cr, W, "DejaVu Sans Bold 31.5", st->headline_markup,
                      27.0, 315.0, st->head_opacity);

    // 3. Split-screen header badges & center divider
    if (st->split.enabled) {
        hud_draw_split_banner(cr, W, H, st->split.opacity,
                              "DejaVu Sans Bold 18", "DejaVu Sans 13", 490.0, 112.0,
                              st->split.left_title, st->split.left_sub, st->split.left_theme,
                              st->split.right_title, st->split.right_sub, st->split.right_theme);
    }

    // 4. Right-Side Live Signal Lab Panel
    draw_signal_lab(cr, W, H, &st->lab);

    // 5. Floating 3D-Projected Callouts
    for (int i = 0; i < st->callout_count && i < SPK_MAX_CALLOUTS; i++) {
        const SpkCallout *c = &st->callouts[i];
        hud_draw_callout_box(cr, W, H, "DejaVu Sans Bold 15",
                             c->anchor_x, c->anchor_y, c->box_x, c->box_y,
                             c->text, c->theme, c->opacity, 96.0, 92.0);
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
        double bar_x = bx + 28.0, bar_y = by + bh - 14.0, bar_w = bw - 56.0;
        rounded_rect(cr, bar_x, bar_y, bar_w, 6.0, 3.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16 * dop);
        cairo_fill(cr);
        rounded_rect(cr, bar_x, bar_y, bar_w * clampf(st->demo_progress, 0.0f, 1.0f), 6.0, 3.0);
        cairo_set_source_rgba(cr, 0.290, 0.871, 0.502, 0.95 * dop);
        cairo_fill(cr);
    }

    // 8. Formula Banner (auto-sized to text width, cached font)
    if (st->formula_banner && st->formula_opacity > 0.01f) {
        double fop = st->formula_opacity;
        double tr, tg, tb;
        theme_rgb(st->formula_theme, &tr, &tg, &tb);
        PangoLayout *fl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(fl, hud_get_cached_font("DejaVu Sans Bold 16.5"));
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
        g_object_unref(fl);
    }

    // 9. Bottom Subtitle Pill (cached font)
    if (st->sub_pill_text && st->sub_opacity > 0.01f) {
        double sop = st->sub_opacity;
        PangoLayout *sl = pango_cairo_create_layout(cr);
        pango_layout_set_font_description(sl, hud_get_cached_font("DejaVu Sans Bold 17"));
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
        g_object_unref(sl);
    }

    // 10. Smooth scene transition dip-to-dark veil
    hud_draw_transition_veil(cr, W, H, st->transition_dim, 0.008, 0.014, 0.032, 1.0f);

    hud->cached_hash = h;
    hud->cached_prog_px = prog_px;
    hud->has_cache = 1;
    hud_build_active_spans(hud->surface, hud->width, hud->height, &hud->spans);

    // Fast span-accelerated 64-bit word-skipping Cairo BGRA -> Vulkan RGBA8 compositing
    hud_composite_argb32_over_rgba8_spans(hud->surface, vk_rgba, hud->width, hud->height, &hud->spans);
}
