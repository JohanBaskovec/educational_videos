#include "scene.h"
#include <math.h>
#include <string.h>

static PbrPush make_pbr(Mat4 model, Vec4 base, Vec4 emis, float rough, float metal, float glass, float unlit) {
    PbrPush p;
    p.model = model;
    p.baseColor = base;
    p.emissive = emis;
    p.matParams = v4(rough, metal, glass, unlit);
    return p;
}

static void draw_electron(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, float glow_alpha) {
    Mat4 m = m4_mul(parent, m4_trs(local_pos, v3(0, 0, 0), v3(scale, scale, scale)));
    PbrPush p = make_pbr(m, v4(0.49f, 0.83f, 0.99f, 1.0f), v4(0.06f, 0.65f, 0.92f, 2.2f), 0.18f, 0.1f, 0.0f, 0.0f);
    vk_engine_draw_mesh(vk, sc->m_sphere, &p, 0);

    Vec3 wp = m4_mul_point(parent, local_pos);
    GlowPush g = {
        .centerAndSize = v4(wp.x, wp.y, wp.z, 0.42f * scale),
        .colorInner = v4(0.92f, 0.99f, 1.0f, glow_alpha * 0.92f),
        .colorOuter = v4(0.16f, 0.72f, 0.98f, 0.0f),
    };
    vk_engine_draw_glow(vk, &g);
}

int scene_init(ElectricityScene *sc, VkEngine *vk) {
    memset(sc, 0, sizeof(*sc));
    MeshData m;

    mesh_gen_sphere(&m, 0.09f, 18, 14);
    sc->m_sphere = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_sphere(&m, 1.0f, 26, 20);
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

    mesh_gen_torus(&m, 1.0f, 0.055f, 56, 14);
    sc->m_torus_ring = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_torus(&m, 0.42f, 0.032f, 36, 10);
    sc->m_torus_thread = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_box(&m, 1.0f, 1.0f, 1.0f);
    sc->m_box = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cone(&m, 0.13f, 0.28f, 16);
    sc->m_cone = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_plane(&m, 24.0f, 24.0f);
    sc->m_plane = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Cutaway copper wire shells (theta = 0 is +Z front; PI is -Z back)
    mesh_gen_cylinder(&m, 1.62f, 1.62f, 7.6f, 44, 1, PI_F * 0.48f, PI_F * 1.04f);
    sc->m_wire_back = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 1.52f, 1.52f, 7.58f, 44, 1, PI_F * 0.48f, PI_F * 1.04f);
    sc->m_wire_inner = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    mesh_gen_cylinder(&m, 1.62f, 1.62f, 7.6f, 44, 1, -PI_F * 0.52f, PI_F * 1.04f);
    sc->m_wire_front_glass = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Smooth A19 Glass Light Bulb Lathe Profile (interpolated cleanly with Catmull-Rom)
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
    mesh_gen_lathe(&m, b_rad, b_y, 45, 48);
    sc->m_bulb_glass = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Bulb internal leads
    const Vec3 lead_l[3] = { {-0.14f, -0.25f, 0}, {-0.22f, 0.45f, 0}, {-0.34f, 0.92f, 0} };
    mesh_gen_tube_spline(&m, lead_l, 3, 18, 0.022f, 8, 0);
    sc->m_bulb_lead_l = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 lead_r[3] = { {0.14f, -0.25f, 0}, {0.22f, 0.45f, 0}, {0.34f, 0.92f, 0} };
    mesh_gen_tube_spline(&m, lead_r, 3, 18, 0.022f, 8, 0);
    sc->m_bulb_lead_r = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Coiled 3D Helical Tungsten Filament (10 turns!)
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

    // Circuit connecting wires
    const Vec3 low_pts[7] = {
        {-1.72f, -1.62f, 0}, {-1.72f, -2.02f, 0}, {-1.30f, -2.08f, 0},
        {-0.10f, -2.08f, 0}, { 0.95f, -2.08f, 0}, { 1.20f, -1.86f, 0}, { 1.22f, -1.52f, 0},
    };
    mesh_gen_tube_spline(&m, low_pts, 7, 72, 0.14f, 16, 0);
    sc->m_circuit_wire_low = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);
    mesh_gen_tube_spline(&m, low_pts, 7, 72, 0.032f, 8, 0);
    sc->m_circuit_core_low = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    const Vec3 up_pts[9] = {
        { 1.78f, -1.52f, 0}, { 2.35f, -1.48f, 0}, { 2.58f, -1.05f, 0},
        { 2.58f,  1.50f, 0}, { 2.25f,  1.98f, 0}, { 0.45f,  2.02f, 0},
        {-1.35f,  2.02f, 0}, {-1.72f,  1.78f, 0}, {-1.72f,  1.02f, 0},
    };
    mesh_gen_tube_spline(&m, up_pts, 9, 84, 0.14f, 16, 0);
    sc->m_circuit_wire_up = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);
    mesh_gen_tube_spline(&m, up_pts, 9, 84, 0.032f, 8, 0);
    sc->m_circuit_core_up = vk_engine_upload_mesh(vk, &m);
    mesh_free(&m);

    // Closed electron path around complete circuit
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

    // Precompute deterministic Copper Atom nucleus cluster
    uint32_t rng = 42u;
    for (int i = 0; i < 22; i++) {
        float phi = acosf(1.0f - (2.0f * (i + 0.5f)) / 22.0f);
        float theta = PI_F * (1.0f + sqrtf(5.0f)) * i;
        float r = (i < 4) ? 0.16f : 0.36f + lcg_next(&rng) * 0.08f;
        sc->nucleons[i] = v3(r * sinf(phi) * cosf(theta), r * sinf(phi) * sinf(theta), r * cosf(phi));
        sc->nucleon_is_proton[i] = (i % 2 == 0);
    }

    // Precompute Copper Wire ion lattice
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

    // Precompute 28 free electrons inside copper wire
    uint32_t rng_w = 1337u;
    for (int i = 0; i < 28; i++) {
        sc->free_e[i].bx = lerpf(-3.1f, 3.1f, lcg_next(&rng_w));
        sc->free_e[i].by = lerpf(-0.9f, 0.9f, lcg_next(&rng_w));
        sc->free_e[i].bz = lerpf(-0.7f, 0.7f, lcg_next(&rng_w));
        sc->free_e[i].ax = 0.45f + lcg_next(&rng_w) * 0.55f;
        sc->free_e[i].ay = 0.28f + lcg_next(&rng_w) * 0.35f;
        sc->free_e[i].az = 0.22f + lcg_next(&rng_w) * 0.30f;
        sc->free_e[i].fx = 1.1f + lcg_next(&rng_w) * 1.4f;
        sc->free_e[i].fy = 1.3f + lcg_next(&rng_w) * 1.6f;
        sc->free_e[i].fz = 1.0f + lcg_next(&rng_w) * 1.2f;
        sc->free_e[i].px = lcg_next(&rng_w) * 2.0f * PI_F;
        sc->free_e[i].py = lcg_next(&rng_w) * 2.0f * PI_F;
        sc->free_e[i].pz = lcg_next(&rng_w) * 2.0f * PI_F;
    }
    return 0;
}

static void add_callout(HudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                        const char *label, CalloutTheme theme, float opacity) {
    if (opacity <= 0.01f || hud->callout_count >= MAX_CALLOUTS) return;
    float ax, ay;
    project_world_to_screen(vp, world_pos, (float)W, (float)H, &ax, &ay);
    HudCallout *c = &hud->callouts[hud->callout_count++];
    c->anchor_x = ax;
    c->anchor_y = ay;
    c->label_x = clampf(ax + off_x, 225.0f, (float)W - 225.0f);
    c->label_y = clampf(ay + off_y, 410.0f, 1250.0f);
    c->label = label;
    c->theme = theme;
    c->opacity = opacity;
}

void scene_render_frame(ElectricityScene *sc, VkEngine *vk, HudCairo *hud, float t, float duration, uint8_t **out_rgba) {
    // -----------------------------------------------------------------------
    // 1. Camera Choreography across 4 beats (normalized to duration so 20s or 30s works!)
    // -----------------------------------------------------------------------
    float b1_end = duration * 0.25f;
    float b2_end = duration * 0.50f;
    float b3_end = duration * 0.75f;

    Vec3 cam_pos, cam_look;
    if (t < b1_end) {
        float u = ease_in_out_cubic(t / b1_end);
        cam_pos = v3(lerpf(-0.35f, 0.30f, u), lerpf(0.55f, 0.38f, u), lerpf(11.4f, 9.8f, u));
        cam_look = v3(0.0f, 0.12f, 0.0f);
    } else if (t < b2_end) {
        float u = ease_in_out_cubic((t - b1_end) / (b2_end - b1_end));
        cam_pos = v3(lerpf(-0.45f, 0.45f, u), lerpf(0.55f, 0.42f, u), lerpf(11.2f, 10.0f, u));
        cam_look = v3(0.0f, 0.15f, 0.0f);
    } else if (t < b3_end) {
        float u = ease_in_out_cubic((t - b2_end) / (b3_end - b2_end));
        cam_pos = v3(lerpf(-0.20f, 0.15f, u), lerpf(1.15f, 0.95f, u), lerpf(14.8f, 13.8f, u));
        cam_look = v3(0.0f, 0.22f, 0.0f);
    } else {
        float u = ease_in_out_cubic((t - b3_end) / (duration - b3_end));
        cam_pos = v3(lerpf(0.15f, 0.85f, u), lerpf(0.95f, 0.82f, u), lerpf(13.8f, 11.4f, u));
        cam_look = v3(lerpf(0.0f, 0.48f, u), lerpf(0.22f, 0.35f, u), 0.0f);
    }

    Vec3 cam_right, cam_up;
    Mat4 view = m4_look_at(cam_pos, cam_look, v3(0, 1, 0), &cam_right, &cam_up);
    Mat4 proj = m4_perspective_vk(40.0f * (PI_F / 180.0f), (float)vk->width / (float)vk->height, 0.1f, 100.0f);
    Mat4 vp = m4_mul(proj, view);

    // Precompute bulb heat for Beat 3 & 4 so FrameUBO carries exact dynamic PointLight!
    float heat = 0.0f;
    Vec3 bulb_light_world = v3(1.14f, 1.25f, 0.2f);
    Mat4 circuit_mat = m4_identity();
    if (t >= b2_end - 0.3f) {
        float local_c = t - b2_end;
        float cs = lerpf(0.75f, 0.96f, ease_out_cubic(clampf((local_c + 0.3f) / 0.8f, 0.0f, 1.0f)));
        float yaw = lerpf(-0.18f, 0.14f, ease_in_out_cubic(clampf(local_c / (duration - b2_end), 0.0f, 1.0f)));
        circuit_mat = m4_trs(v3(-0.34f, 0.72f, 0.0f), v3(0.11f, yaw, 0.0f), v3(cs, cs, cs));

        float heat_start = b3_end - 0.9f;
        heat = ease_in_out_cubic(clampf((t - heat_start) / 2.6f, 0.0f, 1.0f));
        bulb_light_world = m4_mul_point(circuit_mat, v3(1.48f, 0.55f, 0.25f));
    }
    float flicker = 1.0f + sinf(t * 10.5f) * 0.025f * heat;

    FrameUBO ubo = {
        .viewProj = vp,
        .camPos = v4(cam_pos.x, cam_pos.y, cam_pos.z, 1.0f),
        .camRight = v4(cam_right.x, cam_right.y, cam_right.z, 0.0f),
        .camUp = v4(cam_up.x, cam_up.y, cam_up.z, 0.0f),
        .bulbLight = v4(bulb_light_world.x, bulb_light_world.y, bulb_light_world.z, heat * 20.0f * flicker),
    };

    vk_engine_begin_frame(vk, &ubo);

    // Prepare HUD State
    HudState st;
    memset(&st, 0, sizeof(st));
    st.progress = clampf(t / duration, 0.0f, 1.0f);
    st.series_label = "ELECTRICITY 101 · C + VULKAN";

    // =======================================================================
    // BEAT 1: 3D COPPER ATOM
    // =======================================================================
    if (t < b1_end) {
        float fade_in = smoothstepf(0.0f, 0.45f, t);
        float fade_out = 1.0f - smoothstepf(b1_end - 0.40f, b1_end, t);
        float scale = lerpf(0.86f, 1.0f, ease_out_cubic(clampf(t / 1.1f, 0.0f, 1.0f))) *
                      lerpf(1.0f, 0.30f, smoothstepf(b1_end - 0.45f, b1_end, t));

        Mat4 atom_m = m4_trs(v3(0.0f, 0.42f, 0.0f), v3(sinf(t * 0.5f) * 0.08f, t * 0.26f, 0.0f), v3(scale, scale, scale));
        Mat4 nuc_m = m4_mul(atom_m, m4_euler_xyz(t * 0.32f, -t * 0.50f, 0.0f));

        // 1) Draw opaque Protons (+) & Neutrons
        for (int i = 0; i < 22; i++) {
            Mat4 nm = m4_mul(nuc_m, m4_trs(sc->nucleons[i], v3(0, 0, 0), v3(0.24f, 0.24f, 0.24f)));
            PbrPush p = sc->nucleon_is_proton[i]
                ? make_pbr(nm, v4(0.98f, 0.22f, 0.36f, 1.0f), v4(0.88f, 0.10f, 0.26f, 0.75f), 0.28f, 0.25f, 0.0f, 0.0f)
                : make_pbr(nm, v4(0.56f, 0.64f, 0.74f, 1.0f), v4(0.10f, 0.14f, 0.22f, 0.20f), 0.32f, 0.58f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &p, 0);
        }

        // 2) Draw 3 tilted orbital rings (transparent unlit cyan) & orbiting electrons
        const struct { float r, tx, ty, tz, spd, phase; int count; } orbits[3] = {
            {1.25f,  0.95f,  0.35f,  0.20f, 1.75f, 0.4f, 2},
            {1.68f, -0.85f,  0.55f,  0.75f, 1.25f, 1.1f, 3},
            {2.02f,  0.38f, -0.50f, -0.40f, 0.95f, 2.2f, 2},
        };
        Vec3 tracked_e = v3(1.2f, 0.0f, 0.0f);
        int e_idx = 0;

        for (int s = 0; s < 3; s++) {
            Mat4 shell_m = m4_mul(atom_m, m4_euler_xyz(orbits[s].tx, orbits[s].ty, orbits[s].tz));
            PbrPush rp = make_pbr(shell_m, v4(0.22f, 0.74f, 0.97f, 0.28f), v4(0, 0, 0, 0), 0.5f, 0.0f, 0.0f, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_orbit[s], &rp, 1);

            for (int k = 0; k < orbits[s].count; k++) {
                float ang = orbits[s].phase + ((float)k / orbits[s].count) * 2.0f * PI_F + t * orbits[s].spd;
                Vec3 lp = v3(cosf(ang) * orbits[s].r, sinf(ang) * orbits[s].r, 0.0f);
                draw_electron(vk, sc, shell_m, lp, 1.15f, 0.92f);
                if (e_idx == 2) tracked_e = m4_mul_point(shell_m, lp);
                e_idx++;
            }
        }

        // Warm coral core halo behind nucleus
        Vec3 nuc_w = m4_mul_point(atom_m, v3(0, 0, 0));
        GlowPush ng = {
            .centerAndSize = v4(nuc_w.x, nuc_w.y, nuc_w.z, 1.25f),
            .colorInner = v4(1.0f, 0.65f, 0.72f, 0.58f),
            .colorOuter = v4(0.95f, 0.22f, 0.38f, 0.0f),
        };
        vk_engine_draw_glow(vk, &ng);

        // HUD
        st.kicker = "STEP 01 · THE BUILDING BLOCKS";
        st.headline_markup = "WHAT IS <span foreground=\"#38bdf8\">ELECTRICITY</span>?";
        st.caption_markup = "Everything around you is made of tiny <b>atoms</b> — with lightweight <span foreground=\"#38bdf8\"><b>electrons (−)</b></span> orbiting their core.";
        st.head_opacity = fade_in * fade_out;
        st.head_slide_y = (1.0f - ease_out_cubic(fade_in)) * 18.0f;
        float cap_in = smoothstepf(0.25f, 0.75f, t);
        st.cap_opacity = cap_in * fade_out;
        st.cap_slide_y = (1.0f - ease_out_cubic(cap_in)) * 22.0f;

        float nuc_op = smoothstepf(1.0f, 1.55f, t) * fade_out;
        float elec_op = smoothstepf(1.75f, 2.30f, t) * fade_out;
        add_callout(&st, vp, vk->width, vk->height, v3(0.0f, 0.42f, 0.42f), -245.0f, -225.0f, "Nucleus (+)", THEME_CORAL, nuc_op);
        add_callout(&st, vp, vk->width, vk->height, tracked_e, 165.0f, 160.0f, "Electrons (−)", THEME_CYAN, elec_op);
    }

    // =======================================================================
    // BEAT 2: INSIDE A COPPER WIRE (Cutaway Cylinder + Lattice + Free Electrons)
    // =======================================================================
    else if (t < b2_end) {
        float lt = t - b1_end;
        float dur = b2_end - b1_end;
        float fade_in = smoothstepf(0.0f, 0.45f, lt);
        float fade_out = 1.0f - smoothstepf(dur - 0.40f, dur, lt);
        float s = lerpf(0.54f, 0.74f, ease_out_cubic(clampf(lt / 0.75f, 0.0f, 1.0f))) *
                  lerpf(1.0f, 0.45f, smoothstepf(dur - 0.45f, dur, lt));

        float yaw = lerpf(-0.24f, 0.18f, ease_in_out_cubic(lt / dur));
        Mat4 wm = m4_trs(v3(0.0f, 0.48f, 0.0f), v3(0.14f + sinf(t * 0.7f) * 0.03f, yaw, -0.08f), v3(s, s, s));
        Mat4 cyl_rot = m4_mul(wm, m4_rot_z(PI_F * 0.5f));

        // 1) Back copper shell + dark inner cavity + metallic end rings
        PbrPush p_back = make_pbr(cyl_rot, v4(0.83f, 0.47f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_back, &p_back, 0);

        PbrPush p_in = make_pbr(cyl_rot, v4(0.14f, 0.07f, 0.04f, 1.0f), v4(0, 0, 0, 0), 0.55f, 0.50f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_inner, &p_in, 0);

        for (int side = -1; side <= 1; side += 2) {
            Mat4 rm = m4_mul(wm, m4_trs(v3(side * 3.8f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.58f, 1.58f, 1.58f)));
            PbrPush pr = make_pbr(rm, v4(0.83f, 0.47f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 0);
        }

        // 2) Copper Atom Lattice (vibrating gently with thermal energy)
        Vec3 sample_ion_w = v3(0, 0, 0);
        for (int i = 0; i < sc->ion_count; i++) {
            Vec3 b = sc->copper_ions[i];
            float ph = sc->ion_phases[i];
            Vec3 p = v3(b.x + sinf(t * 4.8f + ph) * 0.025f,
                        b.y + cosf(t * 5.2f + ph) * 0.025f,
                        b.z + sinf(t * 4.4f + ph * 1.3f) * 0.025f);
            Mat4 im = m4_mul(wm, m4_trs(p, v3(0, 0, 0), v3(0.28f, 0.28f, 0.28f)));
            PbrPush pi = make_pbr(im, v4(0.91f, 0.48f, 0.30f, 1.0f), v4(0.58f, 0.19f, 0.07f, 0.45f), 0.25f, 0.65f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pi, 0);
            if (i == 2) sample_ion_w = m4_mul_point(wm, p);
        }

        // 3) 28 Free Electrons drifting randomly
        Vec3 hero_fe_w = v3(0, 0, 0);
        for (int i = 0; i < 28; i++) {
            float x = clampf(sc->free_e[i].bx + sinf(t * sc->free_e[i].fx + sc->free_e[i].px) * sc->free_e[i].ax, -3.3f, 3.3f);
            float y = clampf(sc->free_e[i].by + cosf(t * sc->free_e[i].fy + sc->free_e[i].py) * sc->free_e[i].ay, -1.15f, 1.15f);
            float z = clampf(sc->free_e[i].bz + sinf(t * sc->free_e[i].fz + sc->free_e[i].pz) * sc->free_e[i].az, -0.70f, 1.10f);
            draw_electron(vk, sc, wm, v3(x, y, z), 1.0f, 0.90f);
            if (i == 10) hero_fe_w = m4_mul_point(wm, v3(x, y, z));
        }

        // 4) Translucent glass front cutaway cover
        PbrPush p_glass = make_pbr(cyl_rot, v4(0.96f, 0.62f, 0.06f, 0.09f), v4(0, 0, 0, 0), 0.12f, 0.10f, 1.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_wire_front_glass, &p_glass, 1);

        // HUD
        st.kicker = "STEP 02 · INSIDE A WIRE";
        st.headline_markup = "<span foreground=\"#38bdf8\">FREE</span> ELECTRONS";
        st.caption_markup = "Inside metals like <b>copper</b>, outer electrons easily break loose and hop from atom to atom.";
        st.sub_pill_text = "No battery yet → electrons drift randomly";
        st.head_opacity = fade_in * fade_out;
        st.head_slide_y = (1.0f - ease_out_cubic(fade_in)) * 18.0f;
        float cap_in = smoothstepf(0.25f, 0.70f, lt);
        st.cap_opacity = cap_in * fade_out;
        st.cap_slide_y = (1.0f - ease_out_cubic(cap_in)) * 22.0f;
        float sub_in = smoothstepf(1.8f, 2.3f, lt);
        st.sub_opacity = sub_in * fade_out;
        st.sub_slide_y = (1.0f - ease_out_cubic(sub_in)) * 14.0f;

        float lbl_op = smoothstepf(0.55f, 1.15f, lt) * fade_out;
        add_callout(&st, vp, vk->width, vk->height, sample_ion_w, -75.0f, -245.0f, "Copper Atoms", THEME_CORAL, lbl_op);
        add_callout(&st, vp, vk->width, vk->height, hero_fe_w, 60.0f, 245.0f, "Free Electrons (−)", THEME_CYAN, lbl_op);
    }

    // =======================================================================
    // BEATS 3 & 4: COMPLETE 3D CIRCUIT (Battery + Copper Wires + Glowing Bulb)
    // =======================================================================
    else {
        float local_c = t - b2_end;
        int is_beat4 = (t >= b3_end);
        float bt = is_beat4 ? (t - b3_end) : local_c;
        float bdur = is_beat4 ? (duration - b3_end) : (b3_end - b2_end);

        // 1) Dark studio floor + subtle grid lines illuminated by dynamic bulb light!
        Mat4 fl_m = m4_mul(circuit_mat, m4_translate(v3(0.0f, -2.25f, 0.0f)));
        PbrPush pfl = make_pbr(fl_m, v4(0.035f, 0.058f, 0.115f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.35f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_plane, &pfl, 0);

        for (int g = -6; g <= 6; g++) {
            Mat4 gx = m4_mul(circuit_mat, m4_trs(v3(0.0f, -2.235f, g * 1.1f), v3(0, 0, 0), v3(14.0f, 0.008f, 0.02f)));
            Mat4 gz = m4_mul(circuit_mat, m4_trs(v3(g * 1.1f, -2.235f, 0.0f), v3(0, 0, 0), v3(0.02f, 0.008f, 14.0f)));
            PbrPush pgx = make_pbr(gx, v4(0.11f, 0.21f, 0.36f, 0.38f), v4(0, 0, 0, 0), 0.8f, 0.0f, 0.0f, 1.0f);
            PbrPush pgz = make_pbr(gz, v4(0.11f, 0.21f, 0.36f, 0.38f), v4(0, 0, 0, 0), 0.8f, 0.0f, 0.0f, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_box, &pgx, 1);
            vk_engine_draw_mesh(vk, sc->m_box, &pgz, 1);
        }

        // 2) 3D 1.5V Battery (copper top band + dark matte body + metallic caps + embossed 3D + and −!)
        Mat4 batt_m = m4_mul(circuit_mat, m4_translate(v3(-1.72f, -0.35f, 0.0f)));
        // Lower dark matte cylinder
        PbrPush pb_body = make_pbr(m4_mul(batt_m, m4_trs(v3(0, -0.36f, 0), v3(0, 0, 0), v3(0.62f, 1.62f, 0.62f))),
                                   v4(0.07f, 0.095f, 0.155f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.35f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_body, 0);
        // Upper iconic brushed copper-gold band
        PbrPush pb_top = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.81f, 0), v3(0, 0, 0), v3(0.625f, 0.72f, 0.625f))),
                                  v4(0.86f, 0.56f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.26f, 0.78f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_top, 0);
        // Metallic terminals (top cap, + nub, bottom cap)
        PbrPush pt_cap = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.20f, 0), v3(0, 0, 0), v3(0.60f, 0.08f, 0.60f))),
                                  v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pt_cap, 0);
        PbrPush pt_nub = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.33f, 0), v3(0, 0, 0), v3(0.25f, 0.22f, 0.25f))),
                                  v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pt_nub, 0);
        PbrPush pb_cap = make_pbr(m4_mul(batt_m, m4_trs(v3(0, -1.22f, 0), v3(0, 0, 0), v3(0.61f, 0.12f, 0.61f))),
                                  v4(0.86f, 0.91f, 0.98f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.92f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb_cap, 0);

        // Crisp 3D embossed '+' (white) and '−' (electric cyan) on battery front (+Z)!
        PbrPush p_plus_h = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.80f, 0.62f), v3(0, 0, 0), v3(0.28f, 0.075f, 0.04f))),
                                    v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.6f), 0.2f, 0.1f, 0.0f, 0.0f);
        PbrPush p_plus_v = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 0.80f, 0.62f), v3(0, 0, 0), v3(0.075f, 0.28f, 0.04f))),
                                    v4(1, 1, 1, 1), v4(1, 0.95f, 0.95f, 0.6f), 0.2f, 0.1f, 0.0f, 0.0f);
        PbrPush p_minus = make_pbr(m4_mul(batt_m, m4_trs(v3(0, -0.78f, 0.62f), v3(0, 0, 0), v3(0.30f, 0.075f, 0.04f))),
                                   v4(0.22f, 0.74f, 0.97f, 1), v4(0.22f, 0.74f, 0.97f, 1.2f), 0.2f, 0.1f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_box, &p_plus_h, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &p_plus_v, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &p_minus, 0);

        // Power activation rings on + and − terminals
        float power_on = smoothstepf(0.85f, 1.75f, local_c);
        float pwave = sinf(t * 6.0f) * 0.5f + 0.5f;
        if (power_on > 0.01f) {
            float ps = 0.38f * (1.0f + 0.16f * pwave * power_on);
            float ms = 0.54f * (1.0f + 0.16f * pwave * power_on);
            PbrPush prp = make_pbr(m4_mul(batt_m, m4_trs(v3(0, 1.34f, 0), v3(PI_F * 0.5f, 0, 0), v3(ps, ps, ps))),
                                   v4(0.98f, 0.44f, 0.52f, power_on * (0.45f + 0.45f * pwave)), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            PbrPush prm = make_pbr(m4_mul(batt_m, m4_trs(v3(0, -1.26f, 0), v3(PI_F * 0.5f, 0, 0), v3(ms, ms, ms))),
                                   v4(0.22f, 0.74f, 0.97f, power_on * (0.45f + 0.45f * pwave)), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &prp, 1);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &prm, 1);
        }

        // 3) 3D Light Bulb Socket, Brass Screw Threads, Leads, & Heating Coiled Tungsten Filament!
        Mat4 bulb_m = m4_mul(circuit_mat, m4_translate(v3(1.48f, -0.55f, 0.0f)));
        PbrPush psock = make_pbr(m4_mul(bulb_m, m4_trs(v3(0, -1.12f, 0), v3(0, 0, 0), v3(0.72f, 0.56f, 0.72f))),
                                 v4(0.12f, 0.16f, 0.23f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.35f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psock, 0);

        PbrPush pscr = make_pbr(m4_mul(bulb_m, m4_trs(v3(0, -0.58f, 0), v3(0, 0, 0), v3(0.41f, 0.62f, 0.41f))),
                                v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pscr, 0);

        for (int th = 0; th < 4; th++) {
            Mat4 tm = m4_mul(bulb_m, m4_trs(v3(0, -0.78f + th * 0.13f, 0), v3(PI_F * 0.5f, 0, 0), v3(1, 1, 1)));
            PbrPush pth = make_pbr(tm, v4(0.85f, 0.63f, 0.36f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_thread, &pth, 0);
        }

        // Internal stem & leads
        PbrPush pleads = make_pbr(bulb_m, v4(0.62f, 0.68f, 0.76f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.85f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_bulb_lead_l, &pleads, 0);
        vk_engine_draw_mesh(vk, sc->m_bulb_lead_r, &pleads, 0);

        // Coiled Tungsten Filament heating dynamically!
        Vec3 fil_alb = v3_lerp(v3(0.39f, 0.45f, 0.55f), v3(1.0f, 0.96f, 0.84f), heat);
        Vec3 fil_em = v3_lerp(v3(1.0f, 0.35f, 0.0f), v3(1.0f, 0.82f, 0.42f), smoothstepf(0.25f, 1.0f, heat));
        PbrPush pfil = make_pbr(bulb_m, v4(fil_alb.x, fil_alb.y, fil_alb.z, 1.0f),
                                v4(fil_em.x, fil_em.y, fil_em.z, heat * 6.5f * flicker), 0.30f, 0.70f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_bulb_filament, &pfil, 0);

        // Copper wire terminal clips
        const Vec3 clips[4] = { {-1.72f, -1.62f, 0}, {-1.72f, 1.02f, 0}, {1.22f, -1.52f, 0}, {1.78f, -1.52f, 0} };
        for (int i = 0; i < 4; i++) {
            Mat4 cm = m4_mul(circuit_mat, m4_trs(clips[i], v3(0, 0, 0), v3(0.18f, 0.18f, 0.18f)));
            PbrPush pcl = make_pbr(cm, v4(0.85f, 0.47f, 0.27f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0.0f, 0.0f);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcl, 0);
        }

        // 4) Flowing Electrons around the complete circuit!
        float flow_t = local_c - 0.9f;
        if (flow_t < 0.0f) flow_t = 0.0f;
        float speed = 0.145f, ramp = 1.1f;
        float dist = (flow_t < ramp)
            ? (0.5f * speed * flow_t * flow_t) / ramp
            : (0.5f * speed * ramp + speed * (flow_t - ramp));

        for (int i = 0; i < 34; i++) {
            float u = fmodf(((float)i / 34.0f) + dist, 1.0f);
            Vec3 p = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, u, 1);
            if (p.x < -1.45f && p.y > -1.42f && p.y < 0.92f) continue; // Inside battery core
            float j = (1.0f - power_on) * 0.045f;
            float js = i * 1.93f;
            Vec3 jp = v3(p.x + sinf(t * 7.5f + js) * j, p.y + cosf(t * 8.1f + js) * j, p.z + sinf(t * 6.8f + js) * j);
            draw_electron(vk, sc, circuit_mat, jp, 0.92f, lerpf(0.75f, 1.0f, power_on));
        }

        // 5) Translucent Copper Wire Tubes + Inner Cyan Core + Flow Chevrons + Glass Bulb Dome!
        PbrPush pcore = make_pbr(circuit_mat, v4(0.22f, 0.74f, 0.97f, lerpf(0.08f, 0.34f, power_on)),
                                 v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
        vk_engine_draw_mesh(vk, sc->m_circuit_core_low, &pcore, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_core_up, &pcore, 1);

        PbrPush pwire = make_pbr(circuit_mat, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f),
                                 0.18f, 0.50f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pwire, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pwire, 1);

        // Directional flow chevrons (Beat 3)
        float chev_op = smoothstepf(1.3f, 2.1f, local_c) * (1.0f - smoothstepf(5.2f, 5.9f, local_c)) * 0.72f;
        if (chev_op > 0.01f) {
            const struct { Vec3 pos; float rz; } chevs[5] = {
                { {-0.35f, -2.08f, 0.22f}, -PI_F * 0.5f },
                { { 0.45f, -2.08f, 0.22f}, -PI_F * 0.5f },
                { { 2.58f,  0.35f, 0.22f},  0.0f },
                { { 0.35f,  2.02f, 0.22f},  PI_F * 0.5f },
                { {-0.55f,  2.02f, 0.22f},  PI_F * 0.5f },
            };
            for (int c = 0; c < 5; c++) {
                Mat4 cm = m4_mul(circuit_mat, m4_trs(chevs[c].pos, v3(0, 0, chevs[c].rz), v3(1, 1, 1)));
                PbrPush pch = make_pbr(cm, v4(0.22f, 0.74f, 0.97f, chev_op), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
                vk_engine_draw_mesh(vk, sc->m_cone, &pch, 1);
            }
        }

        // Translucent internal glass stem & A19 Glass Bulb Dome with Fresnel specular rim!
        PbrPush pstem = make_pbr(m4_mul(bulb_m, m4_trs(v3(0, 0.08f, 0), v3(0, 0, 0), v3(0.14f, 0.72f, 0.14f))),
                                 v4(0.80f, 0.84f, 0.90f, 0.30f), v4(0, 0, 0, 0), 0.15f, 0.1f, 0.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pstem, 1);

        PbrPush pglass = make_pbr(bulb_m, v4(0.93f, 0.96f, 1.0f, lerpf(0.15f, 0.22f, heat)),
                                  v4(1.0f, 0.78f, 0.38f, heat * 0.25f), 0.08f, 0.10f, 1.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_bulb_glass, &pglass, 1);

        // Warm Incandescent Additive Glow Halos!
        if (heat > 0.01f) {
            Vec3 gw = m4_mul_point(bulb_m, v3(0.0f, 1.08f, 0.0f));
            GlowPush g_in = {
                .centerAndSize = v4(gw.x, gw.y, gw.z, lerpf(0.75f, 1.45f, heat) * flicker),
                .colorInner = v4(1.0f, 0.98f, 0.86f, heat * 0.76f * flicker),
                .colorOuter = v4(1.0f, 0.62f, 0.12f, 0.0f),
            };
            GlowPush g_out = {
                .centerAndSize = v4(gw.x, gw.y, gw.z, lerpf(1.4f, 3.1f, heat) * flicker),
                .colorInner = v4(1.0f, 0.80f, 0.35f, heat * 0.45f * flicker),
                .colorOuter = v4(0.98f, 0.42f, 0.06f, 0.0f),
            };
            vk_engine_draw_glow(vk, &g_in);
            vk_engine_draw_glow(vk, &g_out);
        }

        // HUD for Beat 3 vs Beat 4
        float fade_in = smoothstepf(0.0f, 0.45f, bt);
        float fade_out = is_beat4 ? 1.0f : (1.0f - smoothstepf(bdur - 0.38f, bdur, bt));
        st.head_opacity = fade_in * fade_out;
        st.head_slide_y = (1.0f - ease_out_cubic(fade_in)) * 18.0f;
        float cap_in = smoothstepf(0.25f, 0.70f, bt);
        st.cap_opacity = cap_in * fade_out;
        st.cap_slide_y = (1.0f - ease_out_cubic(cap_in)) * 22.0f;

        if (!is_beat4) {
            st.kicker = "STEP 03 · VOLTAGE (THE PUSH)";
            st.headline_markup = "ADD A <span foreground=\"#fbbf24\">BATTERY</span>";
            st.caption_markup = "A battery creates an electrical push called <span foreground=\"#fbbf24\"><b>Voltage</b></span> — moving electrons in <b>one direction</b>.";
            st.sub_pill_text = "− pushes electrons away · + pulls them in";
            float sub_in = smoothstepf(1.6f, 2.1f, bt);
            st.sub_opacity = sub_in * fade_out;
            st.sub_slide_y = (1.0f - ease_out_cubic(sub_in)) * 14.0f;

            float op3 = smoothstepf(0.8f, 1.4f, bt) * fade_out;
            Vec3 pw = m4_mul_point(batt_m, v3(0, 1.35f, 0));
            Vec3 mw = m4_mul_point(batt_m, v3(0, -1.25f, 0));
            add_callout(&st, vp, vk->width, vk->height, pw, 165.0f, -120.0f, "+ Attracts", THEME_CORAL, op3);
            add_callout(&st, vp, vk->width, vk->height, mw, 190.0f, 110.0f, "− Pushes Electrons", THEME_CYAN, op3);
        } else {
            st.kicker = "STEP 04 · ELECTRIC CURRENT";
            st.headline_markup = "POWERING A <span foreground=\"#fbbf24\">LIGHT BULB</span>";
            st.caption_markup = "As electrons squeeze through the thin <b>bulb filament</b>, friction heats it until it glows bright.";
            st.sub_pill_text = "⚡ Electricity is simply the flow of electrons";
            float sub_in = smoothstepf(2.2f, 2.7f, bt);
            st.sub_opacity = sub_in;
            st.sub_slide_y = (1.0f - ease_out_cubic(sub_in)) * 14.0f;

            st.footer_text = "Rendered natively in C11 · Vulkan (Lavapipe) · Cairo/Pango";
            st.footer_opacity = smoothstepf(3.0f, 3.7f, bt);

            float op4 = smoothstepf(0.4f, 1.0f, bt);
            Vec3 fw = m4_mul_point(bulb_m, v3(0, 1.05f, 0.1f));
            Vec3 lw = m4_mul_point(circuit_mat, v3(-0.35f, -2.08f, 0));
            add_callout(&st, vp, vk->width, vk->height, fw, -185.0f, -225.0f, "Hot Filament Glows", THEME_GOLD, op4);
            add_callout(&st, vp, vk->width, vk->height, lw, 15.0f, -115.0f, "Electric Current", THEME_CYAN, op4);
        }
    }

    // Readback Vulkan RGBA8 frame & composite Cairo/Pango HUD directly in memory!
    uint8_t *rgba = vk_engine_end_frame_readback(vk);
    hud_render_and_composite(hud, rgba, &st);
    *out_rgba = rgba;
}
