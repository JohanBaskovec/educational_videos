#include "scene.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Extended 12 New 3D Scenes — Mesh Initialization (All Physics & Craft Fixes!)
// ---------------------------------------------------------------------------
int scenes_extended_init(ElectricityScene *sc, VkEngine *vk) {
    MeshData m;
    mesh_init(&m);

    // 1. Open glass tube cylinder (Marble Instant Push & Cartridge Fuse)
    mesh_gen_cylinder(&m, 0.42f, 0.42f, 5.6f, 28, 1, 0.0f, 2.0f * PI_F);
    sc->m_ext_glass_tube = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 2. Cutaway Battery Back Shell (200 deg) & Front Glass Window (160 deg)
    mesh_gen_cylinder(&m, 1.05f, 1.05f, 3.0f, 36, 1, PI_F * 0.44f, PI_F * 1.12f);
    sc->m_ext_batt_cut_back = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_cylinder(&m, 1.06f, 1.06f, 3.0f, 32, 1, -PI_F * 0.44f, PI_F * 0.88f);
    sc->m_ext_batt_cut_glass = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 bloop[12] = {
        {-0.55f, -1.62f, 0.0f}, {-0.55f, -2.18f, 0.0f}, { 1.45f, -2.18f, 0.0f},
        { 2.15f, -1.65f, 0.0f}, { 2.22f, -0.45f, 0.0f}, { 2.22f,  0.65f, 0.0f},
        { 2.15f,  1.65f, 0.0f}, { 1.45f,  2.15f, 0.0f}, {-0.55f,  2.15f, 0.0f},
        {-0.55f,  1.65f, 0.0f}, {-0.55f,  0.00f, 0.0f}, {-0.55f, -1.20f, 0.0f},
    };
    memcpy(sc->ext_batt_loop, bloop, sizeof(bloop));
    mesh_gen_tube_spline(&m, bloop, 10, 88, 0.09f, 10, 0);
    sc->m_ext_batt_ext_wire = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 3. Thick 8-turn Helical Heating Coil (Watts: 1500W Heater vs 8W LED)
    for (int i = 0; i < 48; i++) {
        float u = (float)i / 47.0f;
        float x = lerpf(-1.65f, 1.65f, u);
        float ang = u * 7.5f * 2.0f * PI_F;
        sc->ext_heater_pts[i] = v3(x, cosf(ang) * 0.42f, sinf(ang) * 0.42f);
    }
    mesh_gen_tube_spline(&m, sc->ext_heater_pts, 48, 128, 0.095f, 10, 0);
    sc->m_ext_heater_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 4. Transformer Primary (4 turns, left leg) & Secondary (12 turns, right leg)
    for (int i = 0; i <= 40; i++) {
        float u = (float)i / 40.0f;
        float y = lerpf(-1.25f, 1.25f, u);
        float ang = u * 4.0f * 2.0f * PI_F;
        sc->ext_tr_pri_pts[i] = v3(-1.45f + cosf(ang) * 0.56f, y, sinf(ang) * 0.56f);
    }
    mesh_gen_tube_spline(&m, sc->ext_tr_pri_pts, 41, 110, 0.085f, 10, 0);
    sc->m_ext_tr_pri_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    for (int i = 0; i <= 84; i++) {
        float u = (float)i / 84.0f;
        float y = lerpf(-1.32f, 1.32f, u);
        float ang = u * 12.0f * 2.0f * PI_F;
        sc->ext_tr_sec_pts[i] = v3(1.45f + cosf(ang) * 0.56f, y, sinf(ang) * 0.56f);
    }
    mesh_gen_tube_spline(&m, sc->ext_tr_sec_pts, 85, 190, 0.055f, 8, 0);
    sc->m_ext_tr_sec_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 5. Electric Motor Rectangular Armature Rotor Coil
    const Vec3 mcoil[7] = {
        { 0.0f,  0.0f,  1.25f}, {-0.75f, 0.0f,  1.05f}, {-0.75f, 0.0f, -1.05f},
        { 0.0f,  0.0f, -1.25f}, { 0.75f, 0.0f, -1.05f}, { 0.75f, 0.0f,  1.05f},
        { 0.0f,  0.0f,  1.25f},
    };
    mesh_gen_tube_spline(&m, mcoil, 7, 72, 0.095f, 10, 1);
    sc->m_ext_motor_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 6. Electrically Accurate Cross-Plate Capacitor Wiring!
    //    - Top Left Rail: Battery (+) -> Switch 1 -> TOP of Left (+) Plate (-0.38, +1.02)
    //    - Bot Left Rail: Battery (-) -> Bottom Bus -> BOTTOM of Right (-) Plate (+0.38, -1.02)
    //    - Top Right Rail: TOP of Left (+) Plate (-0.38, +1.02) -> Switch 2 -> LED Top (+1.95, +0.42)
    //    - Bot Right Rail: BOTTOM of Right (-) Plate (+0.38, -1.02) -> LED Bottom (+1.95, -0.60)
    const Vec3 c_tl[5] = { {-2.05f, 0.92f, 0}, {-2.05f, 1.85f, 0}, {-1.25f, 1.85f, 0}, {-0.38f, 1.85f, 0}, {-0.38f, 1.02f, 0} };
    const Vec3 c_bl[5] = { {-2.05f,-0.98f, 0}, {-2.05f,-1.85f, 0}, {-0.80f,-1.85f, 0}, { 0.38f,-1.85f, 0}, { 0.38f,-1.02f, 0} };
    const Vec3 c_tr[5] = { {-0.38f, 1.02f, 0}, {-0.38f, 1.85f, 0}, { 0.95f, 1.85f, 0}, { 1.95f, 1.85f, 0}, { 1.95f, 0.42f, 0} };
    const Vec3 c_br[5] = { { 0.38f,-1.02f, 0}, { 0.38f,-1.85f, 0}, { 1.15f,-1.85f, 0}, { 1.95f,-1.85f, 0}, { 1.95f,-0.55f, 0} };
    memcpy(sc->ext_cap_chg_top, c_tl, sizeof(c_tl));
    memcpy(sc->ext_cap_chg_bot, c_bl, sizeof(c_bl));
    memcpy(sc->ext_cap_dis_top, c_tr, sizeof(c_tr));
    memcpy(sc->ext_cap_dis_bot, c_br, sizeof(c_br));

    mesh_gen_tube_spline(&m, c_tl, 5, 44, 0.08f, 10, 0); sc->m_ext_cap_top_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, c_bl, 5, 48, 0.08f, 10, 0); sc->m_ext_cap_bot_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, c_tr, 5, 48, 0.08f, 10, 0); sc->m_ext_cap_top_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, c_br, 5, 44, 0.08f, 10, 0); sc->m_ext_cap_bot_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    return 0;
}

// ---------------------------------------------------------------------------
// Dynamic PointLight Prepass for Extended 12 Scenes
// ---------------------------------------------------------------------------
void scenes_extended_prepass_light(ElectricityScene *sc, SceneId sid, float t, float lt, float beat_dur, Vec3 *out_pos, float *out_int) {
    (void)sc; (void)beat_dur;
    *out_pos = v3(0.0f, 0.6f, 1.2f);
    *out_int = 0.0f;

    switch (sid) {
        case SC_MARBLE_INSTANT: {
            float cyc = fmodf(lt, 2.4f);
            float pop = smoothstepf(0.28f, 0.45f, cyc) * (1.0f - smoothstepf(0.85f, 1.55f, cyc));
            *out_pos = v3(2.85f, 0.55f, 0.6f);
            *out_int = 5.0f + pop * 18.0f;
            break;
        }
        case SC_INSIDE_BATTERY: {
            float sw_t = beat_dur * 0.62f;
            float rem_t = fmaxf(beat_dur - sw_t, 1.0f);
            *out_pos = v3(2.1f, 0.4f, 0.5f);
            *out_int = (lt < sw_t) ? lerpf(15.0f, 3.0f, clampf(lt / sw_t, 0.0f, 1.0f))
                                   : lerpf(4.0f, 14.0f, clampf((lt - sw_t) / (rem_t * 0.85f), 0.0f, 1.0f));
            break;
        }
        case SC_CONV_VS_ELECTRON:
            *out_pos = v3(1.45f, 0.9f, 0.4f);
            *out_int = 16.0f;
            break;
        case SC_OHMS_LAW: {
            float br = (lt < 4.5f) ? 0.58f : (lt < 9.5f ? 1.18f : 0.62f);
            *out_pos = v3(1.55f, 0.75f, 0.4f);
            *out_int = br * 18.0f;
            break;
        }
        case SC_WATTS_POWER:
            *out_pos = v3(0.0f, -1.05f, 1.0f);
            *out_int = 19.0f * (0.92f + 0.08f * sinf(t * 7.5f));
            break;
        case SC_FUSE: {
            int snapped = (lt >= 7.2f);
            if (!snapped) {
                float surge = smoothstepf(4.2f, 7.1f, lt);
                *out_pos = (surge > 0.25f) ? v3(0.0f, 2.15f, 0.5f) : v3(1.45f, 0.7f, 0.4f);
                *out_int = (surge > 0.25f) ? (10.0f + surge * 18.0f) : 14.0f;
            } else {
                float flash = fmaxf(0.0f, 1.0f - (lt - 7.2f) / 0.6f);
                *out_pos = v3(0.0f, 2.15f, 0.6f);
                *out_int = flash * 26.0f;
            }
            break;
        }
        case SC_CAPACITOR: {
            float disch = (lt > 8.0f) ? expf(-(lt - 8.0f) * 0.55f) : 0.0f;
            *out_pos = v3(1.95f, 0.55f, 0.5f);
            *out_int = disch * 24.0f;
            break;
        }
        case SC_DIODE:
            *out_pos = v3(2.2f, 0.5f, 0.5f);
            *out_int = (lt < 6.5f) ? 16.0f : 0.0f;
            break;
        case SC_PHONE_CHARGER:
            *out_pos = v3(0.0f, -1.45f, 0.9f);
            *out_int = 11.0f;
            break;
        case SC_MOTOR:
            *out_pos = v3(0.0f, 0.5f, 1.4f);
            *out_int = 9.0f;
            break;
        case SC_TRANSFORMER:
            *out_pos = v3(0.0f, 0.5f, 1.2f);
            *out_int = 10.0f + 6.0f * fabsf(sinf(t * 3.2f));
            break;
        case SC_BIRD_SAFETY:
            *out_pos = v3(0.0f, 1.0f, 1.0f);
            *out_int = 8.0f;
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Helper: Draw a 3D LED Dome (for Watts, Capacitor, Diode scenes)
// ---------------------------------------------------------------------------
static void draw_led_unit(VkEngine *vk, const ElectricityScene *sc, Mat4 m, float glow, Vec3 col_core, Vec3 col_halo) {
    PbrPush pb = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.45f, 0), v3(0, 0, 0), v3(0.42f, 0.42f, 0.42f))),
                             v4(0.55f, 0.62f, 0.72f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb, 0);
    PbrPush pd = sc_make_pbr(m4_mul(m, m4_trs(v3(0, 0.12f, 0), v3(0, 0, 0), v3(0.46f, 0.52f, 0.46f))),
                             v4(col_core.x, col_core.y, col_core.z, 1.0f),
                             v4(col_halo.x, col_halo.y, col_halo.z, glow * 4.5f), 0.22f, 0.10f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pd, 0);

    if (glow > 0.02f) {
        Vec3 wp = m4_mul_point(m, v3(0, 0.18f, 0.15f));
        GlowPush g1 = { .centerAndSize = v4(wp.x, wp.y, wp.z, 1.05f + 0.55f * glow),
                        .colorInner = v4(col_core.x, col_core.y, col_core.z, fminf(glow * 0.85f, 0.95f)),
                        .colorOuter = v4(col_halo.x, col_halo.y, col_halo.z, 0.0f) };
        vk_engine_draw_glow(vk, &g1);
    }
}

// ---------------------------------------------------------------------------
// Helper: Draw Crisp 3D Embossed 'N' or 'S' Letter on Motor Stator Poles
// ---------------------------------------------------------------------------
static void draw_embossed_pole_letter(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, int is_north) {
    Vec4 col = v4(1.0f, 1.0f, 1.0f, 1.0f);
    Vec4 em  = v4(1.0f, 0.96f, 0.92f, 0.75f);
    if (is_north) {
        // 'N': left bar, right bar, diagonal bar
        PbrPush l = sc_make_pbr(m4_mul(parent, m4_trs(v3(-0.18f, 0, 0), v3(0, 0, 0), v3(0.08f, 0.56f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush r = sc_make_pbr(m4_mul(parent, m4_trs(v3( 0.18f, 0, 0), v3(0, 0, 0), v3(0.08f, 0.56f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush d = sc_make_pbr(m4_mul(parent, m4_trs(v3( 0.00f, 0, 0), v3(0, 0, 0.58f), v3(0.08f, 0.62f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &l, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &r, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &d, 0);
    } else {
        // 'S': 3 horizontal bars + top-left & bottom-right connectors
        PbrPush t = sc_make_pbr(m4_mul(parent, m4_trs(v3(0,  0.24f, 0), v3(0, 0, 0), v3(0.40f, 0.08f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush m = sc_make_pbr(m4_mul(parent, m4_trs(v3(0,  0.00f, 0), v3(0, 0, 0), v3(0.40f, 0.08f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush b = sc_make_pbr(m4_mul(parent, m4_trs(v3(0, -0.24f, 0), v3(0, 0, 0), v3(0.40f, 0.08f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush ul= sc_make_pbr(m4_mul(parent, m4_trs(v3(-0.16f,  0.12f, 0), v3(0, 0, 0), v3(0.08f, 0.24f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush lr= sc_make_pbr(m4_mul(parent, m4_trs(v3( 0.16f, -0.12f, 0), v3(0, 0, 0), v3(0.08f, 0.24f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &t, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &m, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &b, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ul, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &lr, 0);
    }
}

// ---------------------------------------------------------------------------
// Render Extended 12 New 3D Scenes (Fully Audited & Polished!)
// ---------------------------------------------------------------------------
void scenes_extended_render(ElectricityScene *sc, VkEngine *vk, HudState *st, Mat4 vp, SceneId sid, float t, float lt, float beat_dur) {
    float u = ease_in_out_cubic(clampf(lt / beat_dur, 0.0f, 1.0f));
    float fade_out = 1.0f - smoothstepf(beat_dur - 0.42f, beat_dur, lt);
    float call_op = smoothstepf(0.55f, 1.20f, lt) * fade_out;

    // =======================================================================
    // 1. SC_MARBLE_INSTANT: Packed Glass Tube of Marbles (Instant Push!)
    // =======================================================================
    if (sid == SC_MARBLE_INSTANT) {
        float sc_in = lerpf(0.84f, 0.94f, ease_out_cubic(clampf(lt / 0.7f, 0.0f, 1.0f)));
        Mat4 gm = m4_trs(v3(0.0f, 0.65f, 0.0f), v3(0.12f, lerpf(-0.16f, 0.16f, u), 0.0f), v3(sc_in, sc_in, sc_in));
        sc_draw_floor_grid(vk, sc, gm, -2.1f);

        float cyc = fmodf(lt, 2.4f);
        float push_in = smoothstepf(0.05f, 0.28f, cyc) * (1.0f - smoothstepf(0.55f, 1.05f, cyc));
        float wave_x = lerpf(-2.65f, 2.65f, clampf((cyc - 0.10f) / 0.24f, 0.0f, 1.0f));
        float wave_vis = smoothstepf(0.08f, 0.13f, cyc) * (1.0f - smoothstepf(0.32f, 0.42f, cyc));
        float bulb_pop = smoothstepf(0.28f, 0.42f, cyc) * (1.0f - smoothstepf(0.85f, 1.55f, cyc));

        float pist_x = -3.35f + push_in * 0.46f;
        PbrPush ppist = sc_make_pbr(m4_mul(gm, m4_trs(v3(pist_x, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.32f, 0.95f, 0.32f))),
                                    v4(0.96f, 0.72f, 0.18f, 1.0f), v4(0.95f, 0.62f, 0.10f, 0.45f + 0.8f * push_in), 0.22f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ppist, 0);

        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pr = sc_make_pbr(m4_mul(gm, m4_trs(v3(s_i * 2.75f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(0.45f, 0.45f, 0.45f))),
                                     v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 0);
        }

        Mat4 led_m = m4_mul(gm, m4_trs(v3(2.98f, 0.65f, 0.0f), v3(0, 0, 0), v3(0.85f, 0.85f, 0.85f)));
        draw_led_unit(vk, sc, led_m, 0.22f + bulb_pop * 1.15f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.68f, 0.12f));

        Vec3 tracked_marble = v3(0, 0, 0);
        for (int i = 0; i < 12; i++) {
            float base_x = -2.42f + i * 0.44f;
            float dist_to_wave = fabsf(base_x - wave_x);
            float nudge = (wave_vis > 0.01f && dist_to_wave < 0.7f) ? (1.0f - dist_to_wave / 0.7f) * 0.07f : 0.0f;
            float mx = base_x + fmodf(lt * 0.035f, 0.22f) + nudge;
            if (i == 5) {
                sc_draw_electron_colored(vk, sc, gm, v3(mx, 0, 0), 1.48f, v3(1.0f, 0.76f, 0.80f), v3(0.98f, 0.28f, 0.42f), 1.0f);
                tracked_marble = m4_mul_point(gm, v3(mx, 0, 0));
            } else {
                sc_draw_electron(vk, sc, gm, v3(mx, 0, 0), 1.38f, 0.85f);
            }
        }

        if (wave_vis > 0.01f) {
            PbrPush pw = sc_make_pbr(m4_mul(gm, m4_trs(v3(wave_x, 0, 0), v3(0, PI_F * 0.5f, 0), v3(0.56f, 0.56f, 0.56f))),
                                     v4(1.0f, 0.86f, 0.28f, wave_vis * 0.92f), v4(1.0f, 0.75f, 0.15f, 3.0f), 0.2f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pw, 1);
        }

        PbrPush pglass = sc_make_pbr(m4_mul(gm, m4_rot_z(PI_F * 0.5f)),
                                     v4(0.84f, 0.94f, 1.0f, 0.16f), v4(0.22f, 0.74f, 0.97f, 0.08f), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_glass_tube, &pglass, 1);

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.65f, 0.45f, 0)), 80.0f, -185.0f, "Push Zips at ~Light Speed", THEME_GOLD, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, tracked_marble, -10.0f, 180.0f, "1 Electron Creeps ~0.1 mm/s", THEME_CORAL, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.98f, 1.0f, 0)), -110.0f, -155.0f, "Instant Light!", THEME_GREEN, call_op);
    }

    // =======================================================================
    // 2. SC_INSIDE_BATTERY: Cutaway Chemical Pump (Fixed Callout + Embossed +/-!)
    // =======================================================================
    else if (sid == SC_INSIDE_BATTERY) {
        Mat4 gm = m4_trs(v3(-0.35f, 0.65f, 0.0f), v3(0.10f, lerpf(-0.18f, 0.20f, u), 0.0f), v3(0.84f, 0.84f, 0.84f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);

        float sw_t = beat_dur * 0.62f;
        float rem_t = fmaxf(beat_dur - sw_t, 1.0f);
        int recharging = (lt >= sw_t);
        float charge_lvl = !recharging ? lerpf(0.95f, 0.14f, clampf(lt / sw_t, 0.0f, 1.0f))
                                       : lerpf(0.14f, 0.98f, clampf((lt - sw_t) / (rem_t * 0.85f), 0.0f, 1.0f));

        Mat4 bm = m4_mul(gm, m4_translate(v3(-0.55f, 0.0f, 0.0f)));
        // Sleek metallic obsidian back shell + brushed copper-gold top band (matches Hero Battery!)
        PbrPush psh = sc_make_pbr(bm, v4(0.08f, 0.11f, 0.18f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.62f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_cut_back, &psh, 0);

        PbrPush ptcap = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 0), v3(0, 0, 0), v3(1.06f, 0.20f, 1.06f))),
                                    v4(0.86f, 0.58f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.86f, 0, 0);
        PbrPush pnub  = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.76f, 0), v3(0, 0, 0), v3(0.42f, 0.24f, 0.42f))),
                                    v4(0.88f, 0.92f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0, 0);
        PbrPush pbcap = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -1.54f, 0), v3(0, 0, 0), v3(1.06f, 0.18f, 1.06f))),
                                    v4(0.84f, 0.90f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ptcap, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pnub, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pbcap, 0);

        // Embossed 3D '+' on top cap & '-' on bottom anode so polarity is unmistakable!
        PbrPush p_ph = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 1.08f), v3(0, 0, 0), v3(0.28f, 0.075f, 0.05f))),
                                   v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.8f), 0.2f, 0.1f, 0, 0);
        PbrPush p_pv = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 1.08f), v3(0, 0, 0), v3(0.075f, 0.28f, 0.05f))),
                                   v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.8f), 0.2f, 0.1f, 0, 0);
        PbrPush p_mn = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -1.54f, 1.08f), v3(0, 0, 0), v3(0.30f, 0.075f, 0.05f))),
                                   v4(0.22f, 0.74f, 0.97f, 1), v4(0.22f, 0.74f, 0.97f, 1.4f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &p_ph, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &p_pv, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &p_mn, 0);

        // Inside Chambers: Top Coral Cathode (+), Middle Separator Membrane, Bottom Cyan Anode (-)
        PbrPush pcath = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0.76f, -0.15f), v3(0, 0, 0), v3(0.72f, 1.06f, 0.72f))),
                                    v4(0.88f, 0.30f, 0.38f, 0.88f), v4(0.88f, 0.20f, 0.32f, 0.35f + 0.5f * charge_lvl), 0.32f, 0.35f, 0, 0);
        PbrPush panod = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -0.76f, -0.15f), v3(0, 0, 0), v3(0.72f, 1.06f, 0.72f))),
                                    v4(0.14f, 0.48f, 0.72f, 0.88f), v4(0.15f, 0.65f, 0.96f, 0.35f + 0.6f * charge_lvl), 0.32f, 0.35f, 0, 0);
        PbrPush psep = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0.0f, 0.0f), v3(0, 0, 0), v3(0.95f, 0.14f, 0.95f))),
                                   v4(0.98f, 0.80f, 0.25f, 0.92f), v4(0.98f, 0.72f, 0.15f, 0.75f), 0.25f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcath, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &panod, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psep, 0);

        // Chemical charge level pillar bar on the left side of the battery
        float bar_h = 2.4f * charge_lvl;
        Vec3 bar_col = recharging ? v3(0.28f, 0.92f, 0.52f) : (charge_lvl > 0.35f ? v3(0.22f, 0.78f, 0.98f) : v3(0.98f, 0.36f, 0.36f));
        PbrPush pbg = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.38f, 0.0f, 0), v3(0, 0, 0), v3(0.22f, 2.52f, 0.16f))),
                                  v4(0.10f, 0.14f, 0.22f, 0.85f), v4(0, 0, 0, 0), 0.4f, 0.3f, 0, 0);
        PbrPush pbf = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.38f, -1.20f + bar_h * 0.5f, 0.05f), v3(0, 0, 0), v3(0.16f, bar_h, 0.14f))),
                                  v4(bar_col.x, bar_col.y, bar_col.z, 1.0f), v4(bar_col.x, bar_col.y, bar_col.z, 1.4f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pbg, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pbf, 0);

        // External loop right side: glowing load bulb (discharging) or green charger (recharging)
        Mat4 led_m = m4_mul(gm, m4_trs(v3(2.22f, 0.08f, 0.12f), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        if (!recharging)
            draw_led_unit(vk, sc, led_m, 0.25f + charge_lvl * 0.85f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.72f, 0.16f));
        else
            draw_led_unit(vk, sc, led_m, 0.95f, v3(0.84f, 1.0f, 0.88f), v3(0.22f, 0.92f, 0.48f));

        float dir = recharging ? -1.0f : 1.0f;
        float dist = fmodf(lt * 0.14f * dir + 10.0f, 1.0f);
        for (int i = 0; i < 18; i++) {
            float uu = fmodf((float)i / 18.0f + dist, 1.0f);
            Vec3 p = catmull_rom_eval(sc->ext_batt_loop, 10, uu, 0);
            if (recharging)
                sc_draw_electron_colored(vk, sc, gm, p, 0.86f, v3(0.82f, 1.0f, 0.88f), v3(0.20f, 0.92f, 0.48f), 0.95f);
            else
                sc_draw_electron(vk, sc, gm, p, 0.86f, 0.5f + 0.5f * charge_lvl);
        }

        for (int i = 0; i < 8; i++) {
            float iy = fmodf(((float)i / 8.0f) + lt * (recharging ? 0.35f : -0.35f) + 10.0f, 1.0f);
            float y = lerpf(-1.15f, 1.15f, iy);
            float x = sinf(i * 2.3f + t * 1.5f) * 0.45f;
            sc_draw_electron_colored(vk, sc, bm, v3(x, y, 0.48f), 0.62f, v3(1.0f, 0.92f, 0.65f), v3(0.98f, 0.68f, 0.12f), 0.85f);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_ext_wire, &pw, 1);
        PbrPush pgl = sc_make_pbr(bm, v4(0.88f, 0.96f, 1.0f, 0.15f), v4(0, 0, 0, 0), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_cut_glass, &pgl, 1);

        // FIXED Callouts: point directly at Battery Cathode, Anode/Chemical Pump, and Charger!
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0, 1.05f, 0.7f)), 110.0f, -185.0f, "Cathode (+)", THEME_CORAL, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0, -0.78f, 0.82f)), 195.0f, 155.0f, "Anode (−) · Chemical Pump", THEME_CYAN, call_op);
        if (recharging)
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.22f, 0.45f, 0.1f)), -90.0f, -150.0f, "Charger Reverses Flow!", THEME_GREEN, call_op);
        else
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(-1.38f, 0.2f, 0.1f)), 105.0f, -75.0f, "Stored Chemical Energy", THEME_GOLD, call_op);
    }

    // =======================================================================
    // 3. SC_CONV_VS_ELECTRON: Sleeker Gold Arrows (No Bulb Clipping!)
    // =======================================================================
    else if (sid == SC_CONV_VS_ELECTRON) {
        Mat4 gm = m4_trs(v3(-0.28f, 0.72f, 0.0f), v3(0.10f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        Mat4 batt_m = m4_mul(gm, m4_translate(v3(-1.72f, -0.35f, 0.0f)));
        Mat4 bulb_m = m4_mul(gm, m4_translate(v3( 1.48f, -0.55f, 0.0f)));
        sc_draw_battery(vk, sc, batt_m, 1.0f, t);
        sc_draw_bulb_opaque(vk, sc, bulb_m, 0.92f, t, 0);

        float dist_e = fmodf(lt * 0.11f, 1.0f);
        for (int i = 0; i < 24; i++) {
            float uu = fmodf((float)i / 24.0f + dist_e, 1.0f);
            Vec3 p = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.88f, 0.95f);
        }

        // Sleeker Gold Arrows (0.68x) — skip inside battery AND skip inside glass bulb!
        float dist_c = fmodf(10.0f - lt * 0.11f, 1.0f);
        for (int i = 0; i < 12; i++) {
            float uu = fmodf((float)i / 12.0f + dist_c, 1.0f);
            float uu2 = fmodf(uu - 0.02f + 1.0f, 1.0f);
            Vec3 p1 = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1);
            Vec3 p2 = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu2, 1);
            if (p1.x < -1.30f && p1.y > -1.45f && p1.y < 1.00f) continue;
            if (p1.x >  0.80f && p1.x <  2.18f && p1.y > -1.35f && p1.y < 1.35f) continue;
            float ang = atan2f(p2.y - p1.y, p2.x - p1.x) - PI_F * 0.5f;
            PbrPush pa = sc_make_pbr(m4_mul(gm, m4_trs(v3(p1.x, p1.y, 0.34f), v3(0, 0, ang), v3(0.68f, 0.68f, 0.68f))),
                                     v4(1.0f, 0.78f, 0.18f, 0.95f), v4(1.0f, 0.68f, 0.10f, 1.6f), 0.25f, 0.3f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &pa, 0);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.30f), v4(0.23f, 0.11f, 0.05f, 0.30f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, 0.92f, t, 0.0f);

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.1f, 2.02f, 0.34f)), 10.0f, -105.0f, "Diagrams Draw + → − (Gold)", THEME_GOLD, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.15f, -2.08f, 0.0f)), 10.0f, -95.0f, "Real Electrons Flow − → + (Cyan)", THEME_CYAN, call_op);
    }

    // =======================================================================
    // 4. SC_OHMS_LAW: Connected 2nd Battery + Pinched-Narrow Resistor Throat!
    // =======================================================================
    else if (sid == SC_OHMS_LAW) {
        Mat4 gm = m4_trs(v3(-0.15f, 0.42f, 0.0f), v3(0.08f, lerpf(-0.12f, 0.12f, u), 0.0f), v3(0.84f, 0.84f, 0.84f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float p_volt = smoothstepf(4.2f, 5.2f, lt);
        float p_res  = smoothstepf(9.2f, 10.2f, lt);
        float volts = lerpf(3.0f, 6.0f, p_volt);
        float ohms  = lerpf(1.0f, 2.0f, p_res);
        float amps  = volts / ohms;

        static char fbuf[96], vbuf[24], abuf[24], rbuf[24];
        snprintf(fbuf, sizeof(fbuf), "I = V / R   →   %.1fV / %.1fΩ = %.1fA", volts, ohms, amps);
        snprintf(vbuf, sizeof(vbuf), "%.1f V", volts);
        snprintf(abuf, sizeof(abuf), "%.1f A", amps);
        snprintf(rbuf, sizeof(rbuf), "%.1f Ω", ohms);
        st->meter.enabled = 1;
        st->meter.opacity = smoothstepf(0.25f, 0.75f, lt) * fade_out;
        st->meter.formula_text = fbuf;
        st->meter.v_label = vbuf; st->meter.v_frac = volts / 6.0f;
        st->meter.a_label = abuf; st->meter.a_frac = amps / 6.0f;
        st->meter.r_label = rbuf; st->meter.r_frac = ohms / 2.0f;
        st->meter.r_title = "OHMS";

        // Left: Battery 1 + Battery 2 WIRED IN SERIES (Copper jumper bar + bottom lead!)
        Mat4 b1 = m4_mul(gm, m4_trs(v3(-1.75f, -0.35f, 0), v3(0, 0, 0), v3(0.82f, 0.82f, 0.82f)));
        sc_draw_battery(vk, sc, b1, 1.0f, t);
        if (p_volt > 0.01f) {
            float drop_y = lerpf(2.8f, -0.35f, ease_out_cubic(p_volt));
            Mat4 b2 = m4_mul(gm, m4_trs(v3(-2.72f, drop_y, 0), v3(0, 0, 0), v3(0.82f, 0.82f, 0.82f)));
            sc_draw_battery(vk, sc, b2, p_volt, t * 1.4f);
            // Series copper jumper bar linking Cell 2 (+) to Cell 1 (-) + bottom copper bus bar!
            if (p_volt > 0.75f) {
                float jop = smoothstepf(0.75f, 1.0f, p_volt);
                PbrPush pj = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.23f, -0.35f, -0.30f), v3(0, 0, -0.45f), v3(0.065f, 2.25f * jop, 0.065f))),
                                         v4(0.88f, 0.50f, 0.26f, 1.0f), v4(0.35f, 0.16f, 0.06f, 0.4f), 0.22f, 0.88f, 0, 0);
                PbrPush pbot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.23f, -1.60f, 0.0f), v3(0, 0, PI_F * 0.5f), v3(0.075f, 1.08f * jop, 0.075f))),
                                           v4(0.88f, 0.50f, 0.26f, 1.0f), v4(0.35f, 0.16f, 0.06f, 0.4f), 0.22f, 0.88f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pj, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pbot, 0);
            }
        }

        // FIXED Resistor: hourglass pipe whose center throat PINCHES NARROWER when Ohms double (matches Beat 8!)
        float throat_r = lerpf(0.24f, 0.095f, p_res);
        // Two wide copper end collars + narrowed glowing ceramic center throat + external red squeeze rings!
        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pend = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f + s_i * 0.62f, -2.06f, 0), v3(0, 0, PI_F * 0.5f), v3(0.26f, 0.28f, 0.26f))),
                                       v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pend, 0);
        }
        PbrPush pthr = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -2.06f, 0), v3(0, 0, PI_F * 0.5f), v3(throat_r, 1.05f, throat_r))),
                                   v4(0.78f, 0.54f, 0.36f, 1.0f), v4(1.0f, 0.22f, 0.03f, 0.30f + p_res * 3.4f), 0.34f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pthr, 0);
        // Glowing coral clamp arrows squeezing inward from above & below as R doubles!
        if (p_res > 0.05f) {
            float sq = lerpf(0.75f, 0.36f, p_res);
            PbrPush ctop = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -2.06f + sq, 0.12f), v3(0, 0, PI_F), v3(0.75f, 0.75f, 0.75f))),
                                       v4(0.98f, 0.32f, 0.42f, 1), v4(0.98f, 0.22f, 0.32f, 1.8f), 0.25f, 0.2f, 0, 0);
            PbrPush cbot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, -2.06f - sq, 0.12f), v3(0, 0, 0), v3(0.75f, 0.75f, 0.75f))),
                                       v4(0.98f, 0.32f, 0.42f, 1), v4(0.98f, 0.22f, 0.32f, 1.8f), 0.25f, 0.2f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &ctop, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &cbot, 0);
        }

        float bheat = clampf(amps / 5.2f, 0.35f, 1.22f);
        Mat4 bulb_m = m4_mul(gm, m4_translate(v3(1.48f, -0.55f, 0.0f)));
        sc_draw_bulb_opaque(vk, sc, bulb_m, bheat, t, 0);

        float dist = 0.0f;
        if (lt < 4.5f) dist = lt * 0.11f;
        else if (lt < 9.5f) dist = 4.5f * 0.11f + (lt - 4.5f) * 0.23f;
        else dist = 4.5f * 0.11f + 5.0f * 0.23f + (lt - 9.5f) * 0.11f;
        dist = fmodf(dist, 1.0f);

        for (int i = 0; i < 30; i++) {
            Vec3 p = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, fmodf((float)i / 30.0f + dist, 1.0f), 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.88f, clampf(amps / 4.5f, 0.72f, 1.0f));
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, bheat, t, 0.0f);

        if (lt >= 4.5f && lt < 9.5f)
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.3f, 0.75f, 0)), 145.0f, -100.0f, "2× Volts (Series) → 2× Current!", THEME_GOLD, call_op);
        else if (lt >= 9.5f)
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.15f, -1.65f, 0)), 10.0f, -105.0f, "Narrower Choke (2× Ω) → ½ Current!", THEME_CORAL, call_op);
    }

    // =======================================================================
    // 5. SC_WATTS_POWER: 8W Cool LED (Top) vs 1,500W Fiery Heater Coil (Bottom)
    // =======================================================================
    else if (sid == SC_WATTS_POWER) {
        Mat4 gm = m4_trs(v3(0.0f, 0.28f, 0.0f), v3(0.08f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(0.88f, 0.88f, 0.88f));

        int focus_heater = (lt >= 6.8f);
        st->meter.enabled = 1;
        st->meter.opacity = smoothstepf(0.25f, 0.75f, lt) * fade_out;
        st->meter.r_title = "WATTS";
        if (!focus_heater) {
            st->meter.formula_text = "LED Bulb:   120V × 0.07A = 8 Watts";
            st->meter.v_label = "120 V"; st->meter.v_frac = 0.80f;
            st->meter.a_label = "0.07 A"; st->meter.a_frac = 0.08f;
            st->meter.r_label = "8 W";   st->meter.r_frac = 0.08f;
        } else {
            st->meter.formula_text = "Space Heater:   120V × 12.5A = 1,500 Watts!";
            st->meter.v_label = "120 V"; st->meter.v_frac = 0.80f;
            st->meter.a_label = "12.5 A"; st->meter.a_frac = 0.96f;
            st->meter.r_label = "1500 W"; st->meter.r_frac = 0.98f;
        }

        PbrPush pdiv = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.05f, 0), v3(0, 0, 0), v3(5.4f, 0.03f, 0.02f))),
                                   v4(0.28f, 0.36f, 0.50f, 0.75f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &pdiv, 1);

        Mat4 top_m = m4_mul(gm, m4_translate(v3(0.0f, 1.25f, 0.0f)));
        PbrPush ptw = sc_make_pbr(m4_mul(top_m, m4_trs(v3(0, -0.35f, 0), v3(0, 0, PI_F * 0.5f), v3(0.06f, 4.8f, 0.06f))),
                                  v4(0.83f, 0.44f, 0.22f, 0.45f), v4(0, 0, 0, 0), 0.24f, 0.80f, 0, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ptw, 1);
        for (int i = 0; i < 6; i++) {
            float x = lerpf(-2.2f, 2.2f, fmodf((float)i / 6.0f + lt * 0.14f, 1.0f));
            sc_draw_electron(vk, sc, top_m, v3(x, -0.35f, 0), 0.75f, 0.82f);
        }
        draw_led_unit(vk, sc, m4_mul(top_m, m4_trs(v3(0, 0.22f, 0), v3(0, 0, 0), v3(1.05f, 1.05f, 1.05f))),
                      0.85f, v3(0.90f, 0.98f, 1.0f), v3(0.24f, 0.80f, 1.0f));

        Mat4 bot_m = m4_mul(gm, m4_translate(v3(0.0f, -1.18f, 0.0f)));
        float hp = 0.88f + 0.12f * sinf(t * 9.0f);
        PbrPush phc = sc_make_pbr(bot_m, v4(1.0f, 0.42f, 0.10f, 1.0f), v4(1.0f, 0.28f, 0.04f, 4.6f * hp), 0.28f, 0.55f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_heater_coil, &phc, 0);
        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pp = sc_make_pbr(m4_mul(bot_m, m4_trs(v3(s_i * 1.95f, 0, 0), v3(0, 0, 0), v3(0.28f, 1.05f, 0.42f))),
                                     v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pp, 0);
        }
        for (int i = 0; i < 26; i++) {
            float uu = fmodf((float)i / 26.0f + lt * 0.62f, 1.0f);
            Vec3 p = catmull_rom_eval(sc->ext_heater_pts, 48, uu, 0);
            sc_draw_electron_colored(vk, sc, bot_m, p, 0.72f, v3(1.0f, 0.94f, 0.72f), v3(1.0f, 0.48f, 0.08f), 0.92f);
        }
        for (int k = -1; k <= 1; k++) {
            Vec3 gw = m4_mul_point(bot_m, v3(k * 0.9f, 0, 0.25f));
            GlowPush hg = { .centerAndSize = v4(gw.x, gw.y, gw.z, 1.65f * hp),
                            .colorInner = v4(1.0f, 0.78f, 0.35f, 0.48f * hp),
                            .colorOuter = v4(0.98f, 0.20f, 0.03f, 0.0f) };
            vk_engine_draw_glow(vk, &hg);
        }

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(top_m, v3(0.45f, 0.45f, 0)), 140.0f, -65.0f, "8W LED · Tiny Current", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bot_m, v3(0.0f, -0.55f, 0)), 0.0f, 105.0f, "1,500W Heater · Massive Current!", THEME_CORAL, call_op);
    }

    // =======================================================================
    // 6. SC_FUSE: Glass-Tube Cartridge Fuse Snaps Safely During Surge!
    // =======================================================================
    else if (sid == SC_FUSE) {
        Mat4 gm = m4_trs(v3(-0.24f, 0.74f, 0.0f), v3(0.09f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        int surge_on = (lt >= 4.2f);
        int snapped  = (lt >= 7.2f);
        float surge_heat = (!snapped && surge_on) ? smoothstepf(4.2f, 7.1f, lt) : 0.0f;
        float snap_t = snapped ? clampf((lt - 7.2f) / 0.55f, 0.0f, 1.0f) : 0.0f;
        float alive = snapped ? 0.0f : 1.0f;

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-1.72f, -0.35f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));
        Mat4 bulb_m = m4_mul(gm, m4_trs(v3( 1.48f, -0.55f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));
        sc_draw_battery(vk, sc, batt_m, alive, t * (surge_on && !snapped ? 2.5f : 1.0f));
        sc_draw_bulb_opaque(vk, sc, bulb_m, snapped ? 0.0f : (0.85f + surge_heat * 0.4f), t, 0);

        Mat4 fm = m4_mul(gm, m4_translate(v3(0.0f, 2.02f, 0.0f)));
        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pcap = sc_make_pbr(m4_mul(fm, m4_trs(v3(s_i * 0.85f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.32f, 0.42f, 0.32f))),
                                       v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcap, 0);
        }
        if (!snapped) {
            Vec3 fcol = v3_lerp(v3(0.85f, 0.88f, 0.94f), v3(1.0f, 0.95f, 0.78f), surge_heat);
            PbrPush pfw = sc_make_pbr(m4_mul(fm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.045f, 1.45f, 0.045f))),
                                      v4(fcol.x, fcol.y, fcol.z, 1.0f), v4(1.0f, 0.36f, 0.06f, surge_heat * 6.5f), 0.22f, 0.85f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pfw, 0);
        } else {
            float gap = lerpf(0.05f, 0.32f, ease_out_cubic(snap_t));
            float cool = 1.0f - snap_t;
            PbrPush psl = sc_make_pbr(m4_mul(fm, m4_trs(v3(-0.42f - gap * 0.5f, 0.04f * snap_t, 0), v3(0, 0, PI_F * 0.5f + 0.12f * snap_t), v3(0.045f, 0.52f, 0.045f))),
                                      v4(0.55f, 0.58f, 0.64f, 1.0f), v4(1.0f, 0.30f, 0.05f, cool * 4.0f), 0.35f, 0.75f, 0, 0);
            PbrPush psr = sc_make_pbr(m4_mul(fm, m4_trs(v3( 0.42f + gap * 0.5f, -0.04f * snap_t, 0), v3(0, 0, PI_F * 0.5f - 0.12f * snap_t), v3(0.045f, 0.52f, 0.045f))),
                                      v4(0.55f, 0.58f, 0.64f, 1.0f), v4(1.0f, 0.30f, 0.05f, cool * 4.0f), 0.35f, 0.75f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psl, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psr, 0);
        }

        float dist = 0.0f;
        if (lt < 4.2f) dist = lt * 0.11f;
        else if (lt < 7.2f) dist = 4.2f * 0.11f + (lt - 4.2f) * 0.42f;
        else dist = 4.2f * 0.11f + 3.0f * 0.42f;
        dist = fmodf(dist, 1.0f);

        for (int i = 0; i < 30; i++) {
            Vec3 p = catmull_rom_eval(sc->sw_loop, 16, fmodf((float)i / 30.0f + dist, 1.0f), 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue;
            if (snapped && p.y > 1.78f && p.x > -0.75f && p.x < 0.75f) continue;
            if (surge_on && !snapped)
                sc_draw_electron_colored(vk, sc, gm, p, 0.90f, v3(1.0f, 0.88f, 0.75f), v3(1.0f, 0.35f, 0.15f), 1.0f);
            else
                sc_draw_electron(vk, sc, gm, p, 0.88f, snapped ? 0.58f : 0.95f);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sw_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_sw_up_l, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_sw_up_r, &pw, 1);

        PbrPush pfgl = sc_make_pbr(m4_mul(fm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.76f, 0.28f, 0.76f))),
                                   v4(0.90f, 0.96f, 1.0f, 0.22f), v4(1.0f, 0.45f, 0.10f, surge_heat * 0.5f), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_glass_tube, &pfgl, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, snapped ? 0.0f : (0.85f + surge_heat * 0.4f), t, 0.0f);

        if (snapped && snap_t < 0.95f) {
            Vec3 fw = m4_mul_point(fm, v3(0, 0, 0.2f));
            GlowPush gf = { .centerAndSize = v4(fw.x, fw.y, fw.z, lerpf(0.5f, 2.1f, snap_t)),
                            .colorInner = v4(1.0f, 0.96f, 0.85f, 1.0f - snap_t),
                            .colorOuter = v4(1.0f, 0.35f, 0.08f, 0.0f) };
            vk_engine_draw_glow(vk, &gf);
        }

        Vec3 fw = m4_mul_point(fm, v3(0, 0.35f, 0));
        if (!surge_on)
            sc_add_callout(st, vp, vk->width, vk->height, fw, 0.0f, -105.0f, "Thin Safety Fuse Wire", THEME_CYAN, call_op);
        else if (!snapped)
            sc_add_callout(st, vp, vk->width, vk->height, fw, 0.0f, -105.0f, "Surge! Fuse Heats Up First...", THEME_CORAL, call_op);
        else
            sc_add_callout(st, vp, vk->width, vk->height, fw, 0.0f, -105.0f, "Fuse Snaps → House Wires Saved!", THEME_GREEN, call_op);
    }

    // =======================================================================
    // 7. SC_CAPACITOR: Electrically Accurate Cross-Plate Topology + 2 Switches!
    //    Battery (+) -> Switch 1 -> Left (+) Plate | Battery (-) -> Right (-) Plate
    //    Left (+) Plate -> Switch 2 -> LED Top     | Right (-) Plate -> LED Bottom
    // =======================================================================
    else if (sid == SC_CAPACITOR) {
        Mat4 gm = m4_trs(v3(0.0f, 0.68f, 0.0f), v3(0.10f, lerpf(-0.16f, 0.16f, u), 0.0f), v3(0.90f, 0.90f, 0.90f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float charge = 0.0f, led_flash = 0.0f;
        if (lt < 5.8f) charge = smoothstepf(0.4f, 5.2f, lt);
        else if (lt < 8.0f) charge = 1.0f;
        else {
            float dt_d = lt - 8.0f;
            charge = expf(-dt_d * 0.65f);
            led_flash = expf(-dt_d * 0.52f) * 1.35f;
        }
        int sw1_closed = (lt < 5.8f);
        int sw2_closed = (lt >= 8.0f);

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-2.05f, -0.05f, 0), v3(0, 0, 0), v3(0.75f, 0.75f, 0.75f)));
        sc_draw_battery(vk, sc, batt_m, sw1_closed ? 1.0f : 0.0f, t);

        // Two Parallel Aluminum Plates: Left (+) Plate (-0.38) & Right (-) Plate (+0.38)
        PbrPush ppl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.38f, 0, 0), v3(0, 0, 0), v3(0.16f, 2.05f, 1.55f))),
                                  v4(0.84f, 0.88f, 0.95f, 1.0f), v4(0.98f, 0.34f, 0.44f, charge * 1.15f), 0.22f, 0.88f, 0, 0);
        PbrPush ppr = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.38f, 0, 0), v3(0, 0, 0), v3(0.16f, 2.05f, 1.55f))),
                                  v4(0.84f, 0.88f, 0.95f, 1.0f), v4(0.18f, 0.74f, 0.98f, charge * 1.25f), 0.22f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ppl, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ppr, 0);

        int n_chg = (int)roundf(charge * 6.0f);
        for (int i = 0; i < n_chg; i++) {
            float cy = lerpf(-0.78f, 0.78f, (float)i / 5.0f);
            sc_draw_electron_colored(vk, sc, gm, v3(-0.24f, cy, 0.45f), 0.65f, v3(1.0f, 0.78f, 0.82f), v3(0.98f, 0.28f, 0.42f), 0.88f);
            sc_draw_electron(vk, sc, gm, v3( 0.24f, cy, 0.45f), 0.65f, 0.92f);
        }

        // Visible 3D Switch Blades on Top Left (SW1: Charge) & Top Right (SW2: Discharge)!
        float sw1_ang = sw1_closed ? 0.0f : 0.72f;
        float sw2_ang = sw2_closed ? 0.0f : 0.72f;
        Mat4 p1 = m4_mul(gm, m4_mul(m4_translate(v3(-1.52f, 1.88f, 0.05f)), m4_rot_z(sw1_ang)));
        Mat4 p2 = m4_mul(gm, m4_mul(m4_translate(v3( 0.58f, 1.88f, 0.05f)), m4_rot_z(sw2_ang)));
        Vec3 c1 = sw1_closed ? v3(0.28f, 0.94f, 0.52f) : v3(0.98f, 0.34f, 0.42f);
        Vec3 c2 = sw2_closed ? v3(0.28f, 0.94f, 0.52f) : v3(0.98f, 0.34f, 0.42f);
        PbrPush ps1 = sc_make_pbr(m4_mul(p1, m4_trs(v3(0.32f, 0, 0), v3(0, 0, 0), v3(0.68f, 0.12f, 0.14f))),
                                  v4(c1.x, c1.y, c1.z, 1), v4(c1.x, c1.y, c1.z, 1.2f), 0.25f, 0.5f, 0, 0);
        PbrPush ps2 = sc_make_pbr(m4_mul(p2, m4_trs(v3(0.32f, 0, 0), v3(0, 0, 0), v3(0.68f, 0.12f, 0.14f))),
                                  v4(c2.x, c2.y, c2.z, 1), v4(c2.x, c2.y, c2.z, 1.2f), 0.25f, 0.5f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ps1, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ps2, 0);

        PbrPush pdiel = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(0.54f, 1.92f, 1.38f))),
                                    v4(0.45f, 0.82f, 1.0f, 0.14f + 0.14f * charge), v4(0.22f, 0.74f, 0.97f, charge * 0.45f), 0.12f, 0.05f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pdiel, 1);

        Mat4 led_m = m4_mul(gm, m4_trs(v3(1.95f, -0.05f, 0), v3(0, 0, 0), v3(1.15f, 1.15f, 1.15f)));
        draw_led_unit(vk, sc, led_m, led_flash, v3(1.0f, 0.98f, 0.88f), v3(1.0f, 0.78f, 0.18f));

        // Accurate electron movement:
        // Phase 1 (Charging): electrons pushed from Battery (-) along bottom rail ONTO Right (-) plate,
        //                     and pulled OFF Left (+) plate along top rail back into Battery (+)!
        if (sw1_closed) {
            for (int i = 0; i < 6; i++) {
                float u_bot = fmodf((float)i / 6.0f + lt * 0.26f, 1.0f);
                float u_top = fmodf(10.0f + (float)i / 6.0f - lt * 0.26f, 1.0f);
                sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->ext_cap_chg_bot, 5, u_bot, 0), 0.78f, 0.92f);
                sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->ext_cap_chg_top, 5, u_top, 0), 0.78f, 0.92f);
            }
        }
        // Phase 3 (Discharging): electrons rush OUT of Right (-) plate through bottom rail -> UP LED -> top rail -> Left (+) plate!
        else if (sw2_closed && charge > 0.06f) {
            for (int i = 0; i < 6; i++) {
                float u_bot = fmodf((float)i / 6.0f + (lt - 8.0f) * 0.50f, 1.0f);
                float u_top = fmodf(10.0f + (float)i / 6.0f - (lt - 8.0f) * 0.50f, 1.0f);
                sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->ext_cap_dis_bot, 5, u_bot, 0), 0.82f, charge);
                sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->ext_cap_dis_top, 5, u_top, 0), 0.82f, charge);
            }
        }

        PbrPush pwl = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, sw1_closed ? 0.44f : 0.16f), v4(0.23f, 0.11f, 0.05f, 0.25f), 0.18f, 0.50f, 0, 0);
        PbrPush pwr = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, sw2_closed ? 0.46f : 0.18f), v4(0.23f, 0.11f, 0.05f, 0.25f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_top_l, &pwl, 1);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_bot_l, &pwl, 1);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_top_r, &pwr, 1);
        vk_engine_draw_mesh(vk, sc->m_ext_cap_bot_r, &pwr, 1);

        if (sw1_closed)
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.15f, 0)), 0.0f, -125.0f, "Charging Across Both Plates (+ / −)", THEME_CYAN, call_op);
        else if (!sw2_closed)
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 1.15f, 0)), 0.0f, -125.0f, "Battery Disconnected · Charge Held!", THEME_GOLD, call_op);
        else
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.95f, 0.65f, 0)), -80.0f, -135.0f, "Instant Discharge Flash!", THEME_GREEN, call_op);
    }

    // =======================================================================
    // 8. SC_DIODE: Visible Flipping Battery + One-Way Valve + Both Sides Populated!
    // =======================================================================
    else if (sid == SC_DIODE) {
        Mat4 gm = m4_trs(v3(0.0f, 0.68f, 0.0f), v3(0.11f, lerpf(-0.16f, 0.16f, u), 0.0f), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.0f);

        int forward = (lt < 6.5f);
        float gate_open = forward ? smoothstepf(0.4f, 1.2f, lt) : (1.0f - smoothstepf(6.5f, 7.1f, lt));
        // Mini battery on far left visibly flips 180° at lt = 6.1..6.7s!
        float flip_ang = ease_in_out_cubic(clampf((lt - 6.1f) / 0.65f, 0.0f, 1.0f)) * PI_F;
        Mat4 mbatt = m4_mul(gm, m4_trs(v3(-2.62f, 0.0f, 0.0f), v3(0, 0, PI_F * 0.5f + flip_ang), v3(0.55f, 0.55f, 0.55f)));
        sc_draw_battery(vk, sc, mbatt, 1.0f, t);

        // Copper rails
        PbrPush pl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.45f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.22f, 1.65f, 0.22f))),
                                 v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        PbrPush pr = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.65f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.22f, 1.85f, 0.22f))),
                                 v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pl, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pr, 0);

        PbrPush pn = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.42f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.72f, 0.84f, 0.72f))),
                                 v4(0.14f, 0.48f, 0.78f, 0.85f), v4(0.14f, 0.62f, 0.96f, 0.45f), 0.28f, 0.35f, 0, 0);
        PbrPush pp = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.56f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.72f, 0.84f, 0.72f))),
                                 v4(0.78f, 0.24f, 0.36f, 0.85f), v4(0.95f, 0.24f, 0.38f, 0.45f), 0.28f, 0.35f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pn, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pp, 0);

        Vec3 gcol = forward ? v3(0.28f, 0.94f, 0.52f) : v3(0.98f, 0.28f, 0.36f);
        PbrPush pg = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.07f, gate_open * 1.48f, 0.0f), v3(0, 0, 0), v3(0.16f, 1.56f, 1.12f))),
                                 v4(gcol.x, gcol.y, gcol.z, 0.92f), v4(gcol.x, gcol.y, gcol.z, 1.8f), 0.22f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pg, 0);

        draw_led_unit(vk, sc, m4_mul(gm, m4_trs(v3(2.45f, 0.42f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f))),
                      forward ? 1.0f : 0.0f, v3(0.85f, 1.0f, 0.88f), v3(0.22f, 0.92f, 0.48f));

        for (int i = 0; i < 16; i++) {
            float cy = sinf(i * 2.1f) * 0.24f;
            float cz = cosf(i * 1.7f) * 0.20f + 0.52f;
            if (forward) {
                float x = lerpf(-2.05f, 2.30f, fmodf((float)i / 16.0f + lt * 0.36f, 1.0f));
                sc_draw_electron(vk, sc, gm, v3(x, cy, cz), 0.85f, 0.95f);
            } else {
                // Keep idle electrons on left rail (i < 6) & bouncing reverse-pushed electrons on right rail!
                if (i < 6) {
                    float lx = lerpf(-2.00f, -0.75f, (float)i / 5.0f) + sinf(t * 2.5f + i) * 0.05f;
                    sc_draw_electron(vk, sc, gm, v3(lx, cy, cz), 0.78f, 0.55f);
                } else {
                    float ph = fmodf((float)i / 10.0f + (lt - 6.5f) * 0.45f, 1.0f);
                    float x = 0.44f + fabsf(sinf(ph * PI_F)) * 1.85f;
                    sc_draw_electron_colored(vk, sc, gm, v3(x, cy, cz), 0.84f, v3(1.0f, 0.78f, 0.82f), v3(0.98f, 0.28f, 0.38f), 0.90f);
                }
            }
        }

        if (forward) {
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.07f, 2.15f, 0)), 0.0f, -90.0f, "Forward Push → Valve Opens!", THEME_GREEN, call_op);
        } else {
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.62f, -0.65f, 0)), 115.0f, 115.0f, "Battery Flips Polarity!", THEME_GOLD, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.07f, 0.85f, 0)), 25.0f, -125.0f, "Reverse Push → Blocked Shut!", THEME_CORAL, call_op);
        }
    }

    // =======================================================================
    // 9. SC_PHONE_CHARGER: 3D Emerald PCB Circuit Board + Traces + Smartphone!
    // =======================================================================
    else if (sid == SC_PHONE_CHARGER) {
        Mat4 gm = m4_trs(v3(0.0f, 0.82f, 0.0f), v3(0.10f, lerpf(-0.18f, 0.18f, u), 0.0f), v3(0.84f, 0.84f, 0.84f));

        // Stage 1 (Top y = +1.78): Wavy Gold AC Sine Wave + vertical copper input leads into PCB
        for (int i = 0; i < 20; i++) {
            float uu = (float)i / 19.0f;
            float x = lerpf(-2.15f, 2.15f, uu);
            float y = 1.78f + sinf(uu * 4.0f * PI_F - t * 4.2f) * 0.30f;
            sc_draw_electron_colored(vk, sc, gm, v3(x, y, 0.18f), 0.60f, v3(1.0f, 0.96f, 0.76f), v3(0.98f, 0.72f, 0.12f), 0.92f);
        }

        // Stage 2 (Middle y = +0.28): 3D Dark-Emerald PCB Circuit Board + Copper Traces + 4-Diode Bridge + Capacitor!
        PbrPush ppcb = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.0f, 0.28f, -0.24f), v3(0, 0, 0), v3(3.85f, 1.55f, 0.14f))),
                                   v4(0.05f, 0.24f, 0.16f, 1.0f), v4(0.02f, 0.10f, 0.07f, 0.3f), 0.42f, 0.22f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ppcb, 0);
        // Glowing copper PCB traces connecting AC input -> Bridge -> Capacitor -> USB Output!
        const struct { Vec3 pos, scl; } traces[5] = {
            {{-0.85f,  1.25f, -0.14f}, {0.07f, 0.55f, 0.04f}},
            {{ 0.10f,  0.55f, -0.14f}, {0.95f, 0.07f, 0.04f}},
            {{ 0.10f,  0.00f, -0.14f}, {0.95f, 0.07f, 0.04f}},
            {{ 0.98f, -0.62f, -0.14f}, {0.07f, 0.48f, 0.04f}},
            {{ 0.00f, -1.02f, -0.14f}, {0.09f, 0.48f, 0.06f}}, // USB charging cable entering phone!
        };
        for (int tr = 0; tr < 5; tr++) {
            PbrPush pt = sc_make_pbr(m4_mul(gm, m4_trs(traces[tr].pos, v3(0, 0, 0), traces[tr].scl)),
                                     v4(0.88f, 0.56f, 0.24f, 1.0f), v4(0.95f, 0.64f, 0.20f, 0.35f), 0.24f, 0.86f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pt, 0);
        }

        Mat4 br_m = m4_mul(gm, m4_translate(v3(-0.85f, 0.28f, 0.02f)));
        const struct { float x, y, rz; } diodes[4] = {
            {-0.38f,  0.38f,  PI_F * 0.25f}, { 0.38f,  0.38f, -PI_F * 0.25f},
            {-0.38f, -0.38f, -PI_F * 0.25f}, { 0.38f, -0.38f,  PI_F * 0.25f},
        };
        for (int d = 0; d < 4; d++) {
            float pulse = 0.5f + 0.5f * sinf(t * 4.2f + (d % 2) * PI_F);
            PbrPush pd = sc_make_pbr(m4_mul(br_m, m4_trs(v3(diodes[d].x, diodes[d].y, 0), v3(0, 0, diodes[d].rz), v3(0.62f, 0.17f, 0.22f))),
                                     v4(0.14f, 0.18f, 0.26f, 1.0f), v4(0.28f, 0.92f, 0.52f, 0.40f + 1.5f * pulse), 0.25f, 0.55f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pd, 0);
        }
        // Metallic Electrolytic Capacitor can mounted on PCB (+0.98)
        PbrPush pcap = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.98f, 0.28f, 0.10f), v3(0, 0, 0), v3(0.48f, 1.05f, 0.48f))),
                                   v4(0.10f, 0.34f, 0.66f, 1.0f), v4(0.18f, 0.72f, 0.98f, 0.55f), 0.24f, 0.72f, 0, 0);
        PbrPush ptop = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.98f, 0.82f, 0.10f), v3(0, 0, 0), v3(0.45f, 0.08f, 0.45f))),
                                   v4(0.88f, 0.92f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.16f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcap, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ptop, 0);

        // Flat Smooth Cyan DC stream emerging cleanly below PCB (y = -0.68)
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + lt * 0.24f, 1.0f);
            float x = lerpf(-1.80f, 1.80f, uu);
            sc_draw_electron(vk, sc, gm, v3(x, -0.68f, 0.16f), 0.62f, 0.96f);
        }

        // Stage 3 (Bottom y = -1.62): Sleek 3D Smartphone with Silver Aluminum Bezel + Charging Bar!
        Mat4 ph_m = m4_mul(gm, m4_translate(v3(0.0f, -1.62f, 0.0f)));
        PbrPush pfrm  = sc_make_pbr(m4_mul(ph_m, m4_trs(v3(0, 0, -0.02f), v3(0, 0, 0), v3(2.22f, 1.18f, 0.16f))),
                                    v4(0.76f, 0.82f, 0.90f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.90f, 0, 0);
        PbrPush pbody = sc_make_pbr(m4_mul(ph_m, m4_trs(v3(0, 0,  0.02f), v3(0, 0, 0), v3(2.12f, 1.08f, 0.16f))),
                                    v4(0.06f, 0.09f, 0.15f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.55f, 0, 0);
        PbrPush pscr  = sc_make_pbr(m4_mul(ph_m, m4_trs(v3(0, 0,  0.11f), v3(0, 0, 0), v3(1.88f, 0.90f, 0.02f))),
                                    v4(0.04f, 0.08f, 0.14f, 1.0f), v4(0.10f, 0.22f, 0.36f, 0.45f), 0.10f, 0.10f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pfrm, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pbody, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pscr, 0);

        float pct = clampf(0.18f + (lt / beat_dur) * 0.82f, 0.18f, 1.0f);
        float bw = 1.32f * pct;
        PbrPush pbat = sc_make_pbr(m4_mul(ph_m, m4_trs(v3(-0.66f + bw * 0.5f, 0, 0.14f), v3(0, 0, 0), v3(bw, 0.42f, 0.03f))),
                                   v4(0.28f, 0.95f, 0.56f, 1.0f), v4(0.22f, 0.92f, 0.50f, 1.8f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pbat, 0);

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, 2.08f, 0)), 0.0f, -72.0f, "1. Wavy Wall AC", THEME_GOLD, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.85f, 0.28f, 0.1f)), -115.0f, -95.0f, "2. 4 Diodes Flip Waves", THEME_GREEN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.98f, 0.28f, 0.1f)), 110.0f, -95.0f, "3. Capacitor Smooths", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, -2.18f, 0.1f)), 0.0f, 55.0f, "4. Steady 5V DC Charges Phone!", THEME_GREEN, call_op);
    }

    // =======================================================================
    // 10. SC_MOTOR: Curved Stator Pole Shoes + Embossed N/S + Commutator!
    // =======================================================================
    else if (sid == SC_MOTOR) {
        Mat4 gm = m4_trs(v3(0.0f, 0.65f, 0.0f), v3(0.16f, lerpf(-0.22f, 0.22f, u), 0.0f), v3(0.90f, 0.90f, 0.90f));
        sc_draw_floor_grid(vk, sc, gm, -2.2f);

        // Sleek C-shaped Stator Yoke + North (Red) & South (Blue) Pole Shoes with Embossed 'N' / 'S'!
        PbrPush pm_n = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.92f, 0, 0), v3(0, 0, 0), v3(0.88f, 1.78f, 1.65f))),
                                   v4(0.90f, 0.22f, 0.28f, 1.0f), v4(0.60f, 0.08f, 0.10f, 0.32f), 0.28f, 0.48f, 0, 0);
        PbrPush pm_s = sc_make_pbr(m4_mul(gm, m4_trs(v3( 1.92f, 0, 0), v3(0, 0, 0), v3(0.88f, 1.78f, 1.65f))),
                                   v4(0.18f, 0.44f, 0.92f, 1.0f), v4(0.08f, 0.22f, 0.65f, 0.32f), 0.28f, 0.48f, 0, 0);
        // Steel outer stator arch yoke bridging the back of N & S magnets!
        PbrPush pyoke = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.22f, -0.10f), v3(0, 0, 0), v3(4.72f, 0.34f, 1.55f))),
                                    v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.80f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pm_n, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pm_s, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pyoke, 0);

        draw_embossed_pole_letter(vk, sc, m4_mul(gm, m4_translate(v3(-1.92f, 0.05f, 0.86f))), 1);
        draw_embossed_pole_letter(vk, sc, m4_mul(gm, m4_translate(v3( 1.92f, 0.05f, 0.86f))), 0);

        // Copper Commutator Ring & Carbon Brushes at rear of shaft (z = -1.35)
        PbrPush pcomm = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, -1.32f), v3(PI_F * 0.5f, 0, 0), v3(0.32f, 0.36f, 0.32f))),
                                    v4(0.88f, 0.54f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcomm, 0);

        float spin_ang = lt * lt * 0.45f + lt * 1.4f;
        if (lt > 4.0f) spin_ang = 16.0f * 0.45f + 4.0f * 1.4f + (lt - 4.0f) * 5.0f;
        Mat4 rot_m = m4_mul(gm, m4_rot_z(spin_ang));

        PbrPush pax = sc_make_pbr(m4_mul(rot_m, m4_trs(v3(0, 0, 0.25f), v3(PI_F * 0.5f, 0, 0), v3(0.16f, 3.65f, 0.16f))),
                                  v4(0.84f, 0.88f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pax, 0);

        PbrPush pcoil = sc_make_pbr(rot_m, v4(0.88f, 0.48f, 0.24f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.55f), 0.22f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_motor_coil, &pcoil, 0);

        for (int i = 0; i < 8; i++) {
            float z = lerpf(-0.95f, 0.95f, fmodf((float)i / 8.0f + lt * 0.55f, 1.0f));
            sc_draw_electron(vk, sc, rot_m, v3(-0.75f, 0, z), 0.74f, 0.95f);
            sc_draw_electron(vk, sc, rot_m, v3( 0.75f, 0, -z), 0.74f, 0.95f);
        }

        Mat4 fan_m = m4_mul(rot_m, m4_translate(v3(0, 0, 1.75f)));
        PbrPush phub = sc_make_pbr(m4_mul(fan_m, m4_scale(v3(0.24f, 0.24f, 0.24f))),
                                   v4(0.88f, 0.92f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &phub, 0);
        for (int b = 0; b < 3; b++) {
            Mat4 bm = m4_mul(fan_m, m4_mul(m4_rot_z((float)b * 2.0f * PI_F / 3.0f),
                             m4_trs(v3(0, 0.65f, 0), v3(0, 0.25f, 0), v3(0.26f, 1.05f, 0.04f))));
            PbrPush pbl = sc_make_pbr(bm, v4(0.22f, 0.74f, 0.97f, 0.95f), v4(0.14f, 0.55f, 0.85f, 0.45f), 0.22f, 0.35f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pbl, 0);
        }

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.92f, 1.05f, 0)), -10.0f, -105.0f, "North Pole (N)", THEME_CORAL, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 1.92f, 1.05f, 0)),  10.0f, -105.0f, "South Pole (S)", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, -1.05f, 1.5f)), 0.0f, 115.0f, "Current Push Spins Rotor!", THEME_GOLD, call_op);
    }

    // =======================================================================
    // 11. SC_TRANSFORMER: Iron Core Ring + 4-Turn Primary -> 12-Turn Secondary!
    // =======================================================================
    else if (sid == SC_TRANSFORMER) {
        Mat4 gm = m4_trs(v3(0.0f, 0.65f, 0.0f), v3(0.12f, lerpf(-0.20f, 0.20f, u), 0.0f), v3(0.90f, 0.90f, 0.90f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        const struct { Vec3 pos, scl; } beams[4] = {
            {{-1.45f,  0.0f, 0}, {0.58f, 3.35f, 0.58f}},
            {{ 1.45f,  0.0f, 0}, {0.58f, 3.35f, 0.58f}},
            {{ 0.0f,  1.42f, 0}, {3.48f, 0.56f, 0.58f}},
            {{ 0.0f, -1.42f, 0}, {3.48f, 0.56f, 0.58f}},
        };
        float flux_p = fabsf(sinf(t * 3.2f));
        for (int b = 0; b < 4; b++) {
            PbrPush pbm = sc_make_pbr(m4_mul(gm, m4_trs(beams[b].pos, v3(0, 0, 0), beams[b].scl)),
                                      v4(0.24f, 0.28f, 0.35f, 1.0f), v4(0.98f, 0.72f, 0.15f, 0.14f + 0.26f * flux_p), 0.35f, 0.86f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pbm, 0);
        }

        PbrPush ppri = sc_make_pbr(gm, v4(0.86f, 0.48f, 0.24f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.35f), 0.22f, 0.88f, 0, 0);
        PbrPush psec = sc_make_pbr(gm, v4(0.96f, 0.66f, 0.22f, 1.0f), v4(1.0f, 0.76f, 0.18f, 0.55f), 0.22f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_tr_pri_coil, &ppri, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_tr_sec_coil, &psec, 0);

        const Vec3 core_loop[4] = { {-1.45f, -1.42f, 0.34f}, {-1.45f, 1.42f, 0.34f}, {1.45f, 1.42f, 0.34f}, {1.45f, -1.42f, 0.34f} };
        float osc = sinf(t * 3.2f) * 0.25f;
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + osc + 10.0f, 1.0f);
            Vec3 p = catmull_rom_eval(core_loop, 4, uu, 1);
            sc_draw_electron_colored(vk, sc, gm, p, 0.62f, v3(1.0f, 0.96f, 0.74f), v3(0.98f, 0.72f, 0.12f), 0.85f);
        }

        for (int i = 0; i < 8; i++) {
            float u1 = clampf(((float)i + 0.5f) / 8.0f + sinf(t * 3.2f) * 0.08f, 0.02f, 0.98f);
            Vec3 p1 = catmull_rom_eval(sc->ext_tr_pri_pts, 41, u1, 0);
            sc_draw_electron(vk, sc, gm, p1, 0.78f, 0.95f);
        }
        for (int i = 0; i < 10; i++) {
            float u2 = clampf(((float)i + 0.5f) / 10.0f - sinf(t * 3.2f) * 0.08f, 0.02f, 0.98f);
            Vec3 p2 = catmull_rom_eval(sc->ext_tr_sec_pts, 85, u2, 0);
            sc_draw_electron_colored(vk, sc, gm, p2, 0.65f, v3(1.0f, 0.98f, 0.82f), v3(1.0f, 0.72f, 0.14f), 0.95f);
        }

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.45f, 1.35f, 0)), -35.0f, -120.0f, "4 Turns (1× Volts)", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3( 1.45f, 1.35f, 0)),  35.0f, -120.0f, "12 Turns (3× Volts!)", THEME_GOLD, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, -1.42f, 0.35f)), 0.0f, 110.0f, "Magnetic Field Links Coils", THEME_GOLD, call_op);
    }

    // =======================================================================
    // 12. SC_BIRD_SAFETY: Upgraded 3D Bird (With Wings & Claws!) + Ground Safety
    // =======================================================================
    else if (sid == SC_BIRD_SAFETY) {
        Mat4 gm = m4_trs(v3(0.0f, 0.65f, 0.0f), v3(0.08f, lerpf(-0.15f, 0.15f, u), 0.0f), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);

        int show_ground = (lt >= 7.0f);

        PbrPush phv = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.52f, 0), v3(0, 0, PI_F * 0.5f), v3(0.11f, 6.2f, 0.11f))),
                                  v4(0.32f, 0.40f, 0.52f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.45f), 0.28f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &phv, 0);
        for (int i = 0; i < 16; i++) {
            float x = lerpf(-2.9f, 2.9f, fmodf((float)i / 16.0f + lt * 0.25f, 1.0f));
            sc_draw_electron(vk, sc, gm, v3(x, 0.52f, 0.14f), 0.65f, 0.90f);
        }

        float bob = sinf(t * 3.0f) * 0.03f;
        Mat4 bird_m = m4_mul(gm, m4_translate(v3(-0.35f, 0.52f, 0.0f)));
        for (int f = -1; f <= 1; f += 2) {
            PbrPush pleg = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(f * 0.22f, 0.24f, 0), v3(0, 0, 0), v3(0.055f, 0.44f, 0.055f))),
                                       v4(0.95f, 0.65f, 0.18f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.1f, 0, 0);
            // Tiny golden perch claw wrapping the cable
            PbrPush pclaw = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(f * 0.22f, 0.02f, 0), v3(0, PI_F * 0.5f, 0), v3(0.14f, 0.14f, 0.14f))),
                                        v4(0.95f, 0.65f, 0.18f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.15f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pleg, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pclaw, 0);
        }
        // Plump body + sleek folded 3D wings + round head + beak + tail + eye
        PbrPush pbd = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(0.0f, 0.74f + bob, 0), v3(0, 0, 0.25f), v3(0.66f, 0.48f, 0.46f))),
                                  v4(0.24f, 0.56f, 0.92f, 1.0f), v4(0.10f, 0.28f, 0.55f, 0.25f), 0.38f, 0.12f, 0, 0);
        PbrPush pwg = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(-0.08f, 0.78f + bob, 0.38f), v3(0.10f, 0.12f, 0.32f), v3(0.52f, 0.28f, 0.14f))),
                                  v4(0.16f, 0.40f, 0.76f, 1.0f), v4(0.08f, 0.20f, 0.42f, 0.20f), 0.38f, 0.14f, 0, 0);
        PbrPush phd = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(0.42f, 1.15f + bob, 0), v3(0, 0, 0), v3(0.36f, 0.34f, 0.34f))),
                                  v4(0.28f, 0.62f, 0.96f, 1.0f), v4(0.10f, 0.28f, 0.55f, 0.25f), 0.36f, 0.12f, 0, 0);
        PbrPush pbk = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(0.84f, 1.14f + bob, 0), v3(0, 0, -PI_F * 0.5f), v3(0.95f, 0.95f, 0.95f))),
                                  v4(0.98f, 0.72f, 0.16f, 1.0f), v4(0.85f, 0.55f, 0.08f, 0.3f), 0.30f, 0.15f, 0, 0);
        PbrPush ptl = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(-0.74f, 0.66f + bob, 0), v3(0, 0, 0.55f), v3(0.62f, 0.16f, 0.34f))),
                                  v4(0.16f, 0.38f, 0.74f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.12f, 0, 0);
        PbrPush pey = sc_make_pbr(m4_mul(bird_m, m4_trs(v3(0.55f, 1.24f + bob, 0.28f), v3(0, 0, 0), v3(0.07f, 0.07f, 0.07f))),
                                  v4(0.04f, 0.06f, 0.10f, 1.0f), v4(0, 0, 0, 0), 0.12f, 0.2f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pbd, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pwg, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &phd, 0);
        vk_engine_draw_mesh(vk, sc->m_cone, &pbk, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ptl, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere, &pey, 0);

        PbrPush pgrd = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.55f, 0), v3(0, 0, 0), v3(6.0f, 0.16f, 0.75f))),
                                   v4(0.14f, 0.38f, 0.24f, 1.0f), v4(0.20f, 0.85f, 0.45f, 0.35f), 0.45f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pgrd, 0);

        if (show_ground) {
            float g_in = ease_out_cubic(clampf((lt - 7.0f) / 0.8f, 0.0f, 1.0f));
            PbrPush pwarn = sc_make_pbr(m4_mul(gm, m4_trs(v3(1.65f, -0.52f, 0), v3(0, 0, 0), v3(0.10f, 1.95f * g_in, 0.10f))),
                                        v4(0.98f, 0.32f, 0.38f, 0.82f), v4(0.98f, 0.24f, 0.32f, 2.2f), 0.25f, 0.2f, 0, 1);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pwarn, 1);

            Mat4 om = m4_mul(gm, m4_trs(v3(-1.55f, -0.78f, 0.35f), v3(0, 0.22f, 0), v3(g_in, g_in, g_in)));
            PbrPush pface = sc_make_pbr(m4_mul(om, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(1.15f, 1.15f, 0.16f))),
                                        v4(0.88f, 0.90f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.12f, 0, 0);
            PbrPush psl1  = sc_make_pbr(m4_mul(om, m4_trs(v3(-0.24f, 0.18f, 0.10f), v3(0, 0, 0), v3(0.09f, 0.32f, 0.06f))),
                                        v4(0.08f, 0.10f, 0.14f, 1.0f), v4(0, 0, 0, 0), 0.5f, 0.2f, 0, 0);
            PbrPush psl2  = sc_make_pbr(m4_mul(om, m4_trs(v3( 0.24f, 0.18f, 0.10f), v3(0, 0, 0), v3(0.09f, 0.32f, 0.06f))),
                                        v4(0.08f, 0.10f, 0.14f, 1.0f), v4(0, 0, 0, 0), 0.5f, 0.2f, 0, 0);
            PbrPush pgrh  = sc_make_pbr(m4_mul(om, m4_trs(v3(0.0f, -0.26f, 0.10f), v3(PI_F * 0.5f, 0, 0), v3(0.14f, 0.08f, 0.14f))),
                                        v4(0.24f, 0.94f, 0.52f, 1.0f), v4(0.22f, 0.92f, 0.48f, 2.2f), 0.2f, 0.2f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pface, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &psl1, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &psl2, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pgrh, 0);

            float op2 = smoothstepf(7.4f, 8.1f, lt) * fade_out;
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.65f, -0.52f, 0)), -35.0f, -95.0f, "Touch Ground → Shock!", THEME_CORAL, op2);
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(om, v3(0, -0.26f, 0.15f)), 45.0f, 110.0f, "3rd Prong = Safe Earth Path", THEME_GREEN, op2);
        } else {
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bird_m, v3(-0.22f, 0.05f, 0)), -135.0f, 115.0f, "Left Foot: 10,000V", THEME_GREEN, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bird_m, v3( 0.22f, 0.05f, 0)),  155.0f, 115.0f, "Right Foot: 10,000V", THEME_GREEN, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bird_m, v3(0.0f, 1.35f, 0)), 0.0f, -105.0f, "0V Difference → Bird is Safe!", THEME_CYAN, call_op);
        }
    }
}
