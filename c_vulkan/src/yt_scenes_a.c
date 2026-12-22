#include "yt_scene.h"
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Exact 31-Scene Audio-Locked Timeline (778.22s = 12:58.22 · Ludo Gemini TTS)
// ---------------------------------------------------------------------------
const YtBeatSpec YT_BEATS[YT_COUNT] = {
    { YT_HOOK,          0.00f,  19.48f, "HOW DOES <span foreground=\"#38bdf8\">ELECTRICITY</span> ACTUALLY WORK?", "Individual electrons crawl slower than a snail — yet the push is near light speed!" },
    { YT_ATOM,          19.48f, 16.06f, "ZOOMING DOWN TO THE <span foreground=\"#38bdf8\">ATOM</span>", "Lightweight negative electrons (−) orbit every atom's dense core" },
    { YT_FREE_WIRE,     35.54f, 16.24f, "A SEA OF <span foreground=\"#38bdf8\">FREE ELECTRONS</span>", "With no push yet, free electrons in copper just wander randomly in place" },
    { YT_COND_INSUL,    51.78f, 19.38f, "<span foreground=\"#38bdf8\">CONDUCTORS</span> VS. <span foreground=\"#fb7185\">INSULATORS</span>", "Copper carries the flow · Plastic locks electrons safely inside the cord" },
    { YT_MARBLE_SNAIL,  71.16f, 25.66f, "SNAIL SPEED VS. <span foreground=\"#fbbf24\">ELECTRIC FIELD</span>", "Drift: ~0.1 mm/s (slower than a snail) · Electric-field push: ~2/3 the speed of light!" },
    { YT_STATIC_LIGHT,  96.82f, 37.54f, "<span foreground=\"#fbbf24\">STATIC ELECTRICITY</span> &amp; LIGHTNING", "Air insulates until ~3,000,000 V/m breaks it down into lightning" },
    { YT_BATTERY,      134.36f, 21.39f, "INSIDE A <span foreground=\"#fbbf24\">BATTERY</span>", "Batteries don't create electrons — they chemically pump the ones already in the wire" },
    { YT_WATER_ANALOGY,155.75f, 27.20f, "THE <span foreground=\"#38bdf8\">WATER PIPE</span> ANALOGY", "Volts = Pressure  ·  Amps = Flow Rate  ·  Ohms = Pipe Narrowing" },
    { YT_VOLT_BULB,    182.95f, 17.24f, "MORE <span foreground=\"#fbbf24\">VOLTAGE</span> = HOTTER GLOW", "Higher electrical pressure drives more current through the thin tungsten filament" },
    { YT_BEN_FRANKLIN, 200.19f, 25.20f, "BEN FRANKLIN'S <span foreground=\"#fbbf24\">50/50 COIN FLIP</span>", "Real electrons flow − → + · Diagrams draw + → − (and the math works either way!)" },
    { YT_OHMS_LAW,     225.39f, 24.26f, "OHM'S LAW: <span foreground=\"#38bdf8\">I = V / R</span>", "Double Volts → 2× Current  ·  Double Ohms → ½× Current" },
    { YT_WATTS,        249.65f, 28.42f, "<span foreground=\"#4ade80\">WATTS</span> = VOLTS × AMPS", "Same wall voltage: 8W LED sips a trickle · 1,500W Heater guzzles ~200× more current!" },
    { YT_SWITCH,       278.07f, 20.62f, "HOW A <span foreground=\"#4ade80\">SWITCH</span> HALTS THE LOOP", "Air is a strong insulator — even a tiny open gap stops the entire stream instantly" },
    { YT_SERIES_QUIZ,  298.69f, 21.64f, "PUZZLE 1: <span foreground=\"#fb7185\">SERIES</span> CIRCUITS", "One shared loop → one single break shuts off every device" },
    { YT_PARALLEL_QUIZ,320.33f, 24.70f, "PUZZLE 2: <span foreground=\"#4ade80\">PARALLEL</span> CIRCUITS", "Your home is wired in parallel so every lamp and outlet works independently" },
    { YT_SHORT_CIRCUIT,345.03f, 17.90f, "DANGER: <span foreground=\"#fb7185\">SHORT CIRCUITS</span>", "Near-zero resistance → massive current spike → red-hot fire hazard" },
    { YT_FUSE,         362.93f, 22.90f, "HOW A <span foreground=\"#4ade80\">FUSE</span> SAVES YOUR HOME", "A calibrated thin wire melts first — sacrificing itself to open the loop safely" },
    { YT_OUTLET_GFCI,  385.83f, 48.02f, "THE 3RD PRONG &amp; <span foreground=\"#4ade80\">GFCI / RCD</span> SAFETY", "Ground drains casing faults · GFCI/RCD cuts power in milliseconds on any tiny leak" },
    { YT_CAPACITOR,    433.85f, 31.42f, "BUILDING BLOCK 1: <span foreground=\"#38bdf8\">CAPACITORS</span>", "Stores energy in an electric field across a gap — and dumps it in one dazzling burst" },
    { YT_DIODE,        465.27f, 16.86f, "BUILDING BLOCK 2: <span foreground=\"#4ade80\">DIODES</span>", "Silicon one-way check valve — lets current glide forward, snaps shut in reverse" },
    { YT_TRANSISTOR,   482.13f, 41.00f, "BUILDING BLOCK 3: <span foreground=\"#38bdf8\">TRANSISTORS</span>", "A microscopic switch with zero moving parts — billions form logic gates & computers" },
    { YT_DC_VS_AC,     523.13f, 20.00f, "<span foreground=\"#4ade80\">DIRECT (DC)</span> VS. <span foreground=\"#38bdf8\">ALTERNATING (AC)</span>", "Batteries push one-way DC · Wall outlets slosh electrons back & forth 50–60× per second" },
    { YT_CHARGER_SCOPE,543.13f, 47.96f, "INSIDE A <span foreground=\"#4ade80\">POWER ADAPTER</span> (AC → 5V DC)", "Transformer → 4-Diode Bridge → Smoothing Capacitor = Rock-Steady 5V DC" },
    { YT_GENERATOR,    591.09f, 25.92f, "SPINNING MAGNET <span foreground=\"#fbbf24\">GENERATORS</span>", "Moving magnetic fields push & pull electrons — naturally creating AC power" },
    { YT_MOTOR,        617.01f, 19.90f, "<span foreground=\"#4ade80\">ELECTRIC MOTORS</span> (GENERATOR IN REVERSE)", "Send current into a coil between magnets → smooth rotational torque" },
    { YT_WAR_CURRENTS, 636.91f, 34.92f, "WAR OF THE CURRENTS: <span foreground=\"#fb7185\">P = I² × R</span>", "100× Higher Voltage = 100× Less Current = 10,000× Less Heat Wasted!" },
    { YT_TRANSFORMER,  671.83f, 17.38f, "INSIDE A <span foreground=\"#fbbf24\">TRANSFORMER</span>", "Pulsing AC flux in an iron ring steps voltage up & down with zero moving parts" },
    { YT_THREE_PHASE,  689.21f, 27.72f, "<span foreground=\"#38bdf8\">3-PHASE POWER</span> &amp; THE GRID", "3 balanced waves spaced 120° apart need no bulky return wire — less copper across miles!" },
    { YT_BIRD_SAFETY,  716.93f, 18.96f, "WHY <span foreground=\"#4ade80\">BIRDS</span> DON'T GET SHOCKED", "Both feet at 10,000V → 0V difference → 0 Amps (shock requires a path to 0V ground)" },
    { YT_SOLAR_PANEL,  735.89f, 19.00f, "FULL CIRCLE: <span foreground=\"#fbbf24\">SOLAR PANELS</span>", "Photons knock electrons across a silicon P-N junction → steady DC → Inverter → AC Grid" },
    { YT_RECAP_4,      754.89f, 23.33f, "ELECTRICITY IN <span foreground=\"#38bdf8\">4 SIMPLE IDEAS</span>", NULL },
};

float yt_get_total_duration(void) {
    const YtBeatSpec *beats = yt_get_beats();
    return beats[YT_COUNT - 1].start_s + beats[YT_COUNT - 1].dur_s;
}

// ---------------------------------------------------------------------------
// Shared 16:9 Helpers (Callout, 3D Snail, 4-Leg Lattice Pylon, LED, N/S Letters)
// ---------------------------------------------------------------------------
void yt_add_callout(YtHudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity) {
    if (opacity <= 0.01f || hud->callout_count >= YT_MAX_CALLOUTS) return;
    float ax, ay;
    project_world_to_screen(vp, world_pos, (float)W, (float)H, &ax, &ay);
    HudCallout *c = &hud->callouts[hud->callout_count++];
    c->anchor_x = ax;
    c->anchor_y = ay;
    c->label_x = clampf(ax + off_x, 195.0f, (float)W - 195.0f);
    c->label_y = clampf(ay + off_y, 155.0f, (float)H - 135.0f);
    c->label = label;
    c->theme = theme;
    c->opacity = opacity;
}

void yt_draw_led(VkEngine *vk, const ElectricityScene *sc, Mat4 m, float glow, Vec3 col_core, Vec3 col_halo) {
    PbrPush pb = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.45f, 0), v3(0, 0, 0), v3(0.42f, 0.42f, 0.42f))),
                             v4(0.55f, 0.62f, 0.72f, 1.0f), v4(0, 0, 0, 0), 0.25f, 0.88f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pb, 0);
    PbrPush pd = sc_make_pbr(m4_mul(m, m4_trs(v3(0, 0.12f, 0), v3(0, 0, 0), v3(0.46f, 0.52f, 0.46f))),
                             v4(col_core.x, col_core.y, col_core.z, 1.0f),
                             v4(col_halo.x, col_halo.y, col_halo.z, glow * 4.5f), 0.22f, 0.10f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pd, 0);

    if (glow > 0.02f) {
        Vec3 wp = m4_mul_point(m, v3(0, 0.18f, 0.15f));
        GlowPush g1 = { .centerAndSize = v4(wp.x, wp.y, wp.z, 1.10f + 0.55f * glow),
                        .colorInner = v4(col_core.x, col_core.y, col_core.z, fminf(glow * 0.85f, 0.95f)),
                        .colorOuter = v4(col_halo.x, col_halo.y, col_halo.z, 0.0f) };
        vk_engine_draw_glow(vk, &g1);
    }
}

void yt_draw_snail(VkEngine *vk, const ElectricityScene *sc, Mat4 m) {
    // Sleek stylized glowing garden snail facing +X!
    PbrPush body = sc_make_pbr(m4_mul(m, m4_trs(v3(0.05f, 0.08f, 0), v3(0, 0, 0), v3(0.52f, 0.13f, 0.16f))),
                               v4(0.88f, 0.82f, 0.62f, 1.0f), v4(0.55f, 0.48f, 0.25f, 0.28f), 0.35f, 0.10f, 0, 0);
    PbrPush head = sc_make_pbr(m4_mul(m, m4_trs(v3(0.42f, 0.16f, 0), v3(0, 0, 0), v3(0.14f, 0.14f, 0.13f))),
                               v4(0.90f, 0.84f, 0.64f, 1.0f), v4(0.55f, 0.48f, 0.25f, 0.28f), 0.35f, 0.10f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &body, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &head, 0);
    // Warm golden spiral shell (layered offset torus + core)
    PbrPush sh1 = sc_make_pbr(m4_mul(m, m4_trs(v3(-0.08f, 0.34f, 0), v3(0, 0, 0), v3(0.32f, 0.32f, 0.22f))),
                              v4(0.82f, 0.50f, 0.18f, 1.0f), v4(0.75f, 0.40f, 0.08f, 0.45f), 0.28f, 0.42f, 0, 0);
    PbrPush sh2 = sc_make_pbr(m4_mul(m, m4_trs(v3(-0.08f, 0.34f, 0), v3(0, 0, 0), v3(0.28f, 0.28f, 0.28f))),
                              v4(0.98f, 0.76f, 0.28f, 1.0f), v4(0.95f, 0.65f, 0.12f, 0.60f), 0.25f, 0.55f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &sh1, 0);
    vk_engine_draw_mesh(vk, sc->m_torus_ring, &sh2, 0);
    // Twin cute eye-stalk antennae
    for (int s = -1; s <= 1; s += 2) {
        PbrPush ant = sc_make_pbr(m4_mul(m, m4_trs(v3(0.50f, 0.30f, s * 0.06f), v3(s * 0.25f, 0, -0.35f), v3(0.025f, 0.22f, 0.025f))),
                                  v4(0.92f, 0.86f, 0.68f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.1f, 0, 0);
        PbrPush eye = sc_make_pbr(m4_mul(m, m4_trs(v3(0.55f, 0.40f, s * 0.09f), v3(0, 0, 0), v3(0.04f, 0.04f, 0.04f))),
                                  v4(0.10f, 0.12f, 0.16f, 1.0f), v4(0.22f, 0.74f, 0.97f, 0.9f), 0.15f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ant, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &eye, 0);
    }
}

void yt_draw_lattice_pylon(VkEngine *vk, const ElectricityScene *sc, Mat4 base_m) {
    Vec4 steel = v4(0.68f, 0.75f, 0.84f, 1.0f);
    Vec4 dark  = v4(0.45f, 0.52f, 0.62f, 1.0f);
    for (int ix = -1; ix <= 1; ix += 2) {
        for (int iz = -1; iz <= 1; iz += 2) {
            PbrPush leg = sc_make_pbr(m4_mul(base_m, m4_trs(v3(ix * 0.23f, 0.12f, iz * 0.23f), v3(-iz * 0.115f, 0, ix * 0.115f), v3(0.055f, 2.75f, 0.055f))),
                                      steel, v4(0, 0, 0, 0), 0.28f, 0.85f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &leg, 0);
        }
    }
    const float ys[4] = {-0.88f, -0.22f, 0.44f, 1.02f};
    const float ws[4] = {0.72f, 0.56f, 0.42f, 0.28f};
    for (int r = 0; r < 4; r++) {
        for (int iz = -1; iz <= 1; iz += 2) {
            PbrPush hb = sc_make_pbr(m4_mul(base_m, m4_trs(v3(0, ys[r], iz * ws[r] * 0.45f), v3(0, 0, 0), v3(ws[r], 0.045f, 0.045f))),
                                     steel, v4(0, 0, 0, 0), 0.30f, 0.82f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &hb, 0);
        }
        if (r < 3) {
            float ym = 0.5f * (ys[r] + ys[r + 1]);
            float diag = sqrtf(ws[r] * ws[r] * 0.75f + 0.44f);
            for (int d = -1; d <= 1; d += 2) {
                PbrPush xb = sc_make_pbr(m4_mul(base_m, m4_trs(v3(0, ym, ws[r] * 0.38f), v3(0, 0, d * 0.78f), v3(diag, 0.036f, 0.036f))),
                                         dark, v4(0, 0, 0, 0), 0.32f, 0.78f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_box, &xb, 0);
            }
        }
    }
    // 3 crossarms for 3-phase power!
    const float ay[2] = {0.95f, 1.38f};
    const float aw[2] = {1.55f, 1.15f};
    for (int a = 0; a < 2; a++) {
        PbrPush arm = sc_make_pbr(m4_mul(base_m, m4_trs(v3(0, ay[a], 0), v3(0, 0, 0), v3(aw[a], 0.07f, 0.11f))),
                                  steel, v4(0, 0, 0, 0), 0.28f, 0.86f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &arm, 0);
    }
}

void yt_draw_pole_letter(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, int is_north) {
    Vec4 col = v4(1.0f, 1.0f, 1.0f, 1.0f);
    Vec4 em  = v4(1.0f, 0.96f, 0.92f, 0.75f);
    if (is_north) {
        PbrPush l = sc_make_pbr(m4_mul(parent, m4_trs(v3(-0.18f, 0, 0), v3(0, 0, 0), v3(0.08f, 0.56f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush r = sc_make_pbr(m4_mul(parent, m4_trs(v3( 0.18f, 0, 0), v3(0, 0, 0), v3(0.08f, 0.56f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        PbrPush d = sc_make_pbr(m4_mul(parent, m4_trs(v3( 0.00f, 0, 0), v3(0, 0, 0.58f), v3(0.08f, 0.62f, 0.05f))), col, em, 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &l, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &r, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &d, 0);
    } else {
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

static Vec3 eval_poly_loop(const Vec3 *pts, int count, float u) {
    float f = clampf(u, 0.0f, 0.9999f) * (float)(count - 1);
    int i0 = (int)f;
    if (i0 >= count - 1) i0 = count - 2;
    return v3_lerp(pts[i0], pts[i0 + 1], f - (float)i0);
}

// ---------------------------------------------------------------------------
// 16:9 YouTube Scene Initialization (Base Meshes + Brand-New Widescreen Meshes!)
// ---------------------------------------------------------------------------
int yt_scene_init(YtScene *ys, VkEngine *vk) {
    memset(ys, 0, sizeof(*ys));
    if (scene_init(&ys->base, vk) != 0) return -1;

    MeshData m;
    // 1. Water Analogy Closed Glass Pipe Loop
    const Vec3 wp[14] = {
        {-1.85f, -0.75f, 0}, {-1.85f, -1.45f, 0}, {-0.60f, -1.45f, 0}, {0.75f, -1.45f, 0},
        { 1.75f, -1.45f, 0}, { 1.75f, -0.35f, 0}, { 1.75f,  0.65f, 0}, {1.75f,  1.45f, 0},
        { 0.70f,  1.45f, 0}, {-0.15f,  1.45f, 0}, {-1.05f,  1.45f, 0}, {-1.85f, 1.45f, 0},
        {-1.85f,  0.55f, 0}, {-1.85f, -0.75f, 0},
    };
    memcpy(ys->water_loop_pts, wp, sizeof(wp));
    mesh_gen_tube_spline(&m, wp, 14, 96, 0.16f, 14, 1);
    ys->m_water_pipe_glass = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 2. Jagged 3D Lightning Bolt & Branch (Static Electricity Scene!)
    const Vec3 bolt[9] = {
        {-0.35f,  1.65f, 0.10f}, { 0.25f,  1.05f, 0.20f}, {-0.45f,  0.48f, 0.05f},
        { 0.32f, -0.02f, 0.18f}, {-0.18f, -0.58f, 0.06f}, { 0.42f, -1.08f, 0.12f},
        {-0.08f, -1.55f, 0.04f}, { 0.14f, -1.95f, 0.08f}, { 0.00f, -2.25f, 0.00f}
    };
    mesh_gen_tube_spline(&m, bolt, 9, 40, 0.065f, 8, 0);
    ys->m_lightning_bolt = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 br[5] = {
        {0.32f, -0.02f, 0.18f}, {0.95f, -0.45f, 0.14f}, {0.72f, -0.92f, 0.10f}, {1.28f, -1.32f, 0.08f}, {1.10f, -1.68f, 0.04f}
    };
    mesh_gen_tube_spline(&m, br, 5, 22, 0.038f, 8, 0);
    ys->m_lightning_branch = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 3. GFCI / RCD Magnetic Toroidal Sense Ring
    mesh_gen_torus(&m, 0.85f, 0.20f, 48, 16);
    ys->m_gfci_toroid = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 4. War of the Currents Transmission Cable
    mesh_gen_cylinder(&m, 0.14f, 0.14f, 4.4f, 24, 0, 0.0f, 2.0f * PI_F);
    ys->m_war_wire_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 5. Solar Panel External DC Wire Loop
    const Vec3 sw[8] = {
        {-1.85f, -0.35f, 0}, {-1.85f, -1.65f, 0}, {0.0f, -1.65f, 0}, {2.25f, -1.65f, 0},
        { 2.25f,  0.15f, 0}, { 2.25f,  1.25f, 0}, {0.35f, 1.25f, 0}, {-1.35f,  0.15f, 0}
    };
    memcpy(ys->solar_loop_pts, sw, sizeof(sw));
    mesh_gen_tube_spline(&m, sw, 8, 60, 0.085f, 12, 0);
    ys->m_solar_wire = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    return 0;
}

// ---------------------------------------------------------------------------
// Prepass Dynamic Lights — Acts 1, 2, & Early Act 3 (Scenes 0..16)
// ---------------------------------------------------------------------------
void yt_scenes_a_prepass(YtScene *ys, YtSceneId sid, float t, float lt, float dur, Vec3 *lpos, float *lint) {
    (void)ys;
    *lpos = v3(0.0f, 0.8f, 1.5f);
    *lint = 6.0f;

    switch (sid) {
        case YT_HOOK: {
            float snap = smoothstepf(0.9f, 1.35f, lt);
            *lpos = v3(2.8f, 0.9f, 0.6f);
            *lint = snap * 24.0f;
            break;
        }
        case YT_MARBLE_SNAIL: {
            float cyc = fmodf(lt, 3.2f);
            float pop = smoothstepf(0.28f, 0.48f, cyc) * (1.0f - smoothstepf(1.1f, 2.1f, cyc));
            *lpos = v3(3.6f, 0.7f, 0.6f);
            *lint = 5.0f + pop * 20.0f;
            break;
        }
        case YT_STATIC_LIGHT: {
            float strike = fmodf(lt, 4.2f);
            float fl = (lt > 11.0f && strike > 2.2f && strike < 2.85f)
                     ? (0.5f + 0.5f * sinf(strike * 45.0f)) * expf(-(strike - 2.2f) * 3.8f) : 0.0f;
            *lpos = v3(0.0f, 0.2f, 1.2f);
            *lint = 4.0f + fl * 32.0f;
            break;
        }
        case YT_BATTERY: {
            float br = yt_get_cues()->batt_recharge;
            int rech = (lt >= br);
            *lpos = v3(2.4f, 0.4f, 0.6f);
            *lint = !rech ? lerpf(16.0f, 2.5f, clampf(lt / br, 0.0f, 1.0f))
                          : lerpf(4.0f, 16.0f, clampf((lt - br) / 6.0f, 0.0f, 1.0f));
            break;
        }
        case YT_WATER_ANALOGY:
            *lpos = v3(4.2f, 0.6f, 0.8f);
            *lint = 14.0f;
            break;
        case YT_VOLT_BULB:
            *lpos = v3(3.5f, 0.6f, 0.8f);
            *lint = 22.0f * smoothstepf(0.4f, 2.0f, lt);
            break;
        case YT_BEN_FRANKLIN:
            *lpos = v3(1.5f, 0.8f, 0.6f);
            *lint = 16.0f;
            break;
        case YT_OHMS_LAW: {
            float br = (lt < 11.5f) ? 0.60f : (lt < 17.5f ? 1.20f : 0.62f);
            *lpos = v3(-1.4f, 0.6f, 0.6f);
            *lint = br * 18.0f;
            break;
        }
        case YT_WATTS:
            *lpos = v3(2.8f, 0.2f, 1.0f);
            *lint = 20.0f * (0.92f + 0.08f * sinf(t * 7.5f));
            break;
        case YT_SWITCH: {
            float cl = (lt < 5.0f || lt > 14.5f) ? 1.0f : 0.0f;
            *lpos = v3(1.5f, 0.7f, 0.6f);
            *lint = cl * 17.0f;
            break;
        }
        case YT_SERIES_QUIZ: {
            float sr = yt_get_cues()->series_reveal;
            *lpos = v3(0.8f, 0.8f, 0.8f);
            *lint = (lt < sr) ? 14.0f : (fmaxf(0.0f, 1.0f - (lt - sr) / 0.5f) * 24.0f);
            break;
        }
        case YT_PARALLEL_QUIZ:
            *lpos = v3(1.0f, -0.4f, 0.8f);
            *lint = 16.0f;
            break;
        case YT_SHORT_CIRCUIT:
            *lpos = v3(0.0f, 0.2f, 1.0f);
            *lint = 10.0f + smoothstepf(4.0f, 11.0f, lt) * 18.0f;
            break;
        case YT_FUSE: {
            float snap_t = dur * 0.52f;
            *lpos = v3(0.0f, 1.6f, 0.6f);
            *lint = (lt < snap_t) ? (10.0f + smoothstepf(snap_t - 4.0f, snap_t, lt) * 16.0f)
                                  : fmaxf(0.0f, 1.0f - (lt - snap_t) / 0.5f) * 24.0f;
            break;
        }
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Render Acts 1, 2, & Early Act 3 (Scenes 0..16) in True 16:9 Widescreen!
// ---------------------------------------------------------------------------
void yt_scenes_a_render(YtScene *ys, VkEngine *vk, YtHudState *st, Mat4 vp, YtSceneId sid, float t, float lt, float dur) {
    const ElectricityScene *sc = &ys->base;
    float u = ease_in_out_cubic(clampf(lt / dur, 0.0f, 1.0f));
    float fade_out = 1.0f - smoothstepf(dur - 0.42f, dur, lt);
    float call_op = smoothstepf(0.55f, 1.25f, lt) * fade_out;

    // -----------------------------------------------------------------------
    // 0. YT_HOOK: Instant Light Bulb + Copper Wire + Stylized 3D Snail!
    // -----------------------------------------------------------------------
    if (sid == YT_HOOK) {
        Mat4 gm = m4_trs(v3(0, -0.15f, 0), v3(0.10f, lerpf(-0.10f, 0.10f, u), 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.0f);

        float snap = smoothstepf(0.95f, 1.45f, lt);
        // Long horizontal transparent copper wire spanning across 16:9 frame
        PbrPush wcore = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, 0.0f, 0), v3(0, 0, PI_F * 0.5f), v3(0.24f, 6.2f, 0.24f))),
                                    v4(0.84f, 0.46f, 0.24f, 0.32f), v4(0.25f, 0.12f, 0.04f, 0.30f), 0.20f, 0.65f, 0, 0);
        // Left switch block
        PbrPush swb = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.55f, -0.15f, 0), v3(0, 0, 0), v3(0.85f, 0.95f, 0.65f))),
                                  v4(0.12f, 0.16f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.35f, 0.45f, 0, 0);
        float lever_ang = lerpf(0.65f, -0.45f, smoothstepf(0.55f, 0.95f, lt));
        PbrPush swl = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.55f, 0.45f, 0), v3(0, 0, lever_ang), v3(0.14f, 0.72f, 0.14f))),
                                  v4(0.96f, 0.74f, 0.18f, 1.0f), v4(0.96f, 0.65f, 0.10f, 0.4f + snap * 0.8f), 0.2f, 0.8f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &swb, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &swl, 0);

        // Right Hero Light Bulb snapping ON!
        Mat4 bm = m4_mul(gm, m4_trs(v3(3.15f, 0.42f, 0), v3(0, 0, 0), v3(1.12f, 1.12f, 1.12f)));
        sc_draw_bulb_opaque(vk, sc, bm, snap * 1.15f, t, 0);

        // Packed electrons drifting super slowly + one amber tagged electron
        float drift = snap * lt * 0.045f;
        Vec3 tagged_pos = v3(0, 0, 0);
        for (int i = 0; i < 16; i++) {
            float x = -3.1f + (float)i * 0.38f + fmodf(drift, 0.38f);
            if (i == 6) {
                tagged_pos = v3(x, 0.0f, 0.0f);
                sc_draw_electron_colored(vk, sc, gm, tagged_pos, 1.25f, v3(1.0f, 0.92f, 0.48f), v3(0.98f, 0.64f, 0.10f), 1.0f);
            } else {
                sc_draw_electron(vk, sc, gm, v3(x, 0.0f, 0.0f), 0.92f, 0.72f + 0.25f * snap);
            }
        }
        // Electric-field shockwave flash racing left -> right right after switch flips!
        if (lt > 0.95f && lt < 2.2f) {
            float wx = lerpf(-3.2f, 3.0f, clampf((lt - 0.95f) / 0.35f, 0.0f, 1.0f));
            float wa = 1.0f - smoothstepf(1.20f, 1.75f, lt);
            Vec3 wp = m4_mul_point(gm, v3(wx, 0, 0));
            GlowPush wg = { .centerAndSize = v4(wp.x, wp.y, wp.z, 1.6f), .colorInner = v4(1, 0.95f, 0.65f, wa), .colorOuter = v4(0.22f, 0.74f, 0.97f, 0) };
            vk_engine_draw_glow(vk, &wg);
        }

        // Cute 3D Garden Snail actually OUTRACING the tagged electron below the wire!
        float snail_op = smoothstepf(9.2f, 10.2f, lt);
        if (snail_op > 0.01f) {
            float sx = lerpf(-1.2f, 0.85f, clampf((lt - 9.2f) / 10.0f, 0.0f, 1.0f));
            Mat4 sm = m4_mul(gm, m4_trs(v3(sx, -1.25f, 0.25f), v3(0, 0, 0), v3(1.15f * snail_op, 1.15f * snail_op, 1.15f * snail_op)));
            yt_draw_snail(vk, sc, sm);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(sx + 0.1f, -0.95f, 0.25f)), 240.0f, 95.0f,
                           "Garden Snail (~1 mm/s) — FASTER than an Electron!", THEME_GOLD, snail_op * fade_out);
        }

        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &wcore, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, snap * 1.15f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.55f, 0.65f, 0)), 140.0f, -135.0f, "Switch Flips ON", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.15f, 1.25f, 0)), -160.0f, -125.0f, "Instant Light!", THEME_GREEN, smoothstepf(1.2f, 1.8f, lt) * fade_out);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, tagged_pos), -40.0f, -165.0f, "1 Electron: ~0.1 mm/s", THEME_CYAN, smoothstepf(9.8f, 10.6f, lt) * fade_out);
    }

    // -----------------------------------------------------------------------
    // 1. YT_ATOM: Wide Cinematic Copper Atom
    // -----------------------------------------------------------------------
    else if (sid == YT_ATOM) {
        float scale = lerpf(0.82f, 1.12f, ease_out_cubic(clampf(lt / 1.4f, 0.0f, 1.0f)));
        Mat4 atom_m = m4_trs(v3(0, 0.05f, 0), v3(sinf(lt * 0.30f) * 0.10f, lt * 0.22f, 0), v3(scale, scale, scale));
        Mat4 nuc_m = m4_mul(atom_m, m4_euler_xyz(lt * 0.24f, -lt * 0.36f, 0));

        for (int i = 0; i < 22; i++) {
            Mat4 nm = m4_mul(nuc_m, m4_trs(sc->nucleons[i], v3(0, 0, 0), v3(0.24f, 0.24f, 0.24f)));
            PbrPush p = sc->nucleon_is_proton[i]
                ? sc_make_pbr(nm, v4(0.98f, 0.24f, 0.38f, 1.0f), v4(0.88f, 0.10f, 0.26f, 0.78f), 0.28f, 0.25f, 0, 0)
                : sc_make_pbr(nm, v4(0.56f, 0.64f, 0.74f, 1.0f), v4(0.10f, 0.14f, 0.22f, 0.22f), 0.32f, 0.58f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &p, 0);
        }
        const struct { float r, tx, ty, tz, spd, phase; int count; } orbits[3] = {
            {1.25f,  0.95f,  0.35f,  0.20f, 1.18f, 0.4f, 2},
            {1.68f, -0.85f,  0.55f,  0.75f, 0.86f, 1.1f, 3},
            {2.02f,  0.38f, -0.50f, -0.40f, 0.66f, 2.2f, 2},
        };
        Vec3 tracked_e = v3(1.5f, 0, 0);
        int ei = 0;
        for (int s = 0; s < 3; s++) {
            Mat4 shell_m = m4_mul(atom_m, m4_euler_xyz(orbits[s].tx, orbits[s].ty, orbits[s].tz));
            PbrPush rp = sc_make_pbr(shell_m, v4(0.22f, 0.74f, 0.97f, 0.30f), v4(0, 0, 0, 0), 0.5f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_orbit[s], &rp, 1);
            for (int k = 0; k < orbits[s].count; k++) {
                float ang = orbits[s].phase + ((float)k / orbits[s].count) * 2.0f * PI_F + lt * orbits[s].spd;
                Vec3 lp = v3(cosf(ang) * orbits[s].r, sinf(ang) * orbits[s].r, 0);
                sc_draw_electron(vk, sc, shell_m, lp, 1.18f, 0.94f);
                if (ei == 4) tracked_e = m4_mul_point(shell_m, lp);
                ei++;
            }
        }
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(atom_m, v3(0, 0, 0)), -340.0f, -140.0f, "Nucleus (Protons + & Neutrons)", THEME_CORAL, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, tracked_e, 280.0f, 110.0f, "Orbiting Electron (−)", THEME_CYAN, call_op);
    }

    // -----------------------------------------------------------------------
    // 2. YT_FREE_WIRE: Cutaway Copper Lattice + Roaming Free Electrons
    // -----------------------------------------------------------------------
    else if (sid == YT_FREE_WIRE) {
        Mat4 wm = m4_trs(v3(0, 0.0f, 0), v3(0.08f, lerpf(-0.18f, 0.18f, u), 0), v3(1.12f, 1.12f, 1.12f));
        PbrPush pwb = sc_make_pbr(m4_mul(wm, m4_euler_xyz(0, 0, PI_F * 0.5f)), v4(0.60f, 0.29f, 0.13f, 1.0f), v4(0.10f, 0.04f, 0.01f, 0.3f), 0.34f, 0.78f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_wire_back, &pwb, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush pr = sc_make_pbr(m4_mul(wm, m4_trs(v3(s * 3.80f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.62f, 1.62f, 1.62f))),
                                     v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.26f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 0);
        }
        for (int i = 0; i < sc->ion_count; i++) {
            float ph = sc->ion_phases[i];
            Vec3 pos = v3_add(sc->copper_ions[i], v3(sinf(t * 2.1f + ph) * 0.03f, cosf(t * 1.9f + ph) * 0.03f, 0));
            PbrPush pi = sc_make_pbr(m4_mul(wm, m4_trs(pos, v3(0, 0, 0), v3(0.24f, 0.24f, 0.24f))),
                                     v4(0.92f, 0.56f, 0.30f, 1.0f), v4(0.55f, 0.26f, 0.08f, 0.25f), 0.24f, 0.82f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pi, 0);
        }
        Vec3 sample_e = v3(0, 0, 0);
        for (int i = 0; i < 28; i++) {
            float x = clampf(sc->free_e[i].bx + sinf(t * sc->free_e[i].fx + sc->free_e[i].px) * sc->free_e[i].ax, -3.45f, 3.45f);
            float y = clampf(sc->free_e[i].by + cosf(t * sc->free_e[i].fy + sc->free_e[i].py) * sc->free_e[i].ay, -1.12f, 1.12f);
            float z = clampf(sc->free_e[i].bz + sinf(t * sc->free_e[i].fz + sc->free_e[i].pz) * sc->free_e[i].az, -0.95f, 0.95f);
            sc_draw_electron(vk, sc, wm, v3(x, y, z), 1.02f, 0.90f);
            if (i == 4) sample_e = m4_mul_point(wm, v3(x, y, z));
        }
        PbrPush pwf = sc_make_pbr(m4_mul(wm, m4_euler_xyz(0, 0, PI_F * 0.5f)), v4(0.91f, 0.55f, 0.33f, 0.16f), v4(0, 0, 0, 0), 0.12f, 0.45f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_wire_front_glass, &pwf, 1);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(wm, sc->copper_ions[4]), -240.0f, -210.0f, "Copper Atom Core (+)", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, sample_e, 260.0f, 185.0f, "Free Electron Hopping Randomly", THEME_CYAN, call_op);
    }

    // -----------------------------------------------------------------------
    // 3. YT_COND_INSUL: 16:9 Side-by-Side Copper Conductor vs Rubber Insulator!
    // -----------------------------------------------------------------------
    else if (sid == YT_COND_INSUL) {
        st->split.enabled = 1;
        st->split.opacity = smoothstepf(0.25f, 0.85f, lt) * fade_out;
        st->split.left_title  = "CONDUCTOR (Copper)";
        st->split.left_sub    = "Outer electrons roam freely";
        st->split.left_theme  = THEME_CYAN;
        st->split.right_title = "INSULATOR (Rubber / Plastic)";
        st->split.right_sub   = "Electrons locked tightly to atoms";
        st->split.right_theme = THEME_CORAL;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.08f, lerpf(-0.08f, 0.08f, u), 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.1f);

        // Left: Copper Cylinder Cutaway with streaming cyan electrons
        Mat4 lm = m4_mul(gm, m4_translate(v3(-2.75f, 0.0f, 0)));
        PbrPush lcore = sc_make_pbr(m4_mul(lm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1.05f, 3.8f, 1.05f))),
                                    v4(0.84f, 0.45f, 0.22f, 0.26f), v4(0.25f, 0.12f, 0.04f, 0.25f), 0.22f, 0.72f, 0, 0);
        for (int ix = -2; ix <= 2; ix++) {
            for (int iy = -1; iy <= 1; iy += 2) {
                PbrPush ion = sc_make_pbr(m4_mul(lm, m4_trs(v3(ix * 0.72f, iy * 0.44f, 0), v3(0, 0, 0), v3(0.20f, 0.20f, 0.20f))),
                                          v4(0.92f, 0.55f, 0.28f, 1.0f), v4(0.50f, 0.22f, 0.06f, 0.25f), 0.25f, 0.82f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &ion, 0);
            }
        }
        for (int i = 0; i < 16; i++) {
            float x = -1.75f + fmodf((float)i * 0.42f + lt * 1.15f, 3.50f);
            float y = sinf(i * 1.9f + lt * 1.8f) * 0.52f;
            float z = cosf(i * 2.3f) * 0.35f;
            sc_draw_electron(vk, sc, lm, v3(x, y, z), 0.98f, 0.95f);
        }
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lcore, 1);

        // Right: Dark Rubber Insulator with tightly bound vibrating coral-locked electrons
        Mat4 rm = m4_mul(gm, m4_translate(v3(2.75f, 0.0f, 0)));
        PbrPush rcore = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1.05f, 3.8f, 1.05f))),
                                    v4(0.22f, 0.14f, 0.20f, 0.42f), v4(0.18f, 0.04f, 0.08f, 0.18f), 0.65f, 0.05f, 0, 0);
        for (int ix = -2; ix <= 2; ix++) {
            for (int iy = -1; iy <= 1; iy += 2) {
                Vec3 a = v3(ix * 0.72f, iy * 0.44f, 0);
                PbrPush atom = sc_make_pbr(m4_mul(rm, m4_trs(a, v3(0, 0, 0), v3(0.22f, 0.22f, 0.22f))),
                                           v4(0.45f, 0.52f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.20f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &atom, 0);
                // Locked tight orbit ring + bound electron unable to leave!
                float ang = lt * 3.8f + ix * 1.4f + iy;
                Vec3 ep = v3_add(a, v3(cosf(ang) * 0.29f, sinf(ang) * 0.29f, 0.05f));
                sc_draw_electron_colored(vk, sc, rm, ep, 0.72f, v3(1.0f, 0.72f, 0.78f), v3(0.98f, 0.28f, 0.42f), 0.75f);
            }
        }
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rcore, 1);
    }

    // -----------------------------------------------------------------------
    // 4. YT_MARBLE_SNAIL: Wide 16:9 Marble Tube + Electric Field + 3D Snail!
    // -----------------------------------------------------------------------
    else if (sid == YT_MARBLE_SNAIL) {
        Mat4 gm = m4_trs(v3(0, 0.15f, 0), v3(0.10f, lerpf(-0.10f, 0.10f, u), 0), v3(1.05f, 1.05f, 1.05f));
        sc_draw_floor_grid(vk, sc, gm, -2.05f);

        float cyc = fmodf(lt, 3.2f);
        float push_in = smoothstepf(0.05f, 0.28f, cyc) * (1.0f - smoothstepf(0.75f, 1.35f, cyc));
        float wave_x  = lerpf(-2.75f, 2.75f, clampf((cyc - 0.10f) / 0.26f, 0.0f, 1.0f));
        float wave_vis = smoothstepf(0.08f, 0.14f, cyc) * (1.0f - smoothstepf(0.35f, 0.48f, cyc));
        float bulb_pop = smoothstepf(0.28f, 0.46f, cyc) * (1.0f - smoothstepf(1.10f, 2.10f, cyc));

        float pist_x = -3.45f + push_in * 0.48f;
        PbrPush ppist = sc_make_pbr(m4_mul(gm, m4_trs(v3(pist_x, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.32f, 0.95f, 0.32f))),
                                    v4(0.96f, 0.72f, 0.18f, 1.0f), v4(0.95f, 0.62f, 0.10f, 0.45f + 0.8f * push_in), 0.22f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ppist, 0);

        for (int s_i = -1; s_i <= 1; s_i += 2) {
            PbrPush pr = sc_make_pbr(m4_mul(gm, m4_trs(v3(s_i * 2.75f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(0.45f, 0.45f, 0.45f))),
                                     v4(0.83f, 0.44f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pr, 0);
        }

        Mat4 led_m = m4_mul(gm, m4_trs(v3(3.25f, 0.65f, 0), v3(0, 0, 0), v3(0.95f, 0.95f, 0.95f)));
        yt_draw_led(vk, sc, led_m, 0.22f + bulb_pop * 1.18f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.68f, 0.12f));

        Vec3 tracked = v3(0, 0, 0);
        for (int i = 0; i < 12; i++) {
            float bx = -2.42f + i * 0.44f + push_in * 0.16f;
            float dist_w = fabsf(bx - wave_x);
            float pulse = (wave_vis > 0.01f && dist_w < 0.72f) ? (1.0f - dist_w / 0.72f) * wave_vis : 0.0f;
            if (i == 4) {
                tracked = m4_mul_point(gm, v3(bx, 0, 0));
                sc_draw_electron_colored(vk, sc, gm, v3(bx, 0, 0), 1.95f + 0.15f * pulse, v3(1.0f, 0.92f, 0.52f), v3(0.98f, 0.66f, 0.10f), 1.0f);
            } else {
                sc_draw_electron_colored(vk, sc, gm, v3(bx, 0, 0), 1.85f + 0.15f * pulse, v3(0.84f, 0.96f, 1.0f), v3(0.14f, 0.70f, 0.98f), 0.80f + 0.40f * pulse);
            }
        }
        if (wave_vis > 0.02f) {
            PbrPush pw = sc_make_pbr(m4_mul(gm, m4_trs(v3(wave_x, 0, 0), v3(0, PI_F * 0.5f, 0), v3(0.55f, 0.55f, 0.55f))),
                                     v4(1.0f, 0.90f, 0.45f, wave_vis * 0.90f), v4(0, 0, 0, 0), 0.4f, 0, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &pw, 1);
        }
        PbrPush pgl = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1.0f, 1.0f, 1.0f))),
                                  v4(0.86f, 0.95f, 1.0f, 0.18f), v4(0.14f, 0.50f, 0.85f, 0.12f), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_glass_tube, &pgl, 1);

        // 3D Snail creeping underneath and passing the amber marble!
        float sx = lerpf(-1.5f, 0.75f, u);
        yt_draw_snail(vk, sc, m4_mul(gm, m4_trs(v3(sx, -1.28f, 0.25f), v3(0, 0, 0), v3(1.05f, 1.05f, 1.05f))));

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.35f, 0.42f, 0)), 40.0f, -155.0f, "Push 1 In", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.25f, 1.10f, 0)), -40.0f, -150.0f, "Electric Field (~2/3 c)", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, tracked, 40.0f, -185.0f, "1 Electron: ~0.1 mm/s", THEME_CYAN, call_op);
    }

    // -----------------------------------------------------------------------
    // 5. YT_STATIC_LIGHT: Storm Cloud + Charge Separation + 3D Lightning Bolt!
    // -----------------------------------------------------------------------
    else if (sid == YT_STATIC_LIGHT) {
        Mat4 gm = m4_trs(v3(0, 0.05f, 0), v3(0.06f, lerpf(-0.10f, 0.10f, u), 0), v3(1, 1, 1));
        // Dark grassy/ground terrain slab at bottom
        PbrPush gnd = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, -2.35f, 0), v3(0, 0, 0), v3(11.0f, 0.35f, 4.5f))),
                                  v4(0.06f, 0.12f, 0.18f, 1.0f), v4(0.08f, 0.02f, 0.04f, 0.25f), 0.65f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &gnd, 0);

        // Sculpted billowing storm cloud cluster at top
        const struct { float x, y, z, r; } puffs[9] = {
            {-2.4f, 1.85f, -0.2f, 0.85f}, {-1.4f, 2.05f, 0.1f, 1.05f}, {-0.3f, 2.22f, -0.1f, 1.18f},
            { 0.9f, 2.10f,  0.15f, 1.08f},{ 2.0f, 1.92f, -0.15f, 0.92f},{ 2.8f, 1.72f, 0.0f, 0.72f},
            {-1.8f, 1.55f,  0.35f, 0.78f},{ 0.2f, 1.60f,  0.40f, 0.88f},{ 1.5f, 1.55f, 0.30f, 0.82f},
        };
        float strike_cyc = fmodf(lt, 4.2f);
        float flash = (lt > 11.0f && strike_cyc > 2.2f && strike_cyc < 2.90f)
                    ? (0.55f + 0.45f * sinf(strike_cyc * 48.0f)) * expf(-(strike_cyc - 2.2f) * 3.5f) : 0.0f;

        for (int i = 0; i < 9; i++) {
            float bob = sinf(t * 0.9f + i * 1.2f) * 0.06f;
            PbrPush cp = sc_make_pbr(m4_mul(gm, m4_trs(v3(puffs[i].x, puffs[i].y + bob, puffs[i].z), v3(0, 0, 0), v3(puffs[i].r, puffs[i].r * 0.76f, puffs[i].r * 0.82f))),
                                     v4(0.16f + flash * 0.25f, 0.20f + flash * 0.30f, 0.30f + flash * 0.38f, 1.0f),
                                     v4(0.25f, 0.65f, 0.98f, flash * 1.4f), 0.72f, 0.05f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &cp, 0);
        }

        // Negative (-) electrons accumulating along cloud bottom!
        int e_cnt = 4 + (int)(clampf(lt / 12.0f, 0.0f, 1.0f) * 10.0f);
        for (int i = 0; i < e_cnt; i++) {
            float x = lerpf(-2.4f, 2.4f, (float)i / 13.0f) + sinf(t * 2.2f + i) * 0.10f;
            float y = 1.15f + cosf(t * 2.6f + i * 1.7f) * 0.08f;
            sc_draw_electron(vk, sc, gm, v3(x, y, 0.55f), 1.05f, 0.95f);
        }
        // Positive (+) coral charges induced along the ground below!
        for (int i = 0; i < 9; i++) {
            float x = lerpf(-2.6f, 2.6f, (float)i / 8.0f);
            sc_draw_electron_colored(vk, sc, gm, v3(x, -2.02f, 0.45f), 1.05f, v3(1.0f, 0.78f, 0.82f), v3(0.98f, 0.28f, 0.42f), 0.92f);
        }

        // Jagged 3D Branching Lightning Bolt flashing from cloud to ground!
        if (flash > 0.03f) {
            PbrPush lb = sc_make_pbr(gm, v4(0.94f, 0.98f, 1.0f, flash), v4(0.55f, 0.86f, 1.0f, 6.5f * flash), 0.10f, 0.0f, 0, 1.0f);
            vk_engine_draw_mesh(vk, ys->m_lightning_bolt, &lb, 1);
            vk_engine_draw_mesh(vk, ys->m_lightning_branch, &lb, 1);
            Vec3 mid = m4_mul_point(gm, v3(0.0f, -0.2f, 0.2f));
            GlowPush g1 = { .centerAndSize = v4(mid.x, mid.y, mid.z, 4.2f), .colorInner = v4(0.88f, 0.96f, 1.0f, flash * 0.85f), .colorOuter = v4(0.22f, 0.74f, 0.97f, 0) };
            vk_engine_draw_glow(vk, &g1);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.4f, 1.2f, 0.5f)), -230.0f, -95.0f, "Trapped Electrons (−)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.6f, -2.0f, 0.4f)), 240.0f, -75.0f, "Induced Positive Ground (+)", THEME_CORAL, call_op);
        if (lt > 11.0f) {
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.2f, -0.2f, 0.2f)), 310.0f, -20.0f, "~3,000,000 V/m Breakdown!", THEME_GOLD, smoothstepf(11.0f, 12.0f, lt) * fade_out);
        }
    }

    // -----------------------------------------------------------------------
    // 6. YT_BATTERY: Inside a Rechargeable Battery (Exact cue @ 13.09s!)
    // -----------------------------------------------------------------------
    else if (sid == YT_BATTERY) {
        Mat4 gm = m4_trs(v3(-0.25f, 0.05f, 0), v3(0.08f, lerpf(-0.14f, 0.14f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.30f);

        float br = yt_get_cues()->batt_recharge;
        int recharging = (lt >= br);
        float charge_lvl = !recharging ? lerpf(0.96f, 0.10f, clampf(lt / br, 0.0f, 1.0f))
                                       : lerpf(0.10f, 0.98f, clampf((lt - br) / 6.5f, 0.0f, 1.0f));

        Mat4 bm = m4_mul(gm, m4_translate(v3(-0.65f, 0, 0)));
        PbrPush psh = sc_make_pbr(bm, v4(0.08f, 0.11f, 0.18f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.62f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_cut_back, &psh, 0);

        PbrPush ptcap = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 0), v3(0, 0, 0), v3(1.06f, 0.20f, 1.06f))), v4(0.86f, 0.58f, 0.28f, 1), v4(0,0,0,0), 0.22f, 0.86f, 0, 0);
        PbrPush pnub  = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.76f, 0), v3(0, 0, 0), v3(0.42f, 0.24f, 0.42f))), v4(0.88f, 0.92f, 0.98f, 1), v4(0,0,0,0), 0.18f, 0.92f, 0, 0);
        PbrPush pbcap = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -1.54f, 0), v3(0, 0, 0), v3(1.06f, 0.18f, 1.06f))), v4(0.84f, 0.90f, 0.96f, 1), v4(0,0,0,0), 0.18f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ptcap, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pnub, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pbcap, 0);

        // Embossed + and -
        PbrPush ph = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 1.08f), v3(0,0,0), v3(0.28f, 0.075f, 0.05f))), v4(1,1,1,1), v4(1,0.95f,0.95f,0.8f), 0.2f, 0.1f, 0, 0);
        PbrPush pv = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 1.54f, 1.08f), v3(0,0,0), v3(0.075f, 0.28f, 0.05f))), v4(1,1,1,1), v4(1,0.95f,0.95f,0.8f), 0.2f, 0.1f, 0, 0);
        PbrPush pm = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -1.54f, 1.08f), v3(0,0,0), v3(0.30f, 0.075f, 0.05f))), v4(0.22f,0.74f,0.97f,1), v4(0.22f,0.74f,0.97f,1.4f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &ph, 0); vk_engine_draw_mesh(vk, sc->m_box, &pv, 0); vk_engine_draw_mesh(vk, sc->m_box, &pm, 0);

        PbrPush pcath = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0.76f, -0.15f), v3(0,0,0), v3(0.72f, 1.06f, 0.72f))), v4(0.88f,0.30f,0.38f,0.88f), v4(0.88f,0.20f,0.32f,0.35f+0.5f*charge_lvl), 0.32f, 0.35f, 0, 0);
        PbrPush panod = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -0.76f, -0.15f), v3(0,0,0), v3(0.72f, 1.06f, 0.72f))), v4(0.14f,0.48f,0.72f,0.88f), v4(0.15f,0.65f,0.96f,0.35f+0.6f*charge_lvl), 0.32f, 0.35f, 0, 0);
        PbrPush psep  = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0, 0), v3(0,0,0), v3(0.95f, 0.14f, 0.95f))), v4(0.98f,0.80f,0.25f,0.92f), v4(0.98f,0.72f,0.15f,0.75f), 0.25f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcath, 0); vk_engine_draw_mesh(vk, sc->m_cyl_closed, &panod, 0); vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psep, 0);

        float bar_h = 2.4f * charge_lvl;
        Vec3 bcol = recharging ? v3(0.28f, 0.92f, 0.52f) : (charge_lvl > 0.35f ? v3(0.22f, 0.78f, 0.98f) : v3(0.98f, 0.36f, 0.36f));
        PbrPush pbg = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.42f, 0, 0), v3(0,0,0), v3(0.22f, 2.52f, 0.16f))), v4(0.10f,0.14f,0.22f,0.85f), v4(0,0,0,0), 0.4f, 0.3f, 0, 0);
        PbrPush pbf = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.42f, -1.20f + bar_h * 0.5f, 0.05f), v3(0,0,0), v3(0.16f, bar_h, 0.14f))), v4(bcol.x,bcol.y,bcol.z,1), v4(bcol.x,bcol.y,bcol.z,1.4f), 0.2f, 0.1f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &pbg, 0); vk_engine_draw_mesh(vk, sc->m_box, &pbf, 0);

        Mat4 led_m = m4_mul(gm, m4_trs(v3(2.22f, 0.08f, 0.12f), v3(0,0,0), v3(1.0f, 1.0f, 1.0f)));
        if (!recharging) yt_draw_led(vk, sc, led_m, 0.25f + charge_lvl * 0.85f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.72f, 0.16f));
        else             yt_draw_led(vk, sc, led_m, 0.98f, v3(0.84f, 1.0f, 0.88f), v3(0.22f, 0.92f, 0.48f));

        float dir = recharging ? -1.0f : 1.0f;
        float dist = fmodf(lt * 0.14f * dir + 10.0f, 1.0f);
        for (int i = 0; i < 18; i++) {
            float uu = fmodf((float)i / 18.0f + dist, 1.0f);
            Vec3 p = catmull_rom_eval(sc->ext_batt_loop, 10, uu, 0);
            if (recharging) sc_draw_electron_colored(vk, sc, gm, p, 0.88f, v3(0.82f, 1.0f, 0.88f), v3(0.20f, 0.92f, 0.48f), 0.95f);
            else            sc_draw_electron(vk, sc, gm, p, 0.88f, 0.5f + 0.5f * charge_lvl);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_ext_wire, &pw, 1);
        PbrPush pgl = sc_make_pbr(bm, v4(0.88f, 0.96f, 1.0f, 0.15f), v4(0,0,0,0), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_batt_cut_glass, &pgl, 1);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0, 1.05f, 0.7f)), -290.0f, -120.0f, "Cathode (+)", THEME_CORAL, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(0, -0.85f, 0.8f)), -260.0f, 120.0f, "Anode (−) · Chemical Pump", THEME_CYAN, call_op);
        if (recharging)
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.22f, 0.45f, 0.1f)), 240.0f, -120.0f, "Charger Reverses Pump!", THEME_GREEN, call_op);
        else
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(-1.42f, 0.2f, 0.1f)), -250.0f, -10.0f, "Stored Chemical Energy", THEME_GOLD, call_op);
    }

    // -----------------------------------------------------------------------
    // 7. YT_WATER_ANALOGY: True 16:9 Side-by-Side Water Pipe ↔ Electric Circuit!
    // -----------------------------------------------------------------------
    else if (sid == YT_WATER_ANALOGY) {
        st->split.enabled = 1;
        st->split.opacity = smoothstepf(0.25f, 0.85f, lt) * fade_out;
        st->split.left_title  = "WATER CIRCUIT";
        st->split.left_sub    = "Pump (Pressure) · Flow Rate · Pipe Width";
        st->split.left_theme  = THEME_CYAN;
        st->split.right_title = "ELECTRIC CIRCUIT";
        st->split.right_sub   = "Battery (Volts) · Current (Amps) · Resistor (Ohms)";
        st->split.right_theme = THEME_GOLD;

        // Interactive phase: 0..17s normal -> 17..22s HIGH PRESSURE/VOLTS (2x speed!) -> 22..27s NARROW PIPE/OHMS (0.5x speed!)
        float high_p = smoothstepf(16.5f, 17.5f, lt) * (1.0f - smoothstepf(21.2f, 22.2f, lt));
        float narrow = smoothstepf(21.5f, 22.5f, lt);
        float flow_spd = 0.22f * (1.0f + 0.95f * high_p) * (1.0f - 0.55f * narrow);
        float phase_u = lt * flow_spd;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.08f, 0, 0), v3(0.95f, 0.95f, 0.95f));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);

        // === LEFT HALF: 3D WATER LOOP (x = -3.1) ===
        Mat4 wm = m4_mul(gm, m4_translate(v3(-3.10f, 0, 0)));
        // Golden centrifugal water pump on left (-1.85, 0)
        PbrPush pump_h = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0, 0), v3(PI_F * 0.5f, 0, 0), v3(0.55f, 0.35f, 0.55f))),
                                     v4(0.18f, 0.45f, 0.72f, 1.0f), v4(0.10f, 0.45f, 0.85f, 0.3f + high_p * 0.8f), 0.28f, 0.65f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pump_h, 0);
        for (int b = 0; b < 4; b++) {
            float ang = t * (4.0f + high_p * 6.0f) + b * (PI_F * 0.5f);
            PbrPush imp = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0, 0.22f), v3(0, 0, ang), v3(0.75f, 0.10f, 0.08f))),
                                      v4(0.98f, 0.76f, 0.20f, 1.0f), v4(0.96f, 0.65f, 0.10f, 0.5f), 0.22f, 0.85f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &imp, 0);
        }
        // Spinning waterwheel on right (+1.75, 0.1)
        for (int b = 0; b < 6; b++) {
            float ang = -t * (3.5f * (1.0f + 0.9f * high_p) * (1.0f - 0.55f * narrow)) + b * (PI_F / 3.0f);
            PbrPush pad = sc_make_pbr(m4_mul(wm, m4_trs(v3(1.75f, 0.1f, 0.15f), v3(0, 0, ang), v3(0.92f, 0.10f, 0.20f))),
                                      v4(0.78f, 0.54f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.25f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &pad, 0);
        }
        // Squeezing valve jaws on top pipe (x = -0.15, y = 1.45)
        float jaw_gap = lerpf(0.34f, 0.13f, narrow);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush jaw = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f, 1.45f + s * (jaw_gap + 0.14f), 0.06f), v3(0, 0, 0), v3(0.72f, 0.26f, 0.34f))),
                                      v4(0.95f, 0.35f, 0.44f, 1.0f), v4(0.95f, 0.20f, 0.30f, 0.35f + narrow * 0.9f), 0.30f, 0.50f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &jaw, 0);
        }
        // Flowing bright blue water droplets around the glass pipe!
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + phase_u, 1.0f);
            Vec3 dp = eval_poly_loop(ys->water_loop_pts, 14, uu);
            sc_draw_electron_colored(vk, sc, wm, dp, 1.05f, v3(0.55f, 0.88f, 1.0f), v3(0.08f, 0.52f, 0.98f), 0.78f);
        }
        PbrPush wgl = sc_make_pbr(wm, v4(0.76f, 0.92f, 1.0f, 0.22f), v4(0.10f, 0.40f, 0.72f, 0.15f), 0.08f, 0.12f, 1.0f, 0);
        vk_engine_draw_mesh(vk, ys->m_water_pipe_glass, &wgl, 1);

        // === RIGHT HALF: MATCHING 3D ELECTRIC CIRCUIT (x = +3.1) ===
        Mat4 em = m4_mul(gm, m4_translate(v3(3.10f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(em, m4_trs(v3(-1.85f, 0, 0), v3(0, 0, 0), v3(0.72f, 0.72f, 0.72f))), 1.0f, t);
        // Narrowing hourglass resistor on top wire
        float res_r = lerpf(0.24f, 0.10f, narrow);
        PbrPush rch = sc_make_pbr(m4_mul(em, m4_trs(v3(-0.15f, 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(res_r, 0.95f, res_r))),
                                  v4(0.95f, 0.42f, 0.50f, 1.0f), v4(0.95f, 0.24f, 0.32f, 0.4f + narrow * 1.1f), 0.30f, 0.30f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rch, 0);
        Mat4 ebm = m4_mul(em, m4_trs(v3(1.75f, 0.08f, 0), v3(0, 0, 0), v3(0.68f, 0.68f, 0.68f)));
        float bheat = clampf((0.65f + 0.55f * high_p) * (1.0f - 0.50f * narrow), 0.15f, 1.25f);
        sc_draw_bulb_opaque(vk, sc, ebm, bheat, t, 0);
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + phase_u, 1.0f);
            Vec3 dp = eval_poly_loop(ys->water_loop_pts, 14, uu);
            sc_draw_electron(vk, sc, em, dp, 0.95f, 0.92f);
        }
        PbrPush epipe = sc_make_pbr(em, v4(0.85f, 0.47f, 0.27f, 0.28f), v4(0.23f, 0.11f, 0.05f, 0.30f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_water_pipe_glass, &epipe, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, ebm, bheat, t, 0.0f);

        if (high_p > 0.3f) {
            st->formula_banner = "HIGHER PRESSURE / VOLTS  →  FASTER FLOW!";
            st->formula_opacity = high_p * fade_out;
            st->formula_theme = THEME_GOLD;
        } else if (narrow > 0.3f) {
            st->formula_banner = "NARROWER PIPE / MORE OHMS  →  SLOWER FLOW!";
            st->formula_opacity = narrow * fade_out;
            st->formula_theme = THEME_CORAL;
        }
    }

    // -----------------------------------------------------------------------
    // 8. YT_VOLT_BULB: 16:9 Side-by-Side 1.5V (Dim) vs 3.0V (Blazing White-Hot!)
    // -----------------------------------------------------------------------
    else if (sid == YT_VOLT_BULB) {
        st->split.enabled = 1;
        st->split.opacity = smoothstepf(0.25f, 0.85f, lt) * fade_out;
        st->split.left_title  = "1.5 VOLTS (1 Battery)";
        st->split.left_sub    = "Gentle push → Soft orange filament";
        st->split.left_theme  = THEME_CYAN;
        st->split.right_title = "3.0 VOLTS (2 Batteries)";
        st->split.right_sub   = "2× push → Blazing white-hot glow!";
        st->split.right_theme = THEME_GOLD;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.08f, 0, 0), v3(0.95f, 0.95f, 0.95f));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);

        // Left: 1.5V loop
        Mat4 lm = m4_mul(gm, m4_translate(v3(-3.05f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(lm, m4_trs(v3(-1.75f, 0, 0), v3(0,0,0), v3(0.68f, 0.68f, 0.68f))), 1.0f, t);
        Mat4 lb = m4_mul(lm, m4_trs(v3(1.55f, 0.15f, 0), v3(0,0,0), v3(0.75f, 0.75f, 0.75f)));
        sc_draw_bulb_opaque(vk, sc, lb, 0.36f, t, 0);
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + lt * 0.14f, 1.0f);
            sc_draw_electron(vk, sc, lm, catmull_rom_eval(sc->vc_loop_1, 14, uu, 1), 0.85f, 0.78f);
        }
        PbrPush pw = sc_make_pbr(lm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.30f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_vc_low_1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_vc_up_1, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, lb, 0.36f, t, 0.0f);

        // Right: 3.0V stacked 2-battery loop
        Mat4 rm = m4_mul(gm, m4_translate(v3(3.05f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(rm, m4_trs(v3(-2.15f, 0, 0), v3(0,0,0), v3(0.64f, 0.64f, 0.64f))), 1.0f, t);
        sc_draw_battery(vk, sc, m4_mul(rm, m4_trs(v3(-1.26f, 0, 0), v3(0,0,0), v3(0.64f, 0.64f, 0.64f))), 1.0f, t);
        PbrPush jump = sc_make_pbr(m4_mul(rm, m4_trs(v3(-1.70f, 0.90f, 0), v3(0,0,0), v3(0.95f, 0.12f, 0.12f))),
                                   v4(0.85f, 0.47f, 0.27f, 1.0f), v4(0.3f, 0.15f, 0.05f, 0.4f), 0.22f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &jump, 0);
        Mat4 rb = m4_mul(rm, m4_trs(v3(1.55f, 0.15f, 0), v3(0,0,0), v3(0.78f, 0.78f, 0.78f)));
        float heat2 = 0.36f + smoothstepf(6.5f, 9.5f, lt) * 0.86f;
        sc_draw_bulb_opaque(vk, sc, rb, heat2, t, 0);
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + lt * (0.14f + 0.24f * smoothstepf(6.5f, 9.5f, lt)), 1.0f);
            sc_draw_electron(vk, sc, rm, catmull_rom_eval(sc->vc_loop_2, 14, uu, 1), 0.88f, 0.96f);
        }
        PbrPush pwr = sc_make_pbr(rm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_vc_low_2, &pwr, 1);
        vk_engine_draw_mesh(vk, sc->m_vc_up_2, &pwr, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, rb, heat2, t, 0.0f);
    }

    // -----------------------------------------------------------------------
    // 9. YT_BEN_FRANKLIN: Real Electron Flow (- -> +) vs Conventional (+ -> -)
    // -----------------------------------------------------------------------
    else if (sid == YT_BEN_FRANKLIN) {
        Mat4 gm = m4_trs(v3(-0.20f, 0.05f, 0), v3(0.08f, lerpf(-0.12f, 0.12f, u), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.20f);

        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.92f, 0.92f, 0.92f)));
        sc_draw_bulb_opaque(vk, sc, bm, 0.95f, t, 0);

        // Real electrons flowing - -> +
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * 0.13f, 1.0f);
            sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1), 0.90f, 0.95f);
        }
        // Sleeker conventional current gold cones flowing + -> - (skip bulb interior!)
        for (int i = 0; i < 8; i++) {
            float uu = fmodf(1.0f - fmodf((float)i / 8.0f + lt * 0.13f, 1.0f), 1.0f);
            Vec3 p0 = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1);
            if (p0.x > 0.72f && p0.x < 2.25f && p0.y > -0.75f && p0.y < 1.30f) continue;
            Vec3 p1 = catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, fmodf(uu - 0.02f + 1.0f, 1.0f), 1);
            Vec3 d = v3_norm(v3_sub(p1, p0));
            float ang = atan2f(d.y, d.x) - PI_F * 0.5f;
            PbrPush pa = sc_make_pbr(m4_mul(gm, m4_trs(v3(p0.x, p0.y, p0.z + 0.30f), v3(0, 0, ang), v3(0.72f, 0.72f, 0.72f))),
                                     v4(0.98f, 0.78f, 0.22f, 0.92f), v4(0.98f, 0.70f, 0.12f, 1.3f), 0.20f, 0.35f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &pa, 0);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, 0.95f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, -1.68f, 0.15f)), -260.0f, 120.0f, "Real Electrons (− → +)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.2f, 1.88f, 0.30f)), 240.0f, -120.0f, "Conventional Diagrams (+ → − · 1752)", THEME_GOLD, call_op);
    }

    // -----------------------------------------------------------------------
    // 10. YT_OHMS_LAW: Left 3D Hourglass Resistor Circuit + Right V/A/Ω Dashboard!
    // -----------------------------------------------------------------------
    else if (sid == YT_OHMS_LAW) {
        int stage = (lt < 11.5f) ? 0 : (lt < 17.5f ? 1 : 2);
        float target_v = (stage == 0) ? 0.48f : 0.96f;
        float target_r = (stage < 2)  ? 0.46f : 0.94f;
        float target_a = (stage == 1) ? 0.94f : 0.48f;

        st->meter.enabled = 1;
        st->meter.opacity = smoothstepf(0.45f, 1.15f, lt) * fade_out;
        st->meter.formula_text = (stage == 0) ? "I = V / R   (Base)"
                               : (stage == 1) ? "I = 2V / R  →  2× CURRENT!"
                                              : "I = 2V / 2R →  ½× CURRENT!";
        st->meter.v_label = (stage == 0) ? "3.0 V" : "6.0 V";
        st->meter.a_label = (stage == 1) ? "1.00 A" : "0.50 A";
        st->meter.r_title = "OHMS (Resistance)";
        st->meter.r_label = (stage < 2)  ? "6 Ω" : "12 Ω";
        st->meter.v_frac = target_v;
        st->meter.a_frac = target_a;
        st->meter.r_frac = target_r;

        // 3D circuit positioned cleanly on the LEFT half of 16:9!
        Mat4 gm = m4_trs(v3(-2.35f, -0.05f, 0), v3(0.08f, 0.10f, 0), v3(0.95f, 0.95f, 0.95f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-1.75f, 0, 0), v3(0,0,0), v3(0.76f, 0.76f, 0.76f))), 1.0f, t);
        if (stage >= 1) {
            float b2s = ease_out_cubic(clampf((lt - 11.5f) / 0.65f, 0.0f, 1.0f)) * 0.76f;
            sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.78f, 0, 0), v3(0,0,0), v3(b2s, b2s, b2s))), 1.0f, t);
            PbrPush jump = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.26f, 0.95f, 0), v3(0,0,0), v3(1.12f, 0.14f, 0.14f))),
                                       v4(0.85f, 0.47f, 0.27f, 1), v4(0.3f, 0.15f, 0.05f, 0.4f), 0.22f, 0.85f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &jump, 0);
        }
        // Narrowing hourglass resistor choke on top rail!
        float choke_t = smoothstepf(17.2f, 18.2f, lt);
        float throat_r = lerpf(0.24f, 0.095f, choke_t);
        PbrPush rL = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.72f, 1.85f, 0), v3(0,0,PI_F*0.5f), v3(0.32f, 0.46f, 0.32f))), v4(0.84f,0.72f,0.52f,1), v4(0.95f,0.32f,0.20f,0.22f+0.5f*choke_t), 0.35f, 0.15f, 0, 0);
        PbrPush rM = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.18f, 1.85f, 0), v3(0,0,PI_F*0.5f), v3(throat_r, 0.70f, throat_r))), v4(0.98f,0.42f,0.48f,1), v4(0.98f,0.24f,0.32f,0.55f+1.2f*choke_t), 0.28f, 0.20f, 0, 0);
        PbrPush rR = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.36f, 1.85f, 0), v3(0,0,PI_F*0.5f), v3(0.32f, 0.46f, 0.32f))), v4(0.84f,0.72f,0.52f,1), v4(0.95f,0.32f,0.20f,0.22f+0.5f*choke_t), 0.35f, 0.15f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rL, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rM, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rR, 0);

        Mat4 bm = m4_mul(gm, m4_trs(v3(1.50f, 0.15f, 0), v3(0,0,0), v3(0.86f, 0.86f, 0.86f)));
        float bheat = (stage == 1) ? 1.18f : 0.62f;
        sc_draw_bulb_opaque(vk, sc, bm, bheat, t, 0);
        float spd = (stage == 1) ? 0.30f : 0.14f;
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * spd, 1.0f);
            sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1), 0.85f, 0.92f);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, bheat, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.18f, 2.25f, 0)), 40.0f, -95.0f,
                       stage < 2 ? "Resistor (6 Ω)" : "Narrower Bottleneck (12 Ω!)", THEME_CORAL, call_op);
    }

    // -----------------------------------------------------------------------
    // 11. YT_WATTS: 16:9 Side-by-Side 8W Cool LED vs 1,500W Fiery Space Heater!
    // -----------------------------------------------------------------------
    else if (sid == YT_WATTS) {
        st->split.enabled = 1;
        st->split.opacity = smoothstepf(0.25f, 0.85f, lt) * fade_out;
        st->split.left_title  = "8W LED BULB";
        st->split.left_sub    = "Same Wall Voltage · Tiny Current Trickle";
        st->split.left_theme  = THEME_GREEN;
        st->split.right_title = "1,500W SPACE HEATER";
        st->split.right_sub   = "Same Wall Voltage · ~200× More Current!";
        st->split.right_theme = THEME_CORAL;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.08f, 0, 0), v3(1, 1, 1));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);

        // Left: Cool 8W LED + calm slow electrons
        Mat4 lm = m4_mul(gm, m4_translate(v3(-2.85f, 0.15f, 0)));
        yt_draw_led(vk, sc, m4_mul(lm, m4_trs(v3(0, 0.2f, 0), v3(0,0,0), v3(1.45f, 1.45f, 1.45f))), 0.95f, v3(0.84f, 1.0f, 0.90f), v3(0.25f, 0.92f, 0.52f));
        for (int i = 0; i < 5; i++) {
            float x = lerpf(-1.6f, 1.6f, fmodf((float)i / 5.0f + lt * 0.14f, 1.0f));
            sc_draw_electron_colored(vk, sc, lm, v3(x, -1.15f, 0), 0.92f, v3(0.82f, 1.0f, 0.90f), v3(0.22f, 0.92f, 0.50f), 0.90f);
        }

        // Right: Blazing 1,500W Helical Nichrome Space Heater Coil + torrent of electrons!
        Mat4 rm = m4_mul(gm, m4_translate(v3(2.85f, 0.15f, 0)));
        PbrPush hback = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, -0.45f), v3(0,0,0), v3(3.6f, 1.65f, 0.18f))),
                                    v4(0.14f, 0.16f, 0.22f, 1.0f), v4(0.98f, 0.32f, 0.06f, 0.45f), 0.30f, 0.85f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &hback, 0);
        PbrPush pcoil = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0), v3(0,0,0), v3(1.18f, 1.18f, 1.18f))),
                                    v4(1.0f, 0.62f, 0.18f, 1.0f), v4(1.0f, 0.36f, 0.05f, 4.8f), 0.26f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_heater_coil, &pcoil, 0);
        Vec3 hwp = m4_mul_point(rm, v3(0, 0, 0.25f));
        GlowPush hg = { .centerAndSize = v4(hwp.x, hwp.y, hwp.z, 3.6f), .colorInner = v4(1.0f, 0.68f, 0.22f, 0.65f), .colorOuter = v4(0.98f, 0.22f, 0.04f, 0) };
        vk_engine_draw_glow(vk, &hg);
        for (int i = 0; i < 20; i++) {
            float x = lerpf(-1.7f, 1.7f, fmodf((float)i / 20.0f + lt * 0.65f, 1.0f));
            sc_draw_electron_colored(vk, sc, rm, v3(x, -1.15f + sinf(i * 2.1f) * 0.18f, 0.15f), 0.90f, v3(1.0f, 0.85f, 0.55f), v3(0.98f, 0.32f, 0.12f), 0.95f);
        }
    }

    // -----------------------------------------------------------------------
    // 12..16: Delegate Knife Switch, Series Quiz, Parallel Quiz, Short Circuit, Fuse!
    // -----------------------------------------------------------------------
    else if (sid == YT_SWITCH) {
        Mat4 gm = m4_trs(v3(0, 0.0f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        float open_amt = smoothstepf(4.6f, 5.4f, lt) * (1.0f - smoothstepf(14.0f, 14.8f, lt));
        float closed = 1.0f - open_amt;
        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.88f, 0.88f, 0.88f)));
        sc_draw_bulb_opaque(vk, sc, bm, closed * 0.95f, t, 0);

        // Knife switch blade pivoting on top rail!
        Mat4 pivot = m4_mul(gm, m4_trs(v3(-0.75f, 1.88f, 0), v3(0, 0, open_amt * 0.72f), v3(1, 1, 1)));
        PbrPush blade = sc_make_pbr(m4_mul(pivot, m4_trs(v3(0.75f, 0, 0), v3(0,0,0), v3(1.55f, 0.14f, 0.16f))),
                                    v4(0.94f, 0.68f, 0.22f, 1.0f), v4(0.4f, 0.25f, 0.05f, 0.4f), 0.22f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &blade, 0);

        float eff_u = (lt < 5.0f) ? (lt * 0.16f) : (lt < 14.4f ? (5.0f * 0.16f) : (5.0f * 0.16f + (lt - 14.4f) * 0.16f));
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + eff_u, 1.0f);
            sc_draw_electron(vk, sc, gm, catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1), 0.88f, 0.45f + 0.50f * closed);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, closed * 0.95f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, 2.05f, 0)), 220.0f, -85.0f,
                       open_amt > 0.4f ? "Open Air Gap → Flow Halts!" : "Closed Loop → Current Flows", open_amt > 0.4f ? THEME_CORAL : THEME_GREEN, call_op);
    }

    // -----------------------------------------------------------------------
    // 13. YT_SERIES_QUIZ: Non-Spoiler 3.2s Countdown -> Exact Reveal @ 14.08s!
    // -----------------------------------------------------------------------
    else if (sid == YT_SERIES_QUIZ) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.08f, lerpf(-0.08f, 0.08f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.30f);

        float reveal_t = yt_get_cues()->series_reveal;
        int broken = (lt >= reveal_t);
        float flash = broken ? fmaxf(0.0f, 1.0f - (lt - reveal_t) / 0.55f) : 0.0f;

        // 3.2s countdown right during the spliced silent thinking pause!
        float q_start = reveal_t - 3.35f;
        if (lt >= q_start && lt < reveal_t) {
            st->quiz_secs = reveal_t - lt;
            st->quiz_opacity = smoothstepf(q_start, q_start + 0.40f, lt) * (1.0f - smoothstepf(reveal_t - 0.15f, reveal_t, lt));
            st->quiz_prompt = "PREDICT: What happens if Bulb 1 breaks?";
        }

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-1.95f, -0.35f, 0), v3(0,0,0), v3(0.85f, 0.85f, 0.85f))), 1.0f, t);
        Mat4 b1 = m4_mul(gm, m4_trs(v3(0.32f,  0.42f, 0), v3(0,0,0), v3(0.74f, 0.74f, 0.74f)));
        Mat4 b2 = m4_mul(gm, m4_trs(v3(2.05f, -0.78f, 0), v3(0,0,0), v3(0.74f, 0.74f, 0.74f)));
        sc_draw_bulb_opaque(vk, sc, b1, broken ? 0.0f : 0.72f, t, broken);
        sc_draw_bulb_opaque(vk, sc, b2, broken ? 0.0f : 0.72f, t, 0);

        float eff_u = broken ? (reveal_t * 0.14f) : (lt * 0.14f);
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + eff_u, 1.0f);
            Vec3 p = eval_poly_loop(sc->ser_loop, 19, uu);
            if (p.x < -1.65f && p.y > -1.32f && p.y < 0.78f) continue;
            sc_draw_electron(vk, sc, gm, p, 0.82f, broken ? 0.30f : 0.90f);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_ser_w1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_ser_w2, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_ser_w3, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, b1, broken ? 0.0f : 0.72f, t, flash);
        sc_draw_bulb_glass_and_glow(vk, sc, b2, broken ? 0.0f : 0.72f, t, 0.0f);

        if (broken) {
            st->formula_banner = "BOTH BULBS GO OUT! (One single path broken)";
            st->formula_opacity = smoothstepf(reveal_t, reveal_t + 0.45f, lt) * fade_out;
            st->formula_theme = THEME_CORAL;
        }
        float c_op = call_op * (1.0f - st->quiz_opacity);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.32f, 1.38f, 0)), -180.0f, -85.0f, broken ? "Bulb 1 Breaks!" : "Bulb 1", broken ? THEME_CORAL : THEME_GOLD, c_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.05f, 0.25f, 0)), 180.0f, -85.0f, broken ? "Bulb 2 Shuts Off!" : "Bulb 2", broken ? THEME_CORAL : THEME_GOLD, c_op);
    }

    // -----------------------------------------------------------------------
    // 14. YT_PARALLEL_QUIZ: Non-Spoiler 3.2s Countdown -> Exact Reveal!
    // -----------------------------------------------------------------------
    else if (sid == YT_PARALLEL_QUIZ) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.08f, lerpf(-0.08f, 0.08f, u), 0), v3(1.00f, 1.00f, 1.00f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);

        float reveal_t = yt_get_cues()->parallel_reveal;
        int broken = (lt >= reveal_t);
        float flash = broken ? fmaxf(0.0f, 1.0f - (lt - reveal_t) / 0.55f) : 0.0f;

        float q_start = reveal_t - 3.35f;
        if (lt >= q_start && lt < reveal_t) {
            st->quiz_secs = reveal_t - lt;
            st->quiz_opacity = smoothstepf(q_start, q_start + 0.40f, lt) * (1.0f - smoothstepf(reveal_t - 0.15f, reveal_t, lt));
            st->quiz_prompt = "PREDICT: Does Bulb 2 stay lit if Bulb 1 breaks?";
        }

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.02f, -0.25f, 0), v3(0,0,0), v3(0.85f, 0.85f, 0.85f))), 1.0f, t);
        Mat4 b1 = m4_mul(gm, m4_trs(v3(1.05f,  1.02f, 0), v3(0,0,0), v3(0.56f, 0.56f, 0.56f)));
        Mat4 b2 = m4_mul(gm, m4_trs(v3(1.05f, -1.36f, 0), v3(0,0,0), v3(0.56f, 0.56f, 0.56f)));
        sc_draw_bulb_opaque(vk, sc, b1, broken ? 0.0f : 0.96f, t, broken);
        sc_draw_bulb_opaque(vk, sc, b2, 0.98f, t, 0);

        // Piecewise-linear electrons (zero straying outside 90-degree corners!)
        float eu1 = broken ? (reveal_t * 0.16f) : (lt * 0.16f);
        float eu2 = lt * 0.16f;
        for (int i = 0; i < 12; i++) {
            Vec3 p1 = eval_poly_loop(sc->par_loop_top, 11, fmodf((float)i / 12.0f + eu1, 1.0f));
            Vec3 p2 = eval_poly_loop(sc->par_loop_bot, 10, fmodf((float)i / 12.0f + eu2, 1.0f));
            if (!(p1.x < -1.70f && p1.y > -1.25f && p1.y < 0.85f)) sc_draw_electron(vk, sc, gm, p1, 0.78f, broken ? 0.25f : 0.90f);
            if (!(p2.x < -1.70f && p2.y > -1.25f && p2.y < 0.85f)) sc_draw_electron(vk, sc, gm, p2, 0.82f, 0.96f);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_par_left, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_right, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_t1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_t2, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_b1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_par_b2, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, b1, broken ? 0.0f : 0.96f, t, flash);
        sc_draw_bulb_glass_and_glow(vk, sc, b2, 0.98f, t, 0.0f);

        if (broken) {
            st->formula_banner = "YES — BULB 2 STAYS BRIGHT! (Independent lane)";
            st->formula_opacity = smoothstepf(reveal_t, reveal_t + 0.45f, lt) * fade_out;
            st->formula_theme = THEME_GREEN;
        }
        float c_op = call_op * (1.0f - st->quiz_opacity);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.05f, 1.72f, 0)), 270.0f, -45.0f, broken ? "Branch 1 Broken" : "Independent Branch 1", broken ? THEME_CORAL : THEME_CYAN, c_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.05f, -0.70f, 0)), 280.0f, 75.0f, broken ? "Branch 2 Still Flowing!" : "Independent Branch 2", THEME_GREEN, c_op);
    }

    // -----------------------------------------------------------------------
    // 15. YT_SHORT_CIRCUIT: Bypass Wire Overheating Red-Hot + Sparks!
    // -----------------------------------------------------------------------
    else if (sid == YT_SHORT_CIRCUIT) {
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float drop = smoothstepf(3.2f, 4.4f, lt);
        float heat = smoothstepf(4.4f, 11.5f, lt);
        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.88f, 0.88f, 0.88f)));
        sc_draw_bulb_opaque(vk, sc, bm, (1.0f - drop) * 0.90f, t, 0);

        // Bare bypass bar dropping vertically at x = -0.15!
        PbrPush byp = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, lerpf(2.8f, 0.10f, drop), 0.12f), v3(0,0,0), v3(0.16f, 3.50f, 0.16f))),
                                  v4(lerpf(0.85f, 1.0f, heat), lerpf(0.48f, 0.20f, heat), lerpf(0.25f, 0.10f, heat), 1.0f),
                                  v4(1.0f, 0.24f, 0.06f, heat * 4.5f), 0.25f, 0.75f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &byp, 0);

        // Stampeding red-hot electrons!
        float spd = 0.15f + heat * 0.70f;
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * spd, 1.0f);
            Vec3 p = (drop > 0.8f) ? eval_poly_loop(sc->sh_loop_short, 7, uu) : catmull_rom_eval(sc->circuit_loop_pts, sc->circuit_loop_count, uu, 1);
            sc_draw_electron_colored(vk, sc, gm, p, 0.90f, v3(1.0f, lerpf(0.95f, 0.45f, heat), lerpf(1.0f, 0.25f, heat)),
                                     v3(lerpf(0.15f, 1.0f, heat), lerpf(0.70f, 0.18f, heat), lerpf(0.96f, 0.06f, heat)), 0.95f);
        }
        // Flying hot sparks off the overheating wire!
        if (heat > 0.25f) {
            for (int k = 0; k < 10; k++) {
                float a = fmodf(lt * 2.4f + k * 0.37f, 1.0f);
                Vec3 sp = v3(-0.15f + sinf(k * 2.9f) * a * 1.4f, 0.2f + cosf(k * 1.7f) * a * 1.2f - a * a * 0.8f, 0.25f);
                Vec3 sw = m4_mul_point(gm, sp);
                GlowPush sg = { .centerAndSize = v4(sw.x, sw.y, sw.z, 0.42f * (1.0f - a)), .colorInner = v4(1, 0.92f, 0.55f, (1.0f - a) * heat), .colorOuter = v4(1, 0.28f, 0.05f, 0) };
                vk_engine_draw_glow(vk, &sg);
            }
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_low, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_circuit_wire_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, (1.0f - drop) * 0.90f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.15f, 0.3f, 0.15f)), 260.0f, -120.0f, "Zero-Resistance Bypass → Fire Hazard!", THEME_CORAL, smoothstepf(4.0f, 5.0f, lt) * fade_out);
    }

    // -----------------------------------------------------------------------
    // 16. YT_FUSE: Glass-Tube Fuse Melting Cleanly to Save the Home!
    // -----------------------------------------------------------------------
    else if (sid == YT_FUSE) {
        Mat4 gm = m4_trs(v3(0, 0.05f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);

        float snap_t = dur * 0.52f;
        int snapped = (lt >= snap_t);
        float surge = snapped ? 0.0f : smoothstepf(snap_t - 4.5f, snap_t, lt);
        float flash = snapped ? fmaxf(0.0f, 1.0f - (lt - snap_t) / 0.55f) : 0.0f;

        // Giant Hero 3D Glass Fuse Centered!
        for (int s = -1; s <= 1; s += 2) {
            PbrPush cap = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 2.65f, 0, 0), v3(0,0,PI_F*0.5f), v3(0.56f, 0.95f, 0.56f))),
                                      v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0,0,0,0), 0.18f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &cap, 0);
        }
        if (!snapped) {
            Vec3 fc = v3_lerp(v3(0.82f, 0.86f, 0.90f), v3(1.0f, 0.85f, 0.30f), surge);
            PbrPush fil = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0,0,PI_F*0.5f), v3(0.075f, 4.4f, 0.075f))),
                                      v4(fc.x, fc.y, fc.z, 1.0f), v4(1.0f, 0.38f, 0.08f, surge * 5.8f), 0.25f, 0.70f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fil, 0);
            for (int i = 0; i < 16; i++) {
                float x = lerpf(-2.1f, 2.1f, fmodf((float)i / 16.0f + lt * (0.22f + surge * 0.70f), 1.0f));
                sc_draw_electron_colored(vk, sc, gm, v3(x, 0, 0), 0.88f, v3(1, 0.95f - surge * 0.4f, 1.0f - surge * 0.7f),
                                         v3(lerpf(0.15f, 1.0f, surge), lerpf(0.70f, 0.25f, surge), lerpf(0.96f, 0.06f, surge)), 0.95f);
            }
        } else {
            // Two separated melted stubs!
            for (int s = -1; s <= 1; s += 2) {
                PbrPush stub = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 1.45f, -0.05f, 0), v3(0,0,PI_F*0.5f - s * 0.14f), v3(0.07f, 1.5f, 0.07f))),
                                           v4(0.42f, 0.46f, 0.54f, 1.0f), v4(1.0f, 0.35f, 0.08f, flash * 2.5f), 0.45f, 0.60f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &stub, 0);
            }
            if (flash > 0.02f) {
                Vec3 wp = m4_mul_point(gm, v3(0, 0, 0.1f));
                GlowPush fg = { .centerAndSize = v4(wp.x, wp.y, wp.z, 2.8f * flash), .colorInner = v4(1, 0.95f, 0.75f, flash), .colorOuter = v4(1, 0.32f, 0.08f, 0) };
                vk_engine_draw_glow(vk, &fg);
            }
        }
        PbrPush pgl = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0,0,PI_F*0.5f), v3(1.15f, 0.86f, 1.15f))),
                                  v4(0.88f, 0.96f, 1.0f, 0.20f), v4(0.15f, 0.45f, 0.75f, 0.10f), 0.08f, 0.10f, 1.0f, 0);
        vk_engine_draw_mesh(vk, sc->m_ext_glass_tube, &pgl, 1);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0, 0.25f, 0)), 120.0f, -165.0f,
                       snapped ? "Fuse Melted Cleanly → Circuit Safe!" : (surge > 0.2f ? "Dangerous Surge Heating Wire!" : "Calibrated Thin Fuse Wire"),
                       snapped ? THEME_GREEN : (surge > 0.2f ? THEME_CORAL : THEME_GOLD), call_op);
    }
}

// ---------------------------------------------------------------------------
// Master 16:9 YouTube Frame Renderer (Routes Scenes 0..30 + Widescreen Cameras)
// ---------------------------------------------------------------------------
void yt_scene_render_frame(YtScene *ys, VkEngine *vk, YtHudCairo *hud, float t, uint8_t **out_rgba) {
    const YtBeatSpec *beats = yt_get_beats();
    int bidx = YT_COUNT - 1;
    for (int i = 0; i < YT_COUNT; i++) {
        if (t < beats[i].start_s + beats[i].dur_s || i == YT_COUNT - 1) {
            bidx = i;
            break;
        }
    }
    const YtBeatSpec *b = &beats[bidx];
    YtSceneId sid = b->id;
    float lt = clampf(t - b->start_s, 0.0f, b->dur_s);
    float u = ease_in_out_cubic(clampf(lt / b->dur_s, 0.0f, 1.0f));

    // Widescreen 16:9 Cameras (1920x1080, fov_y=38 deg -> generous horizontal breathing room!)
    Vec3 cam_pos = v3(0, 0.55f, 9.6f);
    Vec3 cam_look = v3(0, 0.0f, 0);

    switch (sid) {
        case YT_HOOK:          cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.45f, lerpf(10.6f, 9.8f, u)); break;
        case YT_ATOM:          cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.35f, lerpf(8.8f, 7.6f, u)); break;
        case YT_FREE_WIRE:     cam_pos = v3(lerpf(-0.4f, 0.4f, u), 0.40f, lerpf(9.6f, 8.6f, u)); break;
        case YT_COND_INSUL:    cam_pos = v3(0.0f, 0.45f, 10.6f); break;
        case YT_MARBLE_SNAIL:  cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.50f, lerpf(10.4f, 9.6f, u)); break;
        case YT_STATIC_LIGHT:  cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.25f, 10.2f); break;
        case YT_BATTERY:       cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.55f, lerpf(9.8f, 9.0f, u)); break;
        case YT_WATER_ANALOGY: cam_pos = v3(0.0f, 0.40f, 11.4f); break;
        case YT_VOLT_BULB:     cam_pos = v3(0.0f, 0.45f, 11.0f); break;
        case YT_BEN_FRANKLIN:  cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.55f, 9.6f); break;
        case YT_OHMS_LAW:      cam_pos = v3(0.0f, 0.50f, 10.8f); break;
        case YT_WATTS:         cam_pos = v3(0.0f, 0.40f, 10.6f); break;
        case YT_SWITCH:
        case YT_SERIES_QUIZ:
        case YT_PARALLEL_QUIZ:
        case YT_SHORT_CIRCUIT: cam_pos = v3(0.0f, 0.55f, 10.2f); break;
        case YT_FUSE:          cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.50f, 9.2f); break;
        case YT_OUTLET_GFCI:   cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.45f, 10.2f); break;
        case YT_CAPACITOR:     cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.50f, 9.8f); break;
        case YT_DIODE:         cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.50f, 10.2f); break;
        case YT_TRANSISTOR:    cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.55f, 10.2f); break;
        case YT_DC_VS_AC:      cam_pos = v3(0.0f, 0.45f, 10.8f); break;
        case YT_CHARGER_SCOPE: cam_pos = v3(0.0f, 0.40f, 11.0f); break;
        case YT_GENERATOR:     cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.50f, 10.0f); break;
        case YT_MOTOR:         cam_pos = v3(lerpf(-0.35f, 0.35f, u), 0.55f, 9.4f); break;
        case YT_WAR_CURRENTS:  cam_pos = v3(0.0f, 0.40f, 10.6f); break;
        case YT_TRANSFORMER:   cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.50f, 9.4f); break;
        case YT_THREE_PHASE:   cam_pos = v3(lerpf(-0.6f, 0.6f, u), 0.75f, 12.2f); break;
        case YT_BIRD_SAFETY:   cam_pos = v3(lerpf(-0.25f, 0.25f, u), 0.45f, 9.4f); break;
        case YT_SOLAR_PANEL:   cam_pos = v3(lerpf(-0.3f, 0.3f, u), 0.65f, 10.2f); break;
        case YT_RECAP_4:
        default:               cam_pos = v3(0.0f, 0.35f, 9.0f); break;
    }

    Vec3 cam_right, cam_up;
    Mat4 view = m4_look_at(cam_pos, cam_look, v3(0, 1, 0), &cam_right, &cam_up);
    Mat4 proj = m4_perspective_vk(38.0f * (PI_F / 180.0f), (float)vk->width / (float)vk->height, 0.1f, 100.0f);
    Mat4 vp = m4_mul(proj, view);

    Vec3 light_pos = v3(0, 0.8f, 1.5f);
    float light_int = 6.0f;
    if (sid <= YT_FUSE) yt_scenes_a_prepass(ys, sid, t, lt, b->dur_s, &light_pos, &light_int);
    else                yt_scenes_b_prepass(ys, sid, t, lt, b->dur_s, &light_pos, &light_int);

    FrameUBO ubo = {
        .viewProj = vp,
        .camPos = v4(cam_pos.x, cam_pos.y, cam_pos.z, 1.0f),
        .camRight = v4(cam_right.x, cam_right.y, cam_right.z, 0.0f),
        .camUp = v4(cam_up.x, cam_up.y, cam_up.z, 0.0f),
        .bulbLight = v4(light_pos.x, light_pos.y, light_pos.z, light_int),
    };
    vk_engine_begin_frame(vk, &ubo);

    YtHudState st;
    memset(&st, 0, sizeof(st));
    st.summary_local_t = -1.0f;
    st.lang_fr = g_yt_lang_fr;
    float total_dur = yt_get_total_duration();
    st.progress = clampf(t / total_dur, 0.0f, 1.0f);

    float dip_in  = 1.0f - smoothstepf(0.0f, 0.24f, lt);
    float dip_out = (sid == YT_RECAP_4) ? smoothstepf(b->dur_s - 0.8f, b->dur_s, lt)
                                        : smoothstepf(b->dur_s - 0.24f, b->dur_s, lt);
    st.transition_dim = fmaxf(dip_in, dip_out);

    float fade_in  = smoothstepf(0.0f, 0.50f, lt);
    float fade_out = (sid == YT_RECAP_4) ? (1.0f - smoothstepf(b->dur_s - 0.8f, b->dur_s, lt))
                                         : (1.0f - smoothstepf(b->dur_s - 0.42f, b->dur_s, lt));
    st.headline_markup = b->headline;
    st.head_opacity = fade_in * fade_out;
    st.head_slide_y = (1.0f - ease_out_cubic(fade_in)) * 16.0f;

    if (b->takeaway) {
        const YtCueTimes *cues = yt_get_cues();
        float sub_start = b->dur_s * 0.42f;
        if (sid == YT_SERIES_QUIZ)   sub_start = cues->series_reveal + 0.25f;
        if (sid == YT_PARALLEL_QUIZ) sub_start = cues->parallel_reveal + 0.25f;
        float sub_in = smoothstepf(sub_start, sub_start + 0.55f, lt);
        st.sub_pill_text = b->takeaway;
        st.sub_opacity = sub_in * fade_out;
        st.sub_slide_y = (1.0f - ease_out_cubic(sub_in)) * 12.0f;
    }

    if (sid <= YT_FUSE) yt_scenes_a_render(ys, vk, &st, vp, sid, t, lt, b->dur_s);
    else                yt_scenes_b_render(ys, vk, &st, vp, sid, t, lt, b->dur_s);

    if (g_yt_lang_fr) yt_translate_hud_fr(&st);

    uint8_t *rgba = vk_engine_end_frame_readback(vk);
    yt_hud_draw_and_composite(hud, rgba, &st);
    *out_rgba = rgba;
}
