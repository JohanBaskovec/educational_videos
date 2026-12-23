#include "scene.h"
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Shared 3D Component Drawing Helpers
// ---------------------------------------------------------------------------
PbrPush sc_make_pbr(Mat4 model, Vec4 base, Vec4 emis, float rough, float metal, float glass, float unlit) {
    PbrPush p;
    p.model = model;
    p.baseColor = base;
    p.emissive = emis;
    p.matParams = v4(rough, metal, glass, unlit);
    return p;
}

void sc_draw_electron_colored(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos,
                              float scale, Vec3 inner_col, Vec3 outer_col, float glow_alpha) {
    Mat4 m = m4_mul(parent, m4_trs(local_pos, v3(0, 0, 0), v3(scale, scale, scale)));
    PbrPush p = sc_make_pbr(m, v4(inner_col.x, inner_col.y, inner_col.z, 1.0f),
                            v4(outer_col.x, outer_col.y, outer_col.z, 2.2f), 0.18f, 0.1f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_sphere, &p, 0);

    Vec3 wp = m4_mul_point(parent, local_pos);
    GlowPush g = {
        .centerAndSize = v4(wp.x, wp.y, wp.z, 0.42f * scale),
        .colorInner = v4(inner_col.x, inner_col.y, inner_col.z, glow_alpha * 0.92f),
        .colorOuter = v4(outer_col.x, outer_col.y, outer_col.z, 0.0f),
    };
    vk_engine_draw_glow(vk, &g);
}

void sc_draw_electron(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, float glow_alpha) {
    sc_draw_electron_colored(vk, sc, parent, local_pos, scale,
                             v3(0.88f, 0.97f, 1.0f), v3(0.10f, 0.68f, 0.96f), glow_alpha);
}

void sc_draw_floor_grid(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, float floor_y) {
    Mat4 fl_m = m4_mul(parent, m4_translate(v3(0.0f, floor_y, 0.0f)));
    PbrPush pfl = sc_make_pbr(fl_m, v4(0.032f, 0.052f, 0.106f, 1.0f), v4(0, 0, 0, 0), 0.58f, 0.25f, -2.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_plane, &pfl, 0);

    for (int g = -7; g <= 7; g++) {
        Mat4 gx = m4_mul(parent, m4_trs(v3(0.0f, floor_y + 0.015f, g * 1.1f), v3(0, 0, 0), v3(16.0f, 0.008f, 0.018f)));
        Mat4 gz = m4_mul(parent, m4_trs(v3(g * 1.1f, floor_y + 0.015f, 0.0f), v3(0, 0, 0), v3(0.018f, 0.008f, 16.0f)));
        PbrPush pgx = sc_make_pbr(gx, v4(0.11f, 0.22f, 0.38f, 0.34f), v4(0, 0, 0, 0), 0.8f, 0.0f, -2.0f, 1.0f);
        PbrPush pgz = sc_make_pbr(gz, v4(0.11f, 0.22f, 0.38f, 0.34f), v4(0, 0, 0, 0), 0.8f, 0.0f, -2.0f, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &pgx, 1);
        vk_engine_draw_mesh(vk, sc->m_box, &pgz, 1);
    }
}

void sc_draw_battery(VkEngine *vk, const ElectricityScene *sc, Mat4 batt_m, float power_on, float t) {
    // Matte obsidian lower cylinder + brushed metallic copper-gold top band
    PbrPush pb_body = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, -0.36f, 0), v3(0, 0, 0), v3(0.62f, 1.62f, 0.62f))),
                                  v4(0.07f, 0.095f, 0.155f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.35f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_body, 0);

    PbrPush pb_top = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.81f, 0), v3(0, 0, 0), v3(0.625f, 0.72f, 0.625f))),
                                 v4(0.86f, 0.56f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.26f, 0.78f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_top, 0);

    // Metallic caps & + nub
    PbrPush pt_cap = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.20f, 0), v3(0, 0, 0), v3(0.60f, 0.08f, 0.60f))),
                                 v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pt_cap, 0);

    PbrPush pt_nub = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.33f, 0), v3(0, 0, 0), v3(0.25f, 0.22f, 0.25f))),
                                 v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pt_nub, 0);

    PbrPush pb_cap = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, -1.22f, 0), v3(0, 0, 0), v3(0.61f, 0.12f, 0.61f))),
                                 v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_cap, 0);

    // Embossed 3D '+' and '−' symbols on front face
    PbrPush p_ph = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.80f, 0.62f), v3(0, 0, 0), v3(0.28f, 0.075f, 0.04f))),
                               v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.6f), 0.2f, 0.1f, 0.0f, 0.0f);
    PbrPush p_pv = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.80f, 0.62f), v3(0, 0, 0), v3(0.075f, 0.28f, 0.04f))),
                               v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.6f), 0.2f, 0.1f, 0.0f, 0.0f);
    PbrPush p_mn = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, -0.78f, 0.62f), v3(0, 0, 0), v3(0.30f, 0.075f, 0.04f))),
                               v4(0.22f, 0.74f, 0.97f, 1), v4(0.22f, 0.74f, 0.97f, 1.2f), 0.2f, 0.1f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_box, &p_ph, 0);
    vk_engine_draw_mesh(vk, sc->m_box, &p_pv, 0);
    vk_engine_draw_mesh(vk, sc->m_box, &p_mn, 0);

    if (power_on > 0.01f) {
        float pw = sinf(t * 4.8f) * 0.5f + 0.5f;
        float ps = 0.38f * (1.0f + 0.15f * pw * power_on);
        float ms = 0.54f * (1.0f + 0.15f * pw * power_on);
        PbrPush prp = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.34f, 0), v3(PI_F * 0.5f, 0, 0), v3(ps, ps, ps))),
                                  v4(0.98f, 0.44f, 0.52f, power_on * (0.45f + 0.45f * pw)), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        PbrPush prm = sc_make_pbr(m4_mul(batt_m, m4_trs(v3(0, -1.26f, 0), v3(PI_F * 0.5f, 0, 0), v3(ms, ms, ms))),
                                  v4(0.22f, 0.74f, 0.97f, power_on * (0.45f + 0.45f * pw)), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &prp, 1);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &prm, 1);
    }
}

void sc_draw_bulb_opaque(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, int broken) {
    float h = broken ? 0.0f : clampf(heat, 0.0f, 1.25f);
    float flicker = 1.0f + sinf(t * 9.5f) * 0.025f * fminf(h, 1.0f);

    PbrPush psock = sc_make_pbr(m4_mul(bulb_m, m4_trs(v3(0, -1.12f, 0), v3(0, 0, 0), v3(0.72f, 0.56f, 0.72f))),
                                v4(0.12f, 0.16f, 0.23f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.35f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psock, 0);

    PbrPush pscr = sc_make_pbr(m4_mul(bulb_m, m4_trs(v3(0, -0.58f, 0), v3(0, 0, 0), v3(0.41f, 0.62f, 0.41f))),
                               v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pscr, 0);

    for (int th = 0; th < 4; th++) {
        Mat4 tm = m4_mul(bulb_m, m4_trs(v3(0, -0.78f + th * 0.13f, 0), v3(PI_F * 0.5f, 0, 0), v3(1, 1, 1)));
        PbrPush pth = sc_make_pbr(tm, v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_torus_thread, &pth, 0);
    }

    PbrPush pleads = sc_make_pbr(bulb_m, v4(0.62f, 0.68f, 0.76f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.85f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_bulb_lead_l, &pleads, 0);
    vk_engine_draw_mesh(vk, sc->m_bulb_lead_r, &pleads, 0);

    if (!broken) {
        Vec3 alb = v3_lerp(v3(0.39f, 0.45f, 0.55f), v3(1.0f, 0.96f, 0.84f), fminf(h, 1.0f));
        Vec3 em = v3_lerp(v3(1.0f, 0.35f, 0.0f), v3(1.0f, 0.82f, 0.42f), smoothstepf(0.25f, 1.0f, fminf(h, 1.0f)));
        PbrPush pfil = sc_make_pbr(bulb_m, v4(alb.x, alb.y, alb.z, 1.0f),
                                   v4(em.x, em.y, em.z, h * 6.5f * flicker), 0.30f, 0.70f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_bulb_filament, &pfil, 0);
    }
}

void sc_draw_bulb_glass_and_glow(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, float break_flash) {
    float h = clampf(heat, 0.0f, 1.25f);
    float flicker = 1.0f + sinf(t * 9.5f) * 0.025f * fminf(h, 1.0f);

    // Estimate uniform scale from column 0 length so glow billboards scale cleanly with small bulbs!
    float sc_len = sqrtf(bulb_m.m[0]*bulb_m.m[0] + bulb_m.m[1]*bulb_m.m[1] + bulb_m.m[2]*bulb_m.m[2]);

    PbrPush pstem = sc_make_pbr(m4_mul(bulb_m, m4_trs(v3(0, 0.08f, 0), v3(0, 0, 0), v3(0.14f, 0.72f, 0.14f))),
                                v4(0.80f, 0.84f, 0.90f, 0.30f), v4(0, 0, 0, 0), 0.15f, 0.1f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pstem, 1);

    PbrPush pglass = sc_make_pbr(bulb_m, v4(0.93f, 0.96f, 1.0f, lerpf(0.15f, 0.23f, fminf(h, 1.0f))),
                                 v4(1.0f, 0.78f, 0.38f, h * 0.26f), 0.08f, 0.10f, 1.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_bulb_glass, &pglass, 1);

    if (h > 0.01f) {
        Vec3 gw = m4_mul_point(bulb_m, v3(0.0f, 1.08f, 0.0f));
        GlowPush g_in = {
            .centerAndSize = v4(gw.x, gw.y, gw.z, lerpf(0.75f, 1.45f, fminf(h, 1.15f)) * sc_len * flicker),
            .colorInner = v4(1.0f, 0.98f, 0.86f, fminf(h * 0.76f, 0.94f) * flicker),
            .colorOuter = v4(1.0f, 0.62f, 0.12f, 0.0f),
        };
        GlowPush g_out = {
            .centerAndSize = v4(gw.x, gw.y, gw.z, lerpf(1.4f, 3.1f, fminf(h, 1.15f)) * sc_len * flicker),
            .colorInner = v4(1.0f, 0.80f, 0.35f, fminf(h * 0.45f, 0.62f) * flicker),
            .colorOuter = v4(0.98f, 0.42f, 0.06f, 0.0f),
        };
        vk_engine_draw_glow(vk, &g_in);
        vk_engine_draw_glow(vk, &g_out);
    }

    if (break_flash > 0.01f) {
        Vec3 bw = m4_mul_point(bulb_m, v3(0.0f, 1.12f, 0.1f));
        GlowPush gf = {
            .centerAndSize = v4(bw.x, bw.y, bw.z, lerpf(0.4f, 1.6f, break_flash) * sc_len),
            .colorInner = v4(1.0f, 0.85f, 0.85f, break_flash),
            .colorOuter = v4(0.98f, 0.25f, 0.35f, 0.0f),
        };
        vk_engine_draw_glow(vk, &gf);
    }
}

void sc_add_callout(HudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity) {
    if (opacity <= 0.01f || hud->callout_count >= MAX_CALLOUTS) return;
    float ax, ay;
    project_world_to_screen(vp, world_pos, (float)W, (float)H, &ax, &ay);
    HudCallout *c = &hud->callouts[hud->callout_count++];
    c->anchor_x = ax;
    c->anchor_y = ay;
    c->label_x = clampf(ax + off_x, 235.0f, (float)W - 265.0f);
    c->label_y = clampf(ay + off_y, 380.0f, 1180.0f);
    c->label = label;
    c->theme = theme;
    c->opacity = opacity;
}

// ---------------------------------------------------------------------------
// Scene Initialization (Core + Chapter 1–2 + Delegates Chapters 3–5)
// ---------------------------------------------------------------------------
int scene_init(ElectricityScene *sc, VkEngine *vk) {
    memset(sc, 0, sizeof(*sc));
    MeshData m;

    mesh_gen_sphere(&m, 0.09f, 16, 12);
    sc->m_sphere = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_sphere(&m, 1.0f, 24, 18);
    sc->m_sphere_hi = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 1.0f, 1.0f, 1.0f, 36, 0, 0.0f, 2.0f * PI_F);
    sc->m_cyl_closed = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const float orbit_r[3] = {1.25f, 1.68f, 2.02f};
    for (int i = 0; i < 3; i++) {
        mesh_gen_torus(&m, orbit_r[i], 0.016f, 96, 10);
        sc->m_torus_orbit[i] = vk_engine_upload_mesh(vk, &m);
        mesh_free(&m);
    }

    mesh_gen_torus(&m, 1.0f, 0.055f, 52, 12);
    sc->m_torus_ring = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_torus(&m, 0.42f, 0.032f, 36, 10);
    sc->m_torus_thread = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_torus(&m, 0.52f, 0.045f, 36, 10);
    sc->m_torus_band = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_box(&m, 1.0f, 1.0f, 1.0f);
    sc->m_box = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cone(&m, 0.13f, 0.28f, 16);
    sc->m_cone = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 0.12f, 0.42f, 2.55f, 4, 0, 0.0f, 2.0f * PI_F);
    sc->m_pylon = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 0.005f, 1.06f, 0.68f, 4, 0, 0.0f, 2.0f * PI_F);
    sc->m_roof = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_plane(&m, 26.0f, 26.0f);
    sc->m_plane = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Cutaway copper wire shells
    mesh_gen_cylinder(&m, 1.62f, 1.62f, 7.6f, 44, 1, PI_F * 0.48f, PI_F * 1.04f);
    sc->m_wire_back = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 1.52f, 1.52f, 7.58f, 44, 1, PI_F * 0.48f, PI_F * 1.04f);
    sc->m_wire_inner = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 1.62f, 1.62f, 7.6f, 44, 1, -PI_F * 0.52f, PI_F * 1.04f);
    sc->m_wire_front_glass = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Smooth A19 Glass Light Bulb Lathe
    const Vec3 bulb_ctrl[9] = {
        {0.41f, -0.28f, 0}, {0.43f, 0.00f, 0}, {0.57f, 0.28f, 0},
        {0.84f,  0.66f, 0}, {0.96f, 1.06f, 0}, {0.92f, 1.44f, 0},
        {0.72f,  1.76f, 0}, {0.38f, 1.96f, 0}, {0.01f, 2.02f, 0},
    };
    float b_rad[45], b_y[45];
    for (int i = 0; i < 45; i++) {
        Vec3 p = catmull_rom_eval(bulb_ctrl, 9, (float)i / 44.0f, 0);
        b_rad[i] = p.x < 0.005f ? 0.005f : p.x;
        b_y[i] = p.y;
    }
    mesh_gen_lathe(&m, b_rad, b_y, 45, 44);
    sc->m_bulb_glass = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 lead_l[3] = { {-0.14f, -0.25f, 0}, {-0.22f, 0.45f, 0}, {-0.34f, 0.92f, 0} };
    mesh_gen_tube_spline(&m, lead_l, 3, 18, 0.022f, 8, 0);
    sc->m_bulb_lead_l = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 lead_r[3] = { {0.14f, -0.25f, 0}, {0.22f, 0.45f, 0}, {0.34f, 0.92f, 0} };
    mesh_gen_tube_spline(&m, lead_r, 3, 18, 0.022f, 8, 0);
    sc->m_bulb_lead_r = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    Vec3 fil_pts[111];
    for (int i = 0; i <= 110; i++) {
        float u = (float)i / 110.0f;
        float x = lerpf(-0.34f, 0.34f, u);
        float arch_y = 0.92f + sinf(u * PI_F) * 0.24f;
        float ang = u * 10.0f * 2.0f * PI_F;
        float r_coil = 0.068f * sinf(u * PI_F * 0.9f + 0.15f);
        fil_pts[i] = v3(x, arch_y + cosf(ang) * r_coil, sinf(ang) * r_coil);
    }
    mesh_gen_tube_spline(&m, fil_pts, 111, 110, 0.022f, 8, 0);
    sc->m_bulb_filament = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Beats 3 & 4 Hero Circuit Wires
    const Vec3 low_pts[7] = {
        {-1.72f, -1.62f, 0}, {-1.72f, -2.02f, 0}, {-1.30f, -2.08f, 0},
        {-0.10f, -2.08f, 0}, { 0.95f, -2.08f, 0}, { 1.20f, -1.86f, 0}, { 1.22f, -1.52f, 0},
    };
    mesh_gen_tube_spline(&m, low_pts, 7, 68, 0.14f, 16, 0);
    sc->m_circuit_wire_low = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);
    mesh_gen_tube_spline(&m, low_pts, 7, 68, 0.032f, 8, 0);
    sc->m_circuit_core_low = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 up_pts[9] = {
        { 1.78f, -1.52f, 0}, { 2.35f, -1.48f, 0}, { 2.58f, -1.05f, 0},
        { 2.58f,  1.50f, 0}, { 2.25f,  1.98f, 0}, { 0.45f,  2.02f, 0},
        {-1.35f,  2.02f, 0}, {-1.72f,  1.78f, 0}, {-1.72f,  1.02f, 0},
    };
    mesh_gen_tube_spline(&m, up_pts, 9, 80, 0.14f, 16, 0);
    sc->m_circuit_wire_up = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);
    mesh_gen_tube_spline(&m, up_pts, 9, 80, 0.032f, 8, 0);
    sc->m_circuit_core_up = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 loop_pts[22] = {
        {-1.72f, -1.62f, 0}, {-1.72f, -2.02f, 0}, {-1.35f, -2.08f, 0},
        {-0.15f, -2.08f, 0}, { 0.95f, -2.08f, 0}, { 1.22f, -1.85f, 0},
        { 1.26f, -1.35f, 0}, { 1.26f, -0.30f, 0}, { 1.14f,  0.37f, 0},
        { 1.48f,  0.61f, 0}, { 1.82f,  0.37f, 0}, { 1.74f, -0.35f, 0},
        { 1.92f, -1.30f, 0}, { 2.38f, -1.30f, 0}, { 2.58f, -0.80f, 0},
        { 2.58f,  1.55f, 0}, { 2.25f,  1.98f, 0}, { 0.45f,  2.02f, 0},
        {-1.30f,  2.02f, 0}, {-1.72f,  1.80f, 0}, {-1.72f,  1.02f, 0},
        {-1.72f, -0.35f, 0},
    };
    sc->circuit_loop_count = 22;
    memcpy(sc->circuit_loop_pts, loop_pts, sizeof(loop_pts));

    // Beat 5: Voltage Compare (1.5V Top vs 3.0V Bottom)
    const Vec3 vc1_low[5] = { {-1.75f, -0.82f, 0}, {-1.75f, -1.16f, 0}, {0.0f, -1.16f, 0}, {1.36f, -1.14f, 0}, {1.38f, -0.78f, 0} };
    const Vec3 vc1_up[6]  = { {1.74f, -0.78f, 0}, {2.26f, -0.72f, 0}, {2.38f, 0.96f, 0}, {0.2f, 1.24f, 0}, {-1.75f, 1.22f, 0}, {-1.75f, 0.78f, 0} };
    mesh_gen_tube_spline(&m, vc1_low, 5, 44, 0.095f, 12, 0); sc->m_vc_low_1 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, vc1_up,  6, 52, 0.095f, 12, 0); sc->m_vc_up_1  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 vc2_low[5] = { {-2.22f, -0.82f, 0}, {-2.22f, -1.16f, 0}, {0.0f, -1.16f, 0}, {1.36f, -1.14f, 0}, {1.38f, -0.78f, 0} };
    const Vec3 vc2_up[6]  = { {1.74f, -0.78f, 0}, {2.26f, -0.72f, 0}, {2.38f, 0.96f, 0}, {0.2f, 1.24f, 0}, {-1.26f, 1.22f, 0}, {-1.26f, 0.78f, 0} };
    mesh_gen_tube_spline(&m, vc2_low, 5, 44, 0.095f, 12, 0); sc->m_vc_low_2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, vc2_up,  6, 52, 0.095f, 12, 0); sc->m_vc_up_2  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 vcl1[14] = {
        {-1.75f, -0.85f, 0}, {-1.75f, -1.16f, 0}, {0.0f, -1.16f, 0}, {1.36f, -1.14f, 0},
        {1.29f,  0.84f, 0}, {1.55f,  1.04f, 0}, {1.81f,  0.84f, 0}, {1.76f, -0.78f, 0},
        {2.28f, -0.72f, 0}, {2.38f,  0.96f, 0}, {0.2f,  1.24f, 0}, {-1.75f, 1.22f, 0}, {-1.75f, 0.78f, 0}, {-1.75f, 0.0f, 0},
    };
    const Vec3 vcl2[14] = {
        {-2.22f, -0.85f, 0}, {-2.22f, -1.16f, 0}, {0.0f, -1.16f, 0}, {1.36f, -1.14f, 0},
        {1.29f,  0.84f, 0}, {1.55f,  1.04f, 0}, {1.81f,  0.84f, 0}, {1.76f, -0.78f, 0},
        {2.28f, -0.72f, 0}, {2.38f,  0.96f, 0}, {0.2f,  1.24f, 0}, {-1.26f, 1.22f, 0}, {-1.26f, 0.78f, 0}, {-1.75f, 0.0f, 0},
    };
    memcpy(sc->vc_loop_1, vcl1, sizeof(vcl1));
    memcpy(sc->vc_loop_2, vcl2, sizeof(vcl2));

    // Deterministic Copper Atom & Wire Lattice
    uint32_t rng = 42u;
    for (int i = 0; i < 22; i++) {
        float phi = acosf(1.0f - (2.0f * (i + 0.5f)) / 22.0f);
        float theta = PI_F * (1.0f + sqrtf(5.0f)) * i;
        float r = (i < 4) ? 0.16f : 0.36f + lcg_next(&rng) * 0.08f;
        sc->nucleons[i] = v3(r * sinf(phi) * cosf(theta), r * sinf(phi) * sinf(theta), r * cosf(phi));
        sc->nucleon_is_proton[i] = (i % 2 == 0);
    }

    sc->ion_count = 0;
    for (int c = 0; c < 6; c++) {
        for (int r = 0; r < 3; r++) {
            for (int d = 0; d < 2; d++) {
                float x = lerpf(-2.9f, 2.9f, (float)c / 5.0f);
                float y = (r - 1) * 0.82f;
                float z = (d - 0.5f) * 0.78f;
                if (hypotf(y, z) > 1.25f) continue;
                sc->copper_ions[sc->ion_count] = v3(x, y, z);
                sc->ion_phases[sc->ion_count] = c * 1.3f + r * 2.1f + d * 0.7f;
                sc->ion_count++;
            }
        }
    }

    uint32_t rng_w = 1337u;
    for (int i = 0; i < 28; i++) {
        sc->free_e[i].bx = lerpf(-3.1f, 3.1f, lcg_next(&rng_w));
        sc->free_e[i].by = lerpf(-0.9f, 0.9f, lcg_next(&rng_w));
        sc->free_e[i].bz = lerpf(-0.7f, 0.7f, lcg_next(&rng_w));
        sc->free_e[i].ax = 0.45f + lcg_next(&rng_w) * 0.55f;
        sc->free_e[i].ay = 0.28f + lcg_next(&rng_w) * 0.35f;
        sc->free_e[i].az = 0.22f + lcg_next(&rng_w) * 0.30f;
        sc->free_e[i].fx = 0.75f + lcg_next(&rng_w) * 0.95f; // 1/3 slower drift!
        sc->free_e[i].fy = 0.85f + lcg_next(&rng_w) * 1.05f;
        sc->free_e[i].fz = 0.68f + lcg_next(&rng_w) * 0.82f;
        sc->free_e[i].px = lcg_next(&rng_w) * 2.0f * PI_F;
        sc->free_e[i].py = lcg_next(&rng_w) * 2.0f * PI_F;
        sc->free_e[i].pz = lcg_next(&rng_w) * 2.0f * PI_F;
    }

    if (scenes_ch3_5_init(sc, vk) != 0) return -1;
    return scenes_extended_init(sc, vk);
}

// ---------------------------------------------------------------------------
// 28-Beat Deep-Dive Storyboard (Exact sum = 360.0s = 6:00 Vertical Reels/TikTok)
// No chapter badges, no "thanks for watching" end screen!
// ---------------------------------------------------------------------------
typedef struct {
    SceneId id;
    float dur;
    const char *headline;
    const char *caption;
    const char *sub_pill;
    float sub_offset;
} BeatSpec;

static BeatSpec BEATS[SC_COUNT] = {
    // 0: 0:00–0:11 (11s)
    { SC_ATOM, 11.0f,
      "WHAT IS <span foreground=\"#38bdf8\">ELECTRICITY</span>?",
      "Everything around you is made of tiny <b>atoms</b> — with lightweight <span foreground=\"#38bdf8\"><b>electrons (−)</b></span> orbiting their core.",
      NULL, 0.0f },
    // 1: 0:11–0:23 (12s)
    { SC_FREE_WIRE, 12.0f,
      "<span foreground=\"#38bdf8\">FREE</span> ELECTRONS",
      "Inside metals like <b>copper</b>, outer electrons easily break loose and hop randomly from atom to atom.",
      "No push yet → electrons just drift randomly", 3.6f },
    // 2: 0:23–0:36 (13s) — NEW 1
    { SC_MARBLE_INSTANT, 13.0f,
      "WHY LIGHTS TURN ON <span foreground=\"#fbbf24\">INSTANTLY</span>",
      "A wire is packed full like a tube of marbles. Push one in on the left, and one pops out the right <b>almost at light speed</b>.",
      "Each electron creeps ~0.1 mm/s — the PUSH is instant!", 4.2f },
    // 3: 0:36–0:50 (14s) — NEW 2
    { SC_INSIDE_BATTERY, 14.0f,
      "INSIDE A <span foreground=\"#fbbf24\">BATTERY</span>",
      "A chemical reaction pumps electrons to the <b>− end</b>. When chemicals run out it dies — a <b>charger</b> reverses the flow!",
      "Batteries don't create electrons — they pump them", 4.5f },
    // 4: 0:50–1:01 (11s)
    { SC_HERO_VOLTAGE, 11.0f,
      "<span foreground=\"#fbbf24\">VOLTAGE</span> PUSHES THE FLOW",
      "A battery creates an electrical push called <span foreground=\"#fbbf24\"><b>Voltage</b></span> — driving free electrons around the loop.",
      "− pushes electrons away · + pulls them back in", 3.5f },
    // 5: 1:01–1:13 (12s)
    { SC_HERO_BULB, 12.0f,
      "POWERING A <span foreground=\"#fbbf24\">LIGHT BULB</span>",
      "As electrons squeeze through the thin <b>tungsten filament</b>, friction heats it white-hot until it glows bright.",
      "⚡ Electricity is simply electrons doing work in a loop", 3.8f },
    // 6: 1:13–1:25 (12s) — NEW 3
    { SC_CONV_VS_ELECTRON, 12.0f,
      "WAIT: WHICH WAY DOES IT <span foreground=\"#fbbf24\">FLOW</span>?",
      "Real electrons flow <span foreground=\"#38bdf8\"><b>− to +</b></span>, yet diagrams draw <span foreground=\"#fbbf24\"><b>+ to −</b></span> because Ben Franklin guessed before electrons were found!",
      "Don't panic — the circuit math works either way!", 4.0f },
    // 7: 1:25–1:37 (12s)
    { SC_VOLTAGE_COMPARE, 12.0f,
      "MORE <span foreground=\"#fbbf24\">VOLTAGE</span> = FASTER <span foreground=\"#38bdf8\">FLOW</span>",
      "Higher <span foreground=\"#fbbf24\"><b>Voltage (V)</b></span> pushes harder — creating more <span foreground=\"#38bdf8\"><b>Current (A)</b></span> and a much brighter bulb.",
      "Voltage (V) = Push  ·  Current (A) = Flow Rate", 3.6f },
    // 8: 1:37–1:49 (12s)
    { SC_RESISTOR, 12.0f,
      "WHAT IS <span foreground=\"#fb7185\">RESISTANCE</span>?",
      "<span foreground=\"#fb7185\"><b>Resistance (Ω)</b></span> squeezes electron flow like a narrow pipe — slowing current and turning extra energy into heat.",
      "Measured in Ohms (Ω) · Controls how much current flows", 3.6f },
    // 9: 1:49–2:04 (15s) — NEW 4
    { SC_OHMS_LAW, 15.0f,
      "OHM'S LAW: <span foreground=\"#38bdf8\">I = V / R</span>",
      "Double the <span foreground=\"#fbbf24\"><b>Volts</b></span> and current doubles. Double the <span foreground=\"#fb7185\"><b>Ohms</b></span> and current cuts in half.",
      "The #1 rule that links Push, Flow & Resistance", 4.2f },
    // 10: 2:04–2:18 (14s) — NEW 5
    { SC_WATTS_POWER, 14.0f,
      "WHAT ARE <span foreground=\"#4ade80\">WATTS</span> (POWER)?",
      "<span foreground=\"#4ade80\"><b>Watts = Volts × Amps</b></span> measures total energy per second. Same 120V wall outlet — wildly different current!",
      "8W LED sips 0.07A · 1,500W Heater guzzles 12.5A!", 4.2f },
    // 11: 2:18–2:30 (12s)
    { SC_COND_INSUL, 12.0f,
      "<span foreground=\"#38bdf8\">CONDUCTORS</span> VS. <span foreground=\"#fb7185\">INSULATORS</span>",
      "<b>Conductors</b> like copper let electrons roam free. <b>Insulators</b> like rubber lock them tightly in place.",
      "That's why metal power cords are wrapped in plastic!", 3.6f },
    // 12: 2:30–2:42 (12s)
    { SC_SWITCH, 12.0f,
      "HOW A <span foreground=\"#4ade80\">SWITCH</span> WORKS",
      "Electrons need an unbroken loop. Flip a switch open, and the <b>air gap</b> halts the entire flow instantaneously.",
      "Air is an insulator — electrons can't jump the gap", 3.8f },
    // 13: 2:42–2:56 (14s) — UPGRADED QUIZ
    { SC_SERIES_QUIZ, 14.0f,
      "<span foreground=\"#fb7185\">SERIES</span> CIRCUITS",
      "In a <b>Series</b> circuit, devices share one single loop — if one bulb breaks, the open gap shuts off every bulb.",
      "One single break stops the entire loop", 6.4f },
    // 14: 2:56–3:10 (14s) — UPGRADED QUIZ
    { SC_PARALLEL_QUIZ, 14.0f,
      "<span foreground=\"#4ade80\">PARALLEL</span> CIRCUITS",
      "In a <b>Parallel</b> circuit, each bulb gets its own independent lane — if one fails, the rest stay bright!",
      "Your home is wired in parallel so outlets work solo", 6.4f },
    // 15: 3:10–3:22 (12s)
    { SC_SHORT_CIRCUIT, 12.0f,
      "DANGER: <span foreground=\"#fb7185\">SHORT CIRCUITS</span>",
      "If bare wires bypass the bulb with almost zero resistance, current spikes massively — heating the wire red-hot!",
      "Uncontrolled short circuits can start electrical fires", 4.2f },
    // 16: 3:22–3:36 (14s) — NEW 6
    { SC_FUSE, 14.0f,
      "HOW A <span foreground=\"#4ade80\">FUSE</span> SAVES YOUR HOME",
      "A <b>fuse</b> puts a super-thin weak link in the loop. During a surge, it melts and snaps first — cutting power instantly!",
      "Circuit breakers do the same thing, just resettable", 7.4f },
    // 17: 3:36–3:50 (14s) — NEW 7
    { SC_CAPACITOR, 14.0f,
      "<span foreground=\"#38bdf8\">CAPACITORS</span>: MINI ENERGY TANKS",
      "Two metal plates separated by an insulator store charge fast — then dump it in a bright burst even after power disconnects!",
      "Used in camera flashes, defibrillators & power filters", 5.0f },
    // 18: 3:50–4:03 (13s) — NEW 8
    { SC_DIODE, 13.0f,
      "<span foreground=\"#4ade80\">DIODES</span>: ONE-WAY VALVES",
      "A <b>diode</b> lets electrons flow freely in one direction, then slams shut like a check valve if voltage pushes backward.",
      "LEDs are simply Light-Emitting Diodes (cool & efficient!)", 4.2f },
    // 19: 4:03–4:15 (12s)
    { SC_DC, 12.0f,
      "<span foreground=\"#fbbf24\">DIRECT</span> CURRENT (DC)",
      "Batteries produce <span foreground=\"#fbbf24\"><b>Direct Current (DC)</b></span> — electrons march steadily in one constant direction.",
      "Powers phones, laptops, LEDs, EVs & solar panels", 3.6f },
    // 20: 4:15–4:27 (12s)
    { SC_AC, 12.0f,
      "<span foreground=\"#38bdf8\">ALTERNATING</span> CURRENT (AC)",
      "Wall outlets deliver <span foreground=\"#38bdf8\"><b>Alternating Current (AC)</b></span> — electrons wiggle back and forth 50 to 60 times every second.",
      "Back-and-forth energy still heats filaments & runs motors!", 3.6f },
    // 21: 4:27–4:41 (14s) — NEW 9
    { SC_PHONE_CHARGER, 14.0f,
      "HOW YOUR <span foreground=\"#4ade80\">PHONE CHARGER</span> WORKS",
      "Your wall gives wavy <b>AC</b>, but phones need flat <b>DC</b>. Inside the brick: 4 diodes flip the wave, and a capacitor smooths it!",
      "Wavy AC → Rectifier Diodes → Smoothing Cap → 5V DC", 4.5f },
    // 22: 4:41–4:53 (12s)
    { SC_GENERATOR, 12.0f,
      "HOW <span foreground=\"#fbbf24\">GENERATORS</span> WORK",
      "Spinning a <b>magnet</b> inside a copper coil pushes electrons back and forth — turning motion into electricity.",
      "Wind, hydro, nuclear & steam plants all spin magnets", 3.8f },
    // 23: 4:53–5:07 (14s) — NEW 10
    { SC_MOTOR, 14.0f,
      "<span foreground=\"#38bdf8\">ELECTRIC MOTORS</span>: THE REVERSE!",
      "Run a generator backward: send current into a coil between magnets, and magnetic force <b>spins the shaft</b>!",
      "Powers fans, blenders, drones & electric car wheels", 4.2f },
    // 24: 5:07–5:22 (15s) — NEW 11
    { SC_TRANSFORMER, 15.0f,
      "INSIDE A <span foreground=\"#fbbf24\">TRANSFORMER</span>",
      "AC in a 4-turn coil builds a changing magnetic field in an iron ring — inducing <b>3× higher voltage</b> in a 12-turn coil!",
      "Higher volts = lower current = far less heat lost in lines", 4.5f },
    // 25: 5:22–5:35 (13s)
    { SC_POWER_GRID, 13.0f,
      "FROM PLANT TO <span foreground=\"#fbbf24\">YOUR HOME</span>",
      "<b>Transformers</b> step voltage way up to cross miles of pylons efficiently, then step it safely down for your street.",
      "High voltage for travel · Safe voltage for home", 3.8f },
    // 26: 5:35–5:49 (14s) — NEW 12
    { SC_BIRD_SAFETY, 14.0f,
      "WHY <span foreground=\"#4ade80\">BIRDS</span> DON'T GET SHOCKED",
      "Both feet touch the same 10,000V wire — <b>zero voltage difference</b>, so zero current flows through the bird! Touching ground creates the shock.",
      "Your plug's 3rd prong gives stray current a safe path to Earth", 7.2f },
    // 27: 5:49–6:00 (11s) — CLEAN RECAP (No "Thanks for watching"!)
    { SC_RECAP_4, 11.0f,
      "ELECTRICITY IN <span foreground=\"#38bdf8\">4 ESSENTIALS</span>",
      "From tiny atoms to city power grids — electricity is simply <b>electrons pushed around a loop to do work</b>.",
      NULL, 0.0f },
};

// ---------------------------------------------------------------------------
// 5-Part Instagram Reels / TikTok Episode Partition (65s - 79s per episode!)
//   Part 1 (0..5):   73s  Atoms, Free Electrons, Instant Push, Inside Battery, Voltage & Bulb
//   Part 2 (6..11):  77s  Flow Direction, 1.5V vs 3V, Resistance, Ohm's Law, Watts, Conductors
//   Part 3 (12..16): 66s  Switch, Series Quiz, Parallel Quiz, Short Circuit, Fuse
//   Part 4 (17..21): 65s  Capacitor, Diode, DC, AC, Phone Charger
//   Part 5 (22..27): 79s  Generator, Electric Motor, Transformer, Power Grid, Birds, 4-Key Recap
// ---------------------------------------------------------------------------
static int g_narrated = 0;

void scene_set_beat_durs(const float *durs, int count) {
    for (int i = 0; i < count && i < SC_COUNT; i++) {
        if (durs[i] > 0.5f) BEATS[i].dur = durs[i];
    }
}

void scene_set_narrated(int enabled) {
    g_narrated = enabled ? 1 : 0;
}

void scene_get_part_range(int part, float *out_start, float *out_dur) {
    static const int part_bounds[5][2] = {
        {  0,  5 }, // Part 1: 73s (or audio-synced)
        {  6, 11 }, // Part 2: 77s
        { 12, 16 }, // Part 3: 66s
        { 17, 21 }, // Part 4: 65s
        { 22, 27 }, // Part 5: 79s
    };
    if (part < 1 || part > 5) {
        float tot = 0.0f;
        for (int i = 0; i < SC_COUNT; i++) tot += BEATS[i].dur;
        *out_start = 0.0f;
        *out_dur = tot;
        return;
    }
    int b0 = part_bounds[part - 1][0];
    int b1 = part_bounds[part - 1][1];
    float s = 0.0f, d = 0.0f;
    for (int i = 0; i < b0; i++) s += BEATS[i].dur;
    for (int i = b0; i <= b1; i++) d += BEATS[i].dur;
    *out_start = s;
    *out_dur = d;
}

// ---------------------------------------------------------------------------
// Master 28-Beat Render Entry Point (supports full 360s OR individual Parts 1..5)
// ---------------------------------------------------------------------------
void scene_render_frame(ElectricityScene *sc, VkEngine *vk, HudCairo *hud, float local_t, float part_start, float part_dur, uint8_t **out_rgba) {
    float t = part_start + local_t;
    float accum = 0.0f;
    int beat_idx = SC_COUNT - 1;
    float beat_start = 0.0f;
    float beat_dur = BEATS[SC_COUNT - 1].dur;

    for (int i = 0; i < SC_COUNT; i++) {
        float d = BEATS[i].dur;
        if (t < accum + d || i == SC_COUNT - 1) {
            beat_idx = i;
            beat_start = accum;
            beat_dur = d;
            break;
        }
        accum += d;
    }

    SceneId sid = BEATS[beat_idx].id;
    float lt = clampf(t - beat_start, 0.0f, beat_dur);
    float u = ease_in_out_cubic(clampf(lt / beat_dur, 0.0f, 1.0f));

    // 1. Camera Choreography per scene (smooth gentle fly-ins!)
    Vec3 cam_pos = v3(0, 0.9f, 14.2f);
    Vec3 cam_look = v3(0, 0.22f, 0);

    switch (sid) {
        case SC_ATOM:
            cam_pos = v3(lerpf(-0.35f, 0.30f, u), lerpf(0.55f, 0.38f, u), lerpf(11.4f, 9.8f, u));
            cam_look = v3(0.0f, 0.12f, 0.0f);
            break;
        case SC_FREE_WIRE:
            cam_pos = v3(lerpf(-0.45f, 0.45f, u), lerpf(0.55f, 0.42f, u), lerpf(11.2f, 10.0f, u));
            cam_look = v3(0.0f, 0.15f, 0.0f);
            break;
        case SC_MARBLE_INSTANT:
            cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.72f, lerpf(15.8f, 14.8f, u));
            cam_look = v3(0.10f, 0.35f, 0.0f);
            break;
        case SC_INSIDE_BATTERY:
            cam_pos = v3(lerpf(-0.45f, 0.45f, u), 0.78f, lerpf(14.4f, 13.4f, u));
            cam_look = v3(0.10f, 0.32f, 0.0f);
            break;
        case SC_HERO_VOLTAGE:
            cam_pos = v3(lerpf(-0.20f, 0.15f, u), lerpf(1.15f, 0.95f, u), lerpf(14.8f, 13.8f, u));
            cam_look = v3(0.0f, 0.22f, 0.0f);
            break;
        case SC_HERO_BULB:
            cam_pos = v3(lerpf(0.15f, 0.85f, u), lerpf(0.95f, 0.82f, u), lerpf(13.8f, 11.4f, u));
            cam_look = v3(lerpf(0.0f, 0.48f, u), lerpf(0.22f, 0.35f, u), 0.0f);
            break;
        case SC_CONV_VS_ELECTRON:
            cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.95f, lerpf(14.8f, 13.8f, u));
            cam_look = v3(0.0f, 0.30f, 0.0f);
            break;
        case SC_VOLTAGE_COMPARE:
            cam_pos = v3(0.0f, 0.65f, 15.2f);
            cam_look = v3(0.0f, 0.28f, 0.0f);
            break;
        case SC_RESISTOR:
            cam_pos = v3(lerpf(-0.4f, 0.4f, u), 0.75f, lerpf(11.8f, 10.6f, u));
            cam_look = v3(0.0f, 0.25f, 0.0f);
            break;
        case SC_OHMS_LAW:
            cam_pos = v3(0.0f, 0.78f, 15.8f);
            cam_look = v3(-0.10f, 0.25f, 0.0f);
            break;
        case SC_WATTS_POWER:
            cam_pos = v3(0.0f, 0.50f, 15.2f);
            cam_look = v3(0.0f, 0.22f, 0.0f);
            break;
        case SC_COND_INSUL:
            cam_pos = v3(0.0f, 0.65f, 14.0f);
            cam_look = v3(0.0f, 0.25f, 0.0f);
            break;
        case SC_SWITCH:
        case SC_FUSE:
            cam_pos = v3(0.0f, 1.05f, 14.6f);
            cam_look = v3(0.0f, 0.28f, 0.0f);
            break;
        case SC_SERIES_QUIZ:
            cam_pos = v3(0.0f, 0.95f, 15.4f);
            cam_look = v3(0.05f, 0.28f, 0.0f);
            break;
        case SC_PARALLEL_QUIZ:
            cam_pos = v3(0.0f, 0.95f, 15.6f);
            cam_look = v3(0.05f, 0.28f, 0.0f);
            break;
        case SC_SHORT_CIRCUIT:
            cam_pos = v3(0.0f, 1.0f, 14.6f);
            cam_look = v3(0.0f, 0.26f, 0.0f);
            break;
        case SC_CAPACITOR:
            cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.88f, lerpf(15.2f, 14.2f, u));
            cam_look = v3(0.0f, 0.30f, 0.0f);
            break;
        case SC_DIODE:
            cam_pos = v3(lerpf(-0.30f, 0.30f, u), 0.85f, lerpf(16.0f, 15.0f, u));
            cam_look = v3(-0.05f, 0.32f, 0.0f);
            break;
        case SC_DC:
        case SC_AC:
            cam_pos = v3(0.0f, 1.05f, 15.4f);
            cam_look = v3(0.05f, 0.35f, 0.0f);
            break;
        case SC_PHONE_CHARGER:
            cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.65f, lerpf(15.2f, 14.4f, u));
            cam_look = v3(0.0f, 0.22f, 0.0f);
            break;
        case SC_GENERATOR:
            cam_pos = v3(lerpf(-0.4f, 0.4f, u), 0.78f, lerpf(16.2f, 15.0f, u));
            cam_look = v3(0.0f, -0.10f, 0.0f);
            break;
        case SC_MOTOR:
            cam_pos = v3(lerpf(-0.45f, 0.45f, u), 0.95f, lerpf(14.4f, 13.4f, u));
            cam_look = v3(0.0f, 0.32f, 0.0f);
            break;
        case SC_TRANSFORMER:
            cam_pos = v3(lerpf(-0.40f, 0.40f, u), 0.85f, lerpf(14.6f, 13.6f, u));
            cam_look = v3(0.0f, 0.30f, 0.0f);
            break;
        case SC_POWER_GRID:
            // Pulled slightly wider so full left wind-turbine blade stays 100% inside frame!
            cam_pos = v3(lerpf(-0.35f, 0.35f, u), 1.45f, lerpf(21.4f, 20.0f, u));
            cam_look = v3(0.0f, 0.15f, 0.0f);
            break;
        case SC_BIRD_SAFETY:
            cam_pos = v3(lerpf(-0.30f, 0.30f, u), 0.70f, lerpf(14.4f, 13.4f, u));
            cam_look = v3(0.0f, 0.25f, 0.0f);
            break;
        case SC_RECAP_4:
        default:
            cam_pos = v3(0.0f, 0.4f, 10.5f);
            cam_look = v3(0.0f, 0.2f, 0.0f);
            break;
    }

    Vec3 cam_right, cam_up;
    Mat4 view = m4_look_at(cam_pos, cam_look, v3(0, 1, 0), &cam_right, &cam_up);
    Mat4 proj = m4_perspective_vk(40.0f * (PI_F / 180.0f), (float)vk->width / (float)vk->height, 0.1f, 100.0f);
    Mat4 vp = m4_mul(proj, view);

    // 2. Dynamic 3D PointLight prepass
    Vec3 light_pos = v3(1.1f, 1.2f, 0.25f);
    float light_int = 0.0f;
    Mat4 hero_circ_m = m4_identity();
    float hero_heat = 0.0f;
    float hero_lc = 0.0f;

    if (sid == SC_HERO_VOLTAGE || sid == SC_HERO_BULB) {
        float d_v = BEATS[SC_HERO_VOLTAGE].dur;
        float d_b = BEATS[SC_HERO_BULB].dur;
        hero_lc = (sid == SC_HERO_VOLTAGE) ? lt : (d_v + lt);
        float cs = lerpf(0.78f, 0.96f, ease_out_cubic(clampf(hero_lc / 0.95f, 0.0f, 1.0f)));
        float yaw = lerpf(-0.18f, 0.14f, ease_in_out_cubic(clampf(hero_lc / (d_v + d_b), 0.0f, 1.0f)));
        hero_circ_m = m4_trs(v3(-0.34f, 0.72f, 0.0f), v3(0.11f, yaw, 0.0f), v3(cs, cs, cs));
        if (g_narrated) {
            // In narrated mode, ramp filament glow right as narrator describes tungsten heating white-hot!
            float b_lt = (sid == SC_HERO_BULB) ? lt : -1.0f;
            hero_heat = (b_lt < 0.0f) ? 0.0f : ease_in_out_cubic(clampf((b_lt - 2.4f) / 6.2f, 0.0f, 1.0f));
        } else {
            hero_heat = ease_in_out_cubic(clampf((hero_lc - (d_v - 1.5f)) / 3.8f, 0.0f, 1.0f));
        }
        light_pos = m4_mul_point(hero_circ_m, v3(1.48f, 0.55f, 0.25f));
        light_int = hero_heat * 20.0f * (1.0f + sinf(t * 9.5f) * 0.025f * hero_heat);
    } else if (sid == SC_VOLTAGE_COMPARE) {
        light_pos = v3(1.35f, -0.45f, 0.4f);
        light_int = 18.0f * smoothstepf(0.4f, 1.5f, lt);
    } else if (sid == SC_MARBLE_INSTANT || sid == SC_INSIDE_BATTERY || sid == SC_CONV_VS_ELECTRON ||
               sid == SC_OHMS_LAW || sid == SC_WATTS_POWER || sid == SC_FUSE ||
               sid == SC_CAPACITOR || sid == SC_DIODE || sid == SC_PHONE_CHARGER ||
               sid == SC_MOTOR || sid == SC_TRANSFORMER || sid == SC_BIRD_SAFETY) {
        scenes_extended_prepass_light(sc, sid, t, lt, beat_dur, &light_pos, &light_int);
    } else {
        scenes_ch3_5_prepass_light(sc, sid, t, lt, beat_dur, &light_pos, &light_int);
    }

    FrameUBO ubo = {
        .viewProj = vp,
        .camPos = v4(cam_pos.x, cam_pos.y, cam_pos.z, 1.0f),
        .camRight = v4(cam_right.x, cam_right.y, cam_right.z, 0.0f),
        .camUp = v4(cam_up.x, cam_up.y, cam_up.z, 0.0f),
        .bulbLight = v4(light_pos.x, light_pos.y, light_pos.z, light_int),
    };
    vk_engine_begin_frame(vk, &ubo);

    // 3. Populate Clean Vertical HUD Copy & Smooth Transitions (NO chapter badge, NO end footer!)
    HudState st;
    memset(&st, 0, sizeof(st));
    st.summary_local_t = -1.0f;
    st.progress = clampf(local_t / (part_dur > 0.1f ? part_dur : 360.0f), 0.0f, 1.0f);

    // Smooth cinematic 0.24s dip-to-dark veil between distinct 3D scenes (skip continuous Hero Voltage -> Bulb!)
    float dip_in  = (sid == SC_HERO_BULB) ? 0.0f : (1.0f - smoothstepf(0.0f, 0.24f, lt));
    float dip_out = (sid == SC_HERO_VOLTAGE || sid == SC_RECAP_4) ? 0.0f : smoothstepf(beat_dur - 0.24f, beat_dur, lt);
    // Also fade cleanly out at the very end of any episode
    float ep_out = smoothstepf(part_dur - 0.35f, part_dur, local_t);
    st.transition_dim = fmaxf(fmaxf(dip_in, dip_out), ep_out * 0.85f);

    const BeatSpec *bc = &BEATS[beat_idx];
    float fade_in = smoothstepf(0.0f, 0.50f, lt);
    float fade_out = (sid != SC_RECAP_4) ? (1.0f - smoothstepf(beat_dur - 0.42f, beat_dur, lt)) : 1.0f;
    float cap_in = smoothstepf(0.30f, 0.85f, lt);

    st.headline_markup = bc->headline;
    st.caption_markup = g_narrated ? NULL : bc->caption;
    st.head_opacity = fade_in * fade_out;
    st.head_slide_y = (1.0f - ease_out_cubic(fade_in)) * 16.0f;
    st.cap_opacity = g_narrated ? 0.0f : (cap_in * fade_out);
    st.cap_slide_y = (1.0f - ease_out_cubic(cap_in)) * 20.0f;

    if (bc->sub_pill) {
        float sub_off = g_narrated ? (beat_dur * 0.48f) : bc->sub_offset;
        float sp_in = smoothstepf(sub_off, sub_off + 0.55f, lt);
        st.sub_pill_text = bc->sub_pill;
        st.sub_opacity = sp_in * fade_out;
        st.sub_slide_y = (1.0f - ease_out_cubic(sp_in)) * 12.0f;
    }

    // 4. Render Active 3D Scene!
    if (sid == SC_ATOM) {
        // 3D COPPER ATOM
        float scale = lerpf(0.86f, 1.0f, ease_out_cubic(clampf(lt / 1.2f, 0.0f, 1.0f))) *
                      lerpf(1.0f, 0.35f, smoothstepf(beat_dur - 0.7f, beat_dur, lt));
        Mat4 atom_m = m4_trs(v3(0.0f, 0.42f, 0.0f), v3(sinf(lt * 0.34f) * 0.08f, lt * 0.19f, 0.0f), v3(scale, scale, scale));
        Mat4 nuc_m = m4_mul(atom_m, m4_euler_xyz(lt * 0.24f, -lt * 0.36f, 0.0f));

        for (int i = 0; i < 22; i++) {
            Mat4 nm = m4_mul(nuc_m, m4_trs(sc->nucleons[i], v3(0, 0, 0), v3(0.24f, 0.24f, 0.24f)));
            PbrPush p = sc->nucleon_is_proton[i]
                ? sc_make_pbr(nm, v4(0.98f, 0.24f, 0.38f, 1.0f), v4(0.88f, 0.10f, 0.26f, 0.75f), 0.28f, 0.25f, 0.0f, 0.0f)
                : sc_make_pbr(nm, v4(0.56f, 0.64f, 0.74f, 1.0f), v4(0.10f, 0.14f, 0.22f, 0.20f), 0.32f, 0.58f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &p, 0);
        }

        const struct { float r, tx, ty, tz, spd, phase; int count; } orbits[3] = {
            {1.25f,  0.95f,  0.35f,  0.20f, 1.22f, 0.4f, 2},
            {1.68f, -0.85f,  0.55f,  0.75f, 0.88f, 1.1f, 3},
            {2.02f,  0.38f, -0.50f, -0.40f, 0.68f, 2.2f, 2},
        };
        Vec3 tracked_e = v3(1.2f, 0, 0);
        int ei = 0;
        for (int s = 0; s < 3; s++) {
            Mat4 shell_m = m4_mul(atom_m, m4_euler_xyz(orbits[s].tx, orbits[s].ty, orbits[s].tz));
            PbrPush rp = sc_make_pbr(shell_m, v4(0.22f, 0.74f, 0.97f, 0.28f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_orbit[s], &rp, 1);
            for (int k = 0; k < orbits[s].count; k++) {
                float ang = orbits[s].phase + ((float)k / orbits[s].count) * 2.0f * PI_F + lt * orbits[s].spd;
                Vec3 lp = v3(cosf(ang) * orbits[s].r, sinf(ang) * orbits[s].r, 0.0f);
                sc_draw_electron(vk, sc, shell_m, lp, 1.15f, 0.92f);
                if (ei == 2) tracked_e = m4_mul_point(shell_m, lp);
                ei++;
            }
        }
        Vec3 nw = m4_mul_point(atom_m, v3(0, 0, 0));
        GlowPush ng = { .centerAndSize = v4(nw.x, nw.y, nw.z, 1.25f), .colorInner = v4(1.0f, 0.65f, 0.72f, 0.58f), .colorOuter = v4(0.95f, 0.22f, 0.38f, 0.0f) };
        vk_engine_draw_glow(vk, &ng);

        float nop = smoothstepf(1.4f, 2.1f, lt) * fade_out;
        float eop = smoothstepf(2.4f, 3.1f, lt) * fade_out;
        sc_add_callout(&st, vp, vk->width, vk->height, v3(0, 0.42f, 0.42f), -245.0f, -225.0f, "Nucleus (+)", THEME_CORAL, nop);
        sc_add_callout(&st, vp, vk->width, vk->height, tracked_e, 165.0f, 160.0f, "Electrons (−)", THEME_CYAN, eop);
    }
    else if (sid == SC_FREE_WIRE) {
        // CUTAWAY COPPER WIRE
        float s = lerpf(0.54f, 0.74f, ease_out_cubic(clampf(lt / 0.85f, 0.0f, 1.0f))) *
                  lerpf(1.0f, 0.48f, smoothstepf(beat_dur - 0.7f, beat_dur, lt));
        float yaw = lerpf(-0.24f, 0.18f, u);
        Mat4 wm = m4_trs(v3(0.0f, 0.48f, 0.0f), v3(0.14f + sinf(lt * 0.45f) * 0.03f, yaw, -0.08f), v3(s, s, s));
        Mat4 cyl_rot = m4_mul(wm, m4_rot_z(PI_F * 0.5f));

        PbrPush p_back = sc_make_pbr(cyl_rot, v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_back, &p_back, 0);
        PbrPush p_in = sc_make_pbr(cyl_rot, v4(0.14f, 0.07f, 0.04f, 1.0f), v4(0, 0, 0, 0), 0.55f, 0.50f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_inner, &p_in, 0);

        for (int side = -1; side <= 1; side += 2) {
            Mat4 rm = m4_mul(wm, m4_trs(v3(side * 3.8f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.58f, 1.58f, 1.58f)));
            PbrPush pr = sc_make_pbr(rm, v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 0);
        }

        Vec3 sample_ion_w = v3(0, 0, 0);
        for (int i = 0; i < sc->ion_count; i++) {
            Vec3 b = sc->copper_ions[i];
            float ph = sc->ion_phases[i];
            Vec3 p = v3(b.x + sinf(t * 3.4f + ph) * 0.022f, b.y + cosf(t * 3.8f + ph) * 0.022f, b.z + sinf(t * 3.1f + ph * 1.3f) * 0.022f);
            Mat4 im = m4_mul(wm, m4_trs(p, v3(0, 0, 0), v3(0.28f, 0.28f, 0.28f)));
            PbrPush pi = sc_make_pbr(im, v4(0.92f, 0.45f, 0.24f, 1.0f), v4(0.62f, 0.18f, 0.05f, 0.50f), 0.24f, 0.68f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pi, 0);
            if (i == 2) sample_ion_w = m4_mul_point(wm, p);
        }

        Vec3 hero_fe_w = v3(0, 0, 0);
        for (int i = 0; i < 28; i++) {
            float x = clampf(sc->free_e[i].bx + sinf(t * sc->free_e[i].fx + sc->free_e[i].px) * sc->free_e[i].ax, -3.3f, 3.3f);
            float y = clampf(sc->free_e[i].by + cosf(t * sc->free_e[i].fy + sc->free_e[i].py) * sc->free_e[i].ay, -1.15f, 1.15f);
            float z = clampf(sc->free_e[i].bz + sinf(t * sc->free_e[i].fz + sc->free_e[i].pz) * sc->free_e[i].az, -0.70f, 1.10f);
            sc_draw_electron(vk, sc, wm, v3(x, y, z), 1.0f, 0.90f);
            if (i == 10) hero_fe_w = m4_mul_point(wm, v3(x, y, z));
        }

        PbrPush p_glass = sc_make_pbr(cyl_rot, v4(0.96f, 0.62f, 0.06f, 0.09f), v4(0, 0, 0, 0), 0.12f, 0.10f, 1.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_front_glass, &p_glass, 1);

        float lop = smoothstepf(0.8f, 1.5f, lt) * fade_out;
        sc_add_callout(&st, vp, vk->width, vk->height, sample_ion_w, -75.0f, -245.0f, "Copper Atoms", THEME_CORAL, lop);
        sc_add_callout(&st, vp, vk->width, vk->height, hero_fe_w, 60.0f, 245.0f, "Free Electrons (−)", THEME_CYAN, lop);
    }
    else if (sid == SC_HERO_VOLTAGE || sid == SC_HERO_BULB) {
        // BATTERY VOLTAGE + POWERING LIGHT BULB
        float power_on = smoothstepf(1.5f, 2.8f, hero_lc);

        sc_draw_floor_grid(vk, sc, hero_circ_m, -2.25f);
        Mat4 batt_m = m4_mul(hero_circ_m, m4_translate(v3(-1.72f, -0.35f, 0.0f)));
        Mat4 bulb_m = m4_mul(hero_circ_m, m4_translate(v3( 1.48f, -0.55f, 0.0f)));

        sc_draw_battery(vk, sc, batt_m, power_on, t);
        sc_draw_bulb_opaque(vk, sc, bulb_m, hero_heat, t, 0);

        const Vec3 clips[4] = { {-1.72f, -1.62f, 0}, {-1.72f, 1.02f, 0}, {1.22f, -1.52f, 0}, {1.78f, -1.52f, 0} };
        for (int i = 0; i < 4; i++) {
            PbrPush pcl = sc_make_pbr(m4_mul(hero_circ_m, m4_trs(clips[i], v3(0, 0, 0), v3(0.18f, 0.18f, 0.18f))),
                                      v4(0.85f, 0.47f, 0.27f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcl, 0);
        }

        float flow_t = hero_lc > 1.6f ? (hero_lc - 1.6f) : 0.0f;
        float speed = 0.098f, ramp = 1.4f;
        float dist = (flow_t < ramp) ? (0.5f * speed * flow_t * flow_t) / ramp : (0.5f * speed * ramp + speed * (flow_t - ramp));
        for (int i = 0; i < 34; i++) {
            float uu = fmodf(((float)i / 34.0f) + dist, 1.0f);
            Vec3 p = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue;
            float j = (1.0f - power_on) * 0.04f, js = i * 1.93f;
            Vec3 jp = v3(p.x + sinf(t * 5.2f + js) * j, p.y + cosf(t * 5.6f + js) * j, p.z + sinf(t * 4.8f + js) * j);
            sc_draw_electron(vk, sc, hero_circ_m, jp, 0.92f, lerpf(0.75f, 1.0f, power_on));
        }

        PbrPush pcore = sc_make_pbr(hero_circ_m, v4(0.22f, 0.74f, 0.97f, lerpf(0.08f, 0.34f, power_on)), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_circuit_core_low, &pcore, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_core_up, &pcore, 1);

        PbrPush pwire = sc_make_pbr(hero_circ_m, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pwire, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pwire, 1);

        float chev_op = smoothstepf(2.2f, 3.2f, hero_lc) * (1.0f - smoothstepf(10.5f, 11.4f, hero_lc)) * 0.72f;
        if (chev_op > 0.01f) {
            const struct { Vec3 pos; float rz; } chevs[5] = {
                { {-0.35f, -2.08f, 0.22f}, -PI_F * 0.5f }, { { 0.45f, -2.08f, 0.22f}, -PI_F * 0.5f },
                { { 2.58f,  0.35f, 0.22f},  0.0f },        { { 0.35f,  2.02f, 0.22f},  PI_F * 0.5f },
                { {-0.55f,  2.02f, 0.22f},  PI_F * 0.5f },
            };
            for (int c = 0; c < 5; c++) {
                PbrPush pch = sc_make_pbr(m4_mul(hero_circ_m, m4_trs(chevs[c].pos, v3(0, 0, chevs[c].rz), v3(1, 1, 1))),
                                          v4(0.22f, 0.74f, 0.97f, chev_op), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
                vk_engine_draw_mesh(vk, sc->m_cone, &pch, 1);
            }
        }

        sc_draw_bulb_glass_and_glow(vk, sc, bulb_m, hero_heat, t, 0.0f);

        if (sid == SC_HERO_VOLTAGE) {
            float op3 = smoothstepf(1.2f, 2.0f, lt) * fade_out;
            sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(batt_m, v3(0, 1.35f, 0)), 165.0f, -120.0f, "+ Attracts", THEME_CORAL, op3);
            sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(batt_m, v3(0, -1.25f, 0)), 190.0f, 110.0f, "− Pushes Electrons", THEME_CYAN, op3);
        } else {
            float op4 = smoothstepf(0.5f, 1.3f, lt) * fade_out;
            sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(bulb_m, v3(0, 1.05f, 0.1f)), -185.0f, -225.0f, "Hot Filament Glows", THEME_GOLD, op4);
            sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(hero_circ_m, v3(-0.35f, -2.08f, 0)), 15.0f, -115.0f, "Electric Current", THEME_CYAN, op4);
        }
    }
    else if (sid == SC_VOLTAGE_COMPARE) {
        // VOLTAGE VS CURRENT (Stacked 1.5V Top vs 3.0V Bottom!)
        float s = lerpf(0.86f, 1.0f, ease_out_cubic(clampf(lt / 0.7f, 0.0f, 1.0f)));
        float yaw = lerpf(-0.14f, 0.14f, u);
        Mat4 root_m = m4_trs(v3(0.0f, 0.35f, 0.0f), v3(0.08f, yaw, 0.0f), v3(s, s, s));

        PbrPush pdiv = sc_make_pbr(m4_mul(root_m, m4_trs(v3(0, 0.34f, 0), v3(0, 0, 0), v3(5.6f, 0.028f, 0.02f))),
                                   v4(0.25f, 0.34f, 0.48f, 0.75f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &pdiv, 1);

        Mat4 top_m = m4_mul(root_m, m4_translate(v3(-0.2f, 1.82f, 0.0f)));
        Mat4 tb_m = m4_mul(top_m, m4_trs(v3(-1.75f, 0, 0), v3(0, 0, 0), v3(0.62f, 0.62f, 0.62f)));
        Mat4 tbulb_m = m4_mul(top_m, m4_trs(v3(1.55f, -0.18f, 0), v3(0, 0, 0), v3(0.62f, 0.62f, 0.62f)));
        float h_top = 0.42f * smoothstepf(0.2f, 1.2f, lt);
        sc_draw_battery(vk, sc, tb_m, 0.65f, t);
        sc_draw_bulb_opaque(vk, sc, tbulb_m, h_top, t, 0);

        float d_top = fmodf(lt * 0.095f, 1.0f);
        for (int i = 0; i < 18; i++) {
            Vec3 p = catmull_rom_eval(sc->vc_loop_1, 14, fmodf((float)i / 18.0f + d_top, 1.0f), 1);
            if (p.x < -1.25f && p.y > -0.78f && p.y < 0.72f) continue;
            sc_draw_electron(vk, sc, top_m, p, 0.72f, 0.85f);
        }
        PbrPush pw_t = sc_make_pbr(top_m, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_vc_low_1, &pw_t, 1);
        vk_engine_draw_mesh(vk, sc->m_vc_up_1, &pw_t, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, tbulb_m, h_top, t, 0.0f);

        Mat4 bot_m = m4_mul(root_m, m4_translate(v3(-0.2f, -1.12f, 0.0f)));
        Mat4 bb1_m = m4_mul(bot_m, m4_trs(v3(-2.22f, 0, 0), v3(0, 0, 0), v3(0.62f, 0.62f, 0.62f)));
        Mat4 bb2_m = m4_mul(bot_m, m4_trs(v3(-1.26f, 0, 0), v3(0, 0, 0), v3(0.62f, 0.62f, 0.62f)));
        Mat4 bbulb_m = m4_mul(bot_m, m4_trs(v3(1.55f, -0.18f, 0), v3(0, 0, 0), v3(0.62f, 0.62f, 0.62f)));
        float h_bot = 1.18f * smoothstepf(0.4f, 1.5f, lt);
        sc_draw_battery(vk, sc, bb1_m, 1.0f, t * 1.4f);
        sc_draw_battery(vk, sc, bb2_m, 1.0f, t * 1.4f);
        PbrPush pj = sc_make_pbr(m4_mul(bot_m, m4_trs(v3(-1.74f, 0.0f, -0.35f), v3(0, 0, -0.52f), v3(0.055f, 1.85f, 0.055f))),
                                 v4(0.85f, 0.47f, 0.27f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pj, 0);

        sc_draw_bulb_opaque(vk, sc, bbulb_m, h_bot, t, 0);
        float d_bot = fmodf(lt * 0.24f, 1.0f);
        for (int i = 0; i < 26; i++) {
            Vec3 p = catmull_rom_eval(sc->vc_loop_2, 14, fmodf((float)i / 26.0f + d_bot, 1.0f), 1);
            if (p.x < -0.95f && p.y > -0.78f && p.y < 0.72f) continue;
            sc_draw_electron(vk, sc, bot_m, p, 0.74f, 1.0f);
        }
        PbrPush pw_b = sc_make_pbr(bot_m, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_vc_low_2, &pw_b, 1);
        vk_engine_draw_mesh(vk, sc->m_vc_up_2, &pw_b, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bbulb_m, h_bot, t, 0.0f);

        float op = smoothstepf(0.6f, 1.3f, lt) * fade_out;
        sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(top_m, v3(-0.2f, 1.25f, 0)), 15.0f, -62.0f, "1.5V · Slow Flow · Dim Light", THEME_CYAN, op);
        sc_add_callout(&st, vp, vk->width, vk->height, m4_mul_point(bot_m, v3(-0.2f, 1.25f, 0)), 15.0f, -55.0f, "3.0V · Fast Flow · Bright Light", THEME_GOLD, op);
    }
    else if (sid == SC_MARBLE_INSTANT || sid == SC_INSIDE_BATTERY || sid == SC_CONV_VS_ELECTRON ||
             sid == SC_OHMS_LAW || sid == SC_WATTS_POWER || sid == SC_FUSE ||
             sid == SC_CAPACITOR || sid == SC_DIODE || sid == SC_PHONE_CHARGER ||
             sid == SC_MOTOR || sid == SC_TRANSFORMER || sid == SC_BIRD_SAFETY) {
        scenes_extended_render(sc, vk, &st, vp, sid, t, lt, beat_dur);
    }
    else {
        scenes_ch3_5_render(sc, vk, &st, vp, sid, t, lt, beat_dur);
    }

    uint8_t *rgba = vk_engine_end_frame_readback(vk);
    hud_render_and_composite(hud, rgba, &st);
    *out_rgba = rgba;
}
