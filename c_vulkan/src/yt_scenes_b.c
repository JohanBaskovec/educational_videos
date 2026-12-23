#include "yt_scene.h"
#include <math.h>
#include <string.h>

static Vec3 eval_poly_b(const Vec3 *pts, int count, float u) {
    return poly_eval_arclen(pts, count, u, 0);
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
                float fault = smoothstepf(cues->gfci_fault, cues->gfci_fault + 1.2f, lt);
                *lpos = v3(1.8f, 0.1f, 0.8f);
                *lint = 5.0f + fault * 14.0f;
            } else {
                float trip = smoothstepf(cues->gfci_part + cues->gfci_trip - 0.1f, cues->gfci_part + cues->gfci_trip + 0.5f, lt);
                *lpos = v3(0.0f, 0.4f, 1.2f);
                *lint = 10.0f * (1.0f - 0.65f * trip);
            }
            break;
        }
        case YT_CAPACITOR: {
            float flash = (lt >= cues->cap_flash) ? expf(-(lt - cues->cap_flash) * 1.15f) : 0.0f;
            *lpos = v3(2.05f, 0.35f, 0.6f);
            *lint = 5.0f + flash * 26.0f;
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
            float mag_v = fabsf(cosf(t * 2.8f));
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
            float fault = smoothstepf(cues->gfci_fault, cues->gfci_fault + 1.2f, lt);
            float ground_ok = smoothstepf(cues->gfci_ground, cues->gfci_ground + 1.2f, lt);

            yt_draw_contact_shadow(vk, ys, gm, -2.85f, -2.25f, -0.06f, 1.45f, 0.42f);
            yt_draw_contact_shadow(vk, ys, gm,  2.55f, -2.25f,  0.00f, 1.75f, 0.48f);

            // Left: Beveled Wall Outlet Faceplate + Recessed Socket Well
            Mat4 om = m4_mul(gm, m4_trs(v3(-2.85f, 0.10f, -0.06f), v3(0, 0.18f, 0), v3(1, 1, 1)));
            PbrPush plate = sc_make_pbr(m4_mul(om, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(1.92f, 2.52f, 0.28f))),
                                        v4(0.84f, 0.87f, 0.91f, 1.0f), v4(0, 0, 0, 0), 0.52f, 0.08f, 0, 0);
            PbrPush well  = sc_make_pbr(m4_mul(om, m4_trs(v3(0, 0.05f, 0.12f), v3(PI_F * 0.5f, 0, 0), v3(0.72f, 0.14f, 0.72f))),
                                        v4(0.20f, 0.24f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.62f, 0.12f, 0, 0);
            PbrPush rim   = sc_make_pbr(m4_mul(om, m4_trs(v3(0, 0.05f, 0.15f), v3(0, 0, 0), v3(0.74f, 0.74f, 0.74f))),
                                        v4(0.68f, 0.72f, 0.78f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &plate, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &well, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &rim, 0);
            if (g_yt_lang_fr) {
                // Authentic French Type-E (NF C 15-100): Left Neutral (cyan), Right Phase (coral), TOP protruding brass Earth pin (green glow)!
                PbrPush h_neu = sc_make_pbr(m4_mul(om, m4_trs(v3(-0.34f, -0.02f, 0.19f), v3(PI_F * 0.5f, 0, 0), v3(0.13f, 0.10f, 0.13f))),
                                            v4(0.08f, 0.12f, 0.16f, 1.0f), v4(0.22f, 0.74f, 0.97f, 1.3f), 0.25f, 0.2f, 0, 0);
                PbrPush h_hot = sc_make_pbr(m4_mul(om, m4_trs(v3( 0.34f, -0.02f, 0.19f), v3(PI_F * 0.5f, 0, 0), v3(0.13f, 0.10f, 0.13f))),
                                            v4(0.14f, 0.08f, 0.10f, 1.0f), v4(0.98f, 0.34f, 0.42f, 1.5f), 0.25f, 0.2f, 0, 0);
                PbrPush p_gnd = sc_make_pbr(m4_mul(om, m4_trs(v3( 0.00f,  0.38f, 0.26f), v3(PI_F * 0.5f, 0, 0), v3(0.09f, 0.30f, 0.09f))),
                                            v4(0.86f, 0.72f, 0.28f, 1.0f), v4(0.29f, 0.90f, 0.52f, 0.9f + ground_ok * 1.8f), 0.20f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &h_neu, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &h_hot, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &p_gnd, 0);
            } else {
                PbrPush s_hot = sc_make_pbr(m4_mul(om, m4_trs(v3( 0.30f, 0.22f, 0.19f), v3(0, 0, 0), v3(0.12f, 0.44f, 0.10f))),
                                            v4(0.12f, 0.08f, 0.10f, 1.0f), v4(0.98f, 0.36f, 0.44f, 1.4f), 0.2f, 0.2f, 0, 0);
                PbrPush s_neu = sc_make_pbr(m4_mul(om, m4_trs(v3(-0.30f, 0.22f, 0.19f), v3(0, 0, 0), v3(0.12f, 0.54f, 0.10f))),
                                            v4(0.08f, 0.12f, 0.16f, 1.0f), v4(0.22f, 0.74f, 0.97f, 1.2f), 0.2f, 0.2f, 0, 0);
                PbrPush s_gnd = sc_make_pbr(m4_mul(om, m4_trs(v3( 0.00f, -0.34f, 0.19f), v3(PI_F * 0.5f, 0, 0), v3(0.17f, 0.10f, 0.17f))),
                                            v4(0.08f, 0.16f, 0.10f, 1.0f), v4(0.29f, 0.87f, 0.50f, 1.6f + ground_ok * 1.4f), 0.2f, 0.2f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &s_hot, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &s_neu, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &s_gnd, 0);
            }

            // Molded 3-Conductor Strain-Relief Junction Block seated flush on outlet right housing + 3 Insulated Conductors
            PbrPush plug_s = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.90f, 0.06f, -0.06f), v3(0, 0.10f, 0), v3(0.36f, 1.12f, 0.44f))),
                                         v4(0.18f, 0.22f, 0.29f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.35f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &plug_s, 0);
            const float grom_y[3] = { 0.44f, 0.08f, -0.32f };
            const float grom_z[3] = { 0.04f, 0.14f,  0.05f };
            for (int g = 0; g < 3; g++) {
                PbrPush boot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.70f, grom_y[g], grom_z[g]), v3(0, 0, PI_F * 0.5f), v3(0.11f, 0.16f, 0.11f))),
                                           v4(0.14f, 0.17f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.48f, 0.25f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &boot, 0);
            }

            PbrPush w_hot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.18f, 0.44f, 0.04f), v3(0, 0, PI_F * 0.5f), v3(0.068f, 3.55f, 0.068f))),
                                        v4(0.92f, 0.30f, 0.36f, 1.0f), v4(0.95f, 0.25f, 0.32f, 0.65f + fault * 1.2f), 0.28f, 0.35f, 0, 0);
            PbrPush w_neu = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.18f, 0.08f, 0.14f), v3(0, 0, PI_F * 0.5f), v3(0.068f, 3.55f, 0.068f))),
                                        v4(0.22f, 0.66f, 0.94f, 1.0f), v4(0.18f, 0.62f, 0.92f, 0.45f), 0.28f, 0.35f, 0, 0);
            PbrPush w_gnd = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.18f, -0.32f, 0.05f), v3(0, 0, PI_F * 0.5f), v3(0.076f, 3.55f, 0.076f))),
                                        v4(0.22f, 0.80f, 0.44f, 1.0f), v4(0.25f, 0.88f, 0.48f, 0.40f + ground_ok * 1.8f), 0.28f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_hot, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_neu, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &w_gnd, 0);

            // Right: Detailed Brushed-Stainless Chrome Toaster (pure brushed steel + live fault spark on edge!)
            Mat4 tm = m4_mul(gm, m4_trs(v3(2.55f, 0.12f, 0), v3(0, -0.26f, 0), v3(1, 1, 1)));
            PbrPush t_base = sc_make_pbr(m4_mul(tm, m4_trs(v3(0, -0.80f, 0), v3(0, 0, 0), v3(2.26f, 0.22f, 1.44f))),
                                         v4(0.14f, 0.17f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.48f, 0.30f, 0, 0);
            PbrPush toaster = sc_make_pbr(m4_mul(tm, m4_trs(v3(0, 0.02f, 0), v3(0, 0, 0), v3(2.14f, 1.54f, 1.34f))),
                                          v4(0.70f, 0.76f, 0.82f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0, 0);
            // Front chrome trim band + rotary browning dial with chrome bezel + side toast lever handle
            PbrPush dial = sc_make_pbr(m4_mul(tm, m4_trs(v3(0.65f, -0.34f, 0.70f), v3(PI_F * 0.5f, 0, 0), v3(0.20f, 0.14f, 0.20f))),
                                       v4(0.14f, 0.17f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.75f, 0, 0);
            PbrPush drim = sc_make_pbr(m4_mul(tm, m4_trs(v3(0.65f, -0.34f, 0.74f), v3(0, 0, 0), v3(0.20f, 0.20f, 0.20f))),
                                       v4(0.84f, 0.88f, 0.92f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
            PbrPush l_slot = sc_make_pbr(m4_mul(tm, m4_trs(v3(1.08f, 0.05f, 0.0f), v3(0, 0, 0), v3(0.06f, 0.82f, 0.12f))),
                                         v4(0.08f, 0.10f, 0.14f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.20f, 0, 0);
            PbrPush lever = sc_make_pbr(m4_mul(tm, m4_trs(v3(1.22f, -0.18f, 0.0f), v3(0, 0, 0), v3(0.28f, 0.14f, 0.34f))),
                                        v4(0.18f, 0.22f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.65f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &t_base, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &toaster, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &dial, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &drim, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &l_slot, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &lever, 0);
            // Toast slots + golden-brown toast slices with darker toasted crust peeking from top!
            for (int s = -1; s <= 1; s += 2) {
                PbrPush slot  = sc_make_pbr(m4_mul(tm, m4_trs(v3(0, 0.80f, s * 0.28f), v3(0, 0, 0), v3(1.52f, 0.07f, 0.22f))),
                                            v4(0.06f, 0.07f, 0.10f, 1.0f), v4(0.95f, 0.38f, 0.08f, 0.45f), 0.45f, 0.2f, 0, 0);
                PbrPush crust = sc_make_pbr(m4_mul(tm, m4_trs(v3(0, 0.94f, s * 0.28f), v3(0, 0, 0), v3(1.26f, 0.28f, 0.12f))),
                                            v4(0.46f, 0.27f, 0.12f, 1.0f), v4(0, 0, 0, 0), 0.90f, 0.0f, 0, 0);
                PbrPush crumb = sc_make_pbr(m4_mul(tm, m4_trs(v3(0, 0.93f, s * 0.28f), v3(0, 0, 0), v3(1.12f, 0.22f, 0.135f))),
                                            v4(0.84f, 0.65f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.90f, 0.0f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &slot, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &crust, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &crumb, 0);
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
                sc_draw_electron_colored(vk, sc, gm, v3(lerpf(-1.75f, 1.45f, u), 0.44f, 0.12f), 0.78f,
                                         v3(1.0f, 0.85f, 0.85f), v3(0.98f, 0.34f, 0.42f), 0.9f);
                if (ground_ok > 0.05f) {
                    float ug = fmodf((float)i / 8.0f + t * 0.95f, 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, v3(lerpf(1.45f, -1.75f, ug), -0.32f, 0.12f), 0.88f,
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
            float leak = smoothstepf(cues->gfci_leak, cues->gfci_leak + 1.0f, ltb);
            float trip_t = cues->gfci_trip;
            int tripped = (ltb >= trip_t);

            yt_draw_contact_shadow(vk, ys, gm,  0.0f, -2.25f, 0.0f, 1.85f, 0.42f);
            yt_draw_contact_shadow(vk, ys, gm, -2.35f, -2.25f, -0.25f, 1.35f, 0.42f);

            // Realistic Dark Ferrite Toroidal Sense Core wrapped with 12 Prominent Copper Sense Windings!
            Vec4 t_col = tripped ? v4(0.24f, 0.90f, 0.50f, 1.0f) : (leak > 0.2f ? v4(0.98f, 0.30f, 0.32f, 1.0f) : v4(0.92f, 0.68f, 0.20f, 1.0f));
            Mat4 tm_tor = m4_mul(gm, m4_trs(v3(0.0f, 0.15f, 0), v3(0, 1.02f, 0), v3(1.48f, 1.48f, 1.48f)));
            PbrPush tor = sc_make_pbr(tm_tor, v4(0.14f, 0.18f, 0.24f, 1.0f),
                                      v4(t_col.x, t_col.y, t_col.z, 0.04f + leak * 0.14f), 0.36f, 0.86f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_gfci_toroid, &tor, 0);
            for (int w = 0; w < 12; w++) {
                float wa = (float)w * (2.0f * PI_F / 12.0f);
                Mat4 wm_c = m4_mul(tm_tor, m4_trs(v3(0.85f * cosf(wa), 0.85f * sinf(wa), 0.0f),
                                                  v3(0, PI_F * 0.5f, wa), v3(0.32f, 0.32f, 0.32f)));
                PbrPush cw = sc_make_pbr(wm_c, v4(0.92f, 0.50f, 0.20f, 1.0f),
                                         v4(t_col.x, t_col.y, t_col.z, 0.10f + leak * 0.45f), 0.22f, 0.88f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_torus_ring, &cw, 0);
            }

            // Outgoing Live wire SPLIT cleanly at the relay switch (-2.72 .. -1.92) so tripping exposes a real open air gap!
            PbrPush live_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.26f, 0.52f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 1.08f, 0.09f))),
                                         v4(0.92f, 0.34f, 0.40f, 1.0f), v4(0.95f, 0.30f, 0.36f, 0.65f), 0.25f, 0.6f, 0, 0);
            PbrPush live_r = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.94f, 0.52f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 5.72f, 0.09f))),
                                         v4(0.92f, 0.34f, 0.40f, 1.0f), v4(0.95f, 0.30f, 0.36f, tripped ? 0.12f : 0.65f), 0.25f, 0.6f, 0, 0);
            PbrPush neut_w = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, -0.22f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 7.6f, 0.09f))),
                                         v4(0.22f, 0.72f, 0.96f, 1.0f), v4(0.18f, 0.68f, 0.94f, tripped ? 0.12f : 0.55f), 0.25f, 0.6f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &live_l, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &live_r, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &neut_w, 0);

            // Mechanical GFCI Trip Relay Switch Housing behind the open gap + Twin Brass Binding Posts + Pivoting Blade!
            float sw_ang = tripped ? 0.68f : 0.0f;
            PbrPush relay_box = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.35f, 0.15f, -0.34f), v3(0, 0, 0), v3(1.38f, 1.56f, 0.52f))),
                                            v4(0.16f, 0.22f, 0.30f, 1.0f), v4(tripped ? 0.22f : 0.06f, tripped ? 0.85f : 0.12f, tripped ? 0.42f : 0.22f, tripped ? 0.32f : 0.10f), 0.30f, 0.75f, 0, 0);
            PbrPush r_led = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.35f, -0.36f, -0.06f), v3(0, 0, 0), v3(0.11f, 0.11f, 0.05f))),
                                        tripped ? v4(0.26f, 0.98f, 0.54f, 1) : (leak > 0.2f ? v4(1.0f, 0.24f, 0.28f, 1) : v4(0.22f, 0.78f, 0.98f, 1)),
                                        tripped ? v4(0.24f, 0.98f, 0.52f, 2.6f) : (leak > 0.2f ? v4(1.0f, 0.20f, 0.22f, 2.6f) : v4(0.20f, 0.75f, 0.98f, 1.8f)),
                                        0.18f, 0.10f, 0, 0);
            PbrPush post_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.72f, 0.52f, 0.02f), v3(PI_F * 0.5f, 0, 0), v3(0.13f, 0.24f, 0.13f))),
                                         v4(0.92f, 0.76f, 0.28f, 1.0f), v4(0.95f, 0.78f, 0.25f, 0.25f), 0.20f, 0.92f, 0, 0);
            PbrPush post_r = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.92f, 0.52f, 0.02f), v3(PI_F * 0.5f, 0, 0), v3(0.13f, 0.24f, 0.13f))),
                                         v4(0.92f, 0.76f, 0.28f, 1.0f), v4(0.95f, 0.78f, 0.25f, 0.25f), 0.20f, 0.92f, 0, 0);
            Mat4 blade_m = m4_mul(gm, m4_mul(m4_trs(v3(-2.72f, 0.52f, 0.12f), v3(0, 0, sw_ang), v3(1, 1, 1)),
                                             m4_trs(v3(0.42f, 0.0f, 0.0f), v3(0, 0, 0), v3(0.90f, 0.10f, 0.12f))));
            PbrPush blade = sc_make_pbr(blade_m,
                                        v4(0.95f, 0.78f, 0.25f, 1.0f), v4(0.95f, 0.78f, 0.25f, 0.55f), 0.2f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &relay_box, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &r_led, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &post_l, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &post_r, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &blade, 0);

            // Tiny leak branch dropping downward on right side when leak > 0
            if (leak > 0.05f) {
                PbrPush lwire = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.35f, -0.40f, 0.05f), v3(0, 0, 0.18f), v3(0.05f, 1.75f, 0.05f))),
                                            v4(1.0f, 0.40f, 0.30f, 1.0f), v4(1.0f, 0.30f, 0.20f, tripped ? 0.15f : 1.8f * leak), 0.3f, 0.4f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lwire, 0);
            }
            // Pulsing crimson magnetic imbalance flux halo around the ferrite toroid while leak is detected!
            if (leak > 0.2f && !tripped) {
                float mp = 0.65f + 0.35f * sinf(t * 11.0f);
                Vec3 tp = m4_mul_point(gm, v3(0.0f, 0.15f, 0.25f));
                GlowPush mg = { .centerAndSize = v4(tp.x, tp.y, tp.z, 2.85f * mp),
                                .colorInner = v4(1.0f, 0.42f, 0.28f, 0.42f * leak * mp),
                                .colorOuter = v4(0.98f, 0.14f, 0.22f, 0.0f) };
                vk_engine_draw_glow(vk, &mg);
            }
            // Crisp blue-white electrical snap arc right as the GFCI relay blade flips open (< 30 ms)!
            if (tripped && ltb < trip_t + 0.55f) {
                float af = clampf(1.0f - (ltb - trip_t) / 0.55f, 0.0f, 1.0f);
                Vec3 ap = m4_mul_point(gm, v3(-1.92f, 0.56f, 0.18f));
                GlowPush ag = { .centerAndSize = v4(ap.x, ap.y, ap.z, 1.45f * af),
                                .colorInner = v4(0.90f, 0.98f, 1.0f, af),
                                .colorOuter = v4(0.24f, 0.85f, 1.0f, 0.0f) };
                vk_engine_draw_glow(vk, &ag);
            }

            // Flowing electrons (stop cleanly when tripped!)
            float spd = tripped ? 0.0f : 0.42f;
            float flow_t = tripped ? trip_t : ltb;
            float e_op = tripped ? (0.30f * (1.0f - smoothstepf(trip_t, trip_t + 0.5f, ltb))) : 0.95f;
            if (e_op > 0.02f) {
                for (int i = 0; i < 10; i++) {
                    float u1 = fmodf((float)i / 10.0f + flow_t * spd, 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, v3(lerpf(-3.4f, 3.4f, u1), 0.52f, 0.08f), 0.78f,
                                             v3(1.0f, 0.88f, 0.88f), v3(0.98f, 0.36f, 0.44f), e_op);
                    float u2 = fmodf((float)i / 10.0f + flow_t * spd * (leak > 0.2f ? 0.82f : 1.0f), 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, v3(lerpf(3.4f, -3.4f, u2), -0.22f, 0.08f), 0.78f,
                                             v3(0.85f, 0.96f, 1.0f), v3(0.22f, 0.74f, 0.97f), e_op);
                }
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
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.35f, -0.60f, 0)), -150.0f, 125.0f,
                           tripped ? "POWER CUT — HUMAN SAVED!" : "Instant Cutoff Relay",
                           tripped ? THEME_GREEN : THEME_CYAN, b_op);
        }
    }

    // =========================================================================
    // 18. YT_CAPACITOR — True Split-Switch Capacitor Topology (No Short Across Gap!)
    //     Left Plate (+, x=-0.42) connects at TOP via Switch 1 (Battery +) or Switch 2 (LED).
    //     Right Plate (-, x=+0.42) connects at BOTTOM to common ground rail (Battery - <-> LED tip).
    // =========================================================================
    else if (sid == YT_CAPACITOR) {
        float cf = yt_get_cues()->cap_flash;
        int dis = (lt >= cf);
        float chg = dis ? expf(-(lt - cf) * 1.40f) : clampf(lt / (cf - 0.5f), 0.0f, 1.0f);
        float flash = dis ? fmaxf(expf(-(lt - cf) * 0.72f), 0.34f * (0.75f + 0.25f * sinf(t * 14.0f)) * expf(-(lt - cf) * 0.22f)) : 0.0f;

        Mat4 gm = m4_trs(v3(0, -0.15f, 0), v3(0.11f, 0.05f * sinf(t * 0.45f), 0), v3(1.04f, 1.04f, 1.04f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -2.15f, -2.25f, 0.0f, 1.15f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  0.00f, -2.25f, 0.0f, 1.45f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  2.05f, -2.25f, 0.0f, 1.05f, 0.42f);

        // Left Battery + True Split-Switch Copper Rails + T-Junction Solder Nodes!
        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.15f, -0.02f, 0), v3(0, 0.12f, 0), v3(0.68f, 0.68f, 0.68f))), 1.0f, t);
        PbrPush w_cu = sc_make_pbr(gm, v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_tl1, &w_cu, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_tl2, &w_cu, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_tr1, &w_cu, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_tr2, &w_cu, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_bl,  &w_cu, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_cap_br,  &w_cu, 0);

        // Brass T-junction nodes at (-0.42, 1.82) and (+0.42, -1.78) + Switch Binding Posts!
        const Vec3 jnodes[2] = { {-0.42f, 1.82f, 0.0f}, {0.42f, -1.78f, 0.0f} };
        for (int j = 0; j < 2; j++) {
            PbrPush jn = sc_make_pbr(m4_mul(gm, m4_trs(jnodes[j], v3(0, 0, 0), v3(0.14f, 0.14f, 0.14f))),
                                     v4(0.92f, 0.72f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &jn, 0);
        }
        const float sw_px[4] = { -1.62f, -0.96f, 0.86f, 1.52f };
        for (int p = 0; p < 4; p++) {
            PbrPush sp = sc_make_pbr(m4_mul(gm, m4_trs(v3(sw_px[p], 1.82f, 0.02f), v3(PI_F * 0.5f, 0, 0), v3(0.11f, 0.16f, 0.11f))),
                                     v4(0.94f, 0.76f, 0.28f, 1.0f), v4(0.94f, 0.76f, 0.24f, 0.18f), 0.20f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sp, 0);
        }

        // Switch 1 (Charging Left) & Switch 2 (Discharging Right) pivoting from their left binding posts -> REAL open air gaps!
        float sw1_ang = dis ? 0.58f : 0.0f;
        float sw2_ang = dis ? 0.0f : 0.58f;
        Mat4 sw1_m = m4_mul(gm, m4_mul(m4_trs(v3(-1.62f, 1.82f, 0.08f), v3(0, 0, sw1_ang), v3(1, 1, 1)),
                                       m4_trs(v3(0.35f, 0.0f, 0.0f), v3(0, 0, 0), v3(0.74f, 0.09f, 0.12f))));
        Mat4 sw2_m = m4_mul(gm, m4_mul(m4_trs(v3( 0.86f, 1.82f, 0.08f), v3(0, 0, sw2_ang), v3(1, 1, 1)),
                                       m4_trs(v3(0.35f, 0.0f, 0.0f), v3(0, 0, 0), v3(0.74f, 0.09f, 0.12f))));
        PbrPush sw1 = sc_make_pbr(sw1_m,
                                  v4(0.95f, 0.76f, 0.22f, 1.0f), v4(0.95f, 0.76f, 0.22f, !dis ? 0.65f : 0.15f), 0.20f, 0.92f, 0, 0);
        PbrPush sw2 = sc_make_pbr(sw2_m,
                                  v4(0.95f, 0.76f, 0.22f, 1.0f), v4(0.95f, 0.76f, 0.22f,  dis ? 0.95f : 0.15f), 0.20f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &sw1, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &sw2, 0);

        // Twin Beveled Metallic Parallel Capacitor Plates (x = +-0.42) + edge polarity accents!
        PbrPush pl_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.42f, 0.0f, 0), v3(0, 0, 0), v3(0.16f, 2.08f, 1.12f))),
                                   v4(0.84f, 0.48f, 0.26f, 1.0f), v4(0.98f, 0.30f, 0.38f, 0.12f + chg * 0.55f), 0.22f, 0.92f, 0, 0);
        PbrPush pl_r = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.42f, 0.0f, 0), v3(0, 0, 0), v3(0.16f, 2.08f, 1.12f))),
                                   v4(0.72f, 0.80f, 0.88f, 1.0f), v4(0.18f, 0.72f, 0.98f, 0.12f + chg * 0.55f), 0.22f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pl_l, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pl_r, 0);
        PbrPush st_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.33f, 0.0f, 0.55f), v3(0, 0, 0), v3(0.04f, 1.85f, 0.04f))),
                                   v4(1.0f, 0.42f, 0.48f, 1.0f), v4(1.0f, 0.30f, 0.38f, 0.25f + chg * 1.8f), 0.2f, 0.1f, 0, 0);
        PbrPush st_r = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.33f, 0.0f, 0.55f), v3(0, 0, 0), v3(0.04f, 1.85f, 0.04f))),
                                   v4(0.32f, 0.86f, 1.0f, 1.0f), v4(0.20f, 0.78f, 1.0f, 0.25f + chg * 1.8f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &st_l, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &st_r, 0);

        // Translucent Dielectric Glass Slab + Delicate Glowing Electric-Field Arrows (+ -> -)!
        PbrPush diel = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, 0.0f, 0), v3(0, 0, 0), v3(0.62f, 1.92f, 0.96f))),
                                   v4(0.98f, 0.84f, 0.36f, 0.07f + chg * 0.16f), v4(0.98f, 0.75f, 0.18f, chg * 0.50f), 0.10f, 0.05f, 1.0f, 0);
        if (chg > 0.04f) {
            for (int r = -2; r <= 2; r++) {
                float fy = r * 0.36f;
                PbrPush sh = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.04f, fy, 0.0f), v3(0, 0, PI_F * 0.5f), v3(0.018f, 0.46f, 0.018f))),
                                         v4(1.0f, 0.88f, 0.40f, 1.0f), v4(1.0f, 0.78f, 0.18f, chg * 2.2f), 0.2f, 0.1f, 0, 0);
                PbrPush hd = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.22f, fy, 0.0f), v3(0, 0, -PI_F * 0.5f), v3(0.45f, 0.50f, 0.45f))),
                                         v4(1.0f, 0.90f, 0.45f, 1.0f), v4(1.0f, 0.80f, 0.20f, chg * 2.4f), 0.2f, 0.1f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sh, 0);
                vk_engine_draw_mesh(vk, sc->m_cone, &hd, 0);
            }
        }
        vk_engine_draw_mesh(vk, sc->m_box, &diel, 1);

        // Right Camera Flash LED seated directly at x=2.05!
        yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(2.05f, -0.05f, 0), v3(0, 0, 0), v3(1.05f, 1.05f, 1.05f))),
                    flash * 1.65f, v3(1.0f, 0.98f, 0.88f), v3(0.35f, 0.92f, 1.0f));

        // Physically exact electron flow: ZERO electrons cross the dielectric!
        // Charging: Battery (-) -> Right Plate (-), while electrons leave Left Plate (+) -> Switch 1 -> Battery (+).
        // Discharging: Right Plate (-) -> bottom rail -> LED -> top rail -> Switch 2 -> Left Plate (+).
        static const Vec3 e_chg_bot[4] = { {-2.15f, -0.88f, 0.09f}, {-2.15f, -1.78f, 0.09f}, { 0.42f, -1.78f, 0.09f}, { 0.42f, -1.04f, 0.09f} };
        static const Vec3 e_chg_top[4] = { {-0.42f,  1.04f, 0.09f}, {-0.42f,  1.82f, 0.09f}, {-2.15f,  1.82f, 0.09f}, {-2.15f,  0.90f, 0.09f} };
        static const Vec3 e_dis_bot[4] = { { 0.42f, -1.04f, 0.09f}, { 0.42f, -1.78f, 0.09f}, { 2.05f, -1.78f, 0.09f}, { 2.05f, -0.86f, 0.09f} };
        static const Vec3 e_dis_top[5] = { { 2.28f, -0.62f, 0.09f}, { 2.56f, -0.62f, 0.09f}, { 2.56f,  1.82f, 0.09f}, {-0.42f,  1.82f, 0.09f}, {-0.42f,  1.04f, 0.09f} };
        if (!dis) {
            float op_c = 0.95f * (1.0f - chg * 0.50f);
            for (int i = 0; i < 7; i++) {
                float u = fmodf((float)i / 7.0f + lt * 0.36f, 1.0f);
                sc_draw_electron(vk, sc, gm, poly_eval_arclen(e_chg_bot, 4, u, 0), 0.80f, op_c);
                sc_draw_electron(vk, sc, gm, poly_eval_arclen(e_chg_top, 4, u, 0), 0.80f, op_c);
            }
        } else if (flash > 0.04f) {
            for (int i = 0; i < 8; i++) {
                float u = fmodf((float)i / 8.0f + (lt - cf) * 1.45f, 1.0f);
                sc_draw_electron_colored(vk, sc, gm, poly_eval_arclen(e_dis_bot, 4, u, 0), 0.86f, v3(1, 0.98f, 0.8f), v3(0.22f, 0.92f, 1.0f), flash);
                sc_draw_electron_colored(vk, sc, gm, poly_eval_arclen(e_dis_top, 5, u, 0), 0.86f, v3(1, 0.98f, 0.8f), v3(0.22f, 0.92f, 1.0f), flash);
            }
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, 1.05f, 0)), 0.0f, -195.0f,
                       dis ? "Dumping Stored Energy!" : "Electric Field Storing Charge Across Gap",
                       dis ? THEME_GOLD : THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.05f, 0.55f, 0)), 180.0f, -95.0f,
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

        Mat4 gm = m4_trs(v3(0, 0.05f, 0), v3(0.11f, 0.05f * sinf(t * 0.45f), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -3.15f, -2.25f, 0.0f, 1.15f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  0.05f, -2.25f, 0.0f, 1.65f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  2.85f, -2.25f, 0.0f, 1.05f, 0.42f);

        // Visible Left 3D Battery that physically flips 180 deg!
        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-3.15f, 0.05f, 0), v3(0, 0, flip * PI_F), v3(0.74f, 0.74f, 0.74f))), 1.0f, t);

        // Proper closed copper circuit: top rail through Diode + clean 90-deg L-feed from Battery + + closed bottom return wire!
        PbrPush rail = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.15f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.085f, 5.4f, 0.085f))),
                                   v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        PbrPush f_v1 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.15f, 1.18f, 0), v3(0, 0, 0), v3(0.082f, 0.42f, 0.082f))),
                                   v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        PbrPush f_h  = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.78f, 1.38f, 0), v3(0, 0, PI_F * 0.5f), v3(0.082f, 0.82f, 0.082f))),
                                   v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        PbrPush f_v2 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.40f, 0.72f, 0), v3(0, 0, 0), v3(0.082f, 1.38f, 0.082f))),
                                   v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        PbrPush ret  = sc_make_pbr(gm, v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rail, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &f_v1, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &f_h,  0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &f_v2, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_diode_loop, &ret, 0);

        // Cylindrical Silicon P-N Diode Body with brushed metal end-caps & ACCURATE Silver Cathode Band on Right!
        PbrPush p_half = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.45f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.56f, 1.05f, 0.56f))),
                                     v4(0.24f, 0.26f, 0.32f, 1.0f), v4(0.92f, 0.34f, 0.44f, rev ? 0.26f : 0.55f), 0.28f, 0.55f, 0, 0);
        PbrPush n_half = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.55f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.56f, 1.05f, 0.56f))),
                                     v4(0.20f, 0.28f, 0.36f, 1.0f), v4(0.22f, 0.74f, 0.97f, rev ? 0.26f : 0.55f), 0.28f, 0.55f, 0, 0);
        PbrPush band = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.85f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.585f, 0.26f, 0.585f))),
                                   v4(0.92f, 0.95f, 0.98f, 1.0f), v4(0.75f, 0.82f, 0.92f, 0.32f), 0.16f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &p_half, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &n_half, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &band, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush ecap = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.05f + s * 1.04f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.58f, 0.08f, 0.58f))),
                                       v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ecap, 0);
        }

        // Depletion Zone Barrier in the middle (crisp emerald when forward; DEEP crimson energy wall when reversed!)
        float bar_w = lerpf(0.08f, 0.65f, flip);
        Vec4 bar_col = rev ? v4(0.78f, 0.12f, 0.18f, 1.0f) : v4(0.24f, 0.92f, 0.52f, 1.0f);
        Vec4 bar_em  = rev ? v4(1.0f, 0.14f, 0.20f, 1.35f) : v4(0.24f, 0.92f, 0.52f, 1.2f);
        PbrPush dep = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.05f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.60f, bar_w, 0.60f))),
                                  bar_col, bar_em, 0.24f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &dep, 0);

        // Right Status LED
        yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(2.85f, 0.20f, 0), v3(0, 0, 0), v3(1.1f, 1.1f, 1.1f))),
                    rev ? 0.0f : 1.45f, v3(0.65f, 1.0f, 0.78f), v3(0.24f, 0.92f, 0.48f));

        // Charge carriers traversing the ENTIRE closed diode circuit at constant arc-length speed!
        static const Vec3 diode_full[13] = {
            {-3.15f,  1.02f, 0.09f}, {-3.15f,  1.38f, 0.09f}, {-2.40f,  1.38f, 0.09f},
            {-2.40f,  0.05f, 0.09f}, {-1.05f,  0.05f, 0.62f}, { 1.15f,  0.05f, 0.62f},
            { 2.85f,  0.05f, 0.09f}, { 2.85f, -0.58f, 0.09f}, { 3.16f, -1.24f, 0.09f},
            { 2.68f, -1.56f, 0.09f}, {-2.98f, -1.56f, 0.09f}, {-3.42f, -1.28f, 0.09f},
            {-3.15f, -1.02f, 0.09f},
        };
        if (!rev) {
            for (int i = 0; i < 24; i++) {
                float uu = fmodf((float)i / 24.0f + lt * 0.16f, 1.0f);
                Vec3 p = poly_eval_arclen(diode_full, 13, uu, 0);
                // Smoothly keep carriers cleanly in front of diode cylinder body while passing through it
                if (p.y > -0.25f && p.y < 0.35f && p.x > -1.08f && p.x < 1.18f) p.z = 0.64f;
                sc_draw_electron_colored(vk, sc, gm, p, 0.80f, v3(0.85f, 1.0f, 0.9f), v3(0.24f, 0.92f, 0.50f), 0.95f);
            }
        } else {
            // Reversed: carriers stall & jitter helplessly on both sides of the widened crimson depletion wall!
            for (int i = 0; i < 12; i++) {
                float side = (i < 6) ? -1.0f : 1.0f;
                float x = side * (0.95f + (float)(i % 6) * 0.28f + 0.06f * sinf(t * 7.0f + i));
                sc_draw_electron_colored(vk, sc, gm, v3(x, 0.05f, 0.64f), 0.74f, v3(1.0f, 0.78f, 0.80f), v3(0.98f, 0.30f, 0.38f), 0.82f);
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

            yt_draw_contact_shadow(vk, ys, gm, 0.0f, -2.25f, 0.0f, 3.25f, 0.45f);

            // Beveled Silicon P-Substrate Wafer Block + Copper Base Plate
            PbrPush base_pl = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.36f, 0), v3(0, 0, 0), v3(6.05f, 0.16f, 2.02f))),
                                          v4(0.68f, 0.74f, 0.82f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            PbrPush sub = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -0.55f, 0), v3(0, 0, 0), v3(5.8f, 1.52f, 1.85f))),
                                      v4(0.16f, 0.22f, 0.34f, 1.0f), v4(0.05f, 0.10f, 0.20f, 0.20f), 0.46f, 0.40f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &base_pl, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &sub, 0);

            // Beveled Source (Left N+) & Drain (Right N+) Wells + Metallic Contact Pads & Terminal Pins
            PbrPush src = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.95f, -0.05f, 0.04f), v3(0, 0, 0), v3(1.48f, 0.62f, 1.88f))),
                                      v4(0.14f, 0.48f, 0.78f, 1.0f), v4(0.16f, 0.68f, 0.96f, 0.20f + gate_on * 0.28f), 0.28f, 0.55f, 0, 0);
            PbrPush drn = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.95f, -0.05f, 0.04f), v3(0, 0, 0), v3(1.48f, 0.62f, 1.88f))),
                                      v4(0.14f, 0.48f, 0.78f, 1.0f), v4(0.16f, 0.68f, 0.96f, 0.20f + gate_on * 0.28f), 0.28f, 0.55f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &src, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &drn, 0);
            for (int s = -1; s <= 1; s += 2) {
                PbrPush pad = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 2.02f, 0.34f, 0.0f), v3(0, 0, 0), v3(0.95f, 0.16f, 1.12f))),
                                          v4(0.78f, 0.84f, 0.90f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
                PbrPush pin = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 2.02f, 0.76f, 0.0f), v3(0, 0, 0), v3(0.11f, 0.74f, 0.11f))),
                                          v4(0.84f, 0.58f, 0.32f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &pad, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pin, 0);
            }

            // Translucent Glass-Like Silicon Dioxide Layer + Rich Metallic Gold Gate Electrode + Gate Contact Pin
            PbrPush ox = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.32f, 0), v3(0, 0, 0), v3(2.38f, 0.18f, 1.68f))),
                                     v4(0.84f, 0.92f, 1.0f, 0.44f), v4(0.5f, 0.7f, 0.9f, 0.18f), 0.10f, 0.10f, 1.0f, 0);
            PbrPush gt = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.66f, 0), v3(0, 0, 0), v3(2.12f, 0.44f, 1.44f))),
                                     v4(0.90f, 0.68f, 0.20f, 1.0f), v4(0.98f, 0.74f, 0.14f, 0.08f + gate_on * 0.46f), 0.22f, 0.90f, 0, 0);
            PbrPush gpin = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 1.12f, 0), v3(0, 0, 0), v3(0.11f, 0.56f, 0.11f))),
                                       v4(0.94f, 0.74f, 0.26f, 1.0f), v4(0.98f, 0.78f, 0.18f, gate_on * 0.38f), 0.18f, 0.94f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &gt, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &gpin, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &ox, 1);

            // Glowing Cyan Electron Channel Bridge opening directly under Gate!
            if (gate_on > 0.02f) {
                PbrPush ch = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.06f, 0.08f), v3(0, 0, 0), v3(2.48f, 0.26f * gate_on, 1.88f))),
                                         v4(0.35f, 0.92f, 1.0f, 1.0f), v4(0.22f, 0.85f, 1.0f, gate_on * 2.5f), 0.18f, 0.10f, 0, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &ch, 0);
                for (int i = 0; i < 14; i++) {
                    float x = lerpf(-2.45f, 2.45f, fmodf((float)i / 14.0f + lt * 0.65f, 1.0f));
                    sc_draw_electron(vk, sc, gm, v3(x, 0.06f, 1.02f), 0.82f, gate_on);
                }
            } else {
                for (int i = 0; i < 6; i++) {
                    sc_draw_electron(vk, sc, gm, v3(-2.35f + (float)i * 0.18f, -0.04f + 0.08f * sinf(t * 4.0f + i), 1.02f), 0.75f, 0.75f);
                }
            }

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.38f, 0)), 0.0f, -95.0f,
                           gate_on > 0.3f ? "GATE = ON (1) → Bridge Open!" : "GATE = OFF (0) → Blocked",
                           gate_on > 0.3f ? THEME_GOLD : THEME_CORAL, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.0f, -1.05f, 0)), -165.0f, 155.0f,
                           "SOURCE", THEME_CYAN, p_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 2.0f, -1.05f, 0)), 165.0f, 155.0f,
                           "DRAIN", THEME_CYAN, p_op);
        } else {
            // PART B: 2 Sleek Silicon IC Transistors in Series -> Digital AND Gate with Closed Return Rail!
            float ltb = lt - cues->trans_and;
            float b_op = smoothstepf(0.0f, 0.65f, ltb) * (1.0f - smoothstepf(dur - 0.50f, dur - 0.10f, lt));
            float ga = smoothstepf(2.6f, 3.3f, ltb);
            float gb = smoothstepf(6.0f, 6.7f, ltb);
            float out_on = ga * gb;

            yt_draw_contact_shadow(vk, ys, gm, -1.55f, -2.25f, 0.0f, 1.35f, 0.42f);
            yt_draw_contact_shadow(vk, ys, gm,  0.95f, -2.25f, 0.0f, 1.35f, 0.42f);
            yt_draw_contact_shadow(vk, ys, gm,  3.15f, -2.25f, 0.0f, 1.05f, 0.40f);

            // Main copper bus wire + closed bottom copper return rail (Supply -> Trans A -> Trans B -> LED -> Return!)
            Vec4 cu = v4(0.88f, 0.50f, 0.24f, 1.0f);
            PbrPush bus   = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.09f, 6.6f, 0.09f))),
                                        cu, v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            PbrPush ret_r = sc_make_pbr(m4_mul(gm, m4_trs(v3( 3.15f, -1.02f, 0), v3(0, 0, 0), v3(0.075f, 0.90f, 0.075f))),
                                        cu, v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            PbrPush ret_b = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(0.075f, 6.6f, 0.075f))),
                                        cu, v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            PbrPush ret_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.45f, -0.75f, 0), v3(0, 0, 0), v3(0.075f, 1.40f, 0.075f))),
                                        cu, v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bus, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ret_r, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ret_b, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ret_l, 0);
            const Vec3 rcorn[3] = { {-3.45f, -0.05f, 0}, {-3.45f, -1.45f, 0}, {3.15f, -1.45f, 0} };
            for (int c = 0; c < 3; c++) {
                PbrPush cn = sc_make_pbr(m4_mul(gm, m4_trs(rcorn[c], v3(0, 0, 0), v3(0.095f, 0.095f, 0.095f))),
                                         cu, v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &cn, 0);
            }

            const float tx[2] = {-1.55f, 0.95f};
            const float gv[2] = {ga, gb};
            for (int k = 0; k < 2; k++) {
                PbrPush body = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k], -0.25f, 0), v3(0, 0, 0), v3(1.65f, 0.92f, 1.15f))),
                                           v4(0.14f, 0.19f, 0.28f, 1.0f), v4(0.10f, 0.52f, 0.85f, gv[k] * 0.22f), 0.36f, 0.62f, 0, 0);
                PbrPush chan = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k], -0.05f, 0.58f), v3(0, 0, 0), v3(1.48f, 0.18f, 0.04f))),
                                           v4(0.24f, 0.84f, 1.0f, 1.0f), v4(0.18f, 0.82f, 1.0f, 0.15f + gv[k] * 2.2f), 0.20f, 0.15f, 0, 0);
                PbrPush gate = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k],  0.42f, 0), v3(0, 0, 0), v3(0.92f, 0.34f, 0.82f))),
                                           v4(0.88f, 0.66f, 0.22f, 1.0f), v4(0.98f, 0.78f, 0.18f, 0.12f + gv[k] * 0.95f), 0.22f, 0.90f, 0, 0);
                PbrPush pin  = sc_make_pbr(m4_mul(gm, m4_trs(v3(tx[k],  0.80f, 0), v3(0, 0, 0), v3(0.085f, 0.46f, 0.085f))),
                                           v4(0.92f, 0.72f, 0.24f, 1.0f), v4(0.98f, 0.78f, 0.18f, gv[k] * 0.65f), 0.20f, 0.92f, 0, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &body, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &chan, 0);
                vk_engine_draw_mesh(vk, ys->m_bevel_box, &gate, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pin, 0);
            }

            yt_draw_led(vk, sc, m4_mul(gm, m4_trs(v3(3.15f, 0.15f, 0), v3(0, 0, 0), v3(1.15f, 1.15f, 1.15f))),
                        out_on * 1.45f, v3(0.65f, 1.0f, 0.78f), v3(0.24f, 0.95f, 0.52f));

            if (out_on > 0.15f) {
                for (int i = 0; i < 14; i++) {
                    float x = lerpf(-3.35f, 2.85f, fmodf((float)i / 14.0f + ltb * 0.75f, 1.0f));
                    sc_draw_electron_colored(vk, sc, gm, v3(x, -0.05f, 0.68f), 0.80f, v3(0.85f, 1.0f, 0.92f), v3(0.24f, 0.95f, 0.52f), out_on);
                }
                static const Vec3 ret_path[4] = { {3.15f, -0.65f, 0.08f}, {3.15f, -1.45f, 0.08f}, {-3.45f, -1.45f, 0.08f}, {-3.45f, -0.05f, 0.08f} };
                for (int i = 0; i < 10; i++) {
                    float u = fmodf((float)i / 10.0f + ltb * 0.45f, 1.0f);
                    sc_draw_electron_colored(vk, sc, gm, poly_eval_arclen(ret_path, 4, u, 0), 0.72f, v3(0.85f, 1.0f, 0.92f), v3(0.24f, 0.95f, 0.52f), out_on);
                }
            } else if (ga > 0.25f) {
                // Input A = 1, Input B = 0 -> electrons pass Gate A and visibly pile up & stop at closed Gate B!
                for (int i = 0; i < 6; i++) {
                    float x = lerpf(-3.20f, 0.05f, (float)i / 5.0f) + 0.06f * sinf(t * 6.5f + i * 1.3f);
                    sc_draw_electron(vk, sc, gm, v3(x, -0.05f, 0.68f), 0.78f, ga * (1.0f - out_on) * 0.92f);
                }
            } else {
                // Both gates closed -> electrons waiting calmly on supply wire before Transistor A
                for (int i = 0; i < 3; i++) {
                    float x = lerpf(-3.25f, -2.52f, (float)i / 2.0f) + 0.04f * sinf(t * 5.0f + i);
                    sc_draw_electron(vk, sc, gm, v3(x, -0.05f, 0.68f), 0.72f, 0.75f * b_op);
                }
            }

            st->formula_banner = out_on > 0.5f ? "AND GATE:  A (1)  AND  B (1)  →  OUTPUT = 1!"
                                               : (ga > 0.5f ? "AND GATE:  A (1)  AND  B (0)  →  OUTPUT = 0"
                                                            : "AND GATE:  A (0)  AND  B (0)  →  OUTPUT = 0");
            st->formula_opacity = b_op;
            st->formula_theme = out_on > 0.5f ? THEME_GREEN : THEME_CYAN;

            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(tx[0], 0.86f, 0)), -60.0f, -110.0f,
                           ga > 0.5f ? "Input A = 1 (ON)" : "Input A = 0 (OFF)", ga > 0.5f ? THEME_GOLD : THEME_CORAL, b_op);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(tx[1], 0.86f, 0)), 40.0f, -110.0f,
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
        yt_draw_contact_shadow(vk, ys, gm, -2.75f, -2.20f, 0.0f, 2.15f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  2.75f, -2.20f, 0.0f, 2.15f, 0.42f);

        // Exact closed constant-speed loop matching dcl/dcu wires + vertical lead-ins up into glowing bulb filament!
        static const Vec3 yt_dcac_pts[14] = {
            {-1.78f, -1.52f, 0}, {-1.78f, -2.02f, 0}, { 1.24f, -2.02f, 0}, { 1.28f, -1.48f, 0},
            { 1.26f,  0.42f, 0}, { 1.52f,  0.62f, 0}, { 1.78f,  0.42f, 0}, { 1.78f, -1.48f, 0},
            { 2.38f, -1.35f, 0}, { 2.48f,  1.45f, 0}, { 2.08f,  1.92f, 0}, {-1.35f,  1.92f, 0},
            {-1.78f,  1.62f, 0}, {-1.78f,  0.96f, 0},
        };

        // LEFT LOOP: DC (Green steady one-way march at uniform constant physical speed!)
        Mat4 ml = m4_mul(gm, m4_trs(v3(-2.75f, 0.05f, 0), v3(0, 0.08f, 0), v3(0.76f, 0.76f, 0.76f)));
        sc_draw_battery(vk, sc, m4_mul(ml, m4_trs(v3(-1.78f, -0.25f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 1.0f, t);
        PbrPush wdc = sc_make_pbr(ml, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_low, &wdc, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_up, &wdc, 0);
        sc_draw_bulb_opaque(vk, sc, m4_mul(ml, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 0.82f, t, 0);
        for (int i = 0; i < 16; i++) {
            float u = fmodf((float)i / 16.0f + lt * 0.16f, 1.0f);
            Vec3 p = poly_eval_arclen(yt_dcac_pts, 14, u, 0);
            if (p.x < -1.25f && p.y > -1.40f && p.y < 0.85f) continue;
            sc_draw_electron_colored(vk, sc, ml, p, 0.86f,
                                     v3(0.86f, 1.0f, 0.90f), v3(0.24f, 0.92f, 0.50f), 0.95f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, m4_mul(ml, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), 0.82f, t, 0.0f);

        // RIGHT LOOP: AC (Beveled Wall Outlet AC Source + Cyan sloshing electrons at uniform physical amplitude!)
        Mat4 mr = m4_mul(gm, m4_trs(v3(2.75f, 0.05f, 0), v3(0, -0.08f, 0), v3(0.76f, 0.76f, 0.76f)));
        Mat4 acm = m4_mul(mr, m4_trs(v3(-1.78f, -0.25f, 0), v3(0, 0, 0), v3(1, 1, 1)));
        float ac_pulse = 0.40f + 0.60f * fabsf(sinf(t * 4.2f));
        PbrPush ac_plate = sc_make_pbr(m4_mul(acm, m4_trs(v3(0, 0.04f, 0), v3(0, 0, 0), v3(1.36f, 2.38f, 0.52f))),
                                       v4(0.84f, 0.88f, 0.92f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.14f, 0, 0);
        PbrPush ac_well  = sc_make_pbr(m4_mul(acm, m4_trs(v3(0, 0.08f, 0.24f), v3(PI_F * 0.5f, 0, 0), v3(0.48f, 0.12f, 0.48f))),
                                       v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.20f, 0, 0);
        PbrPush ac_rim   = sc_make_pbr(m4_mul(acm, m4_trs(v3(0, 0.08f, 0.28f), v3(0, 0, 0), v3(0.49f, 0.49f, 0.49f))),
                                       v4(0.24f, 0.74f, 0.98f, 1.0f), v4(0.18f, 0.72f, 0.98f, ac_pulse * 1.4f), 0.22f, 0.65f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &ac_plate, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ac_well, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &ac_rim, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush hole = sc_make_pbr(m4_mul(acm, m4_trs(v3(s * 0.22f, 0.08f, 0.30f), v3(PI_F * 0.5f, 0, 0), v3(0.09f, 0.08f, 0.09f))),
                                       v4(0.08f, 0.12f, 0.18f, 1.0f), v4(0.22f, 0.78f, 1.0f, 1.1f + ac_pulse * 0.8f), 0.22f, 0.20f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &hole, 0);
        }
        PbrPush wac = sc_make_pbr(mr, v4(0.84f, 0.56f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_low, &wac, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_up, &wac, 0);
        float ac_heat = 0.75f + 0.12f * sinf(t * 8.4f);
        sc_draw_bulb_opaque(vk, sc, m4_mul(mr, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), ac_heat, t, 0);
        float slosh = 0.036f * sinf(t * 4.2f);
        for (int i = 0; i < 16; i++) {
            float u = fmodf((float)i / 16.0f + slosh + 1.0f, 1.0f);
            Vec3 p = poly_eval_arclen(yt_dcac_pts, 14, u, 0);
            if (p.x < -1.25f && p.y > -1.40f && p.y < 0.85f) continue;
            sc_draw_electron(vk, sc, mr, p, 0.86f, 0.95f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, m4_mul(mr, m4_trs(v3(1.52f, -0.35f, 0), v3(0, 0, 0), v3(0.84f, 0.84f, 0.84f))), ac_heat, t, 0.0f);
    }

    // =========================================================================
    // 22. YT_CHARGER_SCOPE (47.96s) — Realistic 3D Electronics PCB + Live Scope!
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

        // Left-Half Detailed 3D Power Adapter PCB (x ≈ -2.35f)
        Mat4 gm = m4_trs(v3(-2.35f, -0.15f, 0), v3(0.32f, 0.16f + 0.05f * sinf(t * 0.4f), 0), v3(0.88f, 0.88f, 0.88f));
        sc_draw_floor_grid(vk, sc, gm, -2.0f);
        yt_draw_contact_shadow(vk, ys, gm, 0.0f, -2.0f, 0.0f, 3.45f, 0.45f);

        // Beveled Dark-Emerald PCB + 4 Brass Mounting Standoffs + Copper Trace Bus Bars!
        PbrPush pcb = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -0.35f, 0), v3(0, 0, 0), v3(5.85f, 0.18f, 2.85f))),
                                  v4(0.05f, 0.28f, 0.18f, 1.0f), v4(0.02f, 0.14f, 0.08f, 0.15f), 0.36f, 0.22f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pcb, 0);
        for (int ix = -1; ix <= 1; ix += 2) {
            for (int iz = -1; iz <= 1; iz += 2) {
                PbrPush pad = sc_make_pbr(m4_mul(gm, m4_trs(v3(ix * 2.68f, -0.25f, iz * 1.18f), v3(0, 0, 0), v3(0.11f, 0.06f, 0.11f))),
                                          v4(0.90f, 0.72f, 0.24f, 1.0f), v4(0,0,0,0), 0.22f, 0.92f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pad, 0);
            }
        }
        // Twin gold-plated PCB copper trace tracks connecting stages cleanly along front & back
        for (int s = -1; s <= 1; s += 2) {
            PbrPush trc = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.05f, -0.25f, s * 0.86f), v3(0, 0, 0), v3(4.95f, 0.025f, 0.08f))),
                                      v4(0.88f, 0.64f, 0.24f, 1.0f), v4(0.55f, 0.36f, 0.08f, 0.20f), 0.22f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &trc, 0);
        }

        // Stage 1: Beveled Dark-Charcoal AC Inlet Block + Twin Protruding Brass European Plug Prongs (x = -2.30)
        float h0 = (stage == 0) ? 1.15f : 0.12f;
        PbrPush plug = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.30f, 0.16f, 0), v3(0, 0, 0), v3(0.68f, 0.86f, 1.18f))),
                                   v4(0.16f, 0.20f, 0.26f, 1.0f), v4(0.98f, 0.32f, 0.38f, h0 * 0.35f), 0.36f, 0.45f, 0, 0);
        PbrPush p_ring = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.30f, 0.60f, 0), v3(0, 0, 0), v3(0.54f, 0.06f, 0.96f))),
                                     v4(0.98f, 0.36f, 0.42f, 1.0f), v4(0.98f, 0.28f, 0.34f, h0 * 1.8f), 0.22f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &plug, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &p_ring, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush prong = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.88f, 0.18f, s * 0.28f), v3(0, 0, PI_F * 0.5f), v3(0.065f, 0.64f, 0.065f))),
                                        v4(0.90f, 0.72f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &prong, 0);
        }

        // Stage 2: Realistic Miniature Ferrite E-Core + Golden Kapton-Taped Step-Down Transformer (x = -0.88)
        float h1 = (stage == 1) ? 1.15f : 0.12f;
        PbrPush tr_bob = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.88f, 0.30f, 0), v3(0, 0, 0), v3(0.84f, 0.96f, 0.96f))),
                                     v4(0.92f, 0.68f, 0.12f, 1.0f), v4(0.98f, 0.72f, 0.10f, 0.12f + h1 * 0.55f), 0.26f, 0.55f, 0, 0);
        PbrPush tr_top = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.88f, 0.84f, 0), v3(0, 0, 0), v3(1.18f, 0.20f, 1.08f))),
                                     v4(0.18f, 0.22f, 0.28f, 1.0f), v4(0,0,0,0), 0.36f, 0.78f, 0, 0);
        PbrPush tr_bot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.88f, -0.18f, 0), v3(0, 0, 0), v3(1.18f, 0.18f, 1.08f))),
                                     v4(0.18f, 0.22f, 0.28f, 1.0f), v4(0,0,0,0), 0.36f, 0.78f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &tr_bob, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &tr_top, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &tr_bot, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush leg = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.88f + s * 0.49f, 0.33f, 0), v3(0, 0, 0), v3(0.20f, 1.02f, 1.08f))),
                                      v4(0.18f, 0.22f, 0.28f, 1.0f), v4(0,0,0,0), 0.36f, 0.78f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &leg, 0);
        }

        // Stage 3: 4 Authentic Black DO-41 Silicon Diodes with Silver Cathode Bands in Diamond Bridge (x = 0.52)
        float h2 = (stage == 2) ? 1.15f : 0.12f;
        for (int d = 0; d < 4; d++) {
            float ang = d * PI_F * 0.5f + PI_F * 0.25f;
            Mat4 dm = m4_mul(gm, m4_trs(v3(0.52f + 0.36f * cosf(ang), 0.04f, 0.36f * sinf(ang)), v3(0, -ang, PI_F * 0.5f), v3(1, 1, 1)));
            PbrPush di_b = sc_make_pbr(m4_mul(dm, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(0.105f, 0.42f, 0.105f))),
                                       v4(0.10f, 0.12f, 0.16f, 1.0f), v4(0.18f, 0.76f, 0.98f, h2 * 0.45f), 0.30f, 0.35f, 0, 0);
            PbrPush di_s = sc_make_pbr(m4_mul(dm, m4_trs(v3(0, 0.13f, 0), v3(0, 0, 0), v3(0.112f, 0.08f, 0.112f))),
                                       v4(0.90f, 0.94f, 0.98f, 1.0f), v4(0.22f, 0.80f, 1.0f, h2 * 0.85f), 0.16f, 0.94f, 0, 0);
            PbrPush di_l = sc_make_pbr(m4_mul(dm, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(0.028f, 0.68f, 0.028f))),
                                       v4(0.84f, 0.88f, 0.92f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &di_b, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &di_s, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &di_l, 0);
        }

        // Stage 4: Authentic Metallic Navy-Blue Electrolytic Smoothing Capacitor Can + Silver Vent Top + Polarity Stripe (x = 1.62)
        float h3 = (stage == 3) ? 1.15f : 0.12f;
        PbrPush cap = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.62f, 0.42f, 0), v3(0, 0, 0), v3(0.42f, 1.32f, 0.42f))),
                                  v4(0.08f, 0.22f, 0.56f, 1.0f), v4(0.14f, 0.42f, 0.88f, h3 * 0.14f), 0.26f, 0.68f, 0, 0);
        PbrPush c_top = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.62f, 1.09f, 0), v3(0, 0, 0), v3(0.39f, 0.05f, 0.39f))),
                                    v4(0.84f, 0.88f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.16f, 0.94f, 0, 0);
        PbrPush c_str = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.86f, 0.42f, 0.34f), v3(0, 0.62f, 0), v3(0.12f, 1.24f, 0.03f))),
                                    v4(0.92f, 0.94f, 0.98f, 1.0f), v4(0.28f, 0.94f, 0.56f, h3 * 0.20f), 0.30f, 0.20f, 0, 0);
        PbrPush c_rng = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.62f, -0.22f, 0), v3(PI_F * 0.5f, 0, 0), v3(0.46f, 0.46f, 0.46f))),
                                    v4(0.28f, 0.96f, 0.56f, 1.0f), v4(0.24f, 0.96f, 0.54f, h3 * 1.6f), 0.20f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &cap, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &c_top, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &c_str, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &c_rng, 0);

        // Stage 5: Brushed-Chrome USB-C Metal Port Shroud + Recessed Dark Opening (x = 2.52)
        PbrPush usb = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.52f, 0.04f, 0), v3(0, 0, 0), v3(0.62f, 0.36f, 0.82f))),
                                  v4(0.56f, 0.62f, 0.70f, 1.0f), v4(0.0, 0.0, 0.0, 0.0f), 0.22f, 0.92f, 0, 0);
        PbrPush uslot = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.83f, 0.04f, 0), v3(0, 0, 0), v3(0.04f, 0.18f, 0.56f))),
                                    v4(0.04f, 0.06f, 0.09f, 1.0f), v4(0.24f, 0.95f, 0.54f, stage == 3 ? 0.85f : 0.08f), 0.45f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &usb, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &uslot, 0);

        // Animated glowing energy pulses flowing cleanly along front PCB copper trace!
        for (int i = 0; i < 10; i++) {
            float u = fmodf((float)i / 10.0f + t * 0.42f, 1.0f);
            float x = lerpf(-2.15f, 2.35f, u);
            Vec3 col = (x < -0.85f) ? v3(0.98f, 0.42f, 0.48f) : ((x < 0.55f) ? v3(0.98f, 0.76f, 0.18f) : ((x < 1.60f) ? v3(0.22f, 0.78f, 0.98f) : v3(0.29f, 0.92f, 0.52f)));
            sc_draw_electron_colored(vk, sc, gm, v3(x, -0.18f, 0.86f), 0.68f, v3(1, 1, 1), col, 0.95f);
        }

        // Single clean callout pointing to the currently active PCB component!
        const float cx[4] = {-2.30f, -0.88f, 0.52f, 1.62f};
        const char *cl[4] = {"Wall AC Input", "Step-Down Transformer", "4-Diode Bridge", "Smoothing Capacitor"};
        const CalloutTheme ct[4] = {THEME_CORAL, THEME_GOLD, THEME_CYAN, THEME_GREEN};
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(cx[stage], 1.15f, 0)), 0.0f, -105.0f, cl[stage], ct[stage], call_op);
    }

    // =========================================================================
    // 23. YT_GENERATOR (25.92s) — Spinning Bar Magnet + Gleaming Copper Coil + AC Bulb!
    // =========================================================================
    else if (sid == YT_GENERATOR) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.14f, 0.14f + 0.06f * sinf(t * 0.45f), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -1.35f, -2.25f, 0.0f, 2.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  2.45f, -2.25f, 0.0f, 1.25f, 0.42f);

        float ang = t * 2.8f;
        float flux_vel = fabsf(cosf(ang));

        // Sleek 8-Turn Gleaming Copper Solenoid Coil + Dark Steel Bobbin Mounting Cradle!
        Mat4 cm = m4_mul(gm, m4_trs(v3(-1.35f, 0.0f, 0), v3(0, 0, 0), v3(1, 1, 1)));
        PbrPush coil = sc_make_pbr(cm, v4(0.90f, 0.44f, 0.16f, 1.0f), v4(0.96f, 0.48f, 0.12f, 0.08f + flux_vel * 0.22f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_gen_coil_fine, &coil, 0);
        // Dark steel end-flange rings & coil cradle legs anchoring the solenoid to the studio floor
        for (int s = -1; s <= 1; s += 2) {
            PbrPush flg = sc_make_pbr(m4_mul(cm, m4_trs(v3(s * 1.62f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.24f, 1.24f, 1.24f))),
                                      v4(0.24f, 0.28f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.86f, 0, 0);
            PbrPush leg = sc_make_pbr(m4_mul(cm, m4_trs(v3(s * 1.62f, -1.72f, 0), v3(0, 0, 0), v3(0.24f, 1.06f, 0.48f))),
                                      v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.38f, 0.82f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &flg, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &leg, 0);
        }
        // Rear mechanical bearing pedestal + steel drive axle holding the spinning magnet!
        PbrPush ped  = sc_make_pbr(m4_mul(cm, m4_trs(v3(0, -1.12f, -1.25f), v3(0, 0, 0), v3(0.42f, 2.26f, 0.32f))),
                                   v4(0.20f, 0.24f, 0.32f, 1.0f), v4(0, 0, 0, 0), 0.36f, 0.86f, 0, 0);
        PbrPush bear = sc_make_pbr(m4_mul(cm, m4_trs(v3(0, 0, -1.15f), v3(PI_F * 0.5f, 0, 0), v3(0.26f, 0.28f, 0.26f))),
                                   v4(0.56f, 0.62f, 0.70f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.92f, 0, 0);
        PbrPush axle = sc_make_pbr(m4_mul(cm, m4_trs(v3(0, 0, -0.58f), v3(PI_F * 0.5f, 0, 0), v3(0.085f, 1.65f, 0.085f))),
                                   v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &ped, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bear, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &axle, 0);

        // Spinning Beveled Bar Magnet (Red North + Blue South + Embossed N/S!) + Rotating Magnetic Field Loops!
        Mat4 mm = m4_mul(cm, m4_trs(v3(0, 0, 0), v3(0, 0, ang), v3(1, 1, 1)));
        PbrPush mn = sc_make_pbr(m4_mul(mm, m4_trs(v3(0,  0.46f, 0), v3(0, 0, 0), v3(0.44f, 0.92f, 0.40f))),
                                 v4(0.90f, 0.20f, 0.28f, 1.0f), v4(0.95f, 0.22f, 0.30f, 0.28f), 0.28f, 0.42f, 0, 0);
        PbrPush ms = sc_make_pbr(m4_mul(mm, m4_trs(v3(0, -0.46f, 0), v3(0, 0, 0), v3(0.44f, 0.92f, 0.40f))),
                                 v4(0.18f, 0.52f, 0.96f, 1.0f), v4(0.18f, 0.56f, 0.98f, 0.28f), 0.28f, 0.42f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &mn, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &ms, 0);
        yt_draw_pole_letter(vk, sc, m4_mul(mm, m4_trs(v3(0,  0.48f, 0.22f), v3(0, 0, 0), v3(0.58f, 0.58f, 1.0f))), 1);
        yt_draw_pole_letter(vk, sc, m4_mul(mm, m4_trs(v3(0, -0.48f, 0.22f), v3(0, 0, 0), v3(0.58f, 0.58f, 1.0f))), 0);
        // Translucent sweeping dipole magnetic field loops rotating with the bar magnet!
        for (int side = -1; side <= 1; side += 2) {
            PbrPush flp = sc_make_pbr(m4_mul(mm, m4_trs(v3(side * 0.62f, 0, 0), v3(0, 0, 0), v3(0.58f, 0.88f, 0.58f))),
                                      v4(0.32f, 0.82f, 1.0f, 0.34f + 0.16f * flux_vel),
                                      v4(0.24f, 0.78f, 1.0f, 0.55f + 0.45f * flux_vel), 0.25f, 0.10f, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &flp, 1);
        }

        // Cleanly Routed Gleaming Copper Leads connecting coil ends straight to the bulb's brass socket!
        PbrPush w1 = sc_make_pbr(gm, v4(0.88f, 0.46f, 0.18f, 1.0f), v4(0.25f, 0.10f, 0.02f, 0.10f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_gen_lead_top, &w1, 0);
        vk_engine_draw_mesh(vk, ys->m_gen_lead_bot, &w1, 0);

        float heat = 0.60f + 0.35f * flux_vel;
        Mat4 bm = m4_mul(gm, m4_trs(v3(2.45f, 0.15f, 0), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        sc_draw_bulb_opaque(vk, sc, bm, heat, t, 0);

        // AC sloshing electrons inside the fine helical coil AND along BOTH copper bulb leads + filament!
        // Velocity d(sl)/dt ~ cos(ang), peaking in phase with flux_vel = |dPhi/dt|!
        float sl = 0.035f * sinf(ang);
        for (int i = 0; i < 16; i++) {
            float u = clampf((float)i / 16.0f + sl, 0.02f, 0.98f);
            sc_draw_electron(vk, sc, cm, eval_poly_b(ys->gen_fine_pts, 96, u), 0.72f, 0.95f);
        }
        static const Vec3 gl_t_pts[5] = {
            { 0.20f,  1.18f, 0.06f}, { 0.85f,  1.18f, -0.28f}, { 1.35f,  0.15f, -0.28f},
            { 1.75f, -0.72f, -0.04f}, { 2.32f, -0.72f,  0.06f}
        };
        static const Vec3 gl_b_pts[5] = {
            {-2.90f,  1.18f, 0.06f}, {-3.25f,  0.20f, -0.18f}, {-2.80f, -1.58f, -0.08f},
            { 0.80f, -1.58f,  0.06f}, { 2.45f, -0.95f,  0.06f}
        };
        static const Vec3 g_fil[5] = {
            { 2.18f, -0.30f, 0.0f}, { 2.15f, 1.02f, 0.0f}, { 2.45f, 1.25f, 0.0f},
            { 2.75f,  1.02f, 0.0f}, { 2.72f, -0.30f, 0.0f}
        };
        for (int i = 0; i < 5; i++) {
            float u = clampf(((float)i + 0.5f) / 5.0f + sl * 2.2f, 0.04f, 0.96f);
            sc_draw_electron(vk, sc, gm, catmull_rom_eval_arclen(gl_t_pts, 5, u, 0), 0.66f, 0.90f);
            sc_draw_electron(vk, sc, gm, catmull_rom_eval_arclen(gl_b_pts, 5, u, 0), 0.66f, 0.90f);
        }
        for (int i = 0; i < 3; i++) {
            float u = clampf(((float)i + 0.5f) / 3.0f + sl * 2.5f, 0.05f, 0.95f);
            sc_draw_electron_colored(vk, sc, gm, poly_eval_arclen(g_fil, 5, u, 0), 0.62f,
                                     v3(1.0f, 0.96f, 0.78f), v3(1.0f, 0.74f, 0.16f), 0.92f);
        }
        sc_draw_bulb_glass_and_glow(vk, sc, bm, heat, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(cm, v3(0, 1.32f, 0)), -95.0f, -105.0f,
                       "Spinning Magnet Sweeps Coil", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0.25f, 1.35f, 0)), 195.0f, -125.0f,
                       "Naturally Generates AC!", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 24. YT_MOTOR (19.90s) — 3/4 Studio Hero Motor + DC Battery & Brush Leads!
    // =========================================================================
    else if (sid == YT_MOTOR) {
        Mat4 gm = m4_trs(v3(0.45f, -0.05f, 0), v3(0.18f, 0.28f + 0.08f * sinf(t * 0.45f), 0), v3(1.04f, 1.04f, 1.04f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm,  0.0f, -2.25f, 0.0f, 2.85f, 0.48f);
        yt_draw_contact_shadow(vk, ys, gm, -3.35f, -2.25f, 0.72f, 1.05f, 0.42f);

        // Left: Compact DC Battery powering the commutator brushes with visible copper leads & electrons!
        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-3.35f, -0.78f, 0.72f), v3(0, 0.14f, 0), v3(0.58f, 0.58f, 0.58f))), 1.0f, t);
        Vec4 cu_m = v4(0.88f, 0.48f, 0.22f, 1.0f);
        // Lead 1 (+ terminal -> left brush at (-0.42, 0, 0.72)), routed cleanly below stator N-pole
        PbrPush m_p1 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.00f, -0.04f, 0.72f), v3(0, 0, PI_F * 0.5f), v3(0.06f, 0.70f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush m_p2 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.65f, -0.61f, 0.72f), v3(0, 0, 0),           v3(0.06f, 1.14f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush m_p3 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.535f,-1.18f, 0.72f), v3(0, 0, PI_F * 0.5f), v3(0.06f, 2.23f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush m_p4 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.42f, -0.63f, 0.72f), v3(0, 0, 0),           v3(0.06f, 1.10f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        // Lead 2 (- terminal -> right brush at (+0.42, 0, 0.72)), routed cleanly along lower front rail
        PbrPush m_n1 = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.465f,-1.52f, 0.72f), v3(0, 0, PI_F * 0.5f), v3(0.06f, 3.77f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush m_n2 = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.42f, -0.80f, 0.72f), v3(0, 0, 0),           v3(0.06f, 1.44f, 0.06f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_p1, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_p2, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_p3, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_p4, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_n1, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &m_n2, 0);
        const Vec3 m_elbows[4] = { {-2.65f, -0.04f, 0.72f}, {-2.65f, -1.18f, 0.72f}, {-0.42f, -1.18f, 0.72f}, {0.42f, -1.52f, 0.72f} };
        for (int e = 0; e < 4; e++) {
            PbrPush eb = sc_make_pbr(m4_mul(gm, m4_trs(m_elbows[e], v3(0,0,0), v3(0.075f, 0.075f, 0.075f))), cu_m, v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &eb, 0);
        }
        static const Vec3 mot_in[3]  = { {-3.35f, -1.52f, 0.78f}, { 0.42f, -1.52f, 0.78f}, { 0.42f, -0.10f, 0.78f} };
        static const Vec3 mot_out[5] = { {-0.42f, -0.10f, 0.78f}, {-0.42f, -1.18f, 0.78f}, {-2.65f, -1.18f, 0.78f}, {-2.65f, -0.04f, 0.78f}, {-3.35f, -0.04f, 0.78f} };
        for (int i = 0; i < 6; i++) {
            float u = fmodf((float)i / 6.0f + lt * 0.48f, 1.0f);
            sc_draw_electron(vk, sc, gm, poly_eval_arclen(mot_in,  3, u, 0), 0.62f, 0.92f);
            sc_draw_electron(vk, sc, gm, poly_eval_arclen(mot_out, 5, u, 0), 0.62f, 0.92f);
        }

        // Curved C-Shaped North (Red) & South (Blue) Stator Magnet Shoes encircling the rotor!
        PbrPush sn = sc_make_pbr(gm, v4(0.88f, 0.20f, 0.26f, 1.0f), v4(0.92f, 0.20f, 0.28f, 0.20f), 0.28f, 0.48f, 0, 0);
        PbrPush ss = sc_make_pbr(gm, v4(0.18f, 0.50f, 0.94f, 1.0f), v4(0.18f, 0.52f, 0.98f, 0.20f), 0.28f, 0.48f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_stator_arc_l, &sn, 0);
        vk_engine_draw_mesh(vk, ys->m_stator_arc_r, &ss, 0);
        // Dark machined outer steel motor frame cradle under the stator
        PbrPush cradle = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.78f, 0), v3(0, 0, 0), v3(2.85f, 0.32f, 1.48f))),
                                     v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.36f, 0.82f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &cradle, 0);
        yt_draw_pole_letter(vk, sc, m4_mul(gm, m4_trs(v3(-1.82f, 0.0f, 0.62f), v3(0, 0, 0), v3(0.75f, 0.75f, 1.0f))), 1);
        yt_draw_pole_letter(vk, sc, m4_mul(gm, m4_trs(v3( 1.82f, 0.0f, 0.62f), v3(0, 0, 0), v3(0.75f, 0.75f, 1.0f))), 0);

        // Spinning Rotor Shaft + Gleaming Copper Armature Coil + Split-Ring Brass Commutator + 4 Sleek Metallic Blades!
        float spin = t * 5.2f;
        Mat4 rm = m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0, 0, spin), v3(1, 1, 1)));
        PbrPush rc = sc_make_pbr(rm, v4(0.92f, 0.48f, 0.18f, 1.0f), v4(0.96f, 0.56f, 0.16f, 0.24f), 0.20f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_motor_coil, &rc, 0);
        // Brass commutator ring + twin graphite brushes
        PbrPush comm = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0.72f), v3(PI_F * 0.5f, 0, 0), v3(0.28f, 0.30f, 0.28f))),
                                   v4(0.92f, 0.72f, 0.24f, 1.0f), v4(0.96f, 0.74f, 0.18f, 0.18f), 0.22f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &comm, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush br = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 0.42f, 0, 0.72f), v3(0, 0, 0), v3(0.24f, 0.20f, 0.24f))),
                                     v4(0.14f, 0.16f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.65f, 0.30f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &br, 0);
        }
        // Machined steel drive shaft + aerodynamic emerald-slate nose spinner + 4 tapered blades!
        PbrPush shaft = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0.38f), v3(PI_F * 0.5f, 0, 0), v3(0.13f, 2.25f, 0.13f))),
                                    v4(0.76f, 0.82f, 0.88f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
        PbrPush nose  = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 1.38f), v3(0, 0, 0), v3(0.22f, 0.22f, 0.30f))),
                                    v4(0.14f, 0.64f, 0.46f, 1.0f), v4(0.14f, 0.72f, 0.48f, 0.12f), 0.24f, 0.78f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &shaft, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &nose, 0);
        for (int b = 0; b < 4; b++) {
            float ba = b * (PI_F * 0.5f);
            PbrPush blade = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 1.28f), v3(0, 0, ba), v3(1.06f, 1.06f, 1.06f))),
                                        v4(0.16f, 0.72f, 0.50f, 1.0f), v4(0.14f, 0.76f, 0.48f, 0.14f), 0.26f, 0.72f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_blade_fan, &blade, 0);
        }

        // Current electrons energizing the rotor + twin orbiting golden magnetic-torque direction arrowheads!
        for (int i = 0; i < 8; i++) {
            float a = (float)i * (2.0f * PI_F / 8.0f) + spin;
            sc_draw_electron_colored(vk, sc, gm, v3(0.88f * cosf(a), 0.88f * sinf(a), 0.12f), 0.68f,
                                     v3(0.85f, 1.0f, 0.92f), v3(0.24f, 0.92f, 0.52f), 0.90f);
        }
        for (int k = 0; k < 2; k++) {
            float ta = spin * 0.65f + (float)k * PI_F;
            Vec3 tp = v3(1.16f * cosf(ta), 1.16f * sinf(ta), 0.95f);
            PbrPush tarr = sc_make_pbr(m4_mul(gm, m4_trs(tp, v3(0, 0, ta), v3(0.55f, 0.65f, 0.55f))),
                                       v4(1.0f, 0.82f, 0.24f, 1.0f), v4(1.0f, 0.72f, 0.12f, 1.6f), 0.22f, 0.35f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &tarr, 0);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 0.85f, 0.10f)), 0.0f, -180.0f,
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

        st->formula_banner = "Heat Loss = I² × R   →   100× Less Current = 10,000× LESS HEAT!";
        st->formula_opacity = smoothstepf(9.0f, 10.2f, lt) * (1.0f - smoothstepf(dur - 0.6f, dur - 0.1f, lt));
        st->formula_theme = THEME_GOLD;

        Mat4 gm = m4_trs(v3(0, -0.15f, 0), v3(0.12f, 0, 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);
        yt_draw_contact_shadow(vk, ys, gm, -4.30f, -2.15f, 0.0f, 0.85f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm, -1.20f, -2.15f, 0.0f, 0.85f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  1.20f, -2.15f, 0.0f, 0.85f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  4.30f, -2.15f, 0.0f, 0.85f, 0.42f);

        // Anchor both left & right test cables on grounded steel-and-porcelain insulator pedestals
        const float px[4] = { -4.30f, -1.20f, 1.20f, 4.30f };
        for (int p = 0; p < 4; p++) {
            float x = px[p];
            PbrPush base = sc_make_pbr(m4_mul(gm, m4_trs(v3(x, -2.04f, 0), v3(0, 0, 0), v3(0.56f, 0.22f, 0.56f))),
                                       v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.38f, 0.82f, 0, 0);
            PbrPush post = sc_make_pbr(m4_mul(gm, m4_trs(v3(x, -1.22f, 0), v3(0, 0, 0), v3(0.11f, 1.48f, 0.11f))),
                                       v4(0.36f, 0.42f, 0.50f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &base, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &post, 0);
            for (int r = 0; r < 3; r++) {
                PbrPush ins = sc_make_pbr(m4_mul(gm, m4_trs(v3(x, -0.44f + r * 0.10f, 0), v3(0, 0, 0), v3(0.20f - r * 0.02f, 0.06f, 0.20f - r * 0.02f))),
                                          v4(0.84f, 0.88f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.10f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ins, 0);
            }
            PbrPush clamp = sc_make_pbr(m4_mul(gm, m4_trs(v3(x, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(0.26f, 0.18f, 0.26f))),
                                        v4(0.76f, 0.62f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.26f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &clamp, 0);
        }

        // LEFT: Red-hot 10V x 100A cable + jammed racing electrons + rising heat glow!
        Mat4 ml = m4_mul(gm, m4_trs(v3(-2.75f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(1.15f, 0.92f, 1.15f)));
        PbrPush hot_c = sc_make_pbr(ml, v4(1.0f, 0.34f, 0.18f, 1.0f), v4(1.0f, 0.24f, 0.06f, 2.4f + 0.45f * sinf(t * 7.0f)), 0.28f, 0.60f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_war_wire_l, &hot_c, 0);
        for (int i = 0; i < 20; i++) {
            float x = lerpf(-4.2f, -1.3f, fmodf((float)i / 20.0f + lt * 0.85f, 1.0f));
            float jy = 0.22f * sinf(t * 14.0f + i * 2.1f);
            sc_draw_electron_colored(vk, sc, gm, v3(x, 0.05f + jy, 0.35f), 0.78f, v3(1, 0.92f, 0.6f), v3(1, 0.28f, 0.08f), 0.95f);
        }
        // Rising thermal heat glow puffs above left cable
        for (int k = 0; k < 5; k++) {
            float hu = fmodf((float)k / 5.0f + lt * 0.45f, 1.0f);
            Vec3 hp = m4_mul_point(gm, v3(-4.1f + k * 0.68f, 0.25f + hu * 1.45f, 0.2f));
            GlowPush hg = { .centerAndSize = v4(hp.x, hp.y, hp.z, 1.25f * (1.0f - hu)),
                            .colorInner = v4(1.0f, 0.48f, 0.14f, 0.55f * (1.0f - hu)),
                            .colorOuter = v4(1.0f, 0.16f, 0.04f, 0.0f) };
            vk_engine_draw_glow(vk, &hg);
        }

        // RIGHT: Ice-cool 1,000V x 1A cable + calm sparse electrons!
        Mat4 mr = m4_mul(gm, m4_trs(v3(2.75f, 0.05f, 0), v3(0, 0, PI_F * 0.5f), v3(1.0f, 0.92f, 1.0f)));
        PbrPush cool_c = sc_make_pbr(mr, v4(0.76f, 0.84f, 0.92f, 1.0f), v4(0.18f, 0.72f, 0.98f, 0.42f), 0.20f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_war_wire_l, &cool_c, 0);
        for (int i = 0; i < 4; i++) {
            float x = lerpf(1.3f, 4.2f, fmodf((float)i / 4.0f + lt * 0.25f, 1.0f));
            sc_draw_electron(vk, sc, gm, v3(x, 0.05f, 0.35f), 0.86f, 0.95f);
        }
    }

    // =========================================================================
    // 26. YT_TRANSFORMER (17.38s) — Dark Gunmetal Laminated Iron Core + Precision Copper Coils
    // =========================================================================
    else if (sid == YT_TRANSFORMER) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.12f, 0.08f * sinf(t * 0.45f), 0), v3(1.10f, 1.10f, 1.10f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, 0.0f, -2.25f, 0.0f, 2.65f, 0.48f);

        float flux = fabsf(sinf(t * 3.8f));
        // Rich dark gunmetal laminated silicon-steel core (inner vertical window y = -1.09..+1.09 clears both coils cleanly!)
        Vec4 ic = v4(0.16f, 0.21f, 0.29f, 1.0f);
        Vec4 ie = v4(0.20f, 0.34f, 0.56f, 0.06f);
        PbrPush ct = sc_make_pbr(m4_mul(gm, m4_trs(v3(0,  1.32f, 0), v3(0, 0, 0), v3(3.64f, 0.46f, 0.56f))), ic, ie, 0.36f, 0.86f, 0, 0);
        PbrPush cb = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.32f, 0), v3(0, 0, 0), v3(3.64f, 0.46f, 0.56f))), ic, ie, 0.36f, 0.86f, 0, 0);
        PbrPush cl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.55f, 0, 0), v3(0, 0, 0), v3(0.50f, 2.24f, 0.56f))), ic, ie, 0.36f, 0.86f, 0, 0);
        PbrPush cr = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.55f, 0, 0), v3(0, 0, 0), v3(0.50f, 2.24f, 0.56f))), ic, ie, 0.36f, 0.86f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &ct, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &cb, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &cl, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &cr, 0);

        // Brushed steel mounting bolts on the 4 core corners (completely unobstructed by windings!)
        for (int sx = -1; sx <= 1; sx += 2) {
            for (int sy = -1; sy <= 1; sy += 2) {
                PbrPush bolt = sc_make_pbr(m4_mul(gm, m4_trs(v3(sx * 1.55f, sy * 1.32f, 0.29f), v3(PI_F * 0.5f, 0, 0), v3(0.085f, 0.08f, 0.085f))),
                                           v4(0.62f, 0.68f, 0.76f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.94f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bolt, 0);
            }
        }

        // Primary 4-Turn Coil (Left, x=-1.55) & Secondary 12-Turn Coil (Right, x=+1.55) + Horizontal Side Leads & Terminals
        Vec4 cu_col = v4(0.91f, 0.46f, 0.14f, 1.0f);
        PbrPush pri = sc_make_pbr(gm, cu_col, v4(0.92f, 0.48f, 0.12f, 0.05f + flux * 0.10f), 0.24f, 0.88f, 0, 0);
        PbrPush sec = sc_make_pbr(gm, cu_col, v4(0.94f, 0.52f, 0.12f, 0.06f + flux * 0.12f), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_tr_pri_coil, &pri, 0);
        vk_engine_draw_mesh(vk, ys->m_tr_sec_coil, &sec, 0);

        // Horizontal copper lead wires + brass terminal rings on outer left & right sides
        for (int s = -1; s <= 1; s += 2) {
            PbrPush pl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.36f, s * 0.84f, 0), v3(0, 0, PI_F * 0.5f), v3(0.068f, 0.58f, 0.068f))),
                                     cu_col, v4(0.92f, 0.48f, 0.12f, 0.05f), 0.24f, 0.88f, 0, 0);
            PbrPush pt = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.68f, s * 0.84f, 0), v3(0, 0, 0), v3(0.11f, 0.11f, 0.11f))),
                                     v4(0.74f, 0.78f, 0.84f, 1.0f), v4(0.18f, 0.74f, 0.96f, 0.22f), 0.22f, 0.92f, 0, 0);
            PbrPush sl = sc_make_pbr(m4_mul(gm, m4_trs(v3( 2.36f, s * 0.90f, 0), v3(0, 0, PI_F * 0.5f), v3(0.042f, 0.60f, 0.042f))),
                                     cu_col, v4(0.94f, 0.52f, 0.12f, 0.06f), 0.24f, 0.88f, 0, 0);
            PbrPush st_term = sc_make_pbr(m4_mul(gm, m4_trs(v3( 2.68f, s * 0.90f, 0), v3(0, 0, 0), v3(0.10f, 0.10f, 0.10f))),
                                          v4(0.84f, 0.74f, 0.48f, 1.0f), v4(0.98f, 0.76f, 0.18f, 0.22f), 0.22f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pl, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pt, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sl, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &st_term, 0);
        }

        // Exact analytical CYAN AC electrons centered dead-on BOTH copper helices!
        // Physics: Step-up 3x voltage (4 -> 12 turns) => secondary current amplitude is 1/3 of primary!
        float ac_s = sinf(t * 3.8f);
        float du_pri = 0.085f * ac_s;            // 0.34 turns oscillation on 4-turn primary (high current)
        float du_sec = -(0.085f / 9.0f) * ac_s;  // 0.113 turns (= 1/3 arc displacement!) on 12-turn secondary
        for (int i = 0; i < 9; i++) {
            float u1 = clampf(((float)i + 0.5f) / 9.0f + du_pri, 0.02f, 0.98f);
            float ang1 = PI_F + u1 * 4.0f * 2.0f * PI_F;
            Vec3 p1 = v3(-1.55f + cosf(ang1) * 0.54f, lerpf(-0.84f, 0.84f, u1), sinf(ang1) * 0.54f);
            sc_draw_electron(vk, sc, gm, p1, 0.92f, 0.92f);
        }
        for (int i = 0; i < 17; i++) {
            float u2 = clampf(((float)i + 0.5f) / 17.0f + du_sec, 0.02f, 0.98f);
            float ang2 = u2 * 12.0f * 2.0f * PI_F;
            Vec3 p2 = v3(1.55f + cosf(ang2) * 0.52f, lerpf(-0.90f, 0.90f, u2), sinf(ang2) * 0.52f);
            sc_draw_electron(vk, sc, gm, p2, 0.66f, 0.90f);
        }

        // Glowing GOLDEN Magnetic Flux Loop + Reversing 3D Directional Arrows inside the iron core
        // (Unmistakably a magnetic field vector — never confused with the cyan electrons inside the copper coils!)
        float dir = (ac_s >= 0.0f) ? 1.0f : -1.0f;
        float a_vis = smoothstepf(0.06f, 0.28f, flux);
        float f_slide = -0.22f * cosf(t * 3.8f); // d/dt(-cos) = +sin => slides smoothly in exact arrow direction!
        Vec4 fl_col = v4(1.0f, 0.86f, 0.34f, 0.25f + 0.72f * flux);
        Vec4 fl_em  = v4(1.0f, 0.78f, 0.16f, 0.65f + 1.85f * flux);
        // Continuous closed rectangular magnetic flux line along the iron core face (passes behind front copper turns!)
        PbrPush fl_top = sc_make_pbr(m4_mul(gm, m4_trs(v3(0,  1.32f, 0.305f), v3(0, 0, PI_F * 0.5f), v3(0.022f, 3.10f, 0.022f))), fl_col, fl_em, 0.2f, 0.1f, 0, 1);
        PbrPush fl_bot = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.32f, 0.305f), v3(0, 0, PI_F * 0.5f), v3(0.022f, 3.10f, 0.022f))), fl_col, fl_em, 0.2f, 0.1f, 0, 1);
        PbrPush fl_l   = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.55f, 0, 0.305f), v3(0, 0, 0), v3(0.022f, 2.64f, 0.022f))), fl_col, fl_em, 0.2f, 0.1f, 0, 1);
        PbrPush fl_r   = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.55f, 0, 0.305f), v3(0, 0, 0), v3(0.022f, 2.64f, 0.022f))), fl_col, fl_em, 0.2f, 0.1f, 0, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fl_top, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fl_bot, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fl_l, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fl_r, 1);

        // 3 bold reversing golden 3D arrowheads on top iron bar + 3 on bottom iron bar (clockwise <-> counter-clockwise!)
        if (a_vis > 0.01f) {
            float ascl = 0.72f + 0.28f * a_vis;
            Vec4 ac_col = v4(1.0f, 0.90f, 0.42f, a_vis);
            Vec4 ac_em  = v4(1.0f, 0.76f, 0.14f, 1.9f * a_vis);
            for (int i = 0; i < 3; i++) {
                float base_x = -0.78f + (float)i * 0.78f;
                // Top bar arrow (points +X when dir > 0, -X when dir < 0)
                float xt = base_x + f_slide;
                PbrPush at = sc_make_pbr(m4_mul(gm, m4_trs(v3(xt, 1.32f, 0.34f), v3(0, 0, -dir * PI_F * 0.5f), v3(1.05f * ascl, 1.25f * ascl, 0.75f * ascl))),
                                         ac_col, ac_em, 0.22f, 0.2f, 0, 1);
                vk_engine_draw_mesh(vk, sc->m_cone, &at, 1);
                // Bottom bar arrow (opposite horizontal direction to complete the magnetic loop!)
                float xb = base_x - f_slide;
                PbrPush ab = sc_make_pbr(m4_mul(gm, m4_trs(v3(xb, -1.32f, 0.34f), v3(0, 0, dir * PI_F * 0.5f), v3(1.05f * ascl, 1.25f * ascl, 0.75f * ascl))),
                                         ac_col, ac_em, 0.22f, 0.2f, 0, 1);
                vk_engine_draw_mesh(vk, sc->m_cone, &ab, 1);
            }
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.09f, 0.0f, 0)), -235.0f, 0.0f,
                       "4 Turns (Low V)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.55f, 0)), 0.0f, -88.0f,
                       "Pulsing AC Magnetic Flux", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 2.07f, 0.0f, 0)), 235.0f, 0.0f,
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

        Mat4 gm = m4_trs(v3(-2.35f, -0.35f, 0), v3(0.12f, 0.08f, 0), v3(0.84f, 0.84f, 0.84f));
        sc_draw_floor_grid(vk, sc, gm, -1.65f);
        yt_draw_contact_shadow(vk, ys, gm, -3.35f, -1.65f, 0.0f, 1.05f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm, -1.15f, -1.65f, 0.0f, 1.05f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  1.05f, -1.65f, 0.0f, 1.05f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  2.08f, -1.65f, 0.0f, 0.90f, 0.46f);
        yt_draw_contact_shadow(vk, ys, gm,  3.16f, -1.65f, 0.0f, 1.15f, 0.48f);

        // Left: Sleek Modern 3-Blade Wind Turbine (pedestal, tower, nacelle, spinner, tapered airfoil blades!)
        PbrPush ped = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, -1.56f, 0), v3(0, 0, 0), v3(0.36f, 0.18f, 0.36f))),
                                  v4(0.38f, 0.44f, 0.52f, 1.0f), v4(0, 0, 0, 0), 0.65f, 0.25f, 0, 0);
        PbrPush mast = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, -0.15f, 0), v3(0, 0, 0), v3(0.14f, 3.0f, 0.14f))),
                                   v4(0.88f, 0.91f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.25f, 0, 0);
        PbrPush nac = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, 1.36f, -0.04f), v3(0, 0, 0), v3(0.38f, 0.30f, 0.68f))),
                                  v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.28f, 0, 0);
        PbrPush hub = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, 1.36f,  0.34f), v3(0, 0, 0), v3(0.18f, 0.18f, 0.24f))),
                                  v4(0.92f, 0.95f, 1.0f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.18f), 0.25f, 0.35f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ped, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &mast, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &nac, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &hub, 0);
        for (int b = 0; b < 3; b++) {
            float a = t * 2.1f + b * (2.0f * PI_F / 3.0f);
            PbrPush bl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.35f, 1.36f, 0.34f), v3(0, 0, a), v3(1.0f, 1.0f, 1.0f))),
                                     v4(0.94f, 0.96f, 1.0f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.14f), 0.28f, 0.18f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_blade_wind, &bl, 0);
        }

        // Center: Two 4-Leg Steel Lattice Transmission Pylons
        yt_draw_lattice_pylon(vk, sc, m4_mul(gm, m4_trs(v3(-1.15f, -0.25f, 0), v3(0, 0, 0), v3(1.0f, 1.0f, 1.0f))));
        yt_draw_lattice_pylon(vk, sc, m4_mul(gm, m4_trs(v3( 1.05f, -0.25f, 0), v3(0, 0, 0), v3(1.0f, 1.0f, 1.0f))));

        // 3 Realistic Sagging Catenary Phase Lines + Porcelain Pylon Insulators -> Neighborhood Step-Down Transformer!
        const float py[3] = {1.12f, 0.72f, 0.72f};
        const float pz[3] = {0.00f, 0.45f, -0.45f};
        const Vec3 pcol[3] = { v3(0.98f, 0.44f, 0.52f), v3(0.98f, 0.75f, 0.14f), v3(0.22f, 0.74f, 0.97f) };
        const float pyl_x[2] = { -1.15f, 1.05f };
        for (int pi = 0; pi < 2; pi++) {
            for (int p = 0; p < 3; p++) {
                PbrPush ins = sc_make_pbr(m4_mul(gm, m4_trs(v3(pyl_x[pi], py[p] + 0.06f, pz[p]), v3(0, 0, 0), v3(0.065f, 0.14f, 0.065f))),
                                          v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.12f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ins, 0);
            }
        }
        // Pad-Mounted Neighborhood Step-Down Transformer (x = +2.08) with 3 Ceramic HV Bushings + Cooling Fins!
        PbrPush t_pad = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.08f, -1.58f, 0.0f), v3(0, 0, 0), v3(0.76f, 0.14f, 0.78f))),
                                    v4(0.42f, 0.46f, 0.52f, 1.0f), v4(0, 0, 0, 0), 0.78f, 0.10f, 0, 0);
        PbrPush t_box = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.08f, -1.10f, 0.0f), v3(0, 0, 0), v3(0.62f, 0.82f, 0.64f))),
                                    v4(0.22f, 0.36f, 0.30f, 1.0f), v4(0.95f, 0.74f, 0.16f, 0.08f), 0.36f, 0.72f, 0, 0);
        PbrPush t_badge = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.08f, -1.04f, 0.33f), v3(0, 0, 0), v3(0.20f, 0.20f, 0.02f))),
                                      v4(0.98f, 0.78f, 0.18f, 1.0f), v4(0.98f, 0.72f, 0.12f, 0.65f), 0.25f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &t_pad, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &t_box, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &t_badge, 0);
        for (int f = -1; f <= 1; f++) {
            PbrPush fin = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.08f, -1.10f + f * 0.20f, 0.0f), v3(0, 0, 0), v3(0.70f, 0.06f, 0.50f))),
                                      v4(0.18f, 0.28f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.78f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &fin, 0);
        }
        for (int p = 0; p < 3; p++) {
            PbrPush bush = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.08f, -0.58f, pz[p] * 0.36f), v3(0, 0, 0), v3(0.052f, 0.22f, 0.052f))),
                                       v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.14f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bush, 0);
        }
        // Safe Low-Voltage Service Feed from Neighborhood Transformer -> Home!
        PbrPush lv_feed = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.60f, -1.04f, 0.0f), v3(0, 0, PI_F * 0.5f), v3(0.045f, 0.56f, 0.045f))),
                                      v4(0.24f, 0.88f, 0.52f, 1.0f), v4(0.22f, 0.92f, 0.50f, 0.70f), 0.26f, 0.55f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lv_feed, 0);
        for (int k = 0; k < 2; k++) {
            float lu = fmodf((float)k / 2.0f + t * 0.55f, 1.0f);
            sc_draw_electron_colored(vk, sc, gm, v3(lerpf(2.38f, 2.86f, lu), -1.04f, 0.07f), 0.48f,
                                     v3(0.86f, 1.0f, 0.90f), v3(0.24f, 0.94f, 0.52f), 0.95f);
        }

        for (int p = 0; p < 3; p++) {
            PbrPush ln = sc_make_pbr(gm, v4(pcol[p].x, pcol[p].y, pcol[p].z, 1.0f),
                                     v4(pcol[p].x, pcol[p].y, pcol[p].z, 0.62f), 0.26f, 0.65f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_yt_3ph_line[p], &ln, 0);
            const Vec3 cat[7] = {
                {-3.35f, py[p] + 0.14f, pz[p] * 0.45f},
                {-2.25f, py[p] - 0.18f, pz[p] * 0.85f},
                {-1.15f, py[p],         pz[p]},
                {-0.05f, py[p] - 0.24f, pz[p]},
                { 1.05f, py[p],         pz[p]},
                { 1.62f, py[p] - 0.48f, pz[p] * 0.55f},
                { 2.08f, -0.48f,        pz[p] * 0.36f},
            };
            for (int i = 0; i < 6; i++) {
                float u = fmodf((float)i / 6.0f + t * 0.35f + (float)p * 0.333f, 1.0f);
                sc_draw_electron_colored(vk, sc, gm, catmull_rom_eval_arclen(cat, 7, u, 0), 0.56f, v3(1, 1, 1), pcol[p], 0.92f);
            }
        }

        // Right: Charming Architectural Neighborhood Home (fed by safe low voltage from the transformer!)
        yt_draw_house(vk, ys, m4_mul(gm, m4_trs(v3(3.16f, -1.10f, 0), v3(0, -0.22f, 0), v3(0.86f, 0.86f, 0.86f))), 1.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.05f, 1.35f, 0)), 0.0f, -95.0f,
                       "3-Cable High-Voltage Line", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.08f, -1.35f, 0)), -55.0f, 145.0f,
                       "Neighborhood Transformer", THEME_GOLD, call_op);
    }

    // =========================================================================
    // 28. YT_BIRD_SAFETY (18.96s) — Seamless SDF Songbird on 10,000V Wire!
    // =========================================================================
    else if (sid == YT_BIRD_SAFETY) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.06f, 0.04f * sinf(t * 0.45f), 0), v3(1.14f, 1.14f, 1.14f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -0.45f, -2.25f, 0.0f, 1.35f, 0.32f);
        yt_draw_contact_shadow(vk, ys, gm,  3.15f, -2.25f, -0.30f, 1.05f, 0.48f);

        // Warm metallic 10,000V High-Voltage Conductor Cable (authentic braided copper-aluminum sheen!)
        PbrPush wire = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, -0.35f, 0), v3(0, 0, PI_F * 0.5f), v3(0.088f, 8.6f, 0.088f))),
                                   v4(0.84f, 0.62f, 0.34f, 1.0f), v4(0.98f, 0.72f, 0.16f, 0.34f), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &wire, 0);

        // Realistic Weathered Cedar Utility Pole (right) + Galvanized Crossarm + Porcelain Pin Insulator + Coral 0V Ground Wire!
        PbrPush pole = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f, -0.20f, -0.42f), v3(0, 0, 0), v3(0.24f, 4.15f, 0.24f))),
                                   v4(0.36f, 0.25f, 0.17f, 1.0f), v4(0, 0, 0, 0), 0.86f, 0.02f, 0, 0);
        PbrPush cap  = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f,  1.88f, -0.42f), v3(0, 0, 0), v3(0.26f, 0.06f, 0.26f))),
                                   v4(0.42f, 0.47f, 0.54f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.85f, 0, 0);
        PbrPush band = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f, -0.78f, -0.42f), v3(0, 0, 0), v3(0.265f, 0.16f, 0.265f))),
                                   v4(0.46f, 0.52f, 0.60f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.88f, 0, 0);
        PbrPush brk  = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f, -0.78f, -0.18f), v3(0, 0, 0), v3(0.32f, 0.12f, 0.66f))),
                                   v4(0.42f, 0.48f, 0.56f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.86f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pole, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &cap, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &band, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &brk, 0);
        // Porcelain ribbed pin insulator stack supporting the HV line
        for (int ins = 0; ins < 3; ins++) {
            PbrPush disc = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.15f, -0.66f + ins * 0.095f, 0.0f), v3(0, 0, 0), v3(0.19f - ins * 0.024f, 0.056f, 0.19f - ins * 0.024f))),
                                       v4(0.84f, 0.88f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.16f, 0.10f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &disc, 0);
        }
        // Distinct coral-red 0V grounding strap running cleanly down the pole to earth!
        PbrPush gnd = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.40f, -0.35f, -0.38f), v3(0, 0, 0), v3(0.032f, 3.80f, 0.032f))),
                                  v4(0.92f, 0.28f, 0.34f, 1.0f), v4(0.96f, 0.32f, 0.38f, 0.42f), 0.36f, 0.45f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &gnd, 0);
        for (int cl = 0; cl < 4; cl++) {
            PbrPush clip = sc_make_pbr(m4_mul(gm, m4_trs(v3(3.38f, -1.6f + cl * 0.95f, -0.38f), v3(0, 0, 0), v3(0.09f, 0.055f, 0.08f))),
                                       v4(0.48f, 0.54f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &clip, 0);
        }

        // Seamless Sculpted Pixar/Kurzgesagt Songbird perched naturally on the 10,000V cable!
        float bob = 0.022f * sinf(t * 3.0f);
        float yaw = 0.09f * sinf(t * 1.1f);
        float pitch = 0.035f * sinf(t * 2.2f);
        float wing_breath = 0.025f * sinf(t * 3.0f);
        Mat4 bm = m4_mul(gm, m4_trs(v3(-0.46f, 0.24f + bob, 0.0f), v3(0.03f, 0.22f + yaw, 0.03f + pitch), v3(1.24f, 1.24f, 1.24f)));

        // 1. Unified seamless SDF songbird body + neck + head (velvety matte cerulean-azure feathers!)
        PbrPush body = sc_make_pbr(bm, v4(0.16f, 0.50f, 0.82f, 1.0f), v4(0.06f, 0.22f, 0.40f, 0.06f), 0.86f, 0.0f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bird_body, &body, 0);

        // 2. Flush sculpted warm cream-apricot breast plumage shell hugging the exact chest contour
        PbrPush chest = sc_make_pbr(bm, v4(0.95f, 0.87f, 0.75f, 1.0f), v4(0, 0, 0, 0), 0.88f, 0.0f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bird_chest, &chest, 0);

        // 3. Contoured folded wings hugging both flanks smoothly to pointed primary tips (deep cobalt slate)
        for (int s = -1; s <= 1; s += 2) {
            Mat4 wm = m4_mul(bm, m4_trs(v3(0.0f, 0.0f, s * 0.008f), v3(s * wing_breath, 0, 0), v3(1.0f, 1.0f, (float)s)));
            PbrPush wing = sc_make_pbr(wm, v4(0.09f, 0.32f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.84f, 0.0f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bird_wing, &wing, 0);
        }

        // 4. Sleek swept 3-feather tail angling naturally downward-back from the tapered rump
        for (int tf = -1; tf <= 1; tf++) {
            float len_s = (tf == 0) ? 0.60f : 0.50f;
            PbrPush tfe = sc_make_pbr(m4_mul(bm, m4_trs(v3(-0.88f, -0.34f, tf * 0.040f), v3(0, tf * 0.07f, 0.38f), v3(len_s, 0.028f, 0.082f))),
                                      v4(0.08f, 0.28f, 0.54f, 1.0f), v4(0, 0, 0, 0), 0.84f, 0.0f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &tfe, 0);
        }

        // 5. Organic curved closed golden-ochre songbird beak seated seamlessly into the face
        PbrPush beak = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.57f, 0.465f, 0.0f), v3(0, 0, -0.05f), v3(0.92f, 0.92f, 0.92f))),
                                   v4(0.92f, 0.62f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.04f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bird_beak, &beak, 0);

        // 6. Expressive glossy jet-black eyes framed by delicate pale feather eyerings + bright specular catchlights!
        for (int s = -1; s <= 1; s += 2) {
            PbrPush eyering = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.452f, 0.525f, s * 0.190f), v3(0, 0, 0), v3(0.068f, 0.068f, 0.036f))),
                                          v4(0.92f, 0.94f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.84f, 0.0f, 0, 0);
            PbrPush eye     = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.460f, 0.526f, s * 0.212f), v3(0, 0, 0), v3(0.056f, 0.056f, 0.044f))),
                                          v4(0.008f, 0.008f, 0.012f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.0f, 0, 0);
            PbrPush glint   = sc_make_pbr(m4_mul(bm, m4_trs(v3(0.478f, 0.546f, s * 0.252f), v3(0, 0, 0), v3(0.015f, 0.015f, 0.015f))),
                                          v4(1.0f, 1.0f, 1.0f, 1.0f), v4(1, 1, 1, 1.8f), 0.10f, 0.0f, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &eyering, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &eye, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &glint, 0);
        }

        // 7. Slender natural dark slate-brown legs + delicate gripping toes wrapping the 10,000V cable!
        for (int f = -1; f <= 1; f += 2) {
            float fx = -0.46f + f * 0.16f;
            PbrPush leg   = sc_make_pbr(m4_mul(gm, m4_trs(v3(fx, -0.18f + bob * 0.25f, 0), v3(0, 0, -0.10f), v3(0.024f, 0.34f, 0.024f))),
                                        v4(0.24f, 0.19f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.62f, 0.05f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &leg, 0);
            // 3 slender dark toes gripping cleanly around the copper conductor!
            for (int toe = -1; toe <= 1; toe++) {
                PbrPush cl = sc_make_pbr(m4_mul(gm, m4_trs(v3(fx + toe * 0.038f, -0.35f, 0.0f), v3(0, PI_F * 0.5f, 0), v3(0.104f, 0.104f, 0.104f))),
                                         v4(0.24f, 0.19f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.58f, 0.05f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_torus_ring, &cl, 0);
            }
        }

        // High-voltage electrons cruising happily underneath the bird's feet
        for (int i = 0; i < 12; i++) {
            float x = lerpf(-4.2f, 2.8f, fmodf((float)i / 12.0f + lt * 0.45f, 1.0f));
            sc_draw_electron_colored(vk, sc, gm, v3(x, -0.35f, 0.15f), 0.68f, v3(1, 0.96f, 0.7f), v3(0.98f, 0.76f, 0.16f), 0.88f);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.62f, -0.45f, 0)), -265.0f, 120.0f,
                       "Foot 1: 10,000V", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.30f, -0.45f, 0)), 255.0f, 120.0f,
                       "Foot 2: 10,000V → 0V Difference!", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.15f, 0.85f, 0)), -210.0f, -95.0f,
                       "Grounded Pole (0V)", THEME_CORAL, call_op);
    }

    // =========================================================================
    // 29. YT_SOLAR_PANEL (19.00s) — Sunlight -> Solar Array -> Detailed Inverter -> Home!
    // =========================================================================
    else if (sid == YT_SOLAR_PANEL) {
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.14f, 0.05f * sinf(t * 0.45f), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.20f);
        yt_draw_contact_shadow(vk, ys, gm, -1.45f, -2.20f, 0.0f, 2.05f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.85f, -2.20f, 0.0f, 1.15f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  3.55f, -2.20f, 0.0f, 1.40f, 0.48f);

        // Glowing Golden Sun Orb top-left
        Vec3 sun_p = m4_mul_point(gm, v3(-3.35f, 1.85f, -0.4f));
        GlowPush sg = { .centerAndSize = v4(sun_p.x, sun_p.y, sun_p.z, 2.35f),
                        .colorInner = v4(1.0f, 0.96f, 0.72f, 0.98f),
                        .colorOuter = v4(1.0f, 0.65f, 0.12f, 0.0f) };
        vk_engine_draw_glow(vk, &sg);

        // Tilted Monocrystalline Silicon Solar Panel on Metallic Pedestal Stand!
        PbrPush stand = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.45f, -1.15f, 0), v3(0, 0, 0), v3(0.14f, 2.05f, 0.14f))),
                                    v4(0.55f, 0.62f, 0.70f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.88f, 0, 0);
        PbrPush sbase = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.45f, -2.14f, 0), v3(0, 0, 0), v3(0.95f, 0.10f, 0.85f))),
                                    v4(0.32f, 0.38f, 0.46f, 1.0f), v4(0, 0, 0, 0), 0.40f, 0.82f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &stand, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &sbase, 0);

        Mat4 pm = m4_mul(gm, m4_trs(v3(-1.45f, 0.15f, 0), v3(0, 0, -0.42f), v3(1, 1, 1)));
        PbrPush frame = sc_make_pbr(m4_mul(pm, m4_trs(v3(0, -0.10f, 0), v3(0, 0, 0), v3(3.28f, 0.18f, 2.18f))),
                                    v4(0.76f, 0.82f, 0.88f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.90f, 0, 0);
        PbrPush si_p = sc_make_pbr(m4_mul(pm, m4_trs(v3(0,  0.02f, 0), v3(0, 0, 0), v3(3.04f, 0.12f, 1.94f))),
                                   v4(0.06f, 0.22f, 0.62f, 1.0f), v4(0.10f, 0.38f, 0.90f, 0.45f), 0.14f, 0.72f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &frame, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &si_p, 0);
        // Silver solar cell grid (both vertical & horizontal busbars!)
        for (int g = -2; g <= 2; g++) {
            PbrPush gl = sc_make_pbr(m4_mul(pm, m4_trs(v3(g * 0.58f, 0.09f, 0), v3(0, 0, 0), v3(0.032f, 0.018f, 1.90f))),
                                     v4(0.92f, 0.95f, 1.0f, 1.0f), v4(0.7f, 0.85f, 1.0f, 0.38f), 0.15f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &gl, 0);
        }
        for (int r = -1; r <= 1; r++) {
            PbrPush gh = sc_make_pbr(m4_mul(pm, m4_trs(v3(0, 0.09f, r * 0.62f), v3(0, 0, 0), v3(2.98f, 0.018f, 0.028f))),
                                     v4(0.92f, 0.95f, 1.0f, 1.0f), v4(0.7f, 0.85f, 1.0f, 0.32f), 0.15f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &gh, 0);
        }

        // Descending Golden Sunlight Photons striking the Silicon Panel!
        for (int i = 0; i < 7; i++) {
            float pu = fmodf((float)i / 7.0f + lt * 0.72f, 1.0f);
            Vec3 p0 = v3(-3.2f + (float)(i % 3) * 0.35f, 1.80f, -0.3f + (float)(i % 3) * 0.3f);
            Vec3 p1 = v3(-2.1f + (float)i * 0.24f, 0.35f - (float)i * 0.08f, 0.15f);
            Vec3 pp = v3_lerp(p0, p1, pu);
            sc_draw_electron_colored(vk, sc, gm, pp, 0.72f, v3(1, 0.98f, 0.75f), v3(1.0f, 0.76f, 0.14f), 0.95f);
        }

        // Rear underside weatherproof DC junction box behind solar panel + gleaming copper DC cable!
        PbrPush jbox = sc_make_pbr(m4_mul(pm, m4_trs(v3(-0.15f, -0.26f, -0.32f), v3(0, 0, 0), v3(0.62f, 0.20f, 0.42f))),
                                   v4(0.14f, 0.17f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.35f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &jbox, 0);
        PbrPush sw = sc_make_pbr(gm, v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_solar_wire, &sw, 0);

        Mat4 im = m4_mul(gm, m4_trs(v3(1.85f, -0.58f, 0), v3(0, -0.15f, 0), v3(1, 1, 1)));
        PbrPush inv_body = sc_make_pbr(m4_mul(im, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(1.14f, 1.28f, 0.70f))),
                                       v4(0.84f, 0.88f, 0.92f, 1.0f), v4(0, 0, 0, 0), 0.38f, 0.18f, 0, 0);
        PbrPush inv_trim = sc_make_pbr(m4_mul(im, m4_trs(v3(0, 0.18f, 0.35f), v3(0, 0, 0), v3(0.86f, 0.60f, 0.05f))),
                                       v4(0.12f, 0.16f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.65f, 0, 0);
        PbrPush inv_lcd  = sc_make_pbr(m4_mul(im, m4_trs(v3(0, 0.24f, 0.38f), v3(0, 0, 0), v3(0.66f, 0.28f, 0.03f))),
                                       v4(0.32f, 0.95f, 0.60f, 1.0f), v4(0.22f, 0.92f, 0.52f, 2.2f), 0.15f, 0.05f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &inv_body, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &inv_trim, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &inv_lcd, 0);
        // Side aluminum cooling heatsink fins + status LEDs
        for (int f = -2; f <= 2; f++) {
            PbrPush fin = sc_make_pbr(m4_mul(im, m4_trs(v3(0, f * 0.20f, -0.35f), v3(0, 0, 0), v3(1.22f, 0.06f, 0.18f))),
                                      v4(0.36f, 0.42f, 0.50f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &fin, 0);
        }
        for (int l = 0; l < 2; l++) {
            PbrPush led = sc_make_pbr(m4_mul(im, m4_trs(v3(-0.20f + l * 0.18f, -0.04f, 0.38f), v3(0, 0, 0), v3(0.055f, 0.055f, 0.04f))),
                                      l == 0 ? v4(0.28f, 0.98f, 0.54f, 1) : v4(0.22f, 0.78f, 0.98f, 1),
                                      l == 0 ? v4(0.24f, 0.98f, 0.52f, 2.8f) : v4(0.22f, 0.76f, 0.98f, 2.2f), 0.15f, 0.1f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &led, 0);
        }

        // Clean AC Feed Cable linking Inverter -> Grounded Architectural Home!
        PbrPush ac_feed = sc_make_pbr(m4_mul(gm, m4_trs(v3(2.82f, -0.96f, 0.0f), v3(0, 0, PI_F * 0.5f - 0.42f), v3(0.062f, 1.08f, 0.062f))),
                                      v4(0.26f, 0.86f, 0.52f, 1.0f), v4(0.22f, 0.90f, 0.50f, 0.65f), 0.25f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ac_feed, 0);
        for (int k = 0; k < 3; k++) {
            float au = fmodf((float)k / 3.0f + lt * 0.65f, 1.0f);
            sc_draw_electron_colored(vk, sc, gm, v3(lerpf(2.38f, 3.24f, au), lerpf(-0.78f, -1.16f, au), 0.08f), 0.64f,
                                     v3(0.86f, 1.0f, 0.90f), v3(0.22f, 0.95f, 0.54f), 0.95f);
        }

        // Grounded Architectural Home on Right (foundation seated cleanly on studio floor!)
        yt_draw_house(vk, ys, m4_mul(gm, m4_trs(v3(3.65f, -1.52f, 0), v3(0, -0.25f, 0), v3(1.05f, 1.05f, 1.05f))), 1.0f);

        for (int i = 0; i < 10; i++) {
            float u = fmodf((float)i / 10.0f + lt * 0.42f, 1.0f);
            sc_draw_electron(vk, sc, gm, eval_poly_b(ys->solar_loop_pts, 8, u), 0.74f, 0.95f);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.45f, 0.75f, 0)), -60.0f, -110.0f,
                       "Photons Knock Electrons Free!", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.85f, -1.25f, 0)), -95.0f, 135.0f,
                       "Inverter (DC → AC)", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.65f, -0.40f, 0)), 35.0f, -135.0f,
                       "Clean Power to Your Home", THEME_CYAN, call_op);
    }

    // =========================================================================
    // 30. YT_RECAP_4 (23.33s) — Calm Ambient Luminous Electrons + 2×2 Recap Cards!
    // =========================================================================
    else if (sid == YT_RECAP_4) {
        const YtCueTimes *cues = yt_get_cues();
        st->summary_local_t = lt;
        for (int i = 0; i < 4; i++) st->recap_card_t[i] = cues->recap_t[i];
        Mat4 gm = m4_trs(v3(0, 0, -1.2f), v3(0.08f, t * 0.08f, 0), v3(1, 1, 1));
        for (int i = 0; i < 18; i++) {
            float a = (float)i * (2.0f * PI_F / 18.0f) + t * 0.18f;
            float r = 2.8f + 1.4f * sinf((float)i * 1.7f + t * 0.25f);
            float y = 1.6f * cosf((float)i * 1.3f + t * 0.22f);
            sc_draw_electron(vk, sc, gm, v3(r * cosf(a), y, r * sinf(a) * 0.45f), 0.75f, 0.45f);
        }
    }
}
