#include "yt_scene.h"
#include <math.h>
#include <string.h>

static Vec3 eval_poly_b(const Vec3 *pts, int count, float u) {
    float f = clampf(u, 0.0f, 0.9999f) * (float)(count - 1);
    int i0 = (int)f;
    if (i0 >= count - 1) i0 = count - 2;
    return v3_lerp(pts[i0], pts[i0 + 1], f - (float)i0);
}

// ---------------------------------------------------------------------------
// Prepass Dynamic Lights — Late Act 3 through Act 6 (Scenes 17..30)
// ---------------------------------------------------------------------------
void yt_scenes_b_prepass(YtScene *ys, YtSceneId sid, float t, float lt, float dur, Vec3 *lpos, float *lint) {
    (void)ys;
    (void)dur;
    *lpos = v3(0.0f, 0.9f, 1.5f);
    *lint = 6.0f;

    const YtCueTimes *cues = yt_get_cues();

    switch (sid) {
        case YT_OUTLET_GFCI: {
            if (lt < cues->gfci_part) {
                float fault = smoothstepf(9.0f, 10.5f, lt);
                *lpos = v3(1.8f, 0.1f, 0.8f);
                *lint = 5.0f + fault * 14.0f;
            } else {
                float trip = smoothstepf(cues->gfci_part + 12.8f, cues->gfci_part + 13.5f, lt);
                *lpos = v3(0.0f, 0.4f, 1.2f);
                *lint = 10.0f * (1.0f - 0.65f * trip);
            }
            break;
        }
        case YT_CAPACITOR: {
            float flash = (lt >= cues->cap_flash) ? expf(-(lt - cues->cap_flash) * 1.15f) : 0.0f;
            *lpos = v3(3.15f, 0.45f, 0.6f);
            *lint = 5.0f + flash * 32.0f;
            break;
        }
        case YT_DIODE: {
            float rev = smoothstepf(cues->diode_flip, cues->diode_flip + 1.15f, lt);
            *lpos = v3(0.0f, 0.6f, 1.2f);
            *lint = lerpf(15.0f, 5.0f, rev);
            break;
        }
        case YT_TRANSISTOR: {
            if (lt < cues->trans_and) {
                float on = smoothstepf(cues->trans_on, cues->trans_on + 1.05f, lt);
                *lpos = v3(0.0f, 0.6f, 1.4f);
                *lint = 5.0f + on * 16.0f;
            } else {
                float st_t = lt - cues->trans_and;
                float both = smoothstepf(6.0f, 7.0f, st_t);
                *lpos = v3(3.3f, 0.4f, 0.8f);
                *lint = 5.0f + both * 20.0f;
            }
            break;
        }
        case YT_DC_VS_AC:
            *lpos = v3(0.0f, 0.8f, 1.8f);
            *lint = 12.0f;
            break;
        case YT_CHARGER_SCOPE:
            *lpos = v3(-2.3f, 0.6f, 1.5f);
            *lint = 14.0f;
            break;
        case YT_GENERATOR: {
            float mag_v = fabsf(sinf(t * 2.8f));
            *lpos = v3(2.85f, 0.65f, 0.6f);
            *lint = 8.0f + mag_v * 18.0f;
            break;
        }
        case YT_MOTOR:
            *lpos = v3(0.0f, 0.8f, 1.4f);
            *lint = 12.0f;
            break;
        case YT_WAR_CURRENTS:
            *lpos = v3(-2.8f, 0.2f, 1.0f);
            *lint = 22.0f;
            break;
        case YT_TRANSFORMER:
            *lpos = v3(0.0f, 0.5f, 1.4f);
            *lint = 8.0f + 9.0f * fabsf(sinf(t * 3.8f));
            break;
        case YT_THREE_PHASE:
            *lpos = v3(-2.2f, 1.4f, 1.8f);
            *lint = 12.0f;
            break;
        case YT_BIRD_SAFETY:
            *lpos = v3(0.0f, 0.4f, 1.5f);
            *lint = 11.0f;
            break;
        case YT_SOLAR_PANEL:
            *lpos = v3(-2.2f, 2.2f, 1.4f);
            *lint = 18.0f;
            break;
        case YT_RECAP_4:
        default:
            *lpos = v3(0.0f, 1.0f, 2.0f);
            *lint = 7.0f;
            break;
    }
}

// ---------------------------------------------------------------------------
// Render 3D Scenes — Late Act 3 through Act 6 (Scenes 17..30)
// ---------------------------------------------------------------------------
void yt_scenes_b_render(YtScene *ys, VkEngine *vk, YtHudState *st, Mat4 vp, YtSceneId sid, float t, float lt, float dur) {
    const ElectricityScene *sc = &ys->base;
    float call_op = smoothstepf(0.45f, 0.95f, lt) * (1.0f - smoothstepf(dur - 0.50f, dur - 0.10f, lt));

    // =========================================================================
    // 17. YT_OUTLET_GFCI (48.02s)
    //     0..25.70s: 3-Prong Outlet + Metal Toaster Casing Fault -> Ground Safe Drain
    //     25.70..48.02s: GFCI / RCD Magnetic Toroid Sense Ring cutting power on leak!
    // =========================================================================
    if (sid == YT_OUTLET_GFCI) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.10f, 0.04f * sinf(t * 0.45f), 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        if (lt < cues->gfci_part) {
            float p_op = call_op * (1.0f - smoothstepf(cues->gfci_part - 0.8f, cues->gfci_part - 0.05f, lt));
            float fault = smoothstepf(9.2f, 10.6f, lt);
            float ground_ok = smoothstepf(14.5f, 16.0f, lt);

            // Left: 3-Prong Wall Outlet Faceplate
            PbrPush plate = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.85f, 0.10f, -0.20f), v3(0, 0.25f, 0), v3(1.85f, 2.55f, 0.22f))),
                                        v4(0.86f, 0.89f, 0.93f, 1.0f), v4(0.06f, 0.08f, 0.12f, 0.15f), 0.25f, 0.15f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &plate, 0);
            // Hot (narrow coral), Neutral (tall cyan), Ground (round green D-hole)
            PbrPush s_hot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.50f, 0.45f, -0.02f), v3(0, 0.25f, 0), v3(0.14f, 0.56f, 0.16f))),
                                        v4(0.12f, 0.08f, 0.10f, 1.0f), v4(0.98f, 0.36f, 0.44f, 1.4f), 0.2f, 0.2f, 0, 0);
            PbrPush s_neu = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.18f, 0.45f,  0.14f), v3(0, 0.25f, 0), v3(0.14f, 0.68f, 0.16f))),
                                        v4(0.08f, 0.12f, 0.16f, 1.0f), v4(0.22f, 0.74f, 0.97f, 1.2f), 0.2f, 0.2f, 0, 0);
            PbrPush s_gnd = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.84f, -0.35f, 0.06f), v3(PI_F * 0.5f, 0.25f, 0), v3(0.22f, 0.16f, 0.22f))),
                                        v4(0.08f, 0.16f, 0.10f, 1.0f), v4(0.29f, 0.87f, 0.50f, 1.6f + ground_ok * 1.4f), 0.2f, 0.2f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &s_hot, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &s_neu, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &s_gnd, 0);

            // 3 Insulated Conductors connecting Outlet to Toaster on Right
            PbrPush w_hot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, 0.52f, 0.0f), v3(0, 0, PI_F * 0.5f), v3(0.075f, 4.3f, 0.075f))),
                                        v4(0.92f, 0.30f, 0.36f, 1.0f), v4(0.95f, 0.25f, 0.32f, 0.65f + fault * 1.2f), 0.25f, 0.4f, 0, 0);
            PbrPush w_neu = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, 0.10f, 0.18f), v3(0, 0, PI_F * 0.5f), v3(0.075f, 4.3f, 0.075f))),
                                        v4(0.22f, 0.66f, 0.94f, 1.0f), v4(0.18f, 0.62f, 0.92f, 0.45f), 0.25f, 0.4f, 0, 0);
            PbrPush w_gnd = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, -0.45f, 0.05f), v3(0, 0, PI_F * 0.5f), v3(0.085f, 4.3f, 0.085f))),
                                        v4(0.22f, 0.80f, 0.44f, 1.0f), v4(0.25f, 0.88f, 0.48f, 0.40f + ground_ok * 1.8f), 0.25f, 0.5f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_hot, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_neu, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_gnd, 0);

            // Right: Metallic Chrome Toaster Casing
            float shock_tint = fault * (1.0f - ground_ok * 0.72f);
            Vec4 t_em = v4(lerpf(0.05f, 1.0f, shock_tint), lerpf(0.08f, 0.26f, shock_tint), lerpf(0.12f, 0.14f, shock_tint), 0.20f + shock_tint * 2.2f);
            PbrPush toaster = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.55f, 0.12f, 0), v3(0, -0.22f, 0), v3(2.15f, 1.65f, 1.35f))),
                                          v4(0.76f, 0.82f, 0.88f, 1.0f), t_em, 0.18f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &toaster, 0);
            // Toast slots on top
            for (int s = -1; s <= 1; s += 2) {
                PbrPush slot = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.55f, 0.96f, s * 0.28f), v3(0, -0.22f, 0), v3(1.55f, 0.08f, 0.18f))),
                                           v4(0.08f, 0.09f, 0.12f, 1.0f), v4(0.95f, 0.42f, 0.10f, 0.55f), 0.4f, 0.2f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &slot, 0);
            }

            // Fault spark at toaster casing
            if (fault > 0.05f) {
                Vec3 sp = m4_mul_point(gm, v3(1.52f, 0.52f, 0.45f));
                float pulse = 0.7f + 0.3f * sinf(t * 22.0f);
                GlowPush fg = { .centerAndSize = v4(sp.x, sp.y, sp.z, 1.35f * fault * pulse),
                                .colorInner = v4(1.0f, 0.92f, 0.55f, 0.90f * fault),
                                .colorOuter = v4(1.0f, 0.28f, 0.20f, 0.0f) };
                vk_engine_draw_glow(vk, &fg);
            }

            // Moving electrons along Live & Ground Safe Drain
            for (int i = 0; i < 8; i++) {
                float u = fmodf((float)i / 8.0f + t * 0.45f, 1.0f);
                sc_draw_electron_colored(vk, sc, gm, v3(lerpf(-2.2f, 1.45f, u), 0.52f, 0.08f), 0.78f,
                                         v3(1.0f, 0.85f, 0.85f), v3(0.98f, 0.34f, 0.42f), 0.9f);
                if (ground_ok > 0.05f) {
                    float ug = fmodf((float)i / 8.0f + t * 0.95f, 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, v3(lerpf(1.45f, -2.2f, ug), -0.45f, 0.12f), 0.88f,
                                             v3(0.85f, 1.0f, 0.90f), v3(0.24f, 0.92f, 0.48f), 0.95f * ground_ok);
                }
            }

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.85f, 1.15f, 0)), -110.0f, -110.0f,
                           "Live + Neutral + Ground", THEME_CYAN, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.35f, -0.55f, 0)), 0.0f, 130.0f,
                           ground_ok > 0.3f ? "3rd Prong Ground: Safe Drain!" : "3rd Prong Ground Wire", THEME_GREEN, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.55f, 0.90f, 0)), 110.0f, -110.0f,
                           fault > 0.3f ? (ground_ok > 0.3f ? "Fault Routed Safely → Breaker Trips!" : "Loose Wire Hits Metal Casing!") : "Metal Appliance Casing",
                           fault > 0.3f ? (ground_ok > 0.3f ? THEME_GREEN : THEME_CORAL) : THEME_GOLD, p_op);
        } else {
            // PART B: GFCI / RCD Magnetic Toroid Sense Ring!
            float ltb = lt - cues->gfci_part;
            float b_op = smoothstepf(0.0f, 0.7f, ltb) * (1.0f - smoothstepf(dur - 0.55f, dur - 0.10f, lt));
            float leak = smoothstepf(6.8f, 7.8f, ltb);
            int tripped = (ltb >= 13.0f);

            // Magnetic Toroid Sense Coil in Center (ys->m_gfci_toroid) angled at 60 deg so hollow ring is clearly visible!
            Vec4 t_col = tripped ? v4(0.28f, 0.88f, 0.52f, 1.0f) : (leak > 0.2f ? v4(0.98f, 0.42f, 0.38f, 1.0f) : v4(0.85f, 0.65f, 0.22f, 1.0f));
            PbrPush tor = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, 0.15f, 0), v3(0, 1.02f, 0), v3(1.50f, 1.50f, 1.50f))),
                                      v4(0.32f, 0.38f, 0.46f, 1.0f), v4(t_col.x, t_col.y, t_col.z, 0.45f + leak * 1.4f), 0.28f, 0.86f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_gfci_toroid, &tor, 0);

            // Outgoing Live wire (top) and Returning Neutral wire (bottom) passing straight through toroid!
            PbrPush live_w = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, 0.52f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 7.6f, 0.09f))),
                                         v4(0.92f, 0.34f, 0.40f, 1.0f), v4(0.95f, 0.30f, 0.36f, tripped ? 0.15f : 0.65f), 0.25f, 0.6f, 0, 0);
            PbrPush neut_w = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, -0.22f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 7.6f, 0.09f))),
                                         v4(0.22f, 0.72f, 0.96f, 1.0f), v4(0.18f, 0.68f, 0.94f, tripped ? 0.15f : 0.55f), 0.25f, 0.6f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &live_w, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &neut_w, 0);

            // Mechanical GFCI Trip Relay Switch on Left!
            float sw_ang = tripped ? 0.62f : 0.0f;
            PbrPush relay_box = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.1f, 0.15f, -0.15f), v3(0, 0, 0), v3(1.15f, 1.45f, 0.65f))),
                                            v4(0.16f, 0.22f, 0.30f, 1.0f), v4(tripped ? 0.25f : 0.08f, tripped ? 0.85f : 0.15f, tripped ? 0.45f : 0.25f, tripped ? 0.85f : 0.25f), 0.3f, 0.75f, 0, 0);
            PbrPush blade = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.6f, 0.52f, 0.22f), v3(0, 0, sw_ang), v3(0.90f, 0.10f, 0.12f))),
                                        v4(0.95f, 0.78f, 0.25f, 1.0f), v4(0.95f, 0.78f, 0.25f, 0.6f), 0.2f, 0.9f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &relay_box, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &blade, 0);

            // Tiny leak branch dropping downward on right side when leak > 0
            if (leak > 0.05f) {
                PbrPush lwire = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.35f, -0.40f, 0.05f), v3(0, 0, 0.18f), v3(0.05f, 1.75f, 0.05f))),
                                            v4(1.0f, 0.40f, 0.30f, 1.0f), v4(1.0f, 0.30f, 0.20f, tripped ? 0.15f : 1.8f * leak), 0.3f, 0.4f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lwire, 0);
            }

            // Flowing electrons (stop dead the millisecond tripped == 1!)
            float spd = tripped ? 0.0f : 0.42f;
            float flow_t = tripped ? 13.0f : ltb;
            for (int i = 0; i < 10; i++) {
                float u1 = fmodf((float)i / 10.0f + flow_t * spd, 1.0f);
                sc_draw_electron_colored(vk, sc, gm, v3(lerpf(-3.4f, 3.4f, u1), 0.52f, 0.08f), 0.78f,
                                         v3(1.0f, 0.88f, 0.88f), v3(0.98f, 0.36f, 0.44f), tripped ? 0.30f : 0.95f);
                float u2 = fmodf((float)i / 10.0f + flow_t * spd * (leak > 0.2f ? 0.82f : 1.0f), 1.0f);
                sc_draw_electron_colored(vk, sc, gm, v3(lerpf(3.4f, -3.4f, u2), -0.22f, 0.08f), 0.78f,
                                         v3(0.85f, 0.96f, 1.0f), v3(0.22f, 0.74f, 0.97f), tripped ? 0.30f : 0.95f);
            }
            if (leak > 0.2f && !tripped) {
                for (int i = 0; i < 3; i++) {
                    float ul = fmodf((float)i / 3.0f + ltb * 0.85f, 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, v3(2.35f + ul * 0.22f, lerpf(0.45f, -1.25f, ul), 0.08f), 0.72f,
                                             v3(1.0f, 0.9f, 0.4f), v3(1.0f, 0.32f, 0.20f), 0.95f);
                }
            }

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, 1.35f, 0)), 0.0f, -110.0f,
                           tripped ? "GFCI / RCD Snapped Open (< 30 ms!)" : (leak > 0.2f ? "IMBALANCE: 5.00A Out vs 4.97A Back!" : "GFCI / RCD Sense Coil: 5.00A = 5.00A"),
                           tripped ? THEME_GREEN : (leak > 0.2f ? THEME_CORAL : THEME_GOLD), b_op);
            if (leak > 0.2f) {
                yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.45f, -1.0f, 0)), 145.0f, 80.0f,
                               "Tiny 0.03A Leak Detected!", THEME_CORAL, b_op * leak);
            }
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.1f, -0.55f, 0)), -120.0f, 120.0f,
                           tripped ? "POWER CUT — HUMAN SAVED!" : "Instant Cutoff Relay",
                           tripped ? THEME_GREEN : THEME_CYAN, b_op);
        }
    }

    // =========================================================================
    // 18. YT_CAPACITOR (31.42s) — Charge 0..21.28s, Flash Discharge @ 21.28s!
    // =========================================================================
    else if (sid == YT_CAPACITOR) {
        float cf = yt_get_cues()->cap_flash;
        int dis = (lt >= cf);
        float chg = dis ? expf(-(lt - cf) * 1.45f) : clampf(lt / (cf - 0.5f), 0.0f, 1.0f);
        float flash = dis ? expf(-(lt - cf) * 1.25f) : 0.0f;

        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.11f, 0.05f * sinf(t * 0.45f), 0), v3(1.12f, 1.12f, 1.12f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        // Left Battery + Right LED + Cross-plate Wires (aligned tightly to m_ext_cap_* endpoints!)
        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.05f, -0.02f, 0), v3(0, 0.12f, 0), v3(0.68f, 0.68f, 0.68f))), 1.0f, t);
        PbrPush w_tl = sc_make_pbr(gm, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_top_l, &w_tl, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_bot_l, &w_tl, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_top_r, &w_tl, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_bot_r, &w_tl, 0);

        // Switch 1 (Charging Left) & Switch 2 (Discharging Right) seated cleanly on top rails (y=1.85)!
        float sw1_ang = dis ? 0.55f : 0.0f;
        float sw2_ang = dis ? 0.0f : 0.55f;
        PbrPush sw1 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.22f, 1.85f, 0.08f), v3(0, 0, sw1_ang), v3(0.70f, 0.09f, 0.12f))),
                                  v4(0.95f, 0.78f, 0.25f, 1.0f), v4(0.95f, 0.78f, 0.25f, !dis ? 0.8f : 0.2f), 0.2f, 0.9f, 0, 0);
        PbrPush sw2 = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.85f, 1.85f, 0.08f), v3(0, 0, sw2_ang), v3(0.70f, 0.09f, 0.12f))),
                                  v4(0.95f, 0.78f, 0.25f, 1.0f), v4(0.95f, 0.78f, 0.25f,  dis ? 1.2f : 0.2f), 0.2f, 0.9f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &sw1, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &sw2, 0);

        // Twin Parallel Capacitor Plates at x = +-0.38 separated by insulating air/dielectric gap
        PbrPush pl_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.38f, 0.0f, 0), v3(0, 0, 0), v3(0.14f, 2.05f, 1.10f))),
                                   v4(0.86f, 0.56f, 0.34f, 1.0f), v4(0.98f, 0.35f, 0.42f, chg * 1.6f), 0.22f, 0.90f, 0, 0);
        PbrPush pl_r = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.38f, 0.0f, 0), v3(0, 0, 0), v3(0.14f, 2.05f, 1.10f))),
                                   v4(0.86f, 0.56f, 0.34f, 1.0f), v4(0.22f, 0.74f, 0.97f, chg * 1.6f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pl_l, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pl_r, 0);

        // Glowing Electric Field Beams across the insulating gap!
        if (chg > 0.04f) {
            for (int r = -2; r <= 2; r++) {
                PbrPush ef = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, r * 0.36f, 0.0f), v3(0, 0, PI_F * 0.5f), v3(0.032f, 0.60f, 0.032f))),
                                         v4(0.98f, 0.85f, 0.35f, 1.0f), v4(0.98f, 0.78f, 0.22f, chg * 2.8f), 0.2f, 0.1f, 0, 1.0f);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ef, 0);
            }
        }

        // Right Camera Flash LED seated directly at x=1.95!
        yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(1.95f, -0.05f, 0), v3(0, 0, 0), v3(1.05f, 1.05f, 1.05f))),
                    flash * 2.2f, v3(1.0f, 0.98f, 0.85f), v3(0.35f, 0.88f, 1.0f));

        // Charge / Discharge electrons
        if (!dis) {
            for (int i = 0; i < 6; i++) {
                float u = fmodf((float)i / 6.0f + lt * 0.35f, 1.0f);
                Vec3 p = eval_poly_b(sc->ext_cap_chg_bot, 5, u);
                sc_draw_electron(vk, sc, gm, p, 0.80f, 0.95f * (1.0f - chg * 0.55f));
            }
        } else if (flash > 0.04f) {
            for (int i = 0; i < 10; i++) {
                float u = fmodf((float)i / 10.0f + (lt - cf) * 1.6f, 1.0f);
                Vec3 p = eval_poly_b(sc->ext_cap_dis_top, 5, u);
                sc_draw_electron_colored(vk, sc, gm, p, 0.92f, v3(1, 0.98f, 0.8f), v3(0.22f, 0.92f, 1.0f), flash);
            }
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, 1.25f, 0)), 0.0f, -110.0f,
                       dis ? "Dumping Stored Energy!" : "Electric Field Storing Charge Across Gap",
                       dis ? THEME_GOLD : THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.95f, 0.55f, 0)), 145.0f, -90.0f,
                       dis ? "DAZZLING FLASH BURST!" : "Flash LED (Waiting)",
                       dis ? THEME_GREEN : THEME_GOLD, call_op);
    }

    // =========================================================================
    // 19. YT_DIODE — Forward, then Battery Flips 180° @ diode_flip!
    // =========================================================================
    else if (sid == YT_DIODE) {
        float df = yt_get_cues()->diode_flip;
        float flip = smoothstepf(df, df + 1.20f, lt);
        int rev = (flip > 0.5f);

        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.11f, 0.05f * sinf(t * 0.45f), 0), v3(1.10f, 1.10f, 1.10f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        // Visible Left 3D Battery that physically flips 180 deg at 10.24s!
        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-3.15f, 0.05f, 0), v3(0, 0, flip * PI_F), v3(0.74f, 0.74f, 0.74f))), 1.0f, t);

        // Main horizontal copper rail through the Diode
        PbrPush rail = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.15f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 5.4f, 0.09f))),
                                   v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rail, 0);

        // Cylindrical Silicon P-N Diode Body with ACCURATE Silver Cathode Band on Right!
        // Left half = P-type (warm rose tint), Right half = N-type (cool cyan tint)
        PbrPush p_half = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.45f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.56f, 1.05f, 0.56f))),
                                     v4(0.24f, 0.26f, 0.32f, 1.0f), v4(0.92f, 0.34f, 0.44f, rev ? 0.35f : 0.75f), 0.28f, 0.55f, 0, 0);
        PbrPush n_half = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.55f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.56f, 1.05f, 0.56f))),
                                     v4(0.20f, 0.28f, 0.36f, 1.0f), v4(0.22f, 0.74f, 0.97f, rev ? 0.35f : 0.75f), 0.28f, 0.55f, 0, 0);
        // Silver Cathode Stripe Band on Right end (standard conventional + -> - arrow points toward silver band!)
        PbrPush band = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.85f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.585f, 0.26f, 0.585f))),
                                   v4(0.92f, 0.95f, 0.98f, 1.0f), v4(0.75f, 0.82f, 0.92f, 0.45f), 0.16f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &p_half, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &n_half, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &band, 0);

        // Depletion Zone Barrier in the middle (thin emerald when forward; WIDE coral wall when reversed!)
        float bar_w = lerpf(0.08f, 0.65f, flip);
        Vec4 bar_em = rev ? v4(1.0f, 0.26f, 0.34f, 2.4f) : v4(0.24f, 0.92f, 0.52f, 1.4f);
        PbrPush dep = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.05f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.60f, bar_w, 0.60f))),
                                  v4(0.95f, 0.95f, 1.0f, 1.0f), bar_em, 0.20f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &dep, 0);

        // Right Status LED
        yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(2.85f, 0.20f, 0), v3(0, 0, 0), v3(1.1f, 1.1f, 1.1f))),
                    rev ? 0.0f : 1.45f, v3(0.65f, 1.0f, 0.78f), v3(0.24f, 0.92f, 0.48f));

        // Charge carriers (gliding smoothly in forward bias; bouncing off barrier in reverse!)
        for (int i = 0; i < 12; i++) {
            if (!rev) {
                float x = lerpf(-2.25f, 2.55f, fmodf((float)i / 12.0f + lt * 0.48f, 1.0f));
                sc_draw_electron_colored(vk, sc, gm, v3(x, 0.05f, 0.68f), 0.82f, v3(0.85f, 1.0f, 0.9f), v3(0.24f, 0.92f, 0.50f), 0.95f);
            } else {
                float side = (i < 6) ? -1.0f : 1.0f;
                float x = side * (0.95f + (float)(i % 6) * 0.28f + 0.08f * sinf(t * 7.0f + i));
                sc_draw_electron_colored(vk, sc, gm, v3(x, 0.05f, 0.68f), 0.76f, v3(1.0f, 0.78f, 0.80f), v3(0.98f, 0.30f, 0.38f), 0.85f);
            }
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.15f, 1.05f, 0)), -80.0f, -110.0f,
                       rev ? "Battery Flipped (Reverse Bias)" : "Forward Bias (+ → −)",
                       rev ? THEME_CORAL : THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.05f, 0.75f, 0)), 0.0f, -125.0f,
                       rev ? "Depletion Wall Widens → BLOCKED!" : "One-Way Check Valve OPEN",
                       rev ? THEME_CORAL : THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.85f, -0.55f, 0)), 95.0f, 125.0f,
                       "Silver Cathode Band", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 20. YT_TRANSISTOR (41.00s)
    //     0..27.36s: 3D MOSFET Cutaway (Gate ON @ 13.32s -> Cyan Channel!)
    //     27.36..41.00s: 2 MOSFETs in Series -> AND Logic Gate!
    // =========================================================================
    else if (sid == YT_TRANSISTOR) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.14f, 0.06f * sinf(t * 0.45f), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        if (lt < cues->trans_and) {
            float p_op = call_op * (1.0f - smoothstepf(cues->trans_and - 0.75f, cues->trans_and - 0.05f, lt));
            float gate_on = smoothstepf(cues->trans_on, cues->trans_on + 1.05f, lt);

            // Silicon P-Substrate Block
            PbrPush sub = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -0.55f, 0), v3(0, 0, 0), v3(5.8f, 1.55f, 1.85f))),
                                      v4(0.16f, 0.22f, 0.34f, 1.0f), v4(0.05f, 0.10f, 0.20f, 0.25f), 0.35f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &sub, 0);

            // Source (Left N+) & Drain (Right N+) Wells
            PbrPush src = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.95f, -0.05f, 0.05f), v3(0, 0, 0), v3(1.45f, 0.62f, 1.88f))),
                                      v4(0.18f, 0.56f, 0.82f, 1.0f), v4(0.20f, 0.72f, 0.96f, 0.55f + gate_on * 0.65f), 0.25f, 0.65f, 0, 0);
            PbrPush drn = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.95f, -0.05f, 0.05f), v3(0, 0, 0), v3(1.45f, 0.62f, 1.88f))),
                                      v4(0.18f, 0.56f, 0.82f, 1.0f), v4(0.20f, 0.72f, 0.96f, 0.55f + gate_on * 0.65f), 0.25f, 0.65f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &src, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &drn, 0);

            // Ultra-thin Insulating Oxide Layer + Golden Gate Electrode on Top
            PbrPush ox = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.32f, 0), v3(0, 0, 0), v3(2.35f, 0.16f, 1.65f))),
                                     v4(0.84f, 0.92f, 1.0f, 0.45f), v4(0.5f, 0.7f, 0.9f, 0.18f), 0.10f, 0.10f, 1.0f, 0);
            PbrPush gt = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.68f, 0), v3(0, 0, 0), v3(2.15f, 0.48f, 1.45f))),
                                     v4(0.88f, 0.68f, 0.24f, 1.0f), v4(0.98f, 0.78f, 0.18f, 0.20f + gate_on * 2.2f), 0.20f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &gt, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &ox, 1);

            // Glowing Cyan Electron Channel Bridge opening directly under Gate!
            if (gate_on > 0.02f) {
                PbrPush ch = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.06f, 0.08f), v3(0, 0, 0), v3(2.48f, 0.28f * gate_on, 1.88f))),
                                         v4(0.35f, 0.92f, 1.0f, 1.0f), v4(0.22f, 0.85f, 1.0f, gate_on * 2.8f), 0.15f, 0.10f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &ch, 0);
                for (int i = 0; i < 14; i++) {
                    float x = lerpf(-2.45f, 2.45f, fmodf((float)i / 14.0f + lt * 0.65f, 1.0f));
                    sc_draw_electron(vk, sc, gm, v3(x, 0.06f, 1.02f), 0.85f, gate_on);
                }
            } else {
                // Trapped idle electrons waiting in Source well
                for (int i = 0; i < 6; i++) {
                    sc_draw_electron(vk, sc, gm, v3(-2.35f + (float)i * 0.18f, -0.04f + 0.08f * sinf(t * 4.0f + i), 1.02f), 0.75f, 0.75f);
                }
            }

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.05f, 0)), 0.0f, -110.0f,
                           gate_on > 0.3f ? "GATE = ON (1) → Bridge Open!" : "GATE = OFF (0) → Blocked",
                           gate_on > 0.3f ? THEME_GOLD : THEME_CORAL, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.0f, -0.85f, 0)), -115.0f, 125.0f,
                           "SOURCE", THEME_CYAN, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 2.0f, -0.85f, 0)), 115.0f, 125.0f,
                           "DRAIN", THEME_CYAN, p_op);
        } else {
            // PART B: 2 Transistors in Series -> Digital AND Gate!
            float ltb = lt - cues->trans_and;
            float b_op = smoothstepf(0.0f, 0.65f, ltb) * (1.0f - smoothstepf(dur - 0.50f, dur - 0.10f, lt));
            // Phase 1 (0..3.0s): A=0,B=0; Phase 2 (3.0..6.2s): A=1,B=0; Phase 3 (6.2..end): A=1,B=1 -> OUTPUT=1!
            float ga = smoothstepf(2.6f, 3.3f, ltb);
            float gb = smoothstepf(6.0f, 6.7f, ltb);
            float out_on = ga * gb;

            // Main bus wire connecting Left Supply -> Transistor A -> Transistor B -> Right Output LED
            PbrPush bus = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 6.8f, 0.09f))),
                                      v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bus, 0);

            const float tx[2] = {-1.55f, 0.95f};
            const float gv[2] = {ga, gb};
            for (int k = 0; k < 2; k++) {
                PbrPush body = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k], -0.25f, 0), v3(0, 0, 0), v3(1.65f, 0.92f, 1.15f))),
                                           v4(0.16f, 0.22f, 0.34f, 1.0f), v4(0.12f, 0.65f, 0.95f, gv[k] * 0.95f), 0.30f, 0.55f, 0, 0);
                PbrPush gate = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k],  0.48f, 0), v3(0, 0, 0), v3(0.95f, 0.38f, 0.85f))),
                                           v4(0.88f, 0.68f, 0.24f, 1.0f), v4(0.98f, 0.80f, 0.18f, 0.2f + gv[k] * 2.2f), 0.20f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &body, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &gate, 0);
            }

            yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(3.15f, 0.15f, 0), v3(0, 0, 0), v3(1.15f, 1.15f, 1.15f))),
                        out_on * 1.85f, v3(0.65f, 1.0f, 0.78f), v3(0.24f, 0.95f, 0.52f));

            if (out_on > 0.15f) {
                for (int i = 0; i < 14; i++) {
                    float x = lerpf(-3.35f, 2.85f, fmodf((float)i / 14.0f + ltb * 0.75f, 1.0f));
                    sc_draw_electron_colored(vk, sc, gm, v3(x, -0.05f, 0.68f), 0.82f, v3(0.85f, 1.0f, 0.92f), v3(0.24f, 0.95f, 0.52f), out_on);
                }
            }

            st->formula_banner = out_on > 0.5f ? "AND GATE:  A (1)  AND  B (1)  →  OUTPUT = 1!"
                                               : (ga > 0.5f ? "AND GATE:  A (1)  AND  B (0)  →  OUTPUT = 0"
                                                            : "AND GATE:  A (0)  AND  B (0)  →  OUTPUT = 0");
            st->formula_opacity = b_op;
            st->formula_theme = out_on > 0.5f ? THEME_GREEN : THEME_CYAN;

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(tx[0], 0.72f, 0)), -60.0f, -110.0f,
                           ga > 0.5f ? "Input A = 1 (ON)" : "Input A = 0 (OFF)", ga > 0.5f ? THEME_GOLD : THEME_CORAL, b_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(tx[1], 0.72f, 0)), 40.0f, -110.0f,
                           gb > 0.5f ? "Input B = 1 (ON)" : "Input B = 0 (OFF)", gb > 0.5f ? THEME_GOLD : THEME_CORAL, b_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.15f, 0.65f, 0)), 95.0f, -85.0f,
                           out_on > 0.5f ? "OUTPUT = 1" : "OUTPUT = 0", out_on > 0.5f ? THEME_GREEN : THEME_CORAL, b_op);
        }
    }

    // =========================================================================
    // 21. YT_DC_VS_AC (20.00s) — 16:9 Side-by-Side Split-Screen!
    // =========================================================================
    else if (sid == YT_DC_VS_AC) {
        st->split.enabled = 1;
        st->split.opacity = call_op;
        st->split.left_title = "DIRECT CURRENT (DC)";
        st->split.left_sub = "One-Way Steady Stream (Batteries & Chips)";
        st->split.left_theme = THEME_GREEN;
        st->split.right_title = "ALTERNATING CURRENT (AC)";
        st->split.right_sub = "Back & Forth 50–60× / sec (Wall Outlets)";
        st->split.right_theme = THEME_CYAN;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.10f, 0, 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.20f);

        // LEFT LOOP: DC (Green steady one-way march, aligned tightly to m_dcac_* endpoints!)
        Mat4 ml = m4_mul(gm, m4_trs(v3(-2.75f, 0.05f, 0), v3(0, 0.08f, 0), v3(0.76f, 0.76f, 0.76f)));
        sc_draw_battery(vk, sc, m4_mul(ml, m4_trs(v3(-1.78f, -0.25f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 1.0f, t);
        PbrPush wdc = sc_make_pbr(ml, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_low, &wdc, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_up, &wdc, 0);
        sc_draw_bulb_opaque(vk, sc, m4_mul(ml, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 0.82f, t, 0);
        for (int i = 0; i < 14; i++) {
            float u = fmodf((float)i / 14.0f + lt * 0.26f, 1.0f);
            Vec3 p = eval_poly_b(sc->dcac_loop, 10, u);
            if (p.x < -1.25f && p.y > -1.40f && p.y < 0.85f) continue;
            sc_draw_electron_colored(vk, sc, ml, p, 0.86f,
                                     v3(0.86f, 1.0f, 0.90f), v3(0.24f, 0.92f, 0.50f), 0.95f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, m4_mul(ml, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 0.82f, t, 0.0f);

        // RIGHT LOOP: AC (Cyan sloshing back & forth!)
        Mat4 mr = m4_mul(gm, m4_trs(v3(2.75f, 0.05f, 0), v3(0, -0.08f, 0), v3(0.76f, 0.76f, 0.76f)));
        PbrPush ac_src = sc_make_pbr(m4_mul(mr, m4_trs(v3(-1.78f, -0.25f, 0), v3(0, 0, 0), v3(1.05f, 2.35f, 0.85f))),
                                     v4(0.18f, 0.26f, 0.36f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.55f + 0.45f * fabsf(sinf(t * 4.2f))), 0.28f, 0.75f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ac_src, 0);
        PbrPush wac = sc_make_pbr(mr, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_low, &wac, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_up, &wac, 0);
        float ac_heat = 0.75f + 0.12f * sinf(t * 8.4f);
        sc_draw_bulb_opaque(vk, sc, m4_mul(mr, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), ac_heat, t, 0);
        float slosh = 0.048f * sinf(t * 4.2f);
        for (int i = 0; i < 14; i++) {
            float u = fmodf((float)i / 14.0f + slosh + 1.0f, 1.0f);
            Vec3 p = eval_poly_b(sc->dcac_loop, 10, u);
            if (p.x < -1.25f && p.y > -1.40f && p.y < 0.85f) continue;
            sc_draw_electron(vk, sc, mr, p, 0.86f, 0.95f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, m4_mul(mr, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), ac_heat, t, 0.0f);
    }

    // =========================================================================
    // 22. YT_CHARGER_SCOPE (47.96s) — Left 3D PCB + Right Live 4-Stage Oscilloscope!
    //     Cues: 10.64s (Step-Down), 17.00s (4-Diode Rectifier), 24.42s (Smooth 5V DC)
    // =========================================================================
    else if (sid == YT_CHARGER_SCOPE) {
        const YtCueTimes *cues = yt_get_cues();
        int stage = 0;
        if (lt >= cues->scope_step3) stage = 3;
        else if (lt >= cues->scope_step2) stage = 2;
        else if (lt >= cues->scope_step1) stage = 1;

        st->scope.enabled = 1;
        st->scope.opacity = call_op;
        st->scope.mode = stage;
        st->scope.phase = t * 4.2f;
        st->scope.title = "LIVE OSCILLOSCOPE";
        if (stage == 0) {
            st->scope.badge = "STAGE 1: WALL AC";
            st->scope.formula = "120V / 230V High-Voltage AC Wave";
        } else if (stage == 1) {
            st->scope.badge = "STAGE 2: TRANSFORMER";
            st->scope.formula = "Stepped Down to Gentle Low-Voltage AC";
        } else if (stage == 2) {
            st->scope.badge = "STAGE 3: 4-DIODE BRIDGE";
            st->scope.formula = "Negative Halves Flipped Upward (Pulsing DC)";
        } else {
            st->scope.badge = "STAGE 4: SMOOTH 5.0V DC";
            st->scope.formula = "Capacitor Fills Valleys → Rock-Steady 5V DC!";
        }

        // Left-Half 3D Emerald Power Adapter PCB (x ≈ -2.35f)
        Mat4 gm = m4_trs(v3(-2.35f, -0.15f, 0), v3(0.32f, 0.16f + 0.05f * sinf(t * 0.4f), 0), v3(0.88f, 0.88f, 0.88f));
        sc_draw_floor_grid(vk, sc, gm, -2.0f);

        // PCB Baseboard
        PbrPush pcb = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -0.35f, 0), v3(0, 0, 0), v3(5.6f, 0.18f, 2.8f))),
                                  v4(0.06f, 0.34f, 0.22f, 1.0f), v4(0.04f, 0.24f, 0.16f, 0.22f), 0.32f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pcb, 0);

        // Stage 1: Wall AC Input Terminals (x = -2.2)
        float h0 = (stage == 0) ? 1.8f : 0.25f;
        PbrPush plug = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.25f, 0.22f, 0), v3(0, 0, 0), v3(0.65f, 0.95f, 0.95f))),
                                   v4(0.24f, 0.28f, 0.36f, 1.0f), v4(0.98f, 0.40f, 0.46f, h0), 0.3f, 0.6f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &plug, 0);

        // Stage 2: Mini Yellow-Taped Transformer Block (x = -0.85)
        float h1 = (stage == 1) ? 1.8f : 0.25f;
        PbrPush tr = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.85f, 0.32f, 0), v3(0, 0, 0), v3(1.05f, 1.15f, 1.15f))),
                                 v4(0.94f, 0.74f, 0.16f, 1.0f), v4(0.98f, 0.75f, 0.14f, h1), 0.28f, 0.40f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &tr, 0);

        // Stage 3: 4-Diode Diamond Rectifier Bridge (x = 0.55)
        float h2 = (stage == 2) ? 1.8f : 0.25f;
        for (int d = 0; d < 4; d++) {
            float ang = d * PI_F * 0.5f + PI_F * 0.25f;
            PbrPush di = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.55f + 0.32f * cosf(ang), 0.08f, 0.32f * sinf(ang)), v3(0, -ang, PI_F * 0.5f), v3(0.11f, 0.45f, 0.11f))),
                                     v4(0.22f, 0.26f, 0.34f, 1.0f), v4(0.22f, 0.78f, 0.98f, h2), 0.25f, 0.5f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &di, 0);
        }

        // Stage 4: Tall Blue Electrolytic Smoothing Capacitor (x = 1.65)
        float h3 = (stage == 3) ? 1.8f : 0.25f;
        PbrPush cap = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.60f, 0.42f, 0), v3(0, 0, 0), v3(0.42f, 1.35f, 0.42f))),
                                  v4(0.14f, 0.42f, 0.86f, 1.0f), v4(0.29f, 0.90f, 0.54f, h3), 0.22f, 0.65f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &cap, 0);

        // USB-C Output Port + Glowing Phone Icon (x = 2.45)
        PbrPush usb = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.42f, 0.15f, 0), v3(0, 0, 0), v3(0.45f, 0.48f, 0.78f))),
                                  v4(0.76f, 0.82f, 0.88f, 1.0f), v4(0.29f, 0.92f, 0.52f, stage == 3 ? 1.4f : 0.25f), 0.18f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &usb, 0);

        // Animated glowing energy pulses flowing through PCB traces!
        for (int i = 0; i < 10; i++) {
            float u = fmodf((float)i / 10.0f + t * 0.42f, 1.0f);
            float x = lerpf(-2.15f, 2.35f, u);
            Vec3 col = (x < -0.85f) ? v3(0.98f, 0.42f, 0.48f) : ((x < 0.55f) ? v3(0.98f, 0.76f, 0.18f) : ((x < 1.60f) ? v3(0.22f, 0.78f, 0.98f) : v3(0.29f, 0.92f, 0.52f)));
            sc_draw_electron_colored(vk, sc, gm, v3(x, -0.14f, 0.88f), 0.74f, v3(1, 1, 1), col, 0.95f);
        }

        // Single clean callout pointing to the currently active PCB component!
        const float cx[4] = {-2.25f, -0.85f, 0.55f, 1.60f};
        const char *cl[4] = {"Wall AC Input", "Step-Down Transformer", "4-Diode Bridge", "Smoothing Capacitor"};
        const CalloutTheme ct[4] = {THEME_CORAL, THEME_GOLD, THEME_CYAN, THEME_GREEN};
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(cx[stage], 0.95f, 0)), 0.0f, -110.0f, cl[stage], ct[stage], call_op);
    }

    // =========================================================================
    // 23. YT_GENERATOR (25.92s) — Spinning Bar Magnet + Copper Coil + AC Bulb!
    // =========================================================================
    else if (sid == YT_GENERATOR) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.14f, 0.06f * sinf(t * 0.45f), 0), v3(1.08f, 1.08f, 1.08f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float ang = t * 2.8f;
        float flux_vel = fabsf(sinf(ang));

        // Copper Helical Coil (left-center)
        Mat4 cm = m4_mul(gm, m4_trs(v3(-1.35f, 0.0f, 0), v3(0, 0, 0), v3(1, 1, 1)));
        PbrPush coil = sc_make_pbr(cm, v4(0.86f, 0.54f, 0.28f, 1.0f), v4(0.95f, 0.65f, 0.22f, 0.25f + flux_vel * 0.55f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_gen_coil, &coil, 0);

        // Spinning Bar Magnet (Red North + Blue South + Embossed N/S!)
        Mat4 mm = m4_mul(cm, m4_trs(v3(0, 0, 0), v3(0, 0, ang), v3(1, 1, 1)));
        PbrPush mn = sc_make_pbr(m4_mul(mm, m4_trs(v3(0,  0.52f, 0), v3(0, 0, 0), v3(0.46f, 1.04f, 0.42f))),
                                 v4(0.92f, 0.20f, 0.28f, 1.0f), v4(0.95f, 0.22f, 0.30f, 0.45f), 0.24f, 0.45f, 0, 0);
        PbrPush ms = sc_make_pbr(m4_mul(mm, m4_trs(v3(0, -0.52f, 0), v3(0, 0, 0), v3(0.46f, 1.04f, 0.42f))),
                                 v4(0.18f, 0.52f, 0.96f, 1.0f), v4(0.18f, 0.56f, 0.98f, 0.45f), 0.24f, 0.45f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &mn, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ms, 0);
        yt_draw_pole_letter(vk, sc, m4_mul(mm, m4_trs(v3(0,  0.55f, 0.24f), v3(0, 0, 0), v3(0.65f, 0.65f, 1.0f))), 1);
        yt_draw_pole_letter(vk, sc, m4_mul(mm, m4_trs(v3(0, -0.55f, 0.24f), v3(0, 0, 0), v3(0.65f, 0.65f, 1.0f))), 0);

        // Leads to right-side A19 Bulb
        PbrPush w1 = sc_make_pbr(gm, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_gen_w1, &w1, 0);
        vk_engine_draw_mesh(vk, sc->m_gen_w2, &w1, 0);

        float heat = 0.60f + 0.35f * flux_vel;
        Mat4 bm = m4_mul(gm, m4_trs(v3(2.45f, 0.15f, 0), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        sc_draw_bulb_opaque(vk, sc, bm, heat, t, 0);

        // AC sloshing electrons inside the helical coil
        float sl = 0.04f * cosf(ang);
        for (int i = 0; i < 16; i++) {
            float u = clampf((float)i / 16.0f + sl, 0.02f, 0.98f);
            sc_draw_electron(vk, sc, cm, eval_poly_b(sc->gen_coil_pts, 61, u), 0.78f, 0.95f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, bm, heat, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(cm, v3(0, 1.25f, 0)), -95.0f, -110.0f,
                       "Spinning Magnet Sweeps Coil", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0, 0.95f, 0)), 110.0f, -95.0f,
                       "Naturally Generates AC!", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 24. YT_MOTOR (19.90s) — Stator Yoke + Commutator + Rotor + 3D Spinning Fan!
    // =========================================================================
    else if (sid == YT_MOTOR) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.18f, 0.12f * sinf(t * 0.45f), 0), v3(1.08f, 1.08f, 1.08f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        // Stator Magnets (Left North Red, Right South Blue) + Embossed N/S!
        PbrPush sn = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.35f, 0.0f, 0), v3(0, 0, 0), v3(0.95f, 1.95f, 1.25f))),
                                 v4(0.90f, 0.22f, 0.28f, 1.0f), v4(0.92f, 0.22f, 0.30f, 0.38f), 0.26f, 0.50f, 0, 0);
        PbrPush ss = sc_make_pbr(m4_mul(gm, m4_trs(v3( 2.35f, 0.0f, 0), v3(0, 0, 0), v3(0.95f, 1.95f, 1.25f))),
                                 v4(0.18f, 0.52f, 0.95f, 1.0f), v4(0.18f, 0.54f, 0.98f, 0.38f), 0.26f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &sn, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ss, 0);
        yt_draw_pole_letter(vk, sc, m4_mul(gm, m4_trs(v3(-2.35f, 0.0f, 0.66f), v3(0, 0, 0), v3(0.85f, 0.85f, 1.0f))), 1);
        yt_draw_pole_letter(vk, sc, m4_mul(gm, m4_trs(v3( 2.35f, 0.0f, 0.66f), v3(0, 0, 0), v3(0.85f, 0.85f, 1.0f))), 0);

        // Spinning Rotor Shaft + Copper Coil + 4-Blade Turbo Fan!
        float spin = t * 5.2f;
        Mat4 rm = m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0, 0, spin), v3(1, 1, 1)));
        PbrPush rc = sc_make_pbr(rm, v4(0.90f, 0.58f, 0.30f, 1.0f), v4(0.24f, 0.85f, 0.98f, 0.45f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_motor_coil, &rc, 0);
        PbrPush shaft = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0.35f), v3(PI_F * 0.5f, 0, 0), v3(0.14f, 2.2f, 0.14f))),
                                    v4(0.74f, 0.80f, 0.88f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &shaft, 0);
        for (int b = 0; b < 4; b++) {
            float ba = b * (PI_F * 0.5f);
            PbrPush blade = sc_make_pbr(m4_mul(rm, m4_trs(v3(0.68f * cosf(ba), 0.68f * sinf(ba), 1.25f), v3(0.32f, 0, ba), v3(0.92f, 0.28f, 0.05f))),
                                        v4(0.24f, 0.86f, 0.58f, 1.0f), v4(0.24f, 0.88f, 0.56f, 0.55f), 0.22f, 0.65f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &blade, 0);
        }

        // Current electrons energizing the rotor
        for (int i = 0; i < 8; i++) {
            float a = (float)i * (2.0f * PI_F / 8.0f) + spin;
            sc_draw_electron_colored(vk, sc, gm, v3(0.85f * cosf(a), 0.85f * sinf(a), 0.12f), 0.72f,
                                     v3(0.85f, 1.0f, 0.92f), v3(0.24f, 0.92f, 0.52f), 0.90f);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.25f, 0.2f)), 0.0f, -110.0f,
                       "Current in Coil → Magnetic Torque!", THEME_GREEN, call_op);
    }

    // =========================================================================
    // 25. YT_WAR_CURRENTS (34.92s) — 16:9 Split-Screen I²R Heat Comparison!
    // =========================================================================
    else if (sid == YT_WAR_CURRENTS) {
        st->split.enabled = 1;
        st->split.opacity = call_op;
        st->split.left_title = "LOW VOLTAGE: 10V × 100A";
        st->split.left_sub = "1,000W Delivered · MASSIVE I²R HEAT!";
        st->split.left_theme = THEME_CORAL;
        st->split.right_title = "HIGH VOLTAGE: 1,000V × 1A";
        st->split.right_sub = "Same 1,000W · 10,000× LESS HEAT!";
        st->split.right_theme = THEME_CYAN;

        st->formula_banner = "P_loss = I² × R   →   100× Less Current = 10,000× LESS HEAT!";
        st->formula_opacity = smoothstepf(9.0f, 10.2f, lt) * (1.0f - smoothstepf(dur - 0.6f, dur - 0.1f, lt));
        st->formula_theme = THEME_GOLD;

        Mat4 gm = m4_trs(v3(0, -0.15f, 0), v3(0.12f, 0, 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);

        // LEFT: Red-hot 10V x 100A cable + jammed racing electrons + rising heat glow!
        Mat4 ml = m4_mul(gm, m4_trs(v3(-2.75f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(1.15f, 0.92f, 1.15f)));
        PbrPush hot_c = sc_make_pbr(ml, v4(1.0f, 0.34f, 0.18f, 1.0f), v4(1.0f, 0.24f, 0.06f, 2.8f + 0.5f * sinf(t * 7.0f)), 0.28f, 0.60f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_war_wire_l, &hot_c, 0);
        for (int i = 0; i < 20; i++) {
            float x = lerpf(-4.6f, -0.9f, fmodf((float)i / 20.0f + lt * 0.85f, 1.0f));
            float jy = 0.22f * sinf(t * 14.0f + i * 2.1f);
            sc_draw_electron_colored(vk, sc, gm, v3(x, 0.05f + jy, 0.35f), 0.78f, v3(1, 0.92f, 0.6f), v3(1, 0.28f, 0.08f), 0.95f);
        }
        // Rising thermal heat glow puffs above left cable
        for (int k = 0; k < 5; k++) {
            float hu = fmodf((float)k / 5.0f + lt * 0.45f, 1.0f);
            Vec3 hp = m4_mul_point(gm, v3(-4.2f + k * 0.72f, 0.25f + hu * 1.45f, 0.2f));
            GlowPush hg = { .centerAndSize = v4(hp.x, hp.y, hp.z, 1.25f * (1.0f - hu)),
                            .colorInner = v4(1.0f, 0.48f, 0.14f, 0.55f * (1.0f - hu)),
                            .colorOuter = v4(1.0f, 0.16f, 0.04f, 0.0f) };
            vk_engine_draw_glow(vk, &hg);
        }

        // RIGHT: Ice-cool 1,000V x 1A cable + calm sparse electrons!
        Mat4 mr = m4_mul(gm, m4_trs(v3(2.75f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(1.0f, 0.92f, 1.0f)));
        PbrPush cool_c = sc_make_pbr(mr, v4(0.76f, 0.84f, 0.92f, 1.0f), v4(0.18f, 0.72f, 0.98f, 0.65f), 0.20f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_war_wire_l, &cool_c, 0);
        for (int i = 0; i < 4; i++) {
            float x = lerpf(0.9f, 4.6f, fmodf((float)i / 4.0f + lt * 0.25f, 1.0f));
            sc_draw_electron(vk, sc, gm, v3(x, 0.05f, 0.35f), 0.86f, 0.95f);
        }
    }

    // =========================================================================
    // 26. YT_TRANSFORMER (17.38s) — Iron Core + 4-Turn Primary -> 12-Turn Secondary
    // =========================================================================
    else if (sid == YT_TRANSFORMER) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.12f, 0.08f * sinf(t * 0.45f), 0), v3(1.12f, 1.12f, 1.12f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float flux = fabsf(sinf(t * 3.8f));
        // Laminated Iron Core Square Ring (4 thick beams)
        Vec4 ic = v4(0.36f, 0.42f, 0.50f, 1.0f);
        Vec4 ie = v4(0.98f, 0.74f, 0.16f, 0.15f + flux * 0.85f);
        PbrPush ct = sc_make_pbr(m4_mul(gm, m4_trs(v3(0,  1.25f, 0), v3(0, 0, 0), v3(3.6f, 0.46f, 0.56f))), ic, ie, 0.32f, 0.85f, 0, 0);
        PbrPush cb = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.25f, 0), v3(0, 0, 0), v3(3.6f, 0.46f, 0.56f))), ic, ie, 0.32f, 0.85f, 0, 0);
        PbrPush cl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.55f, 0, 0), v3(0, 0, 0), v3(0.48f, 2.05f, 0.56f))), ic, ie, 0.32f, 0.85f, 0, 0);
        PbrPush cr = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.55f, 0, 0), v3(0, 0, 0), v3(0.48f, 2.05f, 0.56f))), ic, ie, 0.32f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ct, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &cb, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &cl, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &cr, 0);

        // Primary 4-Turn Coil (Left) & Secondary 12-Turn Coil (Right)
        PbrPush pri = sc_make_pbr(gm, v4(0.88f, 0.54f, 0.28f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.35f + flux * 0.55f), 0.22f, 0.90f, 0, 0);
        PbrPush sec = sc_make_pbr(gm, v4(0.92f, 0.62f, 0.24f, 1.0f), v4(0.98f, 0.78f, 0.20f, 0.35f + flux * 0.75f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_tr_pri_coil, &pri, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_tr_sec_coil, &sec, 0);

        // Pulsing Magnetic Flux Orbs circulating around iron core
        for (int i = 0; i < 8; i++) {
            float u = fmodf((float)i / 8.0f + 0.15f * sinf(t * 3.8f) + 1.0f, 1.0f);
            float perim = u * 4.0f;
            Vec3 fp;
            if (perim < 1.0f)      fp = v3(lerpf(-1.55f, 1.55f, perim), 1.25f, 0.38f);
            else if (perim < 2.0f) fp = v3(1.55f, lerpf(1.25f, -1.25f, perim - 1.0f), 0.38f);
            else if (perim < 3.0f) fp = v3(lerpf(1.55f, -1.55f, perim - 2.0f), -1.25f, 0.38f);
            else                   fp = v3(-1.55f, lerpf(-1.25f, 1.25f, perim - 3.0f), 0.38f);
            sc_draw_electron_colored(vk, sc, gm, fp, 0.72f, v3(1, 0.96f, 0.7f), v3(0.98f, 0.72f, 0.14f), 0.55f + 0.45f * flux);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.85f, 0.65f, 0)), -125.0f, -90.0f,
                       "4 Turns (Low V)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.45f, 0)), 0.0f, -105.0f,
                       "Pulsing AC Magnetic Flux", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 1.85f, 0.65f, 0)), 125.0f, -90.0f,
                       "12 Turns (3× Higher V!)", THEME_GOLD, call_op);
    }

    // =========================================================================
    // 27. YT_THREE_PHASE (27.72s) — Left 3D Panorama Grid + Right 3-Phase Scope!
    // =========================================================================
    else if (sid == YT_THREE_PHASE) {
        st->scope.enabled = 1;
        st->scope.opacity = call_op;
        st->scope.mode = 4; // 3-color 120-deg overlapping sine waves!
        st->scope.phase = t * 3.8f;
        st->scope.title = "3-PHASE POWER (120° OFFSET)";
        st->scope.badge = "NO RETURN WIRE NEEDED";
        st->scope.formula = "Phase A + Phase B + Phase C = 0  (Self-Balancing!)";

        Mat4 gm = m4_trs(v3(-2.35f, -0.35f, 0), v3(0.12f, 0.08f, 0), v3(0.86f, 0.86f, 0.86f));
        sc_draw_floor_grid(vk, sc, gm, -1.65f);

        // Left: Spinning 3-Blade Wind Turbine
        PbrPush mast = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, -0.15f, 0), v3(0, 0, 0), v3(0.18f, 3.0f, 0.18f))),
                                   v4(0.86f, 0.90f, 0.95f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.35f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &mast, 0);
        for (int b = 0; b < 3; b++) {
            float a = t * 2.2f + b * (2.0f * PI_F / 3.0f);
            PbrPush bl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f + 0.65f * cosf(a), 1.32f + 0.65f * sinf(a), 0.22f), v3(0, 0, a), v3(1.25f, 0.14f, 0.05f))),
                                     v4(0.94f, 0.96f, 1.0f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.22f), 0.25f, 0.20f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &bl, 0);
        }

        // Center: Two 4-Leg Steel Lattice Transmission Pylons
        yt_draw_lattice_pylon(vk, sc, m4_mul(gm, m4_trs(v3(-1.05f, -0.25f, 0), v3(0, 0, 0), v3(1.0f, 1.0f, 1.0f))));
        yt_draw_lattice_pylon(vk, sc, m4_mul(gm, m4_trs(v3( 1.25f, -0.25f, 0), v3(0, 0, 0), v3(1.0f, 1.0f, 1.0f))));

        // 3 Color-Coded Phase Transmission Lines (Phase A Coral, Phase B Gold, Phase C Cyan)
        const float py[3] = {1.12f, 0.72f, 0.72f};
        const float pz[3] = {0.00f, 0.45f, -0.45f};
        const Vec3 pcol[3] = { v3(0.98f, 0.44f, 0.52f), v3(0.98f, 0.75f, 0.14f), v3(0.22f, 0.74f, 0.97f) };
        for (int p = 0; p < 3; p++) {
            PbrPush ln = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, py[p], pz[p]), v3(0, 0, PI_F * 0.5f), v3(0.045f, 5.8f, 0.045f))),
                                     v4(pcol[p].x, pcol[p].y, pcol[p].z, 1.0f), v4(pcol[p].x, pcol[p].y, pcol[p].z, 0.85f), 0.25f, 0.7f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ln, 0);
            for (int i = 0; i < 6; i++) {
                float u = fmodf((float)i / 6.0f + t * 0.35f + (float)p * 0.333f, 1.0f);
                sc_draw_electron_colored(vk, sc, gm, v3(lerpf(-3.1f, 2.4f, u), py[p], pz[p]), 0.62f, v3(1, 1, 1), pcol[p], 0.92f);
            }
        }

        // Right: Warmly Lit Neighborhood Home
        PbrPush hw = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.85f, -1.05f, 0), v3(0, -0.2f, 0), v3(1.10f, 1.05f, 1.05f))),
                                 v4(0.26f, 0.32f, 0.42f, 1.0f), v4(0.98f, 0.78f, 0.28f, 0.35f), 0.4f, 0.2f, 0, 0);
        PbrPush hr = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.85f, -0.22f, 0), v3(0, 0.58f, 0), v3(0.92f, 0.65f, 0.92f))),
                                 v4(0.75f, 0.28f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.2f, 0, 0);
        PbrPush win = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.85f, -1.02f, 0.54f), v3(0, -0.2f, 0), v3(0.42f, 0.42f, 0.06f))),
                                  v4(1.0f, 0.94f, 0.62f, 1.0f), v4(1.0f, 0.82f, 0.25f, 2.2f), 0.15f, 0.1f, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &hw, 0);
        vk_engine_draw_mesh(vk, sc->m_roof, &hr, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &win, 0);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.10f, 1.35f, 0)), 0.0f, -95.0f,
                       "3-Cable High-Voltage Line", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 28. YT_BIRD_SAFETY (18.96s) — Close-up 3D Bird on 10,000V Wire (0V Diff!)
    // =========================================================================
    else if (sid == YT_BIRD_SAFETY) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.08f, 0.05f * sinf(t * 0.45f), 0), v3(1.12f, 1.12f, 1.12f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        // Glowing 10,000V High-Voltage Cable
        PbrPush wire = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, -0.35f, 0), v3(0, 0, PI_F * 0.5f), v3(0.11f, 8.6f, 0.11f))),
                                   v4(0.84f, 0.88f, 0.94f, 1.0f), v4(0.98f, 0.72f, 0.18f, 0.95f), 0.22f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &wire, 0);

        // Grounded Steel Pole to the Right (0V Danger if touched simultaneously!)
        PbrPush pole = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f, -0.25f, -0.25f), v3(0, 0, 0), v3(0.26f, 4.0f, 0.26f))),
                                   v4(0.42f, 0.48f, 0.56f, 1.0f), v4(0.98f, 0.30f, 0.36f, 0.35f), 0.35f, 0.82f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pole, 0);

        // Stylized 3D Bird perched happily with visible twin golden legs & claws gripping the wire!
        float bob = 0.04f * sinf(t * 3.5f);
        Mat4 bm = m4_mul(gm, m4_trs(v3(-0.45f, 0.50f + bob, 0), v3(0, 0.18f, 0), v3(1, 1, 1)));
        PbrPush body = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0, 0), v3(0, 0, 0.18f), v3(0.75f, 0.50f, 0.48f))),
                                   v4(0.18f, 0.68f, 0.92f, 1.0f), v4(0.14f, 0.52f, 0.80f, 0.35f), 0.30f, 0.20f, 0, 0);
        PbrPush head = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.56f, 0.40f, 0), v3(0, 0, 0), v3(0.36f, 0.34f, 0.34f))),
                                   v4(0.22f, 0.76f, 0.98f, 1.0f), v4(0.18f, 0.62f, 0.88f, 0.35f), 0.28f, 0.20f, 0, 0);
        PbrPush beak = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.95f, 0.38f, 0), v3(0, 0, -PI_F * 0.5f), v3(0.12f, 0.34f, 0.12f))),
                                   v4(0.98f, 0.76f, 0.16f, 1.0f), v4(0.98f, 0.72f, 0.12f, 0.45f), 0.25f, 0.25f, 0, 0);
        PbrPush tail = sc_make_pbr(m4_mul(bm, m4_trs(v3(-0.78f, -0.06f, 0), v3(0, 0, 0.45f), v3(0.68f, 0.12f, 0.32f))),
                                   v4(0.12f, 0.48f, 0.78f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &body, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &head, 0);
        vk_engine_draw_mesh(vk, sc->m_cone, &beak, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &tail, 0);
        for (int f = -1; f <= 1; f += 2) {
            PbrPush leg = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.45f + f * 0.24f, -0.02f, 0), v3(0, 0, 0), v3(0.06f, 0.62f, 0.06f))),
                                      v4(0.98f, 0.76f, 0.18f, 1.0f), v4(0.98f, 0.72f, 0.14f, 0.75f), 0.25f, 0.4f, 0, 0);
            PbrPush claw = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.45f + f * 0.24f, -0.32f, 0.04f), v3(0, 0, 0), v3(0.14f, 0.12f, 0.22f))),
                                       v4(0.98f, 0.76f, 0.18f, 1.0f), v4(0.98f, 0.72f, 0.14f, 0.85f), 0.25f, 0.4f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &leg, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &claw, 0);
        }

        // High-voltage electrons cruising happily underneath the bird's feet
        for (int i = 0; i < 12; i++) {
            float x = lerpf(-4.2f, 2.8f, fmodf((float)i / 12.0f + lt * 0.45f, 1.0f));
            sc_draw_electron_colored(vk, sc, gm, v3(x, -0.35f, 0.18f), 0.76f, v3(1, 0.96f, 0.7f), v3(0.98f, 0.76f, 0.16f), 0.92f);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.70f, -0.45f, 0)), -160.0f, 115.0f,
                       "Foot 1: 10,000V", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.20f, -0.45f, 0)), 140.0f, 115.0f,
                       "Foot 2: 10,000V → 0V Difference!", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.15f, 0.85f, 0)), 75.0f, -95.0f,
                       "Grounded Pole (0V)", THEME_CORAL, call_op);
    }

    // =========================================================================
    // 29. YT_SOLAR_PANEL (19.00s) — Sunlight Photons -> Silicon Panel -> Inverter -> Home!
    // =========================================================================
    else if (sid == YT_SOLAR_PANEL) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.14f, 0.05f * sinf(t * 0.45f), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.20f);

        // Glowing Golden Sun Orb top-left
        Vec3 sun_p = m4_mul_point(gm, v3(-3.35f, 1.85f, -0.4f));
        GlowPush sg = { .centerAndSize = v4(sun_p.x, sun_p.y, sun_p.z, 2.35f),
                        .colorInner = v4(1.0f, 0.96f, 0.72f, 0.98f),
                        .colorOuter = v4(1.0f, 0.65f, 0.12f, 0.0f) };
        vk_engine_draw_glow(vk, &sg);

        // Tilted Blue Monocrystalline Silicon P-N Solar Panel Cutaway (left-center)
        Mat4 pm = m4_mul(gm, m4_trs(v3(-1.45f, 0.15f, 0), v3(0, 0, -0.42f), v3(1, 1, 1)));
        PbrPush frame = sc_make_pbr(m4_mul(pm, m4_trs(v3(0, -0.14f, 0), v3(0, 0, 0), v3(3.25f, 0.20f, 2.15f))),
                                    v4(0.76f, 0.82f, 0.88f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.90f, 0, 0);
        PbrPush si_p = sc_make_pbr(m4_mul(pm, m4_trs(v3(0,  0.02f, 0), v3(0, 0, 0), v3(3.05f, 0.16f, 1.95f))),
                                   v4(0.08f, 0.26f, 0.68f, 1.0f), v4(0.12f, 0.45f, 0.95f, 0.55f), 0.18f, 0.65f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &frame, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &si_p, 0);
        // Silver solar grid fingers
        for (int g = -2; g <= 2; g++) {
            PbrPush gl = sc_make_pbr(m4_mul(pm, m4_trs(v3(g * 0.58f, 0.11f, 0), v3(0, 0, 0), v3(0.035f, 0.02f, 1.92f))),
                                     v4(0.92f, 0.95f, 1.0f, 1.0f), v4(0.7f, 0.85f, 1.0f, 0.45f), 0.15f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &gl, 0);
        }

        // Descending Golden Sunlight Photons striking the Silicon Panel!
        for (int i = 0; i < 7; i++) {
            float pu = fmodf((float)i / 7.0f + lt * 0.72f, 1.0f);
            Vec3 p0 = v3(-3.2f + (float)(i % 3) * 0.35f, 1.80f, -0.3f + (float)(i % 3) * 0.3f);
            Vec3 p1 = v3(-2.1f + (float)i * 0.24f, 0.35f - (float)i * 0.08f, 0.15f);
            Vec3 pp = v3_lerp(p0, p1, pu);
            sc_draw_electron_colored(vk, sc, gm, pp, 0.74f, v3(1, 0.98f, 0.75f), v3(1.0f, 0.76f, 0.14f), 0.95f);
        }

        // External DC Loop Wire -> Inverter Box -> Glowing Home!
        PbrPush sw = sc_make_pbr(gm, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_solar_wire, &sw, 0);
        PbrPush inv = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.25f, -0.55f, 0), v3(0, 0, 0), v3(1.15f, 1.15f, 0.85f))),
                                  v4(0.18f, 0.24f, 0.34f, 1.0f), v4(0.24f, 0.88f, 0.54f, 0.75f), 0.25f, 0.75f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &inv, 0);
        PbrPush home = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.45f, 0.55f, 0), v3(0, -0.2f, 0), v3(1.05f, 1.0f, 1.0f))),
                                   v4(0.26f, 0.32f, 0.42f, 1.0f), v4(0.98f, 0.82f, 0.32f, 0.45f), 0.38f, 0.25f, 0, 0);
        PbrPush roof = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.45f, 1.35f, 0), v3(0, 0.58f, 0), v3(0.88f, 0.62f, 0.88f))),
                                   v4(0.78f, 0.30f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.2f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &home, 0);
        vk_engine_draw_mesh(vk, sc->m_roof, &roof, 0);

        for (int i = 0; i < 10; i++) {
            float u = fmodf((float)i / 10.0f + lt * 0.42f, 1.0f);
            sc_draw_electron(vk, sc, gm, eval_poly_b(ys->solar_loop_pts, 8, u), 0.76f, 0.95f);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.45f, 0.75f, 0)), -60.0f, -110.0f,
                       "Photons Knock Electrons Free!", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.25f, -1.20f, 0)), 40.0f, 115.0f,
                       "Inverter (DC → AC)", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.45f, 1.45f, 0)), 75.0f, -85.0f,
                       "Clean Power to Your Home", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 30. YT_RECAP_4 (23.33s) — Calm Ambient Luminous Electrons + 2×2 Recap Cards!
    // =========================================================================
    else if (sid == YT_RECAP_4) {
        st->summary_local_t = lt;
        Mat4 gm = m4_trs(v3(0, 0, -1.2f), v3(0.08f, t * 0.08f, 0), v3(1, 1, 1));
        for (int i = 0; i < 18; i++) {
            float a = (float)i * (2.0f * PI_F / 18.0f) + t * 0.18f;
            float r = 2.8f + 1.4f * sinf((float)i * 1.7f + t * 0.25f);
            float y = 1.6f * cosf((float)i * 1.3f + t * 0.22f);
            sc_draw_electron(vk, sc, gm, v3(r * cosf(a), y, r * sinf(a) * 0.45f), 0.75f, 0.45f);
        }
    }
}
