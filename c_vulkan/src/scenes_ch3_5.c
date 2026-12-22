#include "scene.h"
#include <math.h>
#include <string.h>

int scenes_ch3_5_init(ElectricityScene *sc, VkEngine *vk) {
    MeshData m;

    // -----------------------------------------------------------------------
    // Beat 6: Resistance Bottleneck (wide pipes + inward cones + resistor throat)
    // -----------------------------------------------------------------------
    mesh_gen_cylinder(&m, 1.1f, 1.1f, 2.3f, 36, 1, PI_F * 0.45f, PI_F * 1.1f);
    sc->m_res_pipe = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // rotation.z = +PI/2 maps local +Y (topR) to -X (left) and -Y (botR) to +X (right)
    mesh_gen_cylinder(&m, 1.1f, 0.48f, 0.75f, 36, 1, PI_F * 0.45f, PI_F * 1.1f);
    sc->m_res_cone_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_cylinder(&m, 0.48f, 1.1f, 0.75f, 36, 1, PI_F * 0.45f, PI_F * 1.1f);
    sc->m_res_cone_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_cylinder(&m, 0.50f, 0.50f, 1.25f, 36, 1, PI_F * 0.45f, PI_F * 1.1f);
    sc->m_res_core = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    uint32_t rng = 555u;
    for (int i = 0; i < 32; i++) {
        sc->res_e[i].u0 = (float)i / 32.0f;
        sc->res_e[i].lane_y = (lcg_next(&rng) - 0.5f) * 1.45f;
        sc->res_e[i].lane_z = (lcg_next(&rng) - 0.5f) * 0.90f;
        sc->res_e[i].phase = lcg_next(&rng) * 2.0f * PI_F;
    }

    // -----------------------------------------------------------------------
    // Beat 7: Conductors vs Insulators
    // -----------------------------------------------------------------------
    mesh_gen_cylinder(&m, 0.95f, 0.95f, 6.2f, 36, 1, PI_F * 0.48f, PI_F * 1.04f);
    sc->m_ci_shell = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    rng = 777u;
    for (int i = 0; i < 18; i++) {
        sc->ci_free[i].u0 = (float)i / 18.0f;
        sc->ci_free[i].y = (lcg_next(&rng) - 0.5f) * 1.05f;
        sc->ci_free[i].z = 0.1f + (lcg_next(&rng) - 0.5f) * 0.45f;
        sc->ci_free[i].phase = lcg_next(&rng) * 6.0f;
    }

    // -----------------------------------------------------------------------
    // Beat 8: Switch Circuit
    // -----------------------------------------------------------------------
    const Vec3 sw_l[5] = { {-1.72f,-1.55f,0}, {-1.72f,-2.02f,0}, {0.0f,-2.04f,0}, {1.20f,-1.96f,0}, {1.24f,-1.48f,0} };
    const Vec3 sw_ul[4] = { {-1.72f,0.98f,0}, {-1.72f,1.92f,0}, {-1.25f,2.02f,0}, {-0.58f,2.02f,0} };
    const Vec3 sw_ur[6] = { {0.58f,2.02f,0}, {2.18f,2.00f,0}, {2.54f,1.52f,0}, {2.54f,-1.05f,0}, {2.30f,-1.48f,0}, {1.76f,-1.48f,0} };
    mesh_gen_tube_spline(&m, sw_l, 5, 52, 0.13f, 14, 0);  sc->m_sw_low  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, sw_ul, 4, 32, 0.13f, 14, 0); sc->m_sw_up_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, sw_ur, 6, 52, 0.13f, 14, 0); sc->m_sw_up_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 swlp[16] = {
        {-1.72f,-1.58f,0}, {-1.72f,-2.02f,0}, {0.0f,-2.04f,0}, {1.20f,-1.96f,0},
        {1.26f,-0.35f,0}, {1.48f,0.56f,0}, {1.74f,-0.35f,0}, {1.92f,-1.42f,0},
        {2.45f,-1.25f,0}, {2.54f,1.50f,0}, {2.15f,2.00f,0}, {0.58f,2.02f,0},
        {-0.58f,2.02f,0}, {-1.72f,1.88f,0}, {-1.72f,0.98f,0}, {-1.72f,-0.35f,0},
    };
    memcpy(sc->sw_loop, swlp, sizeof(swlp));

    // -----------------------------------------------------------------------
    // Beat 9: Series Circuit (2 Bulbs)
    // -----------------------------------------------------------------------
    const Vec3 s1[5] = { {-1.95f,-1.42f,0}, {-1.95f,-2.02f,0}, {0.0f,-2.04f,0}, {1.75f,-1.98f,0}, {1.85f,-1.55f,0} };
    const Vec3 s2[5] = { {2.26f,-1.55f,0}, {2.58f,-1.30f,0}, {2.58f,-0.32f,0}, {0.75f,-0.35f,0}, {0.54f,-0.35f,0} };
    const Vec3 s3[6] = { {0.10f,-0.35f,0}, {-0.35f,-0.35f,0}, {-0.65f,1.85f,0}, {-1.65f,1.92f,0}, {-1.95f,1.65f,0}, {-1.95f,0.82f,0} };
    mesh_gen_tube_spline(&m, s1, 5, 48, 0.11f, 12, 0); sc->m_ser_w1 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, s2, 5, 44, 0.11f, 12, 0); sc->m_ser_w2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, s3, 6, 48, 0.11f, 12, 0); sc->m_ser_w3 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 serlp[19] = {
        {-1.95f,-1.42f,0}, {-1.95f,-2.02f,0}, {0.0f,-2.04f,0}, {1.80f,-1.96f,0},
        {1.86f,-0.75f,0}, {2.05f,0.02f,0}, {2.24f,-0.75f,0}, {2.55f,-1.25f,0},
        {2.55f,-0.35f,0}, {0.55f,-0.35f,0}, {0.52f,0.50f,0}, {0.32f,1.22f,0},
        {0.12f,0.50f,0}, {0.08f,-0.35f,0}, {-0.42f,-0.25f,0}, {-0.65f,1.85f,0},
        {-1.85f,1.88f,0}, {-1.95f,0.82f,0}, {-1.95f,-0.35f,0},
    };
    memcpy(sc->ser_loop, serlp, sizeof(serlp));

    // -----------------------------------------------------------------------
    // Beat 10: Parallel Circuit (2 Cleanly Spaced Lanes, zero spline overshoot!)
    // -----------------------------------------------------------------------
    const Vec3 pl[5] = { {-2.02f,-1.32f,0}, {-2.02f,-1.98f,0}, {-0.32f,-1.98f,0}, {-0.32f,-0.80f,0}, {-0.32f,0.38f,0} };
    const Vec3 pr[7] = { {2.35f,-1.98f,0}, {2.35f,-0.80f,0}, {2.35f,0.38f,0}, {2.35f,2.10f,0}, {0.20f,2.18f,0}, {-2.02f,2.10f,0}, {-2.02f,0.92f,0} };
    const Vec3 pt1[2] = { {-0.32f,0.38f,0}, {0.84f,0.38f,0} };
    const Vec3 pt2[2] = { {1.26f,0.38f,0}, {2.35f,0.38f,0} };
    const Vec3 pb1[2] = { {-0.32f,-1.98f,0}, {0.84f,-1.98f,0} };
    const Vec3 pb2[2] = { {1.26f,-1.98f,0}, {2.35f,-1.98f,0} };
    mesh_gen_tube_spline(&m, pl, 5, 52, 0.11f, 12, 0);  sc->m_par_left  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, pr, 7, 68, 0.11f, 12, 0);  sc->m_par_right = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, pt1, 2, 16, 0.10f, 12, 0); sc->m_par_t1    = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, pt2, 2, 16, 0.10f, 12, 0); sc->m_par_t2    = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, pb1, 2, 16, 0.10f, 12, 0); sc->m_par_b1    = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, pb2, 2, 16, 0.10f, 12, 0); sc->m_par_b2    = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 ptop[11] = {
        {-2.02f,-1.35f,0}, {-2.02f,-1.98f,0}, {-0.32f,-1.98f,0}, {-0.32f,0.38f,0},
        {0.84f,0.38f,0}, {1.05f,1.42f,0}, {1.26f,0.38f,0}, {2.35f,0.38f,0},
        {2.35f,2.10f,0}, {-2.02f,2.10f,0}, {-2.02f,0.92f,0},
    };
    const Vec3 pbot[10] = {
        {-2.02f,-1.35f,0}, {-2.02f,-1.98f,0}, {-0.32f,-1.98f,0}, {0.84f,-1.98f,0},
        {1.05f,-0.92f,0}, {1.26f,-1.98f,0}, {2.35f,-1.98f,0}, {2.35f,2.10f,0},
        {-2.02f,2.10f,0}, {-2.02f,0.92f,0},
    };
    memcpy(sc->par_loop_top, ptop, sizeof(ptop));
    memcpy(sc->par_loop_bot, pbot, sizeof(pbot));

    // -----------------------------------------------------------------------
    // Beat 11: Short Circuit
    // -----------------------------------------------------------------------
    const Vec3 shl[4] = { {-1.75f,-1.52f,0}, {-1.75f,-2.02f,0}, {1.26f,-2.02f,0}, {1.30f,-1.48f,0} };
    const Vec3 shu[6] = { {1.80f,-1.48f,0}, {2.45f,-1.30f,0}, {2.48f,1.65f,0}, {2.10f,2.00f,0}, {-1.75f,2.00f,0}, {-1.75f,0.98f,0} };
    mesh_gen_tube_spline(&m, shl, 4, 44, 0.13f, 14, 0); sc->m_sh_low = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, shu, 6, 56, 0.13f, 14, 0); sc->m_sh_up  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 shn[10] = {
        {-1.75f,-1.52f,0}, {-1.75f,-2.02f,0}, {1.26f,-2.02f,0}, {1.32f,-0.35f,0}, {1.55f,0.52f,0},
        {1.80f,-0.35f,0}, {2.45f,-1.30f,0}, {2.48f,1.65f,0}, {-1.75f,2.00f,0}, {-1.75f,0.98f,0},
    };
    const Vec3 shs[7] = {
        {-1.75f,-1.52f,0}, {-1.75f,-2.02f,0}, {-0.22f,-2.02f,0}, {-0.22f,0.0f,0},
        {-0.22f,2.00f,0}, {-1.75f,2.00f,0}, {-1.75f,0.98f,0},
    };
    memcpy(sc->sh_loop_norm, shn, sizeof(shn));
    memcpy(sc->sh_loop_short, shs, sizeof(shs));

    // -----------------------------------------------------------------------
    // Beats 12 & 13: DC vs AC
    // -----------------------------------------------------------------------
    const Vec3 dcl[5] = { {-1.78f,-1.52f,0}, {-1.78f,-2.02f,0}, {-0.25f,-2.02f,0}, {1.24f,-2.02f,0}, {1.28f,-1.48f,0} };
    const Vec3 dcu[9] = {
        {1.78f,-1.48f,0}, {2.38f,-1.35f,0}, {2.48f,-0.15f,0}, {2.48f,1.45f,0},
        {2.08f,1.92f,0}, {0.35f,1.92f,0}, {-1.35f,1.92f,0}, {-1.78f,1.62f,0}, {-1.78f,0.96f,0}
    };
    mesh_gen_tube_spline(&m, dcl, 5, 48, 0.13f, 14, 0); sc->m_dcac_low = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, dcu, 9, 72, 0.13f, 14, 0); sc->m_dcac_up  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 dclp[10] = {
        {-1.78f,-1.52f,0}, {-1.78f,-2.02f,0}, {1.24f,-2.02f,0}, {1.30f,-0.35f,0}, {1.52f,0.54f,0},
        {1.78f,-0.35f,0}, {2.45f,-1.30f,0}, {2.48f,1.55f,0}, {-1.78f,1.92f,0}, {-1.78f,0.96f,0},
    };
    memcpy(sc->dcac_loop, dclp, sizeof(dclp));

    // -----------------------------------------------------------------------
    // Beat 14: Spinning Magnet Generator (7-turn Helical Copper Coil)
    // -----------------------------------------------------------------------
    for (int i = 0; i <= 60; i++) {
        float u = (float)i / 60.0f;
        float x = lerpf(-1.85f, 1.85f, u);
        float ang = u * 7.0f * 2.0f * PI_F;
        sc->gen_coil_pts[i] = v3(x, cosf(ang) * 1.48f, sinf(ang) * 1.48f);
    }
    mesh_gen_tube_spline(&m, sc->gen_coil_pts, 61, 160, 0.13f, 12, 0);
    sc->m_gen_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 gw1[4] = { {-1.85f,1.48f,0}, {-2.35f,1.48f,0}, {-2.35f,-2.55f,0}, {1.58f,-2.55f,0} };
    const Vec3 gw2[4] = { {1.85f,1.48f,0}, {2.35f,1.48f,0}, {2.35f,-2.55f,0}, {1.92f,-2.55f,0} };
    mesh_gen_tube_spline(&m, gw1, 4, 40, 0.09f, 10, 0); sc->m_gen_w1 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, gw2, 4, 40, 0.09f, 10, 0); sc->m_gen_w2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // -----------------------------------------------------------------------
    // Beat 15: Power Grid Diorama
    // -----------------------------------------------------------------------
    const Vec3 gpts[7] = {
        {-2.65f,-0.70f,0}, {-1.75f,0.45f,0}, {-0.65f,0.82f,0}, {0.15f,0.32f,0},
        { 0.95f,-0.10f,0}, { 1.75f,-0.42f,0}, { 2.45f,-0.58f,0},
    };
    memcpy(sc->grid_pts, gpts, sizeof(gpts));
    mesh_gen_tube_spline(&m, gpts, 7, 84, 0.045f, 10, 0);
    sc->m_grid_line = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    return 0;
}

// ---------------------------------------------------------------------------
// Dynamic Bulb / Heat PointLight Prepass for Beats 6–16
// ---------------------------------------------------------------------------
void scenes_ch3_5_prepass_light(ElectricityScene *sc, SceneId sid, float t, float lt, float beat_dur, Vec3 *out_pos, float *out_int) {
    (void)sc; (void)beat_dur;
    *out_pos = v3(1.1f, 1.0f, 0.4f);
    *out_int = 0.0f;
    switch (sid) {
        case SC_RESISTOR: // Resistance red-orange glow
            *out_pos = v3(0.0f, 0.55f, 0.6f);
            *out_int = 7.0f;
            break;
        case SC_SWITCH: { // Switch bulb (opens at 3.6s, closes at 8.2s)
            float open_amt = smoothstepf(3.5f, 4.0f, lt) * (1.0f - smoothstepf(8.0f, 8.5f, lt));
            *out_pos = v3(1.15f, 1.25f, 0.3f);
            *out_int = (1.0f - open_amt) * 18.0f;
            break;
        }
        case SC_SERIES_QUIZ: // Series bulbs (breaks after 3s quiz countdown at 6.2s!)
            *out_pos = v3(0.9f, 1.0f, 0.4f);
            *out_int = (lt < 6.2f) ? 13.0f : 0.0f;
            break;
        case SC_PARALLEL_QUIZ: // Parallel bottom bulb stays shining!
            *out_pos = v3(0.85f, -0.3f, 0.4f);
            *out_int = 18.0f;
            break;
        case SC_SHORT_CIRCUIT: // Short circuit (wire drops 3.0s, surge 3.7s)
            if (lt < 3.7f) {
                *out_pos = v3(1.3f, 1.2f, 0.3f);
                *out_int = 17.0f;
            } else {
                *out_pos = v3(-0.45f, 0.65f, 0.5f);
                *out_int = smoothstepf(3.7f, 5.5f, lt) * 16.0f;
            }
            break;
        case SC_DC:
        case SC_AC: // DC & AC glowing bulb
            *out_pos = v3(1.25f, 0.95f, 0.3f);
            *out_int = 18.0f;
            break;
        case SC_GENERATOR: // Generator bulb
            *out_pos = v3(1.75f, -0.9f, 0.4f);
            *out_int = 12.0f + 5.0f * fabsf(sinf(lt * 2.6f));
            break;
        case SC_POWER_GRID: // Home windows lit
            *out_pos = v3(2.55f, 0.1f, 0.9f);
            *out_int = smoothstepf(1.2f, 2.8f, lt) * 12.0f;
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Render Existing Ch 3-5 Scenes + Upgraded Quiz Beats & 4-Card Recap
// ---------------------------------------------------------------------------
void scenes_ch3_5_render(ElectricityScene *sc, VkEngine *vk, HudState *st, Mat4 vp, SceneId sid, float t, float lt, float beat_dur) {
    float u = ease_in_out_cubic(clampf(lt / beat_dur, 0.0f, 1.0f));
    float fade_out = (sid != SC_RECAP_4) ? (1.0f - smoothstepf(beat_dur - 0.42f, beat_dur, lt)) : 1.0f;
    float call_op = smoothstepf(0.55f, 1.20f, lt) * fade_out;

    // =======================================================================
    // SC_RESISTOR: WHAT IS RESISTANCE? (Resistor Bottleneck + Heat)
    // =======================================================================
    if (sid == SC_RESISTOR) {
        float s = lerpf(0.82f, 0.92f, ease_out_cubic(clampf(lt / 0.7f, 0.0f, 1.0f)));
        Mat4 gm = m4_trs(v3(0.0f, 0.45f, 0.0f), v3(0.15f, lerpf(-0.22f, 0.22f, u), 0.0f), v3(s, s, s));
        float hp = 0.72f + 0.22f * sinf(t * 4.2f);

        // Wide left & right copper pipes + inward funnels
        PbrPush pcop = sc_make_pbr(m4_identity(), v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        pcop.model = m4_mul(gm, m4_trs(v3(-2.45f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1, 1, 1)));
        vk_engine_draw_mesh(vk, sc->m_res_pipe, &pcop, 0);
        pcop.model = m4_mul(gm, m4_trs(v3(2.45f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1, 1, 1)));
        vk_engine_draw_mesh(vk, sc->m_res_pipe, &pcop, 0);
        pcop.model = m4_mul(gm, m4_trs(v3(-0.95f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1, 1, 1)));
        vk_engine_draw_mesh(vk, sc->m_res_cone_l, &pcop, 0);
        pcop.model = m4_mul(gm, m4_trs(v3(0.95f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1, 1, 1)));
        vk_engine_draw_mesh(vk, sc->m_res_cone_r, &pcop, 0);

        // Ceramic central resistor throat glowing warm red-orange
        PbrPush pres = sc_make_pbr(m4_mul(gm, m4_rot_z(PI_F * 0.5f)),
                                   v4(0.71f, 0.54f, 0.39f, 1.0f), v4(1.0f, 0.24f, 0.0f, 0.45f + 0.45f * hp), 0.42f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_res_core, &pres, 0);

        // 4 Classic Resistor Color Bands (Brown, Black, Red, Gold)
        const Vec3 bcols[4] = { {0.57f,0.25f,0.06f}, {0.07f,0.09f,0.15f}, {0.94f,0.26f,0.26f}, {0.98f,0.75f,0.14f} };
        for (int i = 0; i < 4; i++) {
            Mat4 bm = m4_mul(gm, m4_trs(v3(lerpf(-0.42f, 0.42f, (float)i / 3.0f), 0, 0), v3(0, PI_F * 0.5f, 0), v3(1, 1, 1)));
            PbrPush pb = sc_make_pbr(bm, v4(bcols[i].x, bcols[i].y, bcols[i].z, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.25f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_band, &pb, 0);
        }

        // 8 Dense orange resistor obstacles vibrating inside the narrow bottleneck
        for (int i = 0; i < 8; i++) {
            float bx = lerpf(-0.46f, 0.46f, (float)i / 7.0f);
            float by = (i % 2 == 0) ? 0.18f : -0.18f;
            float bz = (i % 3 == 0) ? 0.12f : -0.12f;
            float ph = i * 1.7f;
            Vec3 op = v3(bx + sinf(t * 9.0f + ph) * 0.025f, by + cosf(t * 10.2f + ph) * 0.025f, bz);
            PbrPush po = sc_make_pbr(m4_mul(gm, m4_trs(op, v3(0, 0, 0), v3(0.14f, 0.14f, 0.14f))),
                                     v4(0.98f, 0.45f, 0.09f, 1.0f), v4(0.92f, 0.34f, 0.05f, 0.85f), 0.3f, 0.2f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &po, 0);
        }

        // 32 Electrons crowding and slowing through the central bottleneck!
        for (int i = 0; i < 32; i++) {
            float uu = fmodf(sc->res_e[i].u0 + lt * 0.13f, 1.0f);
            float c = uu * 2.0f - 1.0f;
            float x = 3.5f * (c >= 0.0f ? 1.0f : -1.0f) * powf(fabsf(c), 1.45f);
            float sq = smoothstepf(0.65f, 1.35f, fabsf(x));
            float rs = lerpf(0.24f, 1.0f, sq);
            float jit = (1.0f - sq) * 0.12f;
            Vec3 ep = v3(x, sc->res_e[i].lane_y * rs + sinf(t * 12.0f + sc->res_e[i].phase) * jit,
                            sc->res_e[i].lane_z * rs + cosf(t * 11.0f + sc->res_e[i].phase) * jit);
            sc_draw_electron(vk, sc, gm, ep, 0.95f, 0.92f);
        }

        // Warm red-orange heat halo around resistor
        Vec3 hw = m4_mul_point(gm, v3(0, 0, 0));
        GlowPush hg = { .centerAndSize = v4(hw.x, hw.y, hw.z, 1.55f), .colorInner = v4(1.0f, 0.78f, 0.45f, 0.42f + 0.18f * hp), .colorOuter = v4(0.95f, 0.22f, 0.06f, 0.0f) };
        vk_engine_draw_glow(vk, &hg);

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-2.3f, 0.9f, 0)), -30.0f, -170.0f, "Easy Flow (Copper)", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 0.35f, 0.3f)), 80.0f, 225.0f, "Resistor · Bottleneck + Heat", THEME_CORAL, call_op);
    }

    // =======================================================================
    // BEAT 7 (idx 6): CONDUCTORS VS INSULATORS (Copper Top vs Rubber Bottom)
    // =======================================================================
    else if (sid == SC_COND_INSUL) {
        float s = lerpf(0.80f, 0.90f, ease_out_cubic(clampf(lt / 0.7f, 0.0f, 1.0f)));
        Mat4 root = m4_trs(v3(0.0f, 0.38f, 0.0f), v3(0.10f, lerpf(-0.18f, 0.18f, u), 0.0f), v3(s, s, s));

        // TOP: Copper Conductor Tube
        Mat4 cop_m = m4_mul(root, m4_translate(v3(0, 1.55f, 0)));
        PbrPush pcs = sc_make_pbr(m4_mul(cop_m, m4_rot_z(PI_F * 0.5f)), v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ci_shell, &pcs, 0);

        for (int i = 0; i < 6; i++) {
            for (int r = 0; r < 2; r++) {
                Vec3 ap = v3(lerpf(-2.4f, 2.4f, (float)i / 5.0f), (r - 0.5f) * 0.72f, -0.15f);
                PbrPush pa = sc_make_pbr(m4_mul(cop_m, m4_trs(ap, v3(0, 0, 0), v3(0.20f, 0.20f, 0.20f))),
                                         v4(0.91f, 0.45f, 0.24f, 1.0f), v4(0.50f, 0.16f, 0.05f, 0.42f), 0.25f, 0.65f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pa, 0);
            }
        }
        for (int i = 0; i < 18; i++) {
            float uu = fmodf(sc->ci_free[i].u0 + lt * 0.19f, 1.0f);
            Vec3 ep = v3(lerpf(-3.0f, 3.0f, uu), sc->ci_free[i].y + sinf(t * 4.0f + sc->ci_free[i].phase) * 0.08f, sc->ci_free[i].z);
            sc_draw_electron(vk, sc, cop_m, ep, 0.85f, 0.92f);
        }

        // BOTTOM: Matte Rubber Insulator Tube (Locked Electrons!)
        Mat4 rub_m = m4_mul(root, m4_translate(v3(0, -1.05f, 0)));
        PbrPush prs = sc_make_pbr(m4_mul(rub_m, m4_rot_z(PI_F * 0.5f)), v4(0.11f, 0.14f, 0.20f, 1.0f), v4(0, 0, 0, 0), 0.85f, 0.05f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ci_shell, &prs, 0);

        for (int i = 0; i < 5; i++) {
            for (int r = 0; r < 2; r++) {
                float ax = lerpf(-2.2f, 2.2f, (float)i / 4.0f);
                float ay = (r - 0.5f) * 0.78f;
                PbrPush pa = sc_make_pbr(m4_mul(rub_m, m4_trs(v3(ax, ay, -0.10f), v3(0, 0, 0), v3(0.20f, 0.20f, 0.20f))),
                                         v4(0.40f, 0.46f, 0.56f, 1.0f), v4(0, 0, 0, 0), 0.55f, 0.20f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pa, 0);

                // Coral lock ring showing bound electron
                PbrPush pr = sc_make_pbr(m4_mul(rub_m, m4_trs(v3(ax, ay, 0.05f), v3(0, 0, 0), v3(0.32f, 0.32f, 0.32f))),
                                         v4(0.98f, 0.44f, 0.52f, 0.58f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
                vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 1);

                float ang = t * 2.4f + i * 1.4f + r * 2.5f;
                sc_draw_electron(vk, sc, rub_m, v3(ax + cosf(ang) * 0.30f, ay + sinf(ang) * 0.30f, 0.14f), 0.75f, 0.85f);
            }
        }

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(cop_m, v3(0, 0.9f, 0.2f)), 0.0f, -80.0f, "Copper · Conductor (Free Flow)", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(rub_m, v3(0, -0.9f, 0.2f)), 0.0f, 95.0f, "Rubber · Insulator (Locked Tight)", THEME_CORAL, call_op);
    }

    // =======================================================================
    // SC_SWITCH: OPEN VS CLOSED CIRCUIT (3D Mechanical Knife Switch!)
    // =======================================================================
    else if (sid == SC_SWITCH) {
        Mat4 gm = m4_trs(v3(-0.32f, 0.68f, 0.0f), v3(0.10f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float open_amt = smoothstepf(3.5f, 4.0f, lt) * (1.0f - smoothstepf(8.0f, 8.5f, lt));
        float closed = 1.0f - open_amt;

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-1.72f, -0.35f, 0), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        Mat4 bulb_m = m4_mul(gm, m4_trs(v3(1.48f, -0.55f, 0), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        sc_draw_battery(vk, sc, batt_m, closed, t);
        sc_draw_bulb_opaque(vk, sc, bulb_m, closed * 0.98f, t, 0);

        // Brass switch posts & pivoting red-handled blade!
        PbrPush ppost_l = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.58f, 2.02f, 0), v3(0, 0, 0), v3(0.15f, 0.28f, 0.15f))),
                                      v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
        PbrPush ppost_r = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.58f, 2.02f, 0), v3(0, 0, 0), v3(0.15f, 0.28f, 0.15f))),
                                      v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ppost_l, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ppost_r, 0);

        Mat4 piv = m4_mul(gm, m4_mul(m4_translate(v3(-0.58f, 2.06f, 0)), m4_rot_z(open_amt * 0.72f)));
        PbrPush pblade = sc_make_pbr(m4_mul(piv, m4_trs(v3(0.61f, 0, 0), v3(0, 0, 0), v3(1.22f, 0.11f, 0.12f))),
                                     v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0, 0);
        PbrPush phand = sc_make_pbr(m4_mul(piv, m4_trs(v3(1.22f, 0.06f, 0), v3(0, 0, -PI_F * 0.5f), v3(0.11f, 0.42f, 0.11f))),
                                    v4(0.94f, 0.26f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pblade, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &phand, 0);

        float seg1 = fminf(lt, 3.7f), seg2 = lt > 8.3f ? (lt - 8.3f) : 0.0f;
        float dist = fmodf((seg1 + seg2) * 0.125f, 1.0f);
        for (int i = 0; i < 32; i++) {
            Vec3 p = catmull_rom_eval(sc->sw_loop, 16, fmodf((float)i / 32.0f + dist, 1.0f), 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue;
            if (open_amt > 0.2f && p.y > 1.8f && p.x > -0.52f && p.x < 0.52f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.90f, lerpf(0.70f, 1.0f, closed));
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sw_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_sw_up_l, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_sw_up_r, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, closed * 0.98f, t, 0.0f);

        Vec3 sww = m4_mul_point(gm, v3(0.05f, 2.15f, 0));
        if (open_amt > 0.35f)
            sc_add_callout(st, vp, vk->width, vk->height, sww, 0.0f, -105.0f, "Switch Open → Gap Stops Flow!", THEME_CORAL, call_op);
        else
            sc_add_callout(st, vp, vk->width, vk->height, sww, 0.0f, -105.0f, "Switch Closed → Complete Loop", THEME_GREEN, call_op);
    }

    // =======================================================================
    // SC_SERIES_QUIZ: SERIES CIRCUIT + 3-SECOND NON-SPOILER "PREDICT!" QUIZ!
    // =======================================================================
    else if (sid == SC_SERIES_QUIZ) {
        Mat4 gm = m4_trs(v3(-0.22f, 0.65f, 0.0f), v3(0.10f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);

        int broken = (lt >= 6.2f);
        // Non-spoiler caption during countdown; punchy reveal after Bulb 1 snaps!
        if (!broken) {
            st->caption_markup = "Both bulbs share <b>one single loop</b>. Watch Bulb 1 carefully — what happens to Bulb 2 when it breaks?";
            if (lt >= 3.2f) {
                st->quiz_secs = 6.2f - lt;
                st->quiz_prompt = "PREDICT: If Bulb 1 breaks, what happens to Bulb 2?";
                st->quiz_opacity = smoothstepf(3.2f, 3.55f, lt) * (1.0f - smoothstepf(5.95f, 6.2f, lt));
            }
        } else {
            st->caption_markup = "<span foreground=\"#fb7185\"><b>BOTH go out!</b></span> In a Series circuit, one open gap cuts off the entire shared loop.";
        }

        float alive = broken ? 0.0f : 1.0f;
        float bflash = broken ? fmaxf(0.0f, 1.0f - (lt - 6.2f) / 0.65f) : 0.0f;

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-1.95f, -0.35f, 0), v3(0, 0, 0), v3(0.85f, 0.85f, 0.85f)));
        Mat4 b1_m   = m4_mul(gm, m4_trs(v3( 0.32f,  0.42f, 0), v3(0, 0, 0), v3(0.74f, 0.74f, 0.74f)));
        Mat4 b2_m   = m4_mul(gm, m4_trs(v3( 2.05f, -0.78f, 0), v3(0, 0, 0), v3(0.74f, 0.74f, 0.74f)));
        sc_draw_battery(vk, sc, batt_m, alive, t);
        sc_draw_bulb_opaque(vk, sc, b1_m, alive * 0.68f, t, broken);
        sc_draw_bulb_opaque(vk, sc, b2_m, alive * 0.68f, t, 0);

        float dist = fmodf(fminf(lt, 6.2f) * 0.115f, 1.0f);
        for (int i = 0; i < 32; i++) {
            Vec3 p = catmull_rom_eval(sc->ser_loop, 19, fmodf((float)i / 32.0f + dist, 1.0f), 1);
            if (p.x < -1.65f && p.y > -1.32f && p.y < 0.78f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.84f, lerpf(0.68f, 0.95f, alive));
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ser_w1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_ser_w2, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_ser_w3, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, b1_m, alive * 0.68f, t, bflash);
        sc_draw_bulb_glass_and_glow(vk, sc, b2_m, alive * 0.68f, t, 0.0f);

        Vec3 b1w = m4_mul_point(b1_m, v3(0, 1.35f, 0));
        Vec3 b2w = m4_mul_point(b2_m, v3(0, 1.35f, 0));
        if (!broken) {
            sc_add_callout(st, vp, vk->width, vk->height, b1w, -15.0f, -90.0f, "Shared Single Path", THEME_CYAN, call_op);
        } else {
            sc_add_callout(st, vp, vk->width, vk->height, b1w, -25.0f, -95.0f, "Bulb 1 Breaks!", THEME_CORAL, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, b2w, -120.0f, 135.0f, "Bulb 2 Goes Out Too!", THEME_CORAL, call_op);
        }
    }

    // =======================================================================
    // SC_PARALLEL_QUIZ: PARALLEL CIRCUIT + 3-SECOND NON-SPOILER "PREDICT!" QUIZ!
    // =======================================================================
    else if (sid == SC_PARALLEL_QUIZ) {
        Mat4 gm = m4_trs(v3(-0.22f, 0.62f, 0.0f), v3(0.08f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(0.90f, 0.90f, 0.90f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);

        int top_broken = (lt >= 6.2f);
        if (!top_broken) {
            st->caption_markup = "Each bulb gets its own <b>separate lane</b>. Watch the Top Bulb — will the Bottom Bulb survive if it breaks?";
            if (lt >= 3.2f) {
                st->quiz_secs = 6.2f - lt;
                st->quiz_prompt = "PREDICT: If Top Bulb breaks, does Bottom stay lit?";
                st->quiz_opacity = smoothstepf(3.2f, 3.55f, lt) * (1.0f - smoothstepf(5.95f, 6.2f, lt));
            }
        } else {
            st->caption_markup = "<span foreground=\"#4ade80\"><b>YES — it stays bright!</b></span> In a Parallel circuit, each lane has its own unbroken path.";
        }

        float bflash = top_broken ? fmaxf(0.0f, 1.0f - (lt - 6.2f) / 0.65f) : 0.0f;

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-2.02f, -0.25f, 0), v3(0, 0, 0), v3(0.85f, 0.85f, 0.85f)));
        Mat4 bt_m   = m4_mul(gm, m4_trs(v3( 1.05f,  1.02f, 0), v3(0, 0, 0), v3(0.56f, 0.56f, 0.56f)));
        Mat4 bb_m   = m4_mul(gm, m4_trs(v3( 1.05f, -1.36f, 0), v3(0, 0, 0), v3(0.56f, 0.56f, 0.56f)));
        sc_draw_battery(vk, sc, batt_m, 1.0f, t);
        sc_draw_bulb_opaque(vk, sc, bt_m, top_broken ? 0.0f : 1.0f, t, top_broken);
        sc_draw_bulb_opaque(vk, sc, bb_m, 1.05f, t, 0);

        // Piecewise-linear evaluation along sharp rectangular rails so ZERO electrons drift outside corners!
        float d_top = fmodf(fminf(lt, 6.2f) * 0.125f, 1.0f);
        float d_bot = fmodf(lt * 0.13f, 1.0f);
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + d_top, 1.0f) * 10.0f;
            int s0 = (int)floorf(uu); if (s0 >= 10) s0 = 9;
            float frac = uu - (float)s0;
            Vec3 p = v3_lerp(sc->par_loop_top[s0], sc->par_loop_top[s0 + 1], frac);
            if (p.x < -1.70f && p.y > -1.25f && p.y < 0.85f) continue;
            if (top_broken && !(p.x > -0.25f && p.x < 2.25f && p.y > -0.1f)) continue;
            sc_draw_electron(vk, sc, gm, p, 0.78f, top_broken ? 0.65f : 0.95f);
        }
        for (int i = 0; i < 18; i++) {
            float uu = fmodf((float)i / 18.0f + d_bot, 1.0f) * 9.0f;
            int s0 = (int)floorf(uu); if (s0 >= 9) s0 = 8;
            float frac = uu - (float)s0;
            Vec3 p = v3_lerp(sc->par_loop_bot[s0], sc->par_loop_bot[s0 + 1], frac);
            if (p.x < -1.70f && p.y > -1.25f && p.y < 0.85f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.82f, 1.0f);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_par_left, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_right, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_t1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_t2, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_b1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_b2, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bt_m, top_broken ? 0.0f : 1.0f, t, bflash);
        sc_draw_bulb_glass_and_glow(vk, sc, bb_m, 1.05f, t, 0.0f);

        Vec3 tw = m4_mul_point(bt_m, v3(0, 1.35f, 0));
        Vec3 bw = m4_mul_point(bb_m, v3(0, 0.50f, 0));
        if (!top_broken) {
            sc_add_callout(st, vp, vk->width, vk->height, tw, -10.0f, -90.0f, "2 Independent Lanes", THEME_CYAN, call_op);
        } else {
            sc_add_callout(st, vp, vk->width, vk->height, tw, -15.0f, -90.0f, "Lane 1 Breaks", THEME_CORAL, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, bw, -20.0f, 125.0f, "YES! Lane 2 Keeps Shining!", THEME_GREEN, call_op);
        }
    }

    // =======================================================================
    // SC_SHORT_CIRCUIT: SHORT CIRCUITS EXPLAINED (Red-Hot Shortcut + Sparks!)
    // =======================================================================
    else if (sid == SC_SHORT_CIRCUIT) {
        Mat4 gm = m4_trs(v3(-0.25f, 0.65f, 0.0f), v3(0.10f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float drop = ease_out_cubic(clampf((lt - 3.0f) / 0.70f, 0.0f, 1.0f));
        int is_short = (lt >= 3.7f);
        float heat = smoothstepf(3.7f, 5.5f, lt);
        float pulse = 0.8f + 0.2f * sinf(t * 14.0f);
        float bheat = is_short ? fmaxf(0.0f, 1.0f - (lt - 3.7f) * 2.5f) : 0.95f;

        Mat4 batt_m = m4_mul(gm, m4_trs(v3(-1.75f, -0.35f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));
        Mat4 bulb_m = m4_mul(gm, m4_trs(v3( 1.55f, -0.55f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));
        sc_draw_battery(vk, sc, batt_m, 1.0f, t * (is_short ? 2.4f : 1.0f));
        sc_draw_bulb_opaque(vk, sc, bulb_m, bheat, t, 0);

        if (lt > 2.95f) {
            float sz = lerpf(3.5f, 0.02f, drop);
            PbrPush psh = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.22f, -0.01f, sz), v3(0, 0, 0), v3(0.11f, 4.02f, 0.11f))),
                                      v4(0.85f, 0.47f, 0.27f, 1.0f), v4(1.0f, 0.20f, 0.02f, heat * 5.2f * pulse), 0.25f, 0.85f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psh, 0);
        }

        float dist = fmodf(lt * (is_short ? 0.52f : 0.12f), 1.0f);
        for (int i = 0; i < 28; i++) {
            float uu = fmodf((float)i / 28.0f + dist, 1.0f);
            Vec3 p = is_short ? catmull_rom_eval(sc->sh_loop_short, 7, uu, 1)
                              : catmull_rom_eval(sc->sh_loop_norm, 10, uu, 1);
            if (p.x < -1.45f && p.y > -1.38f && p.y < 0.88f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.88f, 1.0f);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sh_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_sh_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, bheat, t, 0.0f);

        // Red-hot danger glow & flying sparks off shortcut wire!
        if (heat > 0.01f) {
            for (int k = 0; k < 4; k++) {
                Vec3 gw = m4_mul_point(gm, v3(-0.22f, lerpf(-1.35f, 1.35f, (float)k / 3.0f), 0.15f));
                GlowPush dg = { .centerAndSize = v4(gw.x, gw.y, gw.z, 1.25f * pulse), .colorInner = v4(1.0f, 0.82f, 0.45f, heat * 0.55f * pulse), .colorOuter = v4(0.98f, 0.18f, 0.04f, 0.0f) };
                vk_engine_draw_glow(vk, &dg);
            }
            for (int s_i = 0; s_i < 10; s_i++) {
                float cyc = fmodf(t * 2.2f + s_i * 2.1f, 1.0f);
                float dir = (s_i % 2 == 0) ? 1.0f : -1.0f;
                Vec3 sp = m4_mul_point(gm, v3(-0.22f + dir * cyc * 0.78f, lerpf(-1.5f, 1.5f, (float)s_i / 9.0f) + sinf(cyc * PI_F) * 0.35f, 0.22f));
                GlowPush sg = { .centerAndSize = v4(sp.x, sp.y, sp.z, 0.24f), .colorInner = v4(1.0f, 0.92f, 0.70f, heat * (1.0f - cyc) * 0.95f), .colorOuter = v4(1.0f, 0.30f, 0.05f, 0.0f) };
                vk_engine_draw_glow(vk, &sg);
            }
        }

        if (is_short) {
            float sop = smoothstepf(3.9f, 4.5f, lt) * fade_out;
            sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.22f, 0.2f, 0.1f)), 195.0f, -130.0f, "Shortcut → Wire Overheats!", THEME_CORAL, sop);
        }
    }

    // =======================================================================
    // SC_DC & SC_AC: DC (Flat Steady) vs AC (Oscillating Sine!)
    // =======================================================================
    else if (sid == SC_DC || sid == SC_AC) {
        int is_ac = (sid == SC_AC);
        Mat4 gm = m4_trs(v3(-0.24f, 0.42f, 0.0f), v3(0.09f, lerpf(-0.14f, 0.14f, u), 0.0f), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        Mat4 src_m  = m4_mul(gm, m4_trs(v3(-1.78f, -0.35f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));
        Mat4 bulb_m = m4_mul(gm, m4_trs(v3( 1.52f, -0.55f, 0), v3(0, 0, 0), v3(0.92f, 0.92f, 0.92f)));

        if (!is_ac) {
            sc_draw_battery(vk, sc, src_m, 1.0f, t);
        } else {
            // Stylized 3D AC Power Outlet Box with glowing cyan trim & '~' wave!
            PbrPush pbox = sc_make_pbr(m4_mul(src_m, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(1.42f, 2.30f, 1.15f))),
                                       v4(0.06f, 0.09f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.36f, 0.30f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pbox, 0);
            // Glowing cyan front bezel bars
            const Vec3 bpos[4] = { {0, 1.08f, 0.58f}, {0, -1.08f, 0.58f}, {-0.65f, 0, 0.58f}, {0.65f, 0, 0.58f} };
            const Vec3 bscl[4] = { {1.36f, 0.07f, 0.05f}, {1.36f, 0.07f, 0.05f}, {0.07f, 2.22f, 0.05f}, {0.07f, 2.22f, 0.05f} };
            for (int k = 0; k < 4; k++) {
                PbrPush pfr = sc_make_pbr(m4_mul(src_m, m4_trs(bpos[k], v3(0, 0, 0), bscl[k])),
                                          v4(0.22f, 0.74f, 0.97f, 1), v4(0.22f, 0.74f, 0.97f, 1.5f), 0.2f, 0.1f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &pfr, 0);
            }
            // Glowing '~' symbol built from 14 luminous spheres on front face!
            for (int k = 0; k < 14; k++) {
                float wu = (float)k / 13.0f;
                Vec3 wp = v3(lerpf(-0.36f, 0.36f, wu), 0.18f + sinf(wu * 2.0f * PI_F) * 0.16f, 0.60f);
                PbrPush pw = sc_make_pbr(m4_mul(src_m, m4_trs(wp, v3(0, 0, 0), v3(0.06f, 0.06f, 0.06f))),
                                         v4(0.22f, 0.74f, 0.97f, 1), v4(0.22f, 0.74f, 0.97f, 2.2f), 0.2f, 0.1f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pw, 0);
            }
        }

        sc_draw_bulb_opaque(vk, sc, bulb_m, 0.95f, t, 0);

        // Bold Floating 3D Waveform Ribbon above the circuit!
        PbrPush paxis = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.25f, 2.72f, 0.08f), v3(0, 0, 0), v3(4.4f, 0.028f, 0.02f))),
                                    v4(0.32f, 0.40f, 0.52f, 0.75f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &paxis, 1);

        Vec3 wcol = is_ac ? v3(0.22f, 0.74f, 0.97f) : v3(0.98f, 0.75f, 0.14f);
        for (int i = 0; i < 48; i++) {
            float wu = (float)i / 47.0f;
            float wx = 0.25f + lerpf(-2.1f, 2.1f, wu);
            float wy = 2.72f + (is_ac ? sinf(wu * 4.0f * PI_F - t * 4.5f) * 0.48f : 0.36f);
            PbrPush pb = sc_make_pbr(m4_mul(gm, m4_trs(v3(wx, wy, 0.10f), v3(0, 0, 0), v3(0.055f, 0.055f, 0.055f))),
                                     v4(wcol.x, wcol.y, wcol.z, 1), v4(wcol.x, wcol.y, wcol.z, 1.8f), 0.2f, 0.1f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pb, 0);
        }

        // Electrons: steady march in DC vs synchronized back-and-forth oscillation in AC!
        float shift = is_ac ? sinf(t * 3.8f) * 0.036f : fmodf(lt * 0.125f, 1.0f);
        for (int i = 0; i < 30; i++) {
            float uu = fmodf(fmodf((float)i / 30.0f + shift, 1.0f) + 1.0f, 1.0f);
            Vec3 p = catmull_rom_eval(sc->dcac_loop, 10, uu, 1);
            if (p.x < -1.15f && p.y > -1.40f && p.y < 0.85f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.88f, 0.95f);
        }

        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_dcac_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_dcac_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, 0.95f, t, 0.0f);

        Vec3 wtop = m4_mul_point(gm, v3(0.25f, 3.15f, 0.1f));
        Vec3 wbot = m4_mul_point(gm, v3(-0.2f, -2.02f, 0));
        if (!is_ac) {
            sc_add_callout(st, vp, vk->width, vk->height, wtop, 15.0f, -62.0f, "DC · Flat Steady Push", THEME_GOLD, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, wbot, 10.0f, -105.0f, "One Constant Direction →", THEME_CYAN, call_op);
        } else {
            sc_add_callout(st, vp, vk->width, vk->height, wtop, 15.0f, -62.0f, "AC · Alternating Sine Wave", THEME_CYAN, call_op);
            sc_add_callout(st, vp, vk->width, vk->height, wbot, 10.0f, -105.0f, "⇄ Back & Forth 50–60× / sec", THEME_CYAN, call_op);
        }
    }

    // =======================================================================
    // SC_GENERATOR: SPINNING MAGNET GENERATOR (7-Turn Helical Coil!)
    // =======================================================================
    else if (sid == SC_GENERATOR) {
        Mat4 gm = m4_trs(v3(0.0f, 0.72f, 0.0f), v3(0.16f, lerpf(-0.28f, 0.24f, u), 0.0f), v3(1, 1, 1));
        float spin = lt * 2.6f;

        // Glossy metallic 7-turn copper coil
        PbrPush pcoil = sc_make_pbr(gm, v4(0.92f, 0.46f, 0.20f, 1.0f), v4(0.58f, 0.22f, 0.06f, 0.36f), 0.24f, 0.72f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_gen_coil, &pcoil, 0);

        // Spinning N (red) / S (blue) bar magnet + steel shaft
        Mat4 mag_m = m4_mul(gm, m4_rot_z(spin));
        PbrPush pn = sc_make_pbr(m4_mul(mag_m, m4_trs(v3(0.525f, 0, 0), v3(0, 0, 0), v3(1.05f, 0.56f, 0.56f))),
                                 v4(0.94f, 0.24f, 0.24f, 1.0f), v4(0.60f, 0.10f, 0.10f, 0.45f), 0.30f, 0.40f, 0, 0);
        PbrPush ps = sc_make_pbr(m4_mul(mag_m, m4_trs(v3(-0.525f, 0, 0), v3(0, 0, 0), v3(1.05f, 0.56f, 0.56f))),
                                 v4(0.23f, 0.51f, 0.96f, 1.0f), v4(0.11f, 0.30f, 0.85f, 0.45f), 0.30f, 0.40f, 0, 0);
        PbrPush psh = sc_make_pbr(m4_mul(mag_m, m4_trs(v3(0, 0, 0), v3(PI_F * 0.5f, 0, 0), v3(0.09f, 1.6f, 0.09f))),
                                  v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pn, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ps, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psh, 0);

        // Indicator bulb below-right powered by generator!
        float bheat = 0.78f + 0.28f * fabsf(sinf(spin));
        Mat4 bulb_m = m4_mul(gm, m4_trs(v3(1.75f, -2.15f, 0), v3(0, 0, 0), v3(0.58f, 0.58f, 0.58f)));
        sc_draw_bulb_opaque(vk, sc, bulb_m, bheat, t, 0);

        // Alternating electrons along the copper coil
        float osc = sinf(spin) * 0.032f;
        for (int i = 0; i < 24; i++) {
            float uu = fmodf(fmodf((float)i / 24.0f + osc, 1.0f) + 1.0f, 1.0f);
            Vec3 p = catmull_rom_eval(sc->gen_coil_pts, 61, uu, 0);
            sc_draw_electron(vk, sc, gm, p, 0.84f, 0.90f);
        }

        // Pulsing magnetic field rings + connecting wires + bulb glass
        for (int r = 0; r < 3; r++) {
            float rs = 1.15f + r * 0.35f;
            float rop = 0.18f + 0.22f * fabsf(sinf(spin + r));
            Mat4 rm = m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0, PI_F * 0.5f + sinf(spin) * 0.4f, spin + r * 0.5f), v3(rs, rs, rs)));
            PbrPush pr = sc_make_pbr(rm, v4(0.22f, 0.74f, 0.97f, rop), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 1);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_gen_w1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_gen_w2, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, bheat, t, 0.0f);

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.2f, 1.45f, 0.3f)), -45.0f, -135.0f, "Copper Coil", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 0.2f, 0.3f)), -145.0f, 225.0f, "Spinning Magnet (N / S)", THEME_CORAL, call_op);
    }

    // =======================================================================
    // SC_POWER_GRID: POWER GRID DIORAMA (Wind Turbine -> Pylon -> Home!)
    // =======================================================================
    else if (sid == SC_POWER_GRID) {
        Mat4 gm = m4_trs(v3(0.0f, 0.55f, 0.0f), v3(0.18f, lerpf(-0.24f, 0.22f, u), 0.0f), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -1.55f);

        // Ground plinth pad
        PbrPush ppad = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -1.44f, 0), v3(0, 0, 0), v3(7.2f, 0.22f, 2.2f))),
                                   v4(0.06f, 0.09f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.65f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ppad, 0);

        // 1) Left: Spinning Wind Turbine (-2.65)
        Mat4 turb_m = m4_mul(gm, m4_translate(v3(-2.65f, -1.32f, 0)));
        PbrPush pwh = sc_make_pbr(m4_mul(turb_m, m4_trs(v3(0, 1.32f, 0), v3(0, 0, 0), v3(0.11f, 2.65f, 0.11f))),
                                  v4(0.89f, 0.91f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pwh, 0);
        PbrPush pnac = sc_make_pbr(m4_mul(turb_m, m4_trs(v3(0, 2.66f, 0.05f), v3(0, 0, 0), v3(0.32f, 0.24f, 0.42f))),
                                   v4(0.89f, 0.91f, 0.94f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pnac, 0);

        Mat4 rot_m = m4_mul(turb_m, m4_mul(m4_translate(v3(0, 2.66f, 0.28f)), m4_rot_z(-lt * 2.2f)));
        PbrPush phub = sc_make_pbr(m4_mul(rot_m, m4_scale(v3(0.11f, 0.11f, 0.11f))),
                                   v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &phub, 0);
        for (int b = 0; b < 3; b++) {
            Mat4 bm = m4_mul(rot_m, m4_mul(m4_rot_z((float)b * 2.0f * PI_F / 3.0f), m4_trs(v3(0, 0.60f, 0), v3(0, 0, 0), v3(0.11f, 1.15f, 0.03f))));
            PbrPush pbl = sc_make_pbr(bm, v4(0.92f, 0.94f, 0.96f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.20f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pbl, 0);
        }

        // 2) Center-Left: Genuine 3D Steel Lattice Truss Pylon (-0.65)
        Mat4 pyl_m = m4_mul(gm, m4_translate(v3(-0.65f, -1.32f, 0)));
        // 4 sloped corner steel legs converging from base (±0.34) to top (±0.10)
        for (int lx = -1; lx <= 1; lx += 2) {
            for (int lz = -1; lz <= 1; lz += 2) {
                Mat4 leg = m4_mul(pyl_m, m4_trs(v3(lx * 0.22f, 1.28f, lz * 0.22f),
                                                v3(-lz * 0.095f, 0, lx * 0.095f), v3(0.045f, 2.60f, 0.045f)));
                PbrPush plg = sc_make_pbr(leg, v4(0.50f, 0.56f, 0.66f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.82f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &plg, 0);
            }
        }
        // Horizontal truss levels + diagonal X-bracing struts!
        for (int lv = 0; lv < 4; lv++) {
            float y = 0.42f + lv * 0.54f;
            float w = lerpf(0.62f, 0.26f, (float)lv / 3.0f);
            PbrPush hb1 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, y,  w * 0.45f), v3(0, 0, 0), v3(w, 0.038f, 0.038f))),
                                      v4(0.46f, 0.52f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.80f, 0, 0);
            PbrPush hb2 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, y, -w * 0.45f), v3(0, 0, 0), v3(w, 0.038f, 0.038f))),
                                      v4(0.46f, 0.52f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.32f, 0.80f, 0, 0);
            PbrPush xb1 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, y - 0.24f, w * 0.45f), v3(0, 0,  0.72f), v3(w * 1.12f, 0.030f, 0.030f))),
                                      v4(0.42f, 0.48f, 0.58f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.80f, 0, 0);
            PbrPush xb2 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, y - 0.24f, w * 0.45f), v3(0, 0, -0.72f), v3(w * 1.12f, 0.030f, 0.030f))),
                                      v4(0.42f, 0.48f, 0.58f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.80f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &hb1, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &hb2, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &xb1, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &xb2, 0);
        }
        PbrPush pa1 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, 2.15f, 0), v3(0, 0, 0), v3(1.15f, 0.075f, 0.09f))),
                                  v4(0.50f, 0.56f, 0.66f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.82f, 0, 0);
        PbrPush pa2 = sc_make_pbr(m4_mul(pyl_m, m4_trs(v3(0, 1.65f, 0), v3(0, 0, 0), v3(0.85f, 0.075f, 0.09f))),
                                  v4(0.50f, 0.56f, 0.66f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.82f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pa1, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pa2, 0);

        // 3) Center-Right: Step-Down Transformer (+0.95)
        Mat4 tr_m = m4_mul(gm, m4_translate(v3(0.95f, -1.32f, 0)));
        PbrPush ptb = sc_make_pbr(m4_mul(tr_m, m4_trs(v3(0, 0.46f, 0), v3(0, 0, 0), v3(0.88f, 0.92f, 0.78f))),
                                  v4(0.20f, 0.25f, 0.33f, 1.0f), v4(0, 0, 0, 0), 0.40f, 0.55f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ptb, 0);
        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pbush = sc_make_pbr(m4_mul(tr_m, m4_trs(v3(s_i * 0.22f, 1.08f, 0), v3(0, 0, 0), v3(0.08f, 0.36f, 0.08f))),
                                        v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pbush, 0);
        }

        // 4) Right: Stylized 3D Home (+2.55) with Warm Glowing Windows!
        Mat4 hm_m = m4_mul(gm, m4_translate(v3(2.55f, -1.32f, 0)));
        PbrPush phw = sc_make_pbr(m4_mul(hm_m, m4_trs(v3(0, 0.52f, 0), v3(0, 0, 0), v3(1.28f, 1.05f, 1.15f))),
                                  v4(0.12f, 0.16f, 0.23f, 1.0f), v4(0, 0, 0, 0), 0.60f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &phw, 0);
        PbrPush prf = sc_make_pbr(m4_mul(hm_m, m4_trs(v3(0, 1.38f, 0), v3(0, PI_F * 0.25f, 0), v3(1, 1, 1))),
                                  v4(0.28f, 0.33f, 0.41f, 1.0f), v4(0, 0, 0, 0), 0.55f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_roof, &prf, 0);

        float lit = smoothstepf(1.2f, 2.8f, lt);
        Vec3 wcol = lit > 0.2f ? v3(1.0f, 0.95f, 0.77f) : v3(0.20f, 0.25f, 0.33f);
        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pwn = sc_make_pbr(m4_mul(hm_m, m4_trs(v3(s_i * 0.28f, 0.58f, 0.58f), v3(0, 0, 0), v3(0.32f, 0.34f, 0.03f))),
                                      v4(wcol.x, wcol.y, wcol.z, 1.0f), v4(1.0f, 0.72f, 0.05f, lit * 4.2f), 0.2f, 0.0f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pwn, 0);
        }

        // Glowing power line & energy pulses streaming across the grid into the home!
        PbrPush pln = sc_make_pbr(gm, v4(0.22f, 0.74f, 0.97f, 0.58f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_grid_line, &pln, 1);

        for (int i = 0; i < 14; i++) {
            float uu = fmodf((float)i / 14.0f + lt * 0.22f, 1.0f);
            Vec3 p = catmull_rom_eval(sc->grid_pts, 7, uu, 0);
            if (i % 2 == 0)
                sc_draw_electron_colored(vk, sc, gm, p, 0.85f, v3(1.0f, 0.98f, 0.88f), v3(1.0f, 0.72f, 0.14f), 0.95f);
            else
                sc_draw_electron(vk, sc, gm, p, 0.85f, 0.95f);
        }

        if (lit > 0.01f) {
            Vec3 hgw = m4_mul_point(hm_m, v3(0, 0.6f, 0.85f));
            GlowPush hg = { .centerAndSize = v4(hgw.x, hgw.y, hgw.z, 1.35f), .colorInner = v4(1.0f, 0.92f, 0.65f, lit * 0.58f), .colorOuter = v4(1.0f, 0.60f, 0.10f, 0.0f) };
            vk_engine_draw_glow(vk, &hg);
        }

        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(pyl_m, v3(0, 2.15f, 0)), -35.0f, -125.0f, "High-Voltage Lines", THEME_CYAN, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(tr_m, v3(0, 0.9f, 0)), -40.0f, 165.0f, "Step-Down Transformer", THEME_GOLD, call_op);
        sc_add_callout(st, vp, vk->width, vk->height, m4_mul_point(hm_m, v3(0, 1.4f, 0)), -35.0f, -115.0f, "Your Home", THEME_GOLD, call_op);
    }

    // =======================================================================
    // SC_RECAP_4: CLEAN 4-KEY RECAP (Ambient Atom + V / A / Ω / W Cards — No footer!)
    // =======================================================================
    else if (sid == SC_RECAP_4) {
        Mat4 atom_m = m4_trs(v3(0.0f, 0.40f, -2.5f), v3(0.15f, lt * 0.22f, 0.0f), v3(1.32f, 1.32f, 1.32f));
        Mat4 nuc_m = m4_mul(atom_m, m4_rot_y(-lt * 0.30f));

        for (int i = 0; i < 22; i++) {
            Mat4 nm = m4_mul(nuc_m, m4_trs(sc->nucleons[i], v3(0, 0, 0), v3(0.24f, 0.24f, 0.24f)));
            PbrPush p = sc->nucleon_is_proton[i]
                ? sc_make_pbr(nm, v4(0.98f, 0.24f, 0.38f, 1.0f), v4(0.88f, 0.10f, 0.26f, 0.65f), 0.28f, 0.25f, 0, 0)
                : sc_make_pbr(nm, v4(0.56f, 0.64f, 0.74f, 1.0f), v4(0.10f, 0.14f, 0.22f, 0.20f), 0.32f, 0.58f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &p, 0);
        }

        const struct { float r, tx, ty, tz, spd, phase; int count; } orbits[3] = {
            {1.25f,  0.95f,  0.35f,  0.20f, 1.22f, 0.4f, 2},
            {1.68f, -0.85f,  0.55f,  0.75f, 0.88f, 1.1f, 3},
            {2.02f,  0.38f, -0.50f, -0.40f, 0.68f, 2.2f, 2},
        };
        for (int s = 0; s < 3; s++) {
            Mat4 shell_m = m4_mul(atom_m, m4_euler_xyz(orbits[s].tx, orbits[s].ty, orbits[s].tz));
            PbrPush rp = sc_make_pbr(shell_m, v4(0.22f, 0.74f, 0.97f, 0.24f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_orbit[s], &rp, 1);
            for (int k = 0; k < orbits[s].count; k++) {
                float ang = orbits[s].phase + ((float)k / orbits[s].count) * 2.0f * PI_F + lt * orbits[s].spd;
                sc_draw_electron(vk, sc, shell_m, v3(cosf(ang) * orbits[s].r, sinf(ang) * orbits[s].r, 0), 1.15f, 0.85f);
            }
        }

        st->summary_local_t = lt;
    }
}
