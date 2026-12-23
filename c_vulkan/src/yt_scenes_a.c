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
    { YT_WAR_CURRENTS, 636.91f, 34.92f, "WAR OF THE CURRENTS: <span foreground=\"#fb7185\">P = I² × R</span>", "High voltage slashes current so power can cross hundreds of miles cleanly" },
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
    // Exact pill-width clamping happens in hud_16x9.c after measuring Pango text!
    c->label_x = clampf(ax + off_x, 40.0f, (float)W - 40.0f);
    c->label_y = clampf(ay + off_y, 130.0f, (float)H - 125.0f);
    c->label = label;
    c->theme = theme;
    c->opacity = opacity;
}

void yt_draw_contact_shadow(VkEngine *vk, const YtScene *ys, Mat4 parent, float x, float floor_y, float z, float radius, float alpha) {
    Vec3 wp = m4_mul_point(parent, v3(x, floor_y + 0.022f, z));
    PbrPush sh = sc_make_pbr(
        m4_mul(parent, m4_trs(v3(x, floor_y + 0.022f, z), v3(0, 0, 0), v3(radius, 1.0f, radius))),
        v4(0.008f, 0.012f, 0.026f, alpha),
        v4(wp.x, wp.y, wp.z, radius),
        0.95f, 0.0f, -3.0f, 1.0f
    );
    vk_engine_draw_mesh(vk, ys->m_shadow_quad, &sh, 1);
}

void yt_draw_led(VkEngine *vk, const ElectricityScene *sc, Mat4 m, float glow, Vec3 col_core, Vec3 col_halo) {
    // Sleek modern A19 LED Bulb: dark insulator tip + golden E27 screw base + tapered ceramic heatsink + frosted dome!
    PbrPush tip = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.76f, 0), v3(0, 0, 0), v3(0.14f, 0.08f, 0.14f))),
                              v4(0.10f, 0.12f, 0.16f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.25f, 0, 0);
    PbrPush base = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.60f, 0), v3(0, 0, 0), v3(0.24f, 0.28f, 0.24f))),
                               v4(0.86f, 0.70f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &tip, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &base, 0);
    for (int f = 0; f < 3; f++) {
        PbrPush thr = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.68f + (float)f * 0.08f, 0), v3(PI_F * 0.5f, 0, 0), v3(0.26f, 0.26f, 0.26f))),
                                  v4(0.92f, 0.76f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &thr, 0);
    }
    // Tapered matte-white ceramic thermal heatsink collar (smooth transition from base to frosted dome)
    PbrPush sink_lo = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.36f, 0), v3(0, 0, 0), v3(0.34f, 0.22f, 0.34f))),
                                  v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.36f, 0.22f, 0, 0);
    PbrPush sink_hi = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.18f, 0), v3(0, 0, 0), v3(0.43f, 0.16f, 0.43f))),
                                  v4(0.86f, 0.89f, 0.94f, 1.0f), v4(col_halo.x, col_halo.y, col_halo.z, glow * 0.12f), 0.32f, 0.12f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sink_lo, 0);
    vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sink_hi, 0);
    // Frosted polycarbonate A19 LED emitter dome (balanced emissive preserves 3D shading & rich color!)
    float on_f = clampf(glow, 0.0f, 1.0f);
    Vec3 dc = v3(lerpf(0.76f, col_core.x, on_f), lerpf(0.80f, col_core.y, on_f), lerpf(0.86f, col_core.z, on_f));
    PbrPush pd = sc_make_pbr(m4_mul(m, m4_trs(v3(0, 0.20f, 0), v3(0, 0, 0), v3(0.48f, 0.52f, 0.48f))),
                             v4(dc.x, dc.y, dc.z, 1.0f),
                             v4(col_halo.x, col_halo.y, col_halo.z, fminf(glow, 1.6f) * 1.15f), 0.44f, 0.02f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &pd, 0);

    if (glow > 0.02f) {
        Vec3 wp = m4_mul_point(m, v3(0, 0.22f, 0.15f));
        GlowPush g1 = { .centerAndSize = v4(wp.x, wp.y, wp.z, 1.10f + 0.48f * fminf(glow, 1.5f)),
                        .colorInner = v4(col_core.x, col_core.y, col_core.z, fminf(glow * 0.52f, 0.68f)),
                        .colorOuter = v4(col_halo.x, col_halo.y, col_halo.z, 0.0f) };
        vk_engine_draw_glow(vk, &g1);
    }
}

void yt_draw_snail(VkEngine *vk, const YtScene *ys, Mat4 m, float t) {
    const ElectricityScene *sc = &ys->base;
    float inch = sinf(t * 4.2f) * 0.04f;
    float sway = sinf(t * 3.1f) * 0.09f;

    // Soft matte sculpted snail foot + smooth organic mantle/neck facing +X
    PbrPush foot = sc_make_pbr(m4_mul(m, m4_trs(v3(-0.02f, 0.07f, 0), v3(0, 0, 0), v3(0.56f + inch, 0.10f, 0.18f))),
                               v4(0.84f, 0.76f, 0.56f, 1.0f), v4(0.25f, 0.20f, 0.10f, 0.06f), 0.78f, 0.0f, 0, 0);
    PbrPush tail = sc_make_pbr(m4_mul(m, m4_trs(v3(-0.48f, 0.06f, 0), v3(0, 0, 0.14f), v3(0.24f, 0.07f, 0.11f))),
                               v4(0.80f, 0.72f, 0.52f, 1.0f), v4(0.22f, 0.18f, 0.08f, 0.05f), 0.80f, 0.0f, 0, 0);
    PbrPush neck = sc_make_pbr(m4_mul(m, m4_trs(v3(0.32f, 0.14f + inch * 0.35f, 0), v3(0, 0, -0.45f), v3(0.20f, 0.15f, 0.14f))),
                               v4(0.86f, 0.78f, 0.58f, 1.0f), v4(0.25f, 0.20f, 0.10f, 0.06f), 0.76f, 0.0f, 0, 0);
    PbrPush head = sc_make_pbr(m4_mul(m, m4_trs(v3(0.45f, 0.22f + inch * 0.45f, 0), v3(0, 0, 0), v3(0.14f, 0.13f, 0.13f))),
                               v4(0.88f, 0.80f, 0.60f, 1.0f), v4(0.25f, 0.20f, 0.10f, 0.06f), 0.74f, 0.0f, 0, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &foot, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &tail, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &neck, 0);
    vk_engine_draw_mesh(vk, sc->m_sphere_hi, &head, 0);

    // True 3D logarithmic spiral shell with warm amber-terracotta sheen (now outward-shaded!)
    Mat4 sh_m = m4_mul(m, m4_trs(v3(-0.06f, 0.36f + inch * 0.3f, 0.0f), v3(0.12f, -0.18f, -0.25f + inch * 0.8f), v3(0.86f, 0.86f, 0.86f)));
    PbrPush shell = sc_make_pbr(sh_m, v4(0.82f, 0.48f, 0.22f, 1.0f), v4(0.45f, 0.22f, 0.06f, 0.12f), 0.48f, 0.08f, 0, 0);
    vk_engine_draw_mesh(vk, ys->m_snail_shell, &shell, 0);

    // Twin expressive bobbing eyestalk antennae with crisp obsidian eyes + lower feelers
    for (int s = -1; s <= 1; s += 2) {
        PbrPush ant = sc_make_pbr(m4_mul(m, m4_trs(v3(0.54f, 0.35f + inch * 0.45f, s * 0.065f),
                                                   v3(s * (0.24f + sway * 0.5f), 0, -0.42f + sway), v3(0.020f, 0.22f, 0.020f))),
                                  v4(0.88f, 0.80f, 0.60f, 1.0f), v4(0, 0, 0, 0), 0.74f, 0.0f, 0, 0);
        PbrPush eye = sc_make_pbr(m4_mul(m, m4_trs(v3(0.59f, 0.45f + inch * 0.45f, s * 0.095f), v3(0, 0, 0), v3(0.036f, 0.036f, 0.036f))),
                                  v4(0.02f, 0.03f, 0.05f, 1.0f), v4(0, 0, 0, 0), 0.14f, 0.05f, 0, 0);
        PbrPush feel = sc_make_pbr(m4_mul(m, m4_trs(v3(0.57f, 0.16f, s * 0.06f), v3(s * 0.35f, 0, -1.10f), v3(0.014f, 0.11f, 0.014f))),
                                   v4(0.84f, 0.76f, 0.56f, 1.0f), v4(0, 0, 0, 0), 0.76f, 0.0f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &ant, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &eye, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &feel, 0);
    }
}

void yt_draw_house(VkEngine *vk, const YtScene *ys, Mat4 m, float lit_glow) {
    const ElectricityScene *sc = &ys->base;
    // Foundation plinth
    PbrPush base = sc_make_pbr(m4_mul(m, m4_trs(v3(0, -0.52f, 0), v3(0, 0, 0), v3(1.24f, 0.14f, 1.18f))),
                               v4(0.22f, 0.26f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.82f, 0.08f, 0, 0);
    // Warm cream-slate beveled house walls (matte plaster!)
    PbrPush wall = sc_make_pbr(m4_mul(m, m4_trs(v3(0, 0.02f, 0), v3(0, 0, 0), v3(1.16f, 1.00f, 1.08f))),
                               v4(0.72f, 0.75f, 0.80f, 1.0f), v4(0.95f, 0.76f, 0.35f, 0.08f * lit_glow), 0.82f, 0.04f, 0, 0);
    // Overhanging pitched terracotta gable roof
    PbrPush roof = sc_make_pbr(m4_mul(m, m4_trs(v3(0, 0.80f, 0), v3(0, 0, 0), v3(1.0f, 1.0f, 1.0f))),
                               v4(0.68f, 0.24f, 0.20f, 1.0f), v4(0, 0, 0, 0), 0.78f, 0.05f, 0, 0);
    // Brick chimney on right roof slope
    PbrPush chim = sc_make_pbr(m4_mul(m, m4_trs(v3(0.32f, 0.96f, -0.18f), v3(0, 0, 0), v3(0.18f, 0.42f, 0.18f))),
                               v4(0.45f, 0.22f, 0.20f, 1.0f), v4(0, 0, 0, 0), 0.85f, 0.05f, 0, 0);
    vk_engine_draw_mesh(vk, ys->m_bevel_box, &base, 0);
    vk_engine_draw_mesh(vk, ys->m_bevel_box, &wall, 0);
    vk_engine_draw_mesh(vk, ys->m_gable_roof, &roof, 0);
    vk_engine_draw_mesh(vk, ys->m_bevel_box, &chim, 0);

    // Front wooden door with brass handle
    PbrPush door = sc_make_pbr(m4_mul(m, m4_trs(v3(-0.24f, -0.22f, 0.54f), v3(0, 0, 0), v3(0.28f, 0.48f, 0.05f))),
                               v4(0.36f, 0.22f, 0.14f, 1.0f), v4(0, 0, 0, 0), 0.65f, 0.08f, 0, 0);
    vk_engine_draw_mesh(vk, ys->m_bevel_box, &door, 0);

    // Two warm glowing windows with dark cross-mullions (front & side)
    const Vec3 wpos[2] = { v3(0.26f, -0.02f, 0.54f), v3(-0.24f, 0.26f, 0.54f) };
    const Vec3 wscl[2] = { v3(0.36f, 0.34f, 0.04f), v3(0.26f, 0.22f, 0.04f) };
    for (int i = 0; i < 2; i++) {
        PbrPush frm = sc_make_pbr(m4_mul(m, m4_trs(wpos[i], v3(0, 0, 0), v3(wscl[i].x + 0.06f, wscl[i].y + 0.06f, 0.04f))),
                                  v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.25f, 0, 0);
        PbrPush glw = sc_make_pbr(m4_mul(m, m4_trs(v3(wpos[i].x, wpos[i].y, wpos[i].z + 0.015f), v3(0, 0, 0), wscl[i])),
                                  v4(1.0f, 0.92f, 0.62f, 1.0f), v4(1.0f, 0.78f, 0.22f, 2.2f * lit_glow), 0.20f, 0.05f, 0, 0);
        PbrPush mv  = sc_make_pbr(m4_mul(m, m4_trs(v3(wpos[i].x, wpos[i].y, wpos[i].z + 0.036f), v3(0, 0, 0), v3(0.028f, wscl[i].y, 0.02f))),
                                  v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.25f, 0, 0);
        PbrPush mh  = sc_make_pbr(m4_mul(m, m4_trs(v3(wpos[i].x, wpos[i].y, wpos[i].z + 0.036f), v3(0, 0, 0), v3(wscl[i].x, 0.028f, 0.02f))),
                                  v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.25f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &frm, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &glw, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &mv, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &mh, 0);
    }
    if (lit_glow > 0.2f) {
        Vec3 gwp = m4_mul_point(m, v3(0.10f, 0.05f, 0.72f));
        GlowPush hg = { .centerAndSize = v4(gwp.x, gwp.y, gwp.z, 1.55f * lit_glow),
                        .colorInner = v4(1.0f, 0.88f, 0.45f, 0.38f * lit_glow),
                        .colorOuter = v4(1.0f, 0.58f, 0.12f, 0.0f) };
        vk_engine_draw_glow(vk, &hg);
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
    // 3 crossarms for 3-phase power + ceramic insulator discs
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
        // Smooth curved 'S' composed of 11 overlapping rounded beads along a true S-curve (never looks like a blocky '5'!)
        static const float sx[11] = {  0.14f,  0.04f, -0.09f, -0.16f, -0.13f,  0.00f,  0.13f,  0.16f,  0.09f, -0.04f, -0.14f };
        static const float sy[11] = {  0.22f,  0.26f,  0.24f,  0.15f,  0.05f,  0.00f, -0.05f, -0.15f, -0.24f, -0.26f, -0.22f };
        for (int i = 0; i < 10; i++) {
            float mx = 0.5f * (sx[i] + sx[i + 1]);
            float my = 0.5f * (sy[i] + sy[i + 1]);
            float dx = sx[i + 1] - sx[i], dy = sy[i + 1] - sy[i];
            float len = sqrtf(dx * dx + dy * dy) + 0.045f;
            float ang = atan2f(dy, dx);
            PbrPush seg = sc_make_pbr(m4_mul(parent, m4_trs(v3(mx, my, 0), v3(0, 0, ang), v3(len, 0.075f, 0.05f))),
                                      col, em, 0.2f, 0.1f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &seg, 0);
        }
    }
}

static Vec3 yt_hero_loop_eval(float u) {
    // Exact closed constant-speed electron loop: climbs cleanly up left bulb lead -> across glowing tungsten filament -> down right lead!
    static const Vec3 pts[20] = {
        {-1.72f, -1.04f, 0}, {-1.72f, -1.96f, 0}, {-1.25f, -2.06f, 0},
        { 0.95f, -2.06f, 0}, { 1.24f, -1.80f, 0}, { 1.24f, -0.92f, 0},
        { 1.20f,  0.15f, 0}, { 1.18f,  0.98f, 0}, { 1.45f,  1.19f, 0},
        { 1.72f,  0.98f, 0}, { 1.70f,  0.15f, 0}, { 1.72f, -0.92f, 0},
        { 2.32f, -0.96f, 0}, { 2.58f, -0.60f, 0}, { 2.58f,  1.52f, 0},
        { 2.25f,  1.96f, 0}, { 0.45f,  2.00f, 0}, {-1.35f,  2.00f, 0},
        {-1.72f,  1.68f, 0}, {-1.72f,  0.96f, 0},
    };
    return poly_eval_arclen(pts, 20, u, 0);
}

static Vec3 yt_ohm_loop2_eval(float u) {
    // True 2-battery series loop for YT_OHMS_LAW: leaves B2 (-) at x=-2.82 -> bulb -> returns to B1 (+) at x=-1.72!
    static const Vec3 pts[20] = {
        {-2.82f, -1.04f, 0}, {-2.82f, -1.96f, 0}, {-2.25f, -2.06f, 0},
        { 0.95f, -2.06f, 0}, { 1.24f, -1.80f, 0}, { 1.24f, -0.92f, 0},
        { 1.20f,  0.15f, 0}, { 1.18f,  0.98f, 0}, { 1.45f,  1.19f, 0},
        { 1.72f,  0.98f, 0}, { 1.70f,  0.15f, 0}, { 1.72f, -0.92f, 0},
        { 2.32f, -0.96f, 0}, { 2.58f, -0.60f, 0}, { 2.58f,  1.52f, 0},
        { 2.25f,  1.96f, 0}, { 0.45f,  2.00f, 0}, {-1.35f,  2.00f, 0},
        {-1.72f,  1.68f, 0}, {-1.72f,  0.96f, 0},
    };
    return poly_eval_arclen(pts, 20, u, 0);
}

static Vec3 eval_poly_loop(const Vec3 *pts, int count, float u) {
    return poly_eval_arclen(pts, count, u, 0);
}

// ---------------------------------------------------------------------------
// 16:9 YouTube Scene Initialization (Base Meshes + High-Craft Procedural Models!)
// ---------------------------------------------------------------------------
int yt_scene_init(YtScene *ys, VkEngine *vk) {
    memset(ys, 0, sizeof(*ys));
    if (scene_init(&ys->base, vk) != 0) return -1;

    MeshData m;
    // 1. Water Analogy Closed Glass Pipe Loop + Open-Top Pinchable Water Pipe + Dedicated Right Electric Circuit!
    const Vec3 wp[14] = {
        {-1.85f, -0.75f, 0}, {-1.85f, -1.45f, 0}, {-0.60f, -1.45f, 0}, {0.75f, -1.45f, 0},
        { 1.75f, -1.45f, 0}, { 1.75f, -0.35f, 0}, { 1.75f,  0.65f, 0}, {1.75f,  1.45f, 0},
        { 0.70f,  1.45f, 0}, {-0.15f,  1.45f, 0}, {-1.05f,  1.45f, 0}, {-1.85f, 1.45f, 0},
        {-1.85f,  0.55f, 0}, {-1.85f, -0.75f, 0},
    };
    memcpy(ys->water_loop_pts, wp, sizeof(wp));
    mesh_gen_tube_spline(&m, wp, 14, 96, 0.16f, 14, 1);
    ys->m_water_pipe_glass = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // Open-top water pipe stopping cleanly at coupling collars (x = -0.72 and x = +0.42) so the middle throat visibly pinches!
    const Vec3 wp_open[13] = {
        {-0.72f,  1.45f, 0}, {-1.45f,  1.45f, 0}, {-1.85f,  1.25f, 0}, {-1.85f,  0.20f, 0},
        {-1.85f, -1.15f, 0}, {-1.55f, -1.45f, 0}, { 0.00f, -1.45f, 0}, { 1.45f, -1.45f, 0},
        { 1.75f, -1.15f, 0}, { 1.75f,  0.20f, 0}, { 1.75f,  1.25f, 0}, { 1.35f,  1.45f, 0},
        { 0.42f,  1.45f, 0},
    };
    mesh_gen_tube_spline(&m, wp_open, 13, 96, 0.16f, 14, 0);
    ys->m_water_pipe_open = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_cylinder(&m, 1.0f, 1.0f, 1.0f, 20, 1, 0.0f, 2.0f * PI_F);
    ys->m_cyl_open = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // Dedicated right-side electric circuit wires connecting cleanly to bulb brass socket at (1.75, 0.08, scale 0.68)!
    const Vec3 wel[5] = {
        {-1.85f, -0.82f, 0}, {-1.85f, -1.45f, 0}, {0.00f, -1.45f, 0}, {1.58f, -1.45f, 0}, {1.58f, -0.68f, 0}
    };
    const Vec3 weu[7] = {
        { 1.92f, -0.68f, 0}, { 2.38f, -0.62f, 0}, { 2.46f,  0.45f, 0},
        { 2.38f,  1.45f, 0}, { 0.00f,  1.45f, 0}, {-1.85f,  1.45f, 0}, {-1.85f,  0.82f, 0}
    };
    mesh_gen_tube_spline(&m, wel, 5, 44, 0.115f, 12, 0); ys->m_water_elec_low = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, weu, 7, 64, 0.115f, 12, 0); ys->m_water_elec_up  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 wep[17] = {
        {-1.85f, -0.82f, 0}, {-1.85f, -1.45f, 0}, { 1.58f, -1.45f, 0}, { 1.58f, -0.68f, 0},
        { 1.54f,  0.15f, 0}, { 1.53f,  0.71f, 0}, { 1.75f,  0.87f, 0}, { 1.97f,  0.71f, 0},
        { 1.96f,  0.15f, 0}, { 1.92f, -0.68f, 0}, { 2.38f, -0.62f, 0}, { 2.46f,  0.45f, 0},
        { 2.38f,  1.45f, 0}, {-0.15f,  1.45f, 0}, {-1.85f,  1.45f, 0}, {-1.85f,  0.82f, 0},
        {-1.85f, -0.82f, 0},
    };
    memcpy(ys->water_elec_pts, wep, sizeof(wep));

    // 2. Sculpted Organic Storm Cloud (Marching Tetrahedra) + Dual Forked Fractal Lightning Trees!
    mesh_gen_storm_cloud(&m);
    ys->m_storm_cloud = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_lightning_tree(&m, 0);
    ys->m_lightning_bolt = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_lightning_tree(&m, 1);
    ys->m_lightning_branch = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 3. Studio Beveled Enclosure, 3D Spiral Snail Shell, Curved Stator Shoes, Airfoil Blades, Gable Roof, Sculpted Bird!
    mesh_gen_beveled_box(&m, 1.0f, 1.0f, 1.0f, 0.085f);
    ys->m_bevel_box = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_spiral_shell(&m, 2.75f, 96, 16);
    ys->m_snail_shell = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_curved_arc_box(&m, 1.48f, 2.18f, 1.15f, 2.25f, 4.03f, 22);
    ys->m_stator_arc_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_curved_arc_box(&m, 1.48f, 2.18f, 1.15f, -0.89f, 0.89f, 22);
    ys->m_stator_arc_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_tapered_blade(&m, 1.02f, 0.28f, 0.15f, 0.052f);
    ys->m_blade_fan = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_tapered_blade(&m, 1.44f, 0.18f, 0.045f, 0.048f);
    ys->m_blade_wind = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_gable_roof(&m, 1.38f, 1.32f, 0.62f);
    ys->m_gable_roof = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_bird_body(&m);
    ys->m_bird_body = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_bird_chest(&m);
    ys->m_bird_chest = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_bird_wing(&m);
    ys->m_bird_wing = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    mesh_gen_bird_beak(&m);
    ys->m_bird_beak = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 3b. Zero-Gap Aligned Hero Circuit Wires (Battery at x=-1.72,y=0 & Bulb at x=+1.45,y=+0.15)
    const Vec3 yt_low[7] = {
        {-1.72f, -1.04f, 0}, {-1.72f, -1.96f, 0}, {-1.25f, -2.06f, 0},
        {-0.10f, -2.06f, 0}, { 0.95f, -2.06f, 0}, { 1.24f, -1.80f, 0}, { 1.24f, -0.92f, 0},
    };
    mesh_gen_tube_spline(&m, yt_low, 7, 68, 0.125f, 16, 0);
    ys->m_yt_circ_low = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 yt_up[9] = {
        { 1.72f, -0.92f, 0}, { 2.32f, -0.96f, 0}, { 2.58f, -0.60f, 0},
        { 2.58f,  1.52f, 0}, { 2.25f,  1.96f, 0}, { 0.45f,  2.00f, 0},
        {-1.35f,  2.00f, 0}, {-1.72f,  1.76f, 0}, {-1.72f,  0.96f, 0},
    };
    mesh_gen_tube_spline(&m, yt_up, 9, 80, 0.125f, 16, 0);
    ys->m_yt_circ_up = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // Real physical open-air-gap top rails for YT_SWITCH (binding posts at x=-0.68 and x=+0.64!)
    const Vec3 sw_ul[4] = {
        {-1.72f, 0.96f, 0}, {-1.72f, 1.82f, 0}, {-1.32f, 2.00f, 0}, {-0.68f, 2.00f, 0},
    };
    mesh_gen_tube_spline(&m, sw_ul, 4, 36, 0.125f, 14, 0);
    ys->m_yt_sw_up_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 sw_ur[6] = {
        { 0.64f,  2.00f, 0}, { 2.22f,  1.96f, 0}, { 2.58f,  1.52f, 0},
        { 2.58f, -0.60f, 0}, { 2.32f, -0.96f, 0}, { 1.72f, -0.92f, 0},
    };
    mesh_gen_tube_spline(&m, sw_ur, 6, 56, 0.125f, 14, 0);
    ys->m_yt_sw_up_r = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // Closed copper return loop for YT_DIODE (connects Battery + & - cleanly through Diode & LED!)
    const Vec3 dl_pts[8] = {
        {-3.15f,  1.02f, 0}, {-3.15f,  1.42f, 0}, {-2.45f,  1.42f, 0}, {-2.05f,  0.05f, 0},
        { 2.85f, -0.58f, 0}, { 2.85f, -1.48f, 0}, {-3.15f, -1.48f, 0}, {-3.15f, -1.02f, 0},
    };
    // We'll build two separate halves (top-left feed + bottom return) so the diode stays cleanly in the middle!
    mesh_gen_tube_spline(&m, dl_pts + 4, 4, 48, 0.085f, 12, 0);
    ys->m_yt_diode_loop = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 4. Fine Multi-Turn Generator Solenoid Coil + Non-Clipping Bulb Base Leads!
    for (int i = 0; i < 96; i++) {
        float u = (float)i / 95.0f;
        float th = u * 8.0f * 2.0f * PI_F;
        ys->gen_fine_pts[i] = v3(lerpf(-1.55f, 1.55f, u), 1.18f * cosf(th), 1.18f * sinf(th));
    }
    mesh_gen_tube_spline(&m, ys->gen_fine_pts, 96, 220, 0.068f, 10, 0);
    ys->m_gen_coil_fine = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // Leads cleanly connecting coil ends (-1.35 + -1.55 = -2.90 and -1.35 + 1.55 = +0.20) to bulb brass socket at (+2.45, -0.78)!
    const Vec3 gl_top[5] = {
        { 0.20f,  1.18f, 0.00f}, { 0.85f,  1.18f, -0.35f}, { 1.35f,  0.15f, -0.35f},
        { 1.75f, -0.72f, -0.10f}, { 2.32f, -0.72f,  0.00f}
    };
    mesh_gen_tube_spline(&m, gl_top, 5, 44, 0.052f, 10, 0);
    ys->m_gen_lead_top = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    const Vec3 gl_bot[5] = {
        {-2.90f,  1.18f, 0.00f}, {-3.25f,  0.20f, -0.25f}, {-2.80f, -1.58f, -0.15f},
        { 0.80f, -1.58f,  0.00f}, { 2.45f, -0.95f,  0.00f}
    };
    mesh_gen_tube_spline(&m, gl_bot, 5, 56, 0.052f, 10, 0);
    ys->m_gen_lead_bot = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 5. Tight Glowing Nichrome Space Heater Coil (fits cleanly inside beveled heater reflector!)
    Vec3 hc[90];
    for (int i = 0; i < 90; i++) {
        float u = (float)i / 89.0f;
        float th = u * 11.0f * 2.0f * PI_F;
        hc[i] = v3(lerpf(-1.28f, 1.28f, u), 0.24f * cosf(th), 0.22f * sinf(th));
    }
    mesh_gen_tube_spline(&m, hc, 90, 180, 0.044f, 10, 0);
    ys->m_heater_coil_fine = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 6. Contact Shadow Quad
    mesh_gen_plane(&m, 2.0f, 2.0f);
    ys->m_shadow_quad = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 7. GFCI / RCD Magnetic Toroidal Sense Ring
    mesh_gen_torus(&m, 0.85f, 0.20f, 48, 16);
    ys->m_gfci_toroid = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 8. War of the Currents Transmission Cable
    mesh_gen_cylinder(&m, 0.14f, 0.14f, 4.4f, 24, 0, 0.0f, 2.0f * PI_F);
    ys->m_war_wire_l = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 9. Solar Panel External DC Wire Loop (exits underside rear junction box cleanly — never pierces front glass!)
    const Vec3 sw[8] = {
        {-1.82f, -0.58f, -0.34f}, {-1.82f, -1.68f, -0.10f}, {0.0f, -1.68f, 0.0f}, {1.85f, -1.68f, 0.0f},
        { 1.85f, -0.58f,  0.00f}, { 1.85f,  0.22f, -0.22f}, {0.35f, -0.22f, -0.44f}, {-1.35f, -0.62f, -0.46f}
    };
    memcpy(ys->solar_loop_pts, sw, sizeof(sw));
    mesh_gen_tube_spline(&m, sw, 8, 60, 0.068f, 12, 0);
    ys->m_solar_wire = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 10. True Electrical Capacitor Topology with REAL Open-Air Switch Gaps & Common Bottom Ground Rail!
    //     Left Plate (+, x=-0.42) connects at TOP via Switch 1 (to Battery +) or Switch 2 (to LED collar).
    //     Right Plate (-, x=+0.42) connects at BOTTOM to common ground rail (Battery - <-> Right Plate <-> LED tip).
    const Vec3 cap_tl1[3] = { {-2.15f, 0.90f, 0}, {-2.15f, 1.82f, 0}, {-1.62f, 1.82f, 0} };
    const Vec3 cap_tl2[3] = { {-0.96f, 1.82f, 0}, {-0.42f, 1.82f, 0}, {-0.42f, 1.04f, 0} };
    const Vec3 cap_tr1[2] = { {-0.42f, 1.82f, 0}, { 0.86f, 1.82f, 0} };
    const Vec3 cap_tr2[4] = { { 1.52f, 1.82f, 0}, { 2.56f, 1.82f, 0}, { 2.56f, -0.62f, 0}, { 2.28f, -0.62f, 0} };
    const Vec3 cap_bl[4]  = { {-2.15f, -0.88f, 0}, {-2.15f, -1.78f, 0}, { 0.42f, -1.78f, 0}, { 0.42f, -1.04f, 0} };
    const Vec3 cap_br[3]  = { { 0.42f, -1.78f, 0}, { 2.05f, -1.78f, 0}, { 2.05f, -0.86f, 0} };
    mesh_gen_tube_spline(&m, cap_tl1, 3, 28, 0.088f, 12, 0); ys->m_yt_cap_tl1 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, cap_tl2, 3, 28, 0.088f, 12, 0); ys->m_yt_cap_tl2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, cap_tr1, 2, 20, 0.088f, 12, 0); ys->m_yt_cap_tr1 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, cap_tr2, 4, 44, 0.088f, 12, 0); ys->m_yt_cap_tr2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, cap_bl,  4, 44, 0.088f, 12, 0); ys->m_yt_cap_bl  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_gen_tube_spline(&m, cap_br,  3, 32, 0.088f, 12, 0); ys->m_yt_cap_br  = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 10b. True 2-Battery Series Bottom Wire for YT_OHMS_LAW (connects Battery 2 - at x=-2.82 cleanly to Bulb base!)
    const Vec3 ohm_low2[7] = {
        {-2.82f, -1.04f, 0}, {-2.82f, -1.96f, 0}, {-2.25f, -2.06f, 0},
        {-0.40f, -2.06f, 0}, { 0.95f, -2.06f, 0}, { 1.24f, -1.80f, 0}, { 1.24f, -0.92f, 0},
    };
    mesh_gen_tube_spline(&m, ohm_low2, 7, 72, 0.125f, 16, 0);
    ys->m_ohm_low_2 = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    // 11. Sagging Catenary 3-Phase High-Voltage Lines (Wind Turbine -> Pylon 1 -> Pylon 2 -> Neighborhood Transformer!)
    const float ph_y[3] = { 1.12f, 0.72f, 0.72f };
    const float ph_z[3] = { 0.00f, 0.45f, -0.45f };
    for (int p = 0; p < 3; p++) {
        float y = ph_y[p], z = ph_z[p];
        const Vec3 cat[7] = {
            {-3.35f, y + 0.14f, z * 0.45f},
            {-2.25f, y - 0.18f, z * 0.85f},
            {-1.15f, y,         z},
            {-0.05f, y - 0.24f, z},
            { 1.05f, y,         z},
            { 1.62f, y - 0.48f, z * 0.55f},
            { 2.08f, -0.48f,    z * 0.36f},
        };
        mesh_gen_tube_spline(&m, cat, 7, 72, 0.040f, 10, 0);
        ys->m_yt_3ph_line[p] = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    }

    // 12. High-Resolution Precision-Fitted Transformer Coils (centered on iron limbs x = +-1.55, strictly inside y = +-1.09!)
    {
        Vec3 pri_pts[161];
        for (int i = 0; i <= 160; i++) {
            float u = (float)i / 160.0f;
            float y = lerpf(-0.84f, 0.84f, u);
            float ang = PI_F + u * 4.0f * 2.0f * PI_F;
            pri_pts[i] = v3(-1.55f + cosf(ang) * 0.54f, y, sinf(ang) * 0.54f);
        }
        mesh_gen_tube_spline(&m, pri_pts, 161, 200, 0.068f, 12, 0);
        ys->m_tr_pri_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

        Vec3 sec_pts[289];
        for (int i = 0; i <= 288; i++) {
            float u = (float)i / 288.0f;
            float y = lerpf(-0.90f, 0.90f, u);
            float ang = u * 12.0f * 2.0f * PI_F;
            sec_pts[i] = v3(1.55f + cosf(ang) * 0.52f, y, sinf(ang) * 0.52f);
        }
        mesh_gen_tube_spline(&m, sec_pts, 289, 360, 0.042f, 10, 0);
        ys->m_tr_sec_coil = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Prepass Dynamic Lights — Acts 1, 2, & Early Act 3 (Scenes 0..16)
// ---------------------------------------------------------------------------
void yt_scenes_a_prepass(YtScene *ys, YtSceneId sid, float t, float lt, float dur, Vec3 *lpos, float *lint) {
    (void)ys;
    (void)dur;
    *lpos = v3(0.0f, 0.8f, 1.5f);
    *lint = 6.0f;
    const YtCueTimes *cues = yt_get_cues();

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
            float fl = 0.0f;
            if (lt >= cues->static_strike) {
                float strike = fmodf(lt - cues->static_strike, 3.2f);
                float p1 = (strike < 0.85f) ? (0.60f + 0.40f * sinf(strike * 52.0f)) * expf(-strike * 2.8f) : 0.0f;
                float p2 = (strike > 0.95f && strike < 1.35f) ? 0.85f * expf(-(strike - 0.95f) * 5.2f) : 0.0f;
                fl = fmaxf(p1, p2);
            }
            *lpos = v3(0.0f, -0.15f, 0.85f);
            *lint = 3.5f + fl * 42.0f;
            break;
        }
        case YT_BATTERY: {
            float br = cues->batt_recharge;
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
            *lint = 12.0f + 12.0f * smoothstepf(cues->volt_stack, cues->volt_stack + 2.5f, lt);
            break;
        case YT_BEN_FRANKLIN:
            *lpos = v3(1.5f, 0.8f, 0.6f);
            *lint = 16.0f;
            break;
        case YT_OHMS_LAW: {
            float br = (lt < cues->ohm_2v) ? 0.60f : (lt < cues->ohm_2r ? 1.20f : 0.62f);
            *lpos = v3(-1.4f, 0.6f, 0.6f);
            *lint = br * 18.0f;
            break;
        }
        case YT_WATTS:
            *lpos = v3(2.8f, 0.2f, 1.0f);
            *lint = 20.0f * (0.92f + 0.08f * sinf(t * 7.5f));
            break;
        case YT_SWITCH: {
            float cl = (lt < cues->switch_open + 0.4f || lt > cues->switch_close + 0.2f) ? 1.0f : 0.0f;
            *lpos = v3(1.5f, 0.7f, 0.6f);
            *lint = cl * 17.0f;
            break;
        }
        case YT_SERIES_QUIZ: {
            float sr = cues->series_reveal;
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
            *lint = 10.0f + smoothstepf(cues->short_drop + 1.0f, cues->short_drop + 8.0f, lt) * 18.0f;
            break;
        case YT_FUSE: {
            float snap_t = cues->fuse_snap;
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
        yt_draw_contact_shadow(vk, ys, gm, -3.55f, -2.0f, 0.0f, 1.05f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  3.15f, -2.0f, 0.0f, 1.35f, 0.45f);

        float snap = smoothstepf(0.95f, 1.45f, lt);
        // Long horizontal transparent copper wire spanning across 16:9 frame
        PbrPush wcore = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.35f, 0.0f, 0), v3(0, 0, PI_F * 0.5f), v3(0.24f, 6.2f, 0.24f))),
                                    v4(0.84f, 0.46f, 0.24f, 0.32f), v4(0.25f, 0.12f, 0.04f, 0.30f), 0.20f, 0.65f, 0, 0);
        // Left Beveled Studio Toggle Switch Enclosure + Chrome Collar + Tapered Toggle Lever!
        PbrPush swb = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.55f, -0.15f, 0), v3(0, 0, 0), v3(0.96f, 1.04f, 0.72f))),
                                  v4(0.14f, 0.18f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.62f, 0, 0);
        PbrPush sw_nut = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.55f, 0.40f, 0), v3(0, 0, 0), v3(0.24f, 0.12f, 0.24f))),
                                     v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
        PbrPush sw_led = sc_make_pbr(m4_mul(gm, m4_trs(v3(-3.55f, -0.12f, 0.37f), v3(0, 0, 0), v3(0.10f, 0.10f, 0.05f))),
                                     v4(0.24f, 0.95f, 0.52f, 1.0f), v4(0.22f, 0.95f, 0.50f, 0.25f + snap * 2.4f), 0.18f, 0.10f, 0, 0);
        float lever_ang = lerpf(0.55f, -0.42f, smoothstepf(0.55f, 0.95f, lt));
        Mat4 lvm = m4_mul(gm, m4_trs(v3(-3.55f, 0.44f, 0), v3(0, 0, lever_ang), v3(1, 1, 1)));
        PbrPush swl = sc_make_pbr(m4_mul(lvm, m4_trs(v3(0, 0.32f, 0), v3(0, 0, 0), v3(0.068f, 0.64f, 0.068f))),
                                  v4(0.84f, 0.88f, 0.92f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
        PbrPush sw_tip = sc_make_pbr(m4_mul(lvm, m4_trs(v3(0, 0.66f, 0), v3(0, 0, 0), v3(0.13f, 0.13f, 0.13f))),
                                     v4(0.96f, 0.72f, 0.18f, 1.0f), v4(0.96f, 0.64f, 0.10f, 0.4f + snap * 0.9f), 0.22f, 0.45f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &swb, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sw_nut, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &sw_led, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &swl, 0);
        vk_engine_draw_mesh(vk, sc->m_sphere_hi, &sw_tip, 0);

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
        // Subtle filament electrons climbing inside the glowing bulb right after switch flips ON!
        if (snap > 0.05f) {
            static const Vec3 hfil[5] = {
                {2.82f, -0.35f, 0}, {2.78f, 1.05f, 0}, {3.15f, 1.32f, 0}, {3.52f, 1.05f, 0}, {3.48f, -0.35f, 0}
            };
            for (int f = 0; f < 4; f++) {
                float fu = fmodf((float)f / 4.0f + lt * 0.22f, 1.0f);
                Vec3 fp = poly_eval_arclen(hfil, 5, fu, 0);
                sc_draw_electron_colored(vk, sc, gm, fp, 0.72f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.72f, 0.16f), snap * 0.85f);
            }
        }
        // Electric-field shockwave flash + 3D golden pulse ring racing left -> right right after switch flips!
        if (lt > 0.95f && lt < 2.2f) {
            float wx = lerpf(-3.2f, 3.0f, clampf((lt - 0.95f) / 0.38f, 0.0f, 1.0f));
            float wa = 1.0f - smoothstepf(1.22f, 1.80f, lt);
            PbrPush sring = sc_make_pbr(m4_mul(gm, m4_trs(v3(wx, 0, 0), v3(0, PI_F * 0.5f, 0), v3(0.56f, 0.56f, 0.56f))),
                                        v4(1.0f, 0.90f, 0.42f, wa * 0.95f), v4(1.0f, 0.82f, 0.22f, wa * 3.8f), 0.2f, 0.2f, 0, 1.0f);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &sring, 1);
            Vec3 wp = m4_mul_point(gm, v3(wx, 0, 0));
            GlowPush wg = { .centerAndSize = v4(wp.x, wp.y, wp.z, 1.85f), .colorInner = v4(1, 0.95f, 0.65f, wa), .colorOuter = v4(0.22f, 0.74f, 0.97f, 0) };
            vk_engine_draw_glow(vk, &wg);
        }

        // Cute 3D Garden Snail actually OUTRACING the tagged electron below the wire!
        float snail_t = yt_get_cues()->hook_snail;
        float snail_op = smoothstepf(snail_t, snail_t + 1.0f, lt);
        if (snail_op > 0.01f) {
            float sx = lerpf(-1.2f, 0.85f, clampf((lt - snail_t) / 8.0f, 0.0f, 1.0f));
            yt_draw_contact_shadow(vk, ys, gm, sx, -2.0f, 0.25f, 0.72f * snail_op, 0.42f * snail_op);
            Mat4 sm = m4_mul(gm, m4_trs(v3(sx, -1.25f, 0.25f), v3(0, 0, 0), v3(1.15f * snail_op, 1.15f * snail_op, 1.15f * snail_op)));
            yt_draw_snail(vk, ys, sm, t);
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(sx + 0.1f, -0.95f, 0.25f)), 240.0f, 95.0f,
                           "Garden Snail (~1 mm/s) — FASTER than an Electron!", THEME_GOLD, snail_op * fade_out);
        }

        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &wcore, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, snap * 1.15f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.55f, 0.85f, 0)), 140.0f, -135.0f, "Switch Flips ON", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.15f, 1.25f, 0)), -160.0f, -125.0f, "Instant Light!", THEME_GREEN, smoothstepf(1.2f, 1.8f, lt) * fade_out);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, tagged_pos), -40.0f, -165.0f, "1 Electron: ~0.1 mm/s", THEME_CYAN, smoothstepf(snail_t - 0.8f, snail_t, lt) * fade_out);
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
                if (ei == 5) tracked_e = m4_mul_point(shell_m, lp);
                ei++;
            }
        }
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(atom_m, v3(0, 0, 0)), -380.0f, -135.0f, "Nucleus (Protons + & Neutrons)", THEME_CORAL, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, tracked_e, 340.0f, -95.0f, "Orbiting Electron (−)", THEME_CYAN, call_op);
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
        yt_draw_contact_shadow(vk, ys, gm, -2.75f, -2.1f, 0.0f, 2.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  2.75f, -2.1f, 0.0f, 2.25f, 0.45f);

        // Left: Copper Cylinder Cutaway with metallic copper end flanges + streaming cyan electrons + glowing flow arrows!
        Mat4 lm = m4_mul(gm, m4_translate(v3(-2.75f, 0.0f, 0)));
        for (int s = -1; s <= 1; s += 2) {
            PbrPush fl = sc_make_pbr(m4_mul(lm, m4_trs(v3(s * 1.90f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.06f, 1.06f, 1.06f))),
                                     v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &fl, 0);
        }
        PbrPush lcore = sc_make_pbr(m4_mul(lm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1.05f, 3.8f, 1.05f))),
                                    v4(0.84f, 0.45f, 0.22f, 0.26f), v4(0.25f, 0.12f, 0.04f, 0.25f), 0.22f, 0.72f, 0, 0);
        for (int ix = -2; ix <= 2; ix++) {
            for (int iy = -1; iy <= 1; iy += 2) {
                PbrPush ion = sc_make_pbr(m4_mul(lm, m4_trs(v3(ix * 0.72f, iy * 0.44f, 0), v3(0, 0, 0), v3(0.20f, 0.20f, 0.20f))),
                                          v4(0.92f, 0.55f, 0.28f, 1.0f), v4(0.50f, 0.22f, 0.06f, 0.25f), 0.25f, 0.82f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &ion, 0);
            }
        }
        // Subtle cyan flow chevrons below copper tube emphasizing unrestricted free-electron drift ->
        for (int a = 0; a < 3; a++) {
            float ax = lerpf(-1.25f, 1.25f, fmodf((float)a / 3.0f + lt * 0.45f, 1.0f));
            PbrPush sh = sc_make_pbr(m4_mul(lm, m4_trs(v3(ax - 0.14f, -1.34f, 0), v3(0, 0, PI_F * 0.5f), v3(0.025f, 0.34f, 0.025f))),
                                     v4(0.24f, 0.82f, 1.0f, 1.0f), v4(0.20f, 0.78f, 1.0f, 1.6f), 0.2f, 0.1f, 0, 0);
            PbrPush hd = sc_make_pbr(m4_mul(lm, m4_trs(v3(ax + 0.08f, -1.34f, 0), v3(0, 0, -PI_F * 0.5f), v3(0.42f, 0.48f, 0.42f))),
                                     v4(0.24f, 0.82f, 1.0f, 1.0f), v4(0.20f, 0.78f, 1.0f, 1.8f), 0.2f, 0.1f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &sh, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &hd, 0);
        }
        for (int i = 0; i < 16; i++) {
            float x = -1.75f + fmodf((float)i * 0.42f + lt * 1.15f, 3.50f);
            float y = sinf(i * 1.9f + lt * 1.8f) * 0.52f;
            float z = cosf(i * 2.3f) * 0.35f;
            sc_draw_electron(vk, sc, lm, v3(x, y, z), 0.98f, 0.95f);
        }
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lcore, 1);

        // Right: Dark Rubber Insulator with matte polymer end collars + tightly bound crimson orbital lock rings!
        Mat4 rm = m4_mul(gm, m4_translate(v3(2.75f, 0.0f, 0)));
        for (int s = -1; s <= 1; s += 2) {
            PbrPush fl = sc_make_pbr(m4_mul(rm, m4_trs(v3(s * 1.90f, 0, 0), v3(0, PI_F * 0.5f, 0), v3(1.06f, 1.06f, 1.06f))),
                                     v4(0.28f, 0.20f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.76f, 0.06f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_torus_ring, &fl, 0);
        }
        PbrPush rcore = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, 0), v3(0, 0, PI_F * 0.5f), v3(1.05f, 3.8f, 1.05f))),
                                    v4(0.22f, 0.14f, 0.20f, 0.42f), v4(0.18f, 0.04f, 0.08f, 0.18f), 0.65f, 0.05f, 0, 0);
        for (int ix = -2; ix <= 2; ix++) {
            for (int iy = -1; iy <= 1; iy += 2) {
                Vec3 a = v3(ix * 0.72f, iy * 0.44f, 0);
                PbrPush atom = sc_make_pbr(m4_mul(rm, m4_trs(a, v3(0, 0, 0), v3(0.22f, 0.22f, 0.22f))),
                                           v4(0.45f, 0.52f, 0.62f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.20f, 0, 0);
                // Glowing crimson orbital tether ring showing electrons are tightly locked to each atom!
                PbrPush lock = sc_make_pbr(m4_mul(rm, m4_trs(a, v3(0, 0, 0), v3(0.30f, 0.30f, 0.30f))),
                                           v4(0.98f, 0.32f, 0.42f, 0.82f), v4(0.98f, 0.24f, 0.36f, 1.25f), 0.30f, 0.15f, 0, 1.0f);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &atom, 0);
                vk_engine_draw_mesh(vk, sc->m_torus_ring, &lock, 1);
                float ang = lt * 3.8f + ix * 1.4f + iy;
                Vec3 ep = v3_add(a, v3(cosf(ang) * 0.29f, sinf(ang) * 0.29f, 0.05f));
                sc_draw_electron_colored(vk, sc, rm, ep, 0.72f, v3(1.0f, 0.72f, 0.78f), v3(0.98f, 0.28f, 0.42f), 0.80f);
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

        float pist_x = -3.22f + push_in * 0.42f;
        // Machined brass piston plunger head + chrome push rod + ergonomic crimson T-handle!
        PbrPush p_head = sc_make_pbr(m4_mul(gm, m4_trs(v3(pist_x + 0.16f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.32f, 0.24f, 0.32f))),
                                     v4(0.92f, 0.68f, 0.20f, 1.0f), v4(0.95f, 0.62f, 0.10f, 0.22f + 0.65f * push_in), 0.22f, 0.90f, 0, 0);
        PbrPush p_rod  = sc_make_pbr(m4_mul(gm, m4_trs(v3(pist_x - 0.36f, 0, 0), v3(0, 0, PI_F * 0.5f), v3(0.085f, 0.95f, 0.085f))),
                                     v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
        PbrPush p_grip = sc_make_pbr(m4_mul(gm, m4_trs(v3(pist_x - 0.86f, 0, 0), v3(0, 0, 0), v3(0.18f, 0.72f, 0.24f))),
                                     v4(0.84f, 0.22f, 0.26f, 1.0f), v4(0.90f, 0.20f, 0.22f, 0.18f + 0.35f * push_in), 0.38f, 0.12f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &p_head, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &p_rod, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &p_grip, 0);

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
        yt_draw_contact_shadow(vk, ys, gm, sx, -2.05f, 0.25f, 0.78f, 0.45f);
        yt_draw_snail(vk, ys, m4_mul(gm, m4_trs(v3(sx, -1.28f, 0.25f), v3(0, 0, 0), v3(1.12f, 1.12f, 1.12f))), t);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-3.35f, 0.42f, 0)), 40.0f, -155.0f, "Push 1 In", THEME_GOLD, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(3.25f, 1.10f, 0)), -40.0f, -150.0f, "Electric Field (~2/3 c)", THEME_GREEN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, tracked, 40.0f, -185.0f, "1 Electron: ~0.1 mm/s", THEME_CYAN, call_op);
    }

    // -----------------------------------------------------------------------
    // 5. YT_STATIC_LIGHT: Volumetric Cumulonimbus Storm Cloud + Forked Lightning!
    // -----------------------------------------------------------------------
    else if (sid == YT_STATIC_LIGHT) {
        Mat4 gm = m4_trs(v3(0, 0.02f, 0), v3(0.05f, lerpf(-0.08f, 0.08f, u), 0), v3(1, 1, 1));

        // Audio-locked double-pulse crackling lightning strike timing (strikes right on "blinding flash of lightning" / "éclair aveuglant"!)
        float strike_t = yt_get_cues()->static_strike;
        float strike_cyc = (lt >= strike_t) ? fmodf(lt - strike_t, 3.2f) : -1.0f;
        float p1 = (strike_cyc >= 0.0f && strike_cyc < 0.85f)
                 ? (0.60f + 0.40f * sinf(strike_cyc * 52.0f)) * expf(-strike_cyc * 2.8f) : 0.0f;
        float p2 = (strike_cyc > 0.95f && strike_cyc < 1.35f)
                 ? 0.85f * expf(-(strike_cyc - 0.95f) * 5.2f) : 0.0f;
        float flash = fmaxf(p1, p2);
        // Subtle rumble glow inside cloud belly building up before breakdown
        float charge_glow = smoothstepf(3.0f, strike_t - 1.5f, lt) * (0.16f + 0.08f * sinf(t * 2.6f));

        // Seamless horizon-faded night terrain ground plane + subtle metallic lightning rod target
        Mat4 fl_m = m4_mul(gm, m4_translate(v3(0.0f, -2.30f, 0.0f)));
        PbrPush gnd = sc_make_pbr(fl_m, v4(0.045f + flash * 0.04f, 0.068f + flash * 0.06f, 0.125f + flash * 0.09f, 1.0f),
                                  v4(0.28f, 0.56f, 0.96f, flash * 0.30f), 0.88f, 0.06f, -2.0f, 0.0f);
        vk_engine_draw_mesh(vk, sc->m_plane, &gnd, 0);

        // Sleek dark metallic lightning rod target on strike point (corona tip glows as breakdown approaches!)
        float corona = smoothstepf(strike_t - 3.2f, strike_t, lt) * (0.65f + 0.35f * sinf(t * 14.0f));
        PbrPush rod_b = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.02f, -2.23f, 0.02f), v3(0, 0, 0), v3(0.28f, 0.14f, 0.28f))),
                                    v4(0.20f, 0.24f, 0.32f, 1.0f), v4(0.35f, 0.72f, 1.0f, flash * 0.55f), 0.36f, 0.85f, 0, 0);
        PbrPush rod_s = sc_make_pbr(m4_mul(gm, m4_trs(v3(0.02f, -1.96f, 0.02f), v3(0, 0, 0), v3(0.030f, 0.46f, 0.030f))),
                                    v4(0.74f, 0.80f, 0.88f, 1.0f), v4(0.85f, 0.94f, 1.0f, corona * 0.9f + flash * 2.2f), 0.20f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rod_b, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rod_s, 0);
        if (corona > 0.05f) {
            Vec3 rtip = m4_mul_point(gm, v3(0.02f, -1.70f, 0.05f));
            GlowPush cg = { .centerAndSize = v4(rtip.x, rtip.y, rtip.z, 0.95f * corona),
                            .colorInner = v4(0.80f, 0.94f, 1.0f, 0.65f * corona),
                            .colorOuter = v4(0.24f, 0.68f, 1.0f, 0.0f) };
            vk_engine_draw_glow(vk, &cg);
        }

        // Distant secondary background storm anvil cloud for atmospheric depth
        float drift = sinf(t * 0.35f) * 0.14f;
        Mat4 bg_cm = m4_mul(gm, m4_trs(v3(-1.45f - drift * 0.6f, 1.46f, -1.65f), v3(0, 0.18f, 0), v3(0.76f, 0.64f, 0.70f)));
        PbrPush bg_c = sc_make_pbr(bg_cm, v4(0.11f, 0.14f, 0.22f, 1.0f),
                                   v4(0.22f, 0.52f, 0.96f, charge_glow * 0.3f + flash * 0.45f), 0.96f, 0.0f, -1.0f, 0);
        vk_engine_draw_mesh(vk, ys->m_storm_cloud, &bg_c, 0);

        // Hero Sculpted Cumulonimbus Storm Cloud (clean headroom below title + localized lightning belly scatter!)
        Mat4 cm = m4_mul(gm, m4_trs(v3(drift, 1.28f + sinf(t * 0.65f) * 0.04f, 0.05f), v3(0.04f, sinf(t * 0.25f) * 0.05f, 0), v3(1.04f, 0.80f, 0.94f)));
        PbrPush cloud = sc_make_pbr(cm,
                                    v4(0.22f, 0.26f, 0.36f, 1.0f),
                                    v4(0.28f, 0.68f, 1.0f, charge_glow * 0.85f + flash * 0.95f),
                                    0.96f, 0.0f, -1.0f, 0);
        vk_engine_draw_mesh(vk, ys->m_storm_cloud, &cloud, 0);

        // Negative (-) cyan electrons accumulating cleanly along the flat storm cloud base!
        int e_cnt = 4 + (int)(clampf(lt / (strike_t - 3.0f), 0.0f, 1.0f) * 10.0f);
        for (int i = 0; i < e_cnt; i++) {
            float x = lerpf(-2.25f, 2.25f, (float)i / 13.0f) + sinf(t * 2.1f + i) * 0.08f;
            float y = 0.88f + cosf(t * 2.5f + i * 1.7f) * 0.05f;
            sc_draw_electron(vk, sc, gm, v3(x, y, 0.62f), 0.92f, 0.95f);
        }
        // Positive (+) coral charges induced along the ground surface below!
        for (int i = 0; i < 9; i++) {
            float x = lerpf(-2.75f, 2.75f, (float)i / 8.0f);
            sc_draw_electron_colored(vk, sc, gm, v3(x, -2.14f, 0.35f), 0.92f, v3(1.0f, 0.78f, 0.82f), v3(0.98f, 0.28f, 0.42f), 0.88f);
        }

        // Crackling Forked 3D Fractal Lightning Bolt (alternating variants A/B on rapid micro-pulses!)
        if (flash > 0.03f) {
            int use_b = (((int)(strike_cyc * 18.0f)) & 1) || (p2 > p1);
            int bolt_mesh = use_b ? ys->m_lightning_branch : ys->m_lightning_bolt;
            PbrPush lb = sc_make_pbr(gm, v4(0.96f, 0.99f, 1.0f, clampf(flash * 1.25f, 0.0f, 1.0f)),
                                     v4(0.55f, 0.86f, 1.0f, 7.5f * flash), 0.10f, 0.0f, 0, 1.0f);
            vk_engine_draw_mesh(vk, bolt_mesh, &lb, 1);

            // Layered atmospheric plasma glows: cloud-base flash + electric violet-cyan channel corona + ground strike burst
            Vec3 top_p = m4_mul_point(gm, v3(0.0f,  1.25f, 0.25f));
            Vec3 u1_p  = m4_mul_point(gm, v3(-0.18f, 0.52f, 0.22f));
            Vec3 mid_p = m4_mul_point(gm, v3(0.08f, -0.35f, 0.25f));
            Vec3 lo_p  = m4_mul_point(gm, v3(-0.04f, -1.25f, 0.18f));
            Vec3 imp_p = m4_mul_point(gm, v3(0.02f, -2.05f, 0.12f));
            GlowPush g_top = { .centerAndSize = v4(top_p.x, top_p.y, top_p.z, 3.6f), .colorInner = v4(0.84f, 0.94f, 1.0f, flash * 0.78f), .colorOuter = v4(0.28f, 0.62f, 1.0f, 0) };
            GlowPush g_u1  = { .centerAndSize = v4(u1_p.x,  u1_p.y,  u1_p.z,  2.6f), .colorInner = v4(0.80f, 0.92f, 1.0f, flash * 0.55f), .colorOuter = v4(0.42f, 0.48f, 1.0f, 0) };
            GlowPush g_mid = { .centerAndSize = v4(mid_p.x, mid_p.y, mid_p.z, 3.8f), .colorInner = v4(0.92f, 0.98f, 1.0f, flash * 0.68f), .colorOuter = v4(0.32f, 0.66f, 1.0f, 0) };
            GlowPush g_lo  = { .centerAndSize = v4(lo_p.x,  lo_p.y,  lo_p.z,  2.5f), .colorInner = v4(0.82f, 0.94f, 1.0f, flash * 0.58f), .colorOuter = v4(0.38f, 0.52f, 1.0f, 0) };
            GlowPush g_imp = { .centerAndSize = v4(imp_p.x, imp_p.y, imp_p.z, 2.5f), .colorInner = v4(1.00f, 0.98f, 0.88f, flash * 0.96f), .colorOuter = v4(0.35f, 0.80f, 1.0f, 0) };
            vk_engine_draw_glow(vk, &g_top);
            vk_engine_draw_glow(vk, &g_u1);
            vk_engine_draw_glow(vk, &g_mid);
            vk_engine_draw_glow(vk, &g_lo);
            vk_engine_draw_glow(vk, &g_imp);
        }

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-1.45f, 1.24f, 0.6f)), -230.0f, -95.0f, "Trapped Electrons (−)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.65f, -2.10f, 0.35f)), 240.0f, -75.0f, "Induced Positive Ground (+)", THEME_CORAL, call_op);
        // Anchor breakdown callout cleanly to the glowing corona tip of the lightning rod (never points into empty black space!)
        if (lt > strike_t - 2.6f) {
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.02f, -1.72f, 0.05f)), 310.0f, -120.0f, "~3,000,000 V/m Breakdown!", THEME_GOLD, smoothstepf(strike_t - 2.6f, strike_t - 1.8f, lt) * fade_out);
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

        // Detailed layered cutaway cell interior: metallic central carbon/collector rod + segmented cathode/anode rings + porous separator!
        PbrPush core_rod = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0.0f, -0.15f), v3(0,0,0), v3(0.16f, 2.86f, 0.16f))),
                                       v4(0.28f, 0.32f, 0.40f, 1.0f), v4(0,0,0,0), 0.28f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &core_rod, 0);
        PbrPush pcath = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0.76f, -0.15f), v3(0,0,0), v3(0.72f, 1.06f, 0.72f))), v4(0.84f,0.26f,0.34f,1.0f), v4(0.88f,0.20f,0.32f,0.22f+0.35f*charge_lvl), 0.36f, 0.28f, 0, 0);
        PbrPush panod = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, -0.76f, -0.15f), v3(0,0,0), v3(0.72f, 1.06f, 0.72f))), v4(0.12f,0.44f,0.68f,1.0f), v4(0.15f,0.65f,0.96f,0.22f+0.40f*charge_lvl), 0.36f, 0.28f, 0, 0);
        PbrPush psep  = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, 0, 0), v3(0,0,0), v3(0.95f, 0.12f, 0.95f))), v4(0.96f,0.78f,0.24f,1.0f), v4(0.98f,0.72f,0.15f,0.45f), 0.32f, 0.20f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pcath, 0); vk_engine_draw_mesh(vk, sc->m_cyl_closed, &panod, 0); vk_engine_draw_mesh(vk, sc->m_cyl_closed, &psep, 0);
        for (int r = 0; r < 2; r++) {
            float ry = (r == 0) ? 0.76f : -0.76f;
            for (int k = -1; k <= 1; k += 2) {
                PbrPush cr = sc_make_pbr(m4_mul(bm, m4_trs(v3(0, ry + k * 0.36f, -0.15f), v3(PI_F * 0.5f, 0, 0), v3(0.74f, 0.74f, 0.74f))),
                                         v4(0.78f, 0.82f, 0.88f, 1.0f), v4(0,0,0,0), 0.24f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_torus_ring, &cr, 0);
            }
        }

        float bar_h = 2.28f * charge_lvl;
        Vec3 bcol = recharging ? v3(0.28f, 0.92f, 0.52f) : (charge_lvl > 0.35f ? v3(0.22f, 0.78f, 0.98f) : v3(0.98f, 0.36f, 0.36f));
        yt_draw_contact_shadow(vk, ys, gm, -0.65f, -2.30f, 0.0f, 1.55f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  2.22f, -2.30f, 0.12f, 0.95f, 0.42f);
        PbrPush pbg = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.46f, 0, 0), v3(0,0,0), v3(0.30f, 2.52f, 0.22f))), v4(0.12f,0.16f,0.24f,1.0f), v4(0,0,0,0), 0.36f, 0.55f, 0, 0);
        PbrPush pbt = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.46f, 1.32f, 0), v3(0,0,0), v3(0.14f, 0.12f, 0.12f))), v4(0.76f,0.82f,0.88f,1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
        PbrPush pbf = sc_make_pbr(m4_mul(bm, m4_trs(v3(-1.46f, -1.14f + bar_h * 0.5f, 0.08f), v3(0,0,0), v3(0.18f, bar_h, 0.12f))), v4(bcol.x,bcol.y,bcol.z,1), v4(bcol.x,bcol.y,bcol.z,1.35f), 0.20f, 0.12f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pbg, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pbt, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &pbf, 0);

        // Smoothly swap LED load for a crisp non-overexposed 3D USB-C Charger Block plugged into a mini wall socket!
        float chg_sw = smoothstepf(br - 0.28f, br + 0.34f, lt);
        if (chg_sw < 0.5f) {
            float ls = clampf(1.0f - chg_sw * 2.0f, 0.01f, 1.0f);
            Mat4 led_m = m4_mul(gm, m4_trs(v3(2.22f, 0.08f, 0.12f), v3(0, 0, 0), v3(ls, ls, ls)));
            yt_draw_led(vk, sc, led_m, 0.25f + charge_lvl * 0.85f, v3(1.0f, 0.96f, 0.80f), v3(1.0f, 0.72f, 0.16f));
        } else {
            float cs = ease_out_cubic(clampf((chg_sw - 0.5f) * 2.0f, 0.01f, 1.0f));
            Mat4 chm = m4_mul(gm, m4_trs(v3(2.22f, 0.08f, 0.12f), v3(0, -0.18f, 0), v3(cs, cs, cs)));
            // Matte charcoal-white power adapter housing with dark recessed front display so green emblem reads sharply!
            PbrPush c_body = sc_make_pbr(m4_mul(chm, m4_trs(v3(0, 0, 0), v3(0, 0, 0), v3(1.02f, 1.24f, 0.66f))),
                                         v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.10f, 0, 0);
            PbrPush c_face = sc_make_pbr(m4_mul(chm, m4_trs(v3(0, 0.04f, 0.32f), v3(0, 0, 0), v3(0.78f, 0.94f, 0.06f))),
                                         v4(0.10f, 0.14f, 0.20f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.35f, 0, 0);
            PbrPush c_trim = sc_make_pbr(m4_mul(chm, m4_trs(v3(0.46f, 0, 0), v3(0, 0, 0), v3(0.14f, 1.12f, 0.58f))),
                                         v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.42f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &c_body, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &c_face, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &c_trim, 0);
            // Mini wall-socket block receiving the twin brushed-steel AC prongs on right (+x) so prongs never float!
            PbrPush w_sock = sc_make_pbr(m4_mul(chm, m4_trs(v3(0.96f, 0, 0), v3(0, 0, 0), v3(0.24f, 1.46f, 0.92f))),
                                         v4(0.22f, 0.26f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.50f, 0.20f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &w_sock, 0);
            for (int pz = -1; pz <= 1; pz += 2) {
                PbrPush prg = sc_make_pbr(m4_mul(chm, m4_trs(v3(0.68f, 0, pz * 0.18f), v3(0, 0, PI_F * 0.5f), v3(0.055f, 0.42f, 0.055f))),
                                          v4(0.80f, 0.84f, 0.90f, 1.0f), v4(0, 0, 0, 0), 0.18f, 0.94f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &prg, 0);
            }
            // Top & bottom dark strain-relief cable collars gripping the copper charging leads
            for (int sy = -1; sy <= 1; sy += 2) {
                PbrPush col = sc_make_pbr(m4_mul(chm, m4_trs(v3(0, sy * 0.72f, 0), v3(0, 0, 0), v3(0.18f, 0.22f, 0.18f))),
                                          v4(0.16f, 0.20f, 0.28f, 1.0f), v4(0, 0, 0, 0), 0.45f, 0.35f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &col, 0);
            }
            // Crisp emerald charging bar + high-contrast lightning bolt emblem on dark display face!
            float pulse = 0.80f + 0.20f * sinf(t * 7.5f);
            PbrPush bar = sc_make_pbr(m4_mul(chm, m4_trs(v3(0, -0.32f, 0.36f), v3(0, 0, 0), v3(0.56f, 0.08f, 0.03f))),
                                      v4(0.24f, 0.96f, 0.52f, 1.0f), v4(0.20f, 0.94f, 0.48f, 1.45f * pulse), 0.22f, 0.10f, 0, 0);
            PbrPush b1  = sc_make_pbr(m4_mul(chm, m4_trs(v3(-0.04f, 0.24f, 0.36f), v3(0, 0, -0.48f), v3(0.11f, 0.32f, 0.04f))),
                                      v4(0.32f, 0.98f, 0.58f, 1.0f), v4(0.20f, 0.95f, 0.48f, 1.35f * pulse), 0.22f, 0.12f, 0, 0);
            PbrPush b2  = sc_make_pbr(m4_mul(chm, m4_trs(v3( 0.04f,  0.02f, 0.36f), v3(0, 0, -0.48f), v3(0.11f, 0.32f, 0.04f))),
                                      v4(0.32f, 0.98f, 0.58f, 1.0f), v4(0.20f, 0.95f, 0.48f, 1.35f * pulse), 0.22f, 0.12f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &bar, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &b1, 0);
            vk_engine_draw_mesh(vk, sc->m_box, &b2, 0);
            Vec3 gw = m4_mul_point(chm, v3(0, 0.06f, 0.45f));
            GlowPush cg = { .centerAndSize = v4(gw.x, gw.y, gw.z, 1.05f * cs),
                            .colorInner = v4(0.35f, 0.96f, 0.60f, 0.22f * pulse * cs),
                            .colorOuter = v4(0.14f, 0.82f, 0.40f, 0.0f) };
            vk_engine_draw_glow(vk, &cg);
        }

        float dir = recharging ? -1.0f : 1.0f;
        float dist = fmodf(lt * 0.14f * dir + 10.0f, 1.0f);
        for (int i = 0; i < 18; i++) {
            float uu = fmodf((float)i / 18.0f + dist, 1.0f);
            Vec3 p = catmull_rom_eval_arclen(sc->ext_batt_loop, 10, uu, 0);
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
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.22f, 0.48f, 0.35f)), 220.0f, -135.0f, "Charger Reverses Pump!", THEME_GREEN, call_op);
        else
            yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(bm, v3(-1.46f, 0.2f, 0.1f)), -250.0f, -10.0f, "Stored Chemical Energy", THEME_GOLD, call_op);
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

        // Audio-locked interactive phases: normal -> HIGH PRESSURE/VOLTS -> NARROW PIPE/OHMS!
        const YtCueTimes *cues = yt_get_cues();
        float high_p = smoothstepf(cues->water_high_start, cues->water_high_start + 0.75f, lt)
                     * (1.0f - smoothstepf(cues->water_narrow - 0.55f, cues->water_narrow, lt));
        float narrow = smoothstepf(cues->water_narrow, cues->water_narrow + 0.75f, lt);
        float flow_spd = 0.22f * (1.0f + 0.95f * high_p) * (1.0f - 0.55f * narrow);
        float phase_u = lt * flow_spd;

        Mat4 gm = m4_trs(v3(0, -0.35f, 0), v3(0.08f, 0, 0), v3(0.95f, 0.95f, 0.95f));
        sc_draw_floor_grid(vk, sc, gm, -2.15f);
        yt_draw_contact_shadow(vk, ys, gm, -3.10f, -2.15f, 0.0f, 2.25f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  3.10f, -2.15f, 0.0f, 2.25f, 0.42f);

        // === LEFT HALF: 3D WATER LOOP (x = -3.1) ===
        Mat4 wm = m4_mul(gm, m4_translate(v3(-3.10f, 0, 0)));

        // Precision Centrifugal Volute Water Pump on left (-1.85, 0)
        // Dark metallic pump housing + anodized bezel ring + center impeller hub + 5 tapered golden blades!
        PbrPush pump_back = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0, -0.14f), v3(PI_F * 0.5f, 0, 0), v3(0.64f, 0.24f, 0.64f))),
                                        v4(0.14f, 0.30f, 0.52f, 1.0f), v4(0.08f, 0.38f, 0.78f, 0.22f + high_p * 0.55f), 0.32f, 0.78f, 0, 0);
        PbrPush pump_rim  = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0,  0.14f), v3(0, 0, 0), v3(0.60f, 0.60f, 0.60f))),
                                        v4(0.56f, 0.66f, 0.78f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.90f, 0, 0);
        PbrPush pump_hub  = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0,  0.10f), v3(PI_F * 0.5f, 0, 0), v3(0.16f, 0.22f, 0.16f))),
                                        v4(0.86f, 0.66f, 0.22f, 1.0f), v4(0.95f, 0.68f, 0.14f, 0.35f), 0.20f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pump_back, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &pump_rim, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &pump_hub, 0);
        for (int b = 0; b < 5; b++) {
            float ang = t * (4.2f + high_p * 6.5f) + b * (2.0f * PI_F / 5.0f);
            PbrPush imp = sc_make_pbr(m4_mul(wm, m4_trs(v3(-1.85f, 0, 0.12f), v3(0, 0, ang), v3(0.46f, 0.52f, 0.65f))),
                                      v4(0.96f, 0.74f, 0.22f, 1.0f), v4(0.96f, 0.65f, 0.10f, 0.35f + high_p * 0.45f), 0.22f, 0.88f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_blade_fan, &imp, 0);
        }
        // Brass-bezeled precision pressure gauge with dark face, brass bezel ring & crisp red needle!
        PbrPush g_stem = sc_make_pbr(m4_mul(wm, m4_trs(v3(-2.48f, 0.34f, 0.08f), v3(0, 0, 0.95f), v3(0.055f, 0.34f, 0.055f))),
                                     v4(0.76f, 0.80f, 0.86f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.92f, 0, 0);
        PbrPush g_case = sc_make_pbr(m4_mul(wm, m4_trs(v3(-2.74f, 0.49f, 0.11f), v3(PI_F * 0.5f, 0, 0), v3(0.28f, 0.14f, 0.28f))),
                                     v4(0.86f, 0.68f, 0.24f, 1.0f), v4(0, 0, 0, 0), 0.22f, 0.90f, 0, 0);
        PbrPush g_dial = sc_make_pbr(m4_mul(wm, m4_trs(v3(-2.74f, 0.49f, 0.18f), v3(PI_F * 0.5f, 0, 0), v3(0.23f, 0.04f, 0.23f))),
                                     v4(0.10f, 0.14f, 0.22f, 1.0f), v4(0.20f, 0.55f, 0.85f, 0.12f + high_p * 0.45f), 0.30f, 0.15f, 0, 0);
        PbrPush g_rim  = sc_make_pbr(m4_mul(wm, m4_trs(v3(-2.74f, 0.49f, 0.19f), v3(0, 0, 0), v3(0.26f, 0.26f, 0.26f))),
                                     v4(0.90f, 0.72f, 0.26f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
        PbrPush g_ndl  = sc_make_pbr(m4_mul(wm, m4_trs(v3(-2.74f, 0.49f, 0.22f), v3(0, 0, lerpf(0.75f, -0.95f, high_p)), v3(0.028f, 0.19f, 0.02f))),
                                     v4(0.98f, 0.26f, 0.30f, 1.0f), v4(0.98f, 0.22f, 0.26f, 0.95f), 0.20f, 0.2f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &g_stem, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &g_case, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &g_dial, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &g_rim,  0);
        vk_engine_draw_mesh(vk, sc->m_box, &g_ndl, 0);

        // Housed Brass Water Turbine on right (+1.75, 0.08)
        PbrPush t_ring = sc_make_pbr(m4_mul(wm, m4_trs(v3(1.75f, 0.08f, 0.02f), v3(0, 0, 0), v3(0.56f, 0.56f, 0.56f))),
                                     v4(0.32f, 0.40f, 0.50f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.88f, 0, 0);
        PbrPush t_hub  = sc_make_pbr(m4_mul(wm, m4_trs(v3(1.75f, 0.08f, 0.06f), v3(PI_F * 0.5f, 0, 0), v3(0.15f, 0.28f, 0.15f))),
                                     v4(0.76f, 0.56f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &t_ring, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &t_hub, 0);
        for (int b = 0; b < 6; b++) {
            float ang = -t * (3.6f * (1.0f + 0.9f * high_p) * (1.0f - 0.55f * narrow)) + b * (PI_F / 3.0f);
            PbrPush pad = sc_make_pbr(m4_mul(wm, m4_trs(v3(1.75f, 0.08f, 0.08f), v3(0, 0, ang), v3(0.48f, 0.52f, 0.72f))),
                                      v4(0.84f, 0.60f, 0.30f, 1.0f), v4(0.45f, 0.30f, 0.12f, 0.15f), 0.26f, 0.84f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_blade_fan, &pad, 0);
        }

        // Sleek Narrow-Profile Pinch Valve Jaws so the pinching hourglass glass throat stays clearly visible!
        float jaw_gap = lerpf(0.24f, 0.062f, narrow);
        PbrPush c_bk = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f, 1.45f, -0.24f), v3(0, 0, 0), v3(0.44f, 0.92f, 0.12f))),
                                   v4(0.18f, 0.22f, 0.30f, 1.0f), v4(0, 0, 0, 0), 0.34f, 0.86f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &c_bk, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush jaw = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f, 1.45f + s * (jaw_gap + 0.075f), 0.0f), v3(0, 0, 0), v3(0.36f, 0.13f, 0.32f))),
                                      v4(0.86f, 0.26f, 0.34f, 1.0f), v4(0.95f, 0.20f, 0.30f, 0.14f + narrow * 0.55f), 0.34f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &jaw, 0);
            // Metallic pipe coupling flanges on left & right of flexible pinchable throat (x = -0.72 and +0.42)
            PbrPush flg = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f + s * 0.57f, 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(0.21f, 0.10f, 0.21f))),
                                      v4(0.68f, 0.74f, 0.82f, 1.0f), v4(0, 0, 0, 0), 0.24f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &flg, 0);
        }
        PbrPush vstem = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f, 1.45f + jaw_gap + 0.30f, 0.0f), v3(0, 0, 0), v3(0.055f, 0.34f, 0.055f))),
                                    v4(0.74f, 0.78f, 0.84f, 1.0f), v4(0, 0, 0, 0), 0.20f, 0.92f, 0, 0);
        PbrPush vwh   = sc_make_pbr(m4_mul(wm, m4_trs(v3(-0.15f, 1.45f + jaw_gap + 0.48f, 0.0f), v3(PI_F * 0.5f, 0, 0), v3(0.22f, 0.22f, 0.22f))),
                                    v4(0.92f, 0.28f, 0.34f, 1.0f), v4(0, 0, 0, 0), 0.30f, 0.45f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &vstem, 0);
        vk_engine_draw_mesh(vk, sc->m_torus_ring, &vwh, 0);

        // Flowing bright blue water droplets around the glass pipe (visually squeezing as they pass the narrow throat!)
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + phase_u, 1.0f);
            Vec3 dp = eval_poly_loop(ys->water_loop_pts, 14, uu);
            float bell = (dp.y > 1.0f && fabsf(dp.x + 0.15f) < 0.56f) ? cosf((dp.x + 0.15f) / 0.56f * PI_F * 0.5f) : 0.0f;
            float dsc = 1.05f * lerpf(1.0f, 0.48f, narrow * bell * bell);
            sc_draw_electron_colored(vk, sc, wm, dp, dsc, v3(0.55f, 0.88f, 1.0f), v3(0.08f, 0.52f, 0.98f), 0.78f);
        }
        PbrPush wgl = sc_make_pbr(wm, v4(0.76f, 0.92f, 1.0f, 0.24f), v4(0.10f, 0.40f, 0.72f, 0.16f), 0.08f, 0.12f, 1.0f, 0);
        vk_engine_draw_mesh(vk, ys->m_water_pipe_open, &wgl, 1);
        // Live-deforming 16-slice flexible translucent pipe throat that ACTUALLY narrows to a tight hourglass as the jaws close!
        for (int k = 0; k < 16; k++) {
            float fk = ((float)k + 0.5f) / 16.0f;
            float kx = lerpf(-0.72f, 0.42f, fk);
            float bell = sinf(fk * PI_F);
            float kr = lerpf(0.16f, 0.052f, narrow * bell * bell);
            PbrPush sl = sc_make_pbr(m4_mul(wm, m4_trs(v3(kx, 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(kr, 0.080f, kr))),
                                     v4(0.78f, 0.93f, 1.0f, 0.28f + narrow * 0.14f),
                                     v4(lerpf(0.10f, 0.88f, narrow * bell), lerpf(0.42f, 0.24f, narrow * bell), lerpf(0.76f, 0.34f, narrow * bell), 0.18f + narrow * 0.35f * bell),
                                     0.08f, 0.12f, 1.0f, 0);
            vk_engine_draw_mesh(vk, ys->m_cyl_open, &sl, 1);
        }

        // === RIGHT HALF: MATCHING 3D ELECTRIC CIRCUIT (x = +3.1) ===
        Mat4 em = m4_mul(gm, m4_translate(v3(3.10f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(em, m4_trs(v3(-1.85f, 0, 0), v3(0, 0, 0), v3(0.72f, 0.72f, 0.72f))), 1.0f, t);
        // Authentic 4-Band Color-Coded Ceramic Resistor with metallic end-caps on top wire!
        float res_r = lerpf(0.24f, 0.11f, narrow);
        PbrPush rch = sc_make_pbr(m4_mul(em, m4_trs(v3(-0.15f, 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(res_r, 0.96f, res_r))),
                                  v4(0.84f, 0.70f, 0.50f, 1.0f), v4(0.95f, 0.28f, 0.18f, 0.12f + narrow * 0.85f), 0.38f, 0.12f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rch, 0);
        const Vec4 rbands[4] = {
            v4(0.42f, 0.22f, 0.10f, 1.0f), // Brown
            v4(0.10f, 0.12f, 0.16f, 1.0f), // Black
            v4(0.92f, 0.20f, 0.24f, 1.0f), // Red
            v4(0.94f, 0.76f, 0.24f, 1.0f), // Gold tolerance
        };
        const float rbx[4] = { -0.42f, -0.24f, -0.06f, 0.18f };
        for (int b = 0; b < 4; b++) {
            PbrPush bnd = sc_make_pbr(m4_mul(em, m4_trs(v3(rbx[b], 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(res_r + 0.008f, 0.075f, res_r + 0.008f))),
                                      rbands[b], v4(0, 0, 0, 0), 0.30f, b == 3 ? 0.85f : 0.10f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bnd, 0);
        }
        for (int s = -1; s <= 1; s += 2) {
            PbrPush rcap = sc_make_pbr(m4_mul(em, m4_trs(v3(-0.15f + s * 0.48f, 1.45f, 0), v3(0, 0, PI_F * 0.5f), v3(0.27f, 0.18f, 0.27f))),
                                       v4(0.84f, 0.72f, 0.54f, 1.0f), v4(0, 0, 0, 0), 0.28f, 0.35f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rcap, 0);
        }
        Mat4 ebm = m4_mul(em, m4_trs(v3(1.75f, 0.08f, 0), v3(0, 0, 0), v3(0.68f, 0.68f, 0.68f)));
        float bheat = clampf((0.65f + 0.55f * high_p) * (1.0f - 0.50f * narrow), 0.15f, 1.25f);
        sc_draw_bulb_opaque(vk, sc, ebm, bheat, t, 0);
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + phase_u, 1.0f);
            Vec3 dp = eval_poly_loop(ys->water_elec_pts, 17, uu);
            if (dp.x < -1.55f && dp.y > -0.78f && dp.y < 0.78f) continue;
            sc_draw_electron(vk, sc, em, dp, 0.90f, 0.92f);
        }
        PbrPush epipe = sc_make_pbr(em, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.30f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_water_elec_low, &epipe, 1);
        vk_engine_draw_mesh(vk, ys->m_water_elec_up,  &epipe, 1);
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
        yt_draw_contact_shadow(vk, ys, gm, -3.05f, -2.15f, 0.0f, 2.25f, 0.42f);
        yt_draw_contact_shadow(vk, ys, gm,  3.05f, -2.15f, 0.0f, 2.35f, 0.42f);

        // Left: 1.5V loop
        Mat4 lm = m4_mul(gm, m4_translate(v3(-3.05f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(lm, m4_trs(v3(-1.75f, 0, 0), v3(0,0,0), v3(0.68f, 0.68f, 0.68f))), 1.0f, t);
        Mat4 lb = m4_mul(lm, m4_trs(v3(1.55f, 0.15f, 0), v3(0,0,0), v3(0.75f, 0.75f, 0.75f)));
        sc_draw_bulb_opaque(vk, sc, lb, 0.36f, t, 0);
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + lt * 0.14f, 1.0f);
            Vec3 ep = catmull_rom_eval_arclen(sc->vc_loop_1, 14, uu, 1);
            if (ep.x < -1.40f && ep.y > -0.78f && ep.y < 0.78f) continue;
            sc_draw_electron(vk, sc, lm, ep, 0.85f, 0.78f);
        }
        PbrPush pw = sc_make_pbr(lm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.30f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_vc_low_1, &pw, 1);
        vk_engine_draw_mesh(vk, sc->m_vc_up_1, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, lb, 0.36f, t, 0.0f);

        // Right: 3.0V true electrical series 2-battery loop (B1 + -> diagonal copper busbar -> B2 - -> B2 +!)
        Mat4 rm = m4_mul(gm, m4_translate(v3(3.05f, 0, 0)));
        sc_draw_battery(vk, sc, m4_mul(rm, m4_trs(v3(-2.22f, 0, 0), v3(0,0,0), v3(0.64f, 0.64f, 0.64f))), 1.0f, t);
        sc_draw_battery(vk, sc, m4_mul(rm, m4_trs(v3(-1.26f, 0, 0), v3(0,0,0), v3(0.64f, 0.64f, 0.64f))), 1.0f, t);
        // True series diagonal copper busbar from Left battery top (+) to Right battery bottom (-)!
        PbrPush j_bar = sc_make_pbr(m4_mul(rm, m4_trs(v3(-1.74f, 0.02f, -0.04f), v3(0, 0, 0.54f), v3(0.062f, 1.88f, 0.062f))),
                                    v4(0.92f, 0.52f, 0.24f, 1.0f), v4(0.55f, 0.24f, 0.06f, 0.25f), 0.22f, 0.90f, 0, 0);
        PbrPush j_top = sc_make_pbr(m4_mul(rm, m4_trs(v3(-2.22f, 0.84f, 0.0f), v3(0, 0, 0), v3(0.16f, 0.08f, 0.16f))),
                                    v4(0.92f, 0.58f, 0.26f, 1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
        PbrPush j_bot = sc_make_pbr(m4_mul(rm, m4_trs(v3(-1.26f, -0.82f, 0.0f), v3(0, 0, 0), v3(0.16f, 0.08f, 0.16f))),
                                    v4(0.92f, 0.58f, 0.26f, 1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &j_bar, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &j_top, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &j_bot, 0);

        Mat4 rb = m4_mul(rm, m4_trs(v3(1.55f, 0.15f, 0), v3(0,0,0), v3(0.78f, 0.78f, 0.78f)));
        float vs_t = yt_get_cues()->volt_stack;
        float v_ramp = smoothstepf(vs_t, vs_t + 2.4f, lt);
        float heat2 = 0.36f + v_ramp * 0.86f;
        sc_draw_bulb_opaque(vk, sc, rb, heat2, t, 0);
        for (int i = 0; i < 16; i++) {
            float uu = fmodf((float)i / 16.0f + lt * (0.14f + 0.24f * v_ramp), 1.0f);
            Vec3 ep = catmull_rom_eval_arclen(sc->vc_loop_2, 14, uu, 1);
            if (ep.x < -0.95f && ep.y > -0.78f && ep.y < 0.78f) continue;
            sc_draw_electron(vk, sc, rm, ep, 0.88f, 0.96f);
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
        yt_draw_contact_shadow(vk, ys, gm, -1.72f, -2.20f, 0.0f, 1.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.45f, -2.20f, 0.0f, 1.35f, 0.45f);

        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.92f, 0.92f, 0.92f)));
        sc_draw_bulb_opaque(vk, sc, bm, 0.95f, t, 0);

        // Real electrons flowing - -> +
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * 0.13f, 1.0f);
            sc_draw_electron(vk, sc, gm, yt_hero_loop_eval(uu), 0.90f, 0.95f);
        }
        // Sleek 3D conventional current golden arrows (shaft + arrowhead) flowing + -> -!
        for (int i = 0; i < 8; i++) {
            float uu = fmodf(1.0f - fmodf((float)i / 8.0f + lt * 0.13f, 1.0f), 1.0f);
            Vec3 p0 = yt_hero_loop_eval(uu);
            if (p0.x > 0.72f && p0.x < 2.25f && p0.y > -0.75f && p0.y < 1.30f) continue;
            Vec3 p1 = yt_hero_loop_eval(fmodf(uu - 0.02f + 1.0f, 1.0f));
            Vec3 d = v3_norm(v3_sub(p1, p0));
            float ang = atan2f(d.y, d.x) - PI_F * 0.5f;
            Mat4 am = m4_mul(gm, m4_trs(v3(p0.x, p0.y, p0.z + 0.30f), v3(0, 0, ang), v3(1, 1, 1)));
            PbrPush tip = sc_make_pbr(m4_mul(am, m4_trs(v3(0, 0.10f, 0), v3(0, 0, 0), v3(0.75f, 0.75f, 0.75f))),
                                      v4(0.98f, 0.78f, 0.22f, 1.0f), v4(0.98f, 0.70f, 0.12f, 1.3f), 0.20f, 0.45f, 0, 0);
            PbrPush shf = sc_make_pbr(m4_mul(am, m4_trs(v3(0, -0.10f, 0), v3(0, 0, 0), v3(0.036f, 0.24f, 0.036f))),
                                      v4(0.98f, 0.78f, 0.22f, 1.0f), v4(0.98f, 0.70f, 0.12f, 1.1f), 0.20f, 0.45f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cone, &tip, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &shf, 0);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.35f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_low, &pw, 1);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, 0.95f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.0f, -2.02f, 0.15f)), -290.0f, 95.0f, "Real Electrons (− → +)", THEME_CYAN, call_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.40f, 2.04f, 0.30f)), -280.0f, -95.0f, "Conventional Diagrams (+ → − · 1752)", THEME_GOLD, call_op);
    }

    // -----------------------------------------------------------------------
    // 10. YT_OHMS_LAW: Left 3D Hourglass Resistor Circuit + Right V/A/Ω Dashboard!
    // -----------------------------------------------------------------------
    else if (sid == YT_OHMS_LAW) {
        const YtCueTimes *cues = yt_get_cues();
        int stage = (lt < cues->ohm_2v) ? 0 : (lt < cues->ohm_2r ? 1 : 2);
        float target_v = (stage == 0) ? 0.48f : 0.96f;
        float target_r = (stage < 2)  ? 0.46f : 0.94f;
        float target_a = (stage == 1) ? 0.94f : 0.48f;

        st->meter.enabled = 1;
        st->meter.opacity = smoothstepf(0.45f, 1.15f, lt) * fade_out;
        st->meter.formula_text = (stage == 0) ? "I = V / R   (Base)"
                               : (stage == 1) ? "I = 2V / R  →  2× CURRENT!"
                                              : "I = 2V / 2R  →  ½× (0.50 A)";
        st->meter.v_label = (stage == 0) ? "3.0 V" : "6.0 V";
        st->meter.a_label = (stage == 1) ? "1.00 A" : "0.50 A";
        st->meter.r_title = "OHMS (Resistance)";
        st->meter.r_label = (stage < 2)  ? "6 Ω" : "12 Ω";
        st->meter.v_frac = target_v;
        st->meter.a_frac = target_a;
        st->meter.r_frac = target_r;

        // 3D circuit positioned cleanly on the LEFT half of 16:9!
        Mat4 gm = m4_trs(v3(-2.15f, -0.05f, 0), v3(0.08f, 0.10f, 0), v3(0.92f, 0.92f, 0.92f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, stage >= 1 ? -2.25f : -1.72f, -2.25f, 0.0f, stage >= 1 ? 1.85f : 1.35f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.45f, -2.25f, 0.0f, 1.30f, 0.45f);

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-1.72f, 0, 0), v3(0,0,0), v3(0.84f, 0.84f, 0.84f))), 1.0f, t);
        if (stage >= 1) {
            float b2_f = ease_out_cubic(clampf((lt - cues->ohm_2v) / 0.55f, 0.0f, 1.0f));
            float b2s = b2_f * 0.84f;
            if (b2_f > 0.02f) {
                sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.82f, 0, 0), v3(0,0,0), v3(b2s, b2s, b2s))), 1.0f, t);
                // True series diagonal copper busbar (B2 + top -> B1 - bottom) with terminal caps!
                PbrPush jump = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.27f, 0.0f, -0.05f), v3(0, 0, 0.48f), v3(0.072f * b2_f, 2.30f * b2_f, 0.072f * b2_f))),
                                           v4(0.92f, 0.52f, 0.24f, 1.0f), v4(0.45f, 0.20f, 0.05f, 0.28f), 0.22f, 0.88f, 0, 0);
                PbrPush j_top = sc_make_pbr(m4_mul(gm, m4_trs(v3(-2.82f,  1.06f, 0.0f), v3(0, 0, 0), v3(0.18f * b2_f, 0.10f * b2_f, 0.18f * b2_f))),
                                            v4(0.92f, 0.58f, 0.26f, 1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
                PbrPush j_bot = sc_make_pbr(m4_mul(gm, m4_trs(v3(-1.72f, -1.04f, 0.0f), v3(0, 0, 0), v3(0.18f * b2_f, 0.10f * b2_f, 0.18f * b2_f))),
                                            v4(0.92f, 0.58f, 0.26f, 1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &jump, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &j_top, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &j_bot, 0);
            }
        }
        // Narrowing hourglass resistor choke with ACCURATE 4-band color code rings (6 Ω = Blue-Black-Gold, 12 Ω = Brown-Red-Black)!
        float choke_t = smoothstepf(cues->ohm_2r, cues->ohm_2r + 0.85f, lt);
        float throat_r = lerpf(0.24f, 0.11f, choke_t);
        PbrPush rL = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.72f, 2.00f, 0), v3(0,0,PI_F*0.5f), v3(0.30f, 0.44f, 0.30f))), v4(0.84f,0.72f,0.52f,1), v4(0.95f,0.32f,0.20f,0.12f+0.35f*choke_t), 0.36f, 0.18f, 0, 0);
        PbrPush rM = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.18f, 2.00f, 0), v3(0,0,PI_F*0.5f), v3(throat_r, 0.72f, throat_r))), v4(0.86f,0.70f,0.50f,1), v4(0.98f,0.26f,0.22f,0.22f+0.95f*choke_t), 0.34f, 0.14f, 0, 0);
        PbrPush rR = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.36f, 2.00f, 0), v3(0,0,PI_F*0.5f), v3(0.30f, 0.44f, 0.30f))), v4(0.84f,0.72f,0.52f,1), v4(0.95f,0.32f,0.20f,0.12f+0.35f*choke_t), 0.36f, 0.18f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rL, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rM, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rR, 0);
        const Vec4 bands_6ohm[4] = {
            v4(0.18f, 0.42f, 0.88f, 1.0f), // Blue (6)
            v4(0.10f, 0.12f, 0.16f, 1.0f), // Black (0)
            v4(0.94f, 0.76f, 0.24f, 1.0f), // Gold (x0.1 -> 6.0 Ω!)
            v4(0.94f, 0.76f, 0.24f, 1.0f), // Gold (±5%)
        };
        const Vec4 bands_12ohm[4] = {
            v4(0.48f, 0.24f, 0.10f, 1.0f), // Brown (1)
            v4(0.92f, 0.20f, 0.24f, 1.0f), // Red (2)
            v4(0.10f, 0.12f, 0.16f, 1.0f), // Black (x1 -> 12 Ω!)
            v4(0.94f, 0.76f, 0.24f, 1.0f), // Gold (±5%)
        };
        const Vec4 *obands = (stage < 2) ? bands_6ohm : bands_12ohm;
        const float obx[4] = { -0.44f, -0.26f, -0.08f, 0.26f };
        for (int b = 0; b < 4; b++) {
            float br = (b == 3) ? 0.308f : (throat_r + 0.008f);
            float met = (b == 3 || (stage < 2 && b == 2)) ? 0.85f : 0.10f;
            PbrPush rb = sc_make_pbr(m4_mul(gm, m4_trs(v3(obx[b], 2.00f, 0), v3(0,0,PI_F*0.5f), v3(br, 0.075f, br))),
                                     obands[b], v4(0,0,0,0), 0.30f, met, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &rb, 0);
        }

        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.88f, 0.88f, 0.88f)));
        float bheat = (stage == 1) ? 1.18f : 0.62f;
        sc_draw_bulb_opaque(vk, sc, bm, bheat, t, 0);
        float spd = (stage == 1) ? 0.30f : 0.14f;
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * spd, 1.0f);
            Vec3 ep = (stage >= 1) ? yt_ohm_loop2_eval(uu) : yt_hero_loop_eval(uu);
            sc_draw_electron(vk, sc, gm, ep, 0.85f, 0.92f);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, (stage >= 1) ? ys->m_ohm_low_2 : ys->m_yt_circ_low, &pw, 1);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, bheat, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.18f, 2.30f, 0)), 40.0f, -85.0f,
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
        yt_draw_contact_shadow(vk, ys, gm, -2.85f, -2.15f, 0.0f, 1.35f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  2.85f, -2.15f, 0.0f, 2.35f, 0.48f);

        // Left: Cool 8W A19 LED + TRUE 2-Wire Closed Feed & Return Copper Cord + calm slow electrons!
        Mat4 lm = m4_mul(gm, m4_translate(v3(-2.85f, 0.22f, 0)));
        yt_draw_led(vk, sc, m4_mul(lm, m4_trs(v3(0, 0.30f, 0), v3(0,0,0), v3(1.36f, 1.36f, 1.36f))), 0.82f, v3(0.76f, 0.98f, 0.86f), v3(0.22f, 0.88f, 0.48f));
        for (int i = 0; i < 4; i++) {
            float x_out = lerpf(-1.65f, 1.65f, fmodf((float)i / 4.0f + lt * 0.14f, 1.0f));
            float x_ret = lerpf( 1.65f,-1.65f, fmodf((float)i / 4.0f + lt * 0.14f, 1.0f));
            sc_draw_electron_colored(vk, sc, lm, v3(x_out, -1.12f, 0.0f), 0.76f, v3(0.82f, 1.0f, 0.90f), v3(0.22f, 0.92f, 0.50f), 0.92f);
            sc_draw_electron_colored(vk, sc, lm, v3(x_ret, -1.48f, 0.0f), 0.76f, v3(0.82f, 0.96f, 1.00f), v3(0.20f, 0.74f, 0.96f), 0.88f);
        }
        PbrPush l_cord1 = sc_make_pbr(m4_mul(lm, m4_trs(v3(0, -1.12f, 0), v3(0, 0, PI_F * 0.5f), v3(0.11f, 3.6f, 0.11f))),
                                      v4(0.84f, 0.50f, 0.26f, 0.30f), v4(0.16f, 0.58f, 0.36f, 0.22f), 0.18f, 0.55f, 0, 0);
        PbrPush l_cord2 = sc_make_pbr(m4_mul(lm, m4_trs(v3(0, -1.48f, 0), v3(0, 0, PI_F * 0.5f), v3(0.11f, 3.6f, 0.11f))),
                                      v4(0.84f, 0.50f, 0.26f, 0.30f), v4(0.16f, 0.48f, 0.68f, 0.20f), 0.18f, 0.55f, 0, 0);
        // Twin terminal taps connecting E27 side brass collar & bottom insulator tip to feed & return rails!
        PbrPush l_tap1  = sc_make_pbr(m4_mul(lm, m4_trs(v3(-0.24f, -0.84f, 0), v3(0, 0, 0), v3(0.065f, 0.58f, 0.065f))),
                                      v4(0.86f, 0.50f, 0.24f, 1.0f), v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush l_tap2  = sc_make_pbr(m4_mul(lm, m4_trs(v3( 0.04f, -1.12f, 0), v3(0, 0, 0), v3(0.065f, 0.72f, 0.065f))),
                                      v4(0.86f, 0.50f, 0.24f, 1.0f), v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &l_tap1, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &l_tap2, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &l_cord1, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &l_cord2, 1);

        // Right: Realistic Beveled 1,500W Space Heater Cabinet + Chrome Reflector + Dual Nichrome Coils + Protective Grille!
        Mat4 rm = m4_mul(gm, m4_translate(v3(2.85f, 0.26f, 0)));
        // Outer dark gunmetal beveled chassis (top, bottom, left, right, back frame forming a recessed firebox!)
        Vec4 cab = v4(0.16f, 0.20f, 0.27f, 1.0f);
        PbrPush h_bk = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, -0.42f), v3(0,0,0), v3(3.45f, 1.78f, 0.24f))), cab, v4(0,0,0,0), 0.36f, 0.78f, 0, 0);
        PbrPush h_tp = sc_make_pbr(m4_mul(rm, m4_trs(v3(0,  0.84f, -0.04f), v3(0,0,0), v3(3.45f, 0.22f, 0.86f))), cab, v4(0,0,0,0), 0.34f, 0.80f, 0, 0);
        PbrPush h_bt = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, -0.84f, -0.04f), v3(0,0,0), v3(3.45f, 0.22f, 0.86f))), cab, v4(0,0,0,0), 0.34f, 0.80f, 0, 0);
        PbrPush h_lf = sc_make_pbr(m4_mul(rm, m4_trs(v3(-1.62f, 0, -0.04f), v3(0,0,0), v3(0.26f, 1.60f, 0.86f))), cab, v4(0,0,0,0), 0.34f, 0.80f, 0, 0);
        PbrPush h_rt = sc_make_pbr(m4_mul(rm, m4_trs(v3( 1.62f, 0, -0.04f), v3(0,0,0), v3(0.26f, 1.60f, 0.86f))), cab, v4(0,0,0,0), 0.34f, 0.80f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &h_bk, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &h_tp, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &h_bt, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &h_lf, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &h_rt, 0);
        // Side rubberized feet + glowing red power rocker switch on right bezel
        for (int s = -1; s <= 1; s += 2) {
            PbrPush ft = sc_make_pbr(m4_mul(rm, m4_trs(v3(s * 1.25f, -1.00f, -0.04f), v3(0,0,0), v3(0.45f, 0.14f, 0.72f))),
                                     v4(0.08f, 0.10f, 0.14f, 1.0f), v4(0,0,0,0), 0.65f, 0.15f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &ft, 0);
        }
        PbrPush psw = sc_make_pbr(m4_mul(rm, m4_trs(v3(1.62f, 0.45f, 0.40f), v3(0,0,0), v3(0.11f, 0.18f, 0.06f))),
                                  v4(1.0f, 0.25f, 0.20f, 1.0f), v4(1.0f, 0.18f, 0.12f, 2.5f), 0.20f, 0.10f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &psw, 0);
        // Polished chrome reflector plate catching orange heat glow behind coils
        PbrPush refl = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, 0, -0.26f), v3(0,0,0), v3(2.96f, 1.44f, 0.06f))),
                                   v4(0.86f, 0.62f, 0.42f, 1.0f), v4(1.0f, 0.34f, 0.06f, 0.62f + 0.10f * sinf(t * 5.0f)), 0.14f, 0.94f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_box, &refl, 0);
        // Dual blazing incandescent nichrome heater coils (upper + lower quartz bars)
        float heat_pulse = 4.2f + 0.55f * sinf(t * 6.0f);
        for (int row = -1; row <= 1; row += 2) {
            PbrPush pcoil = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, row * 0.36f, -0.02f), v3(0,0,0), v3(1.0f, 1.0f, 1.0f))),
                                        v4(1.0f, 0.68f, 0.24f, 1.0f), v4(1.0f, 0.36f, 0.05f, heat_pulse), 0.24f, 0.40f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_heater_coil_fine, &pcoil, 0);
        }
        // 5 sleek metallic protective front grille bars
        for (int g = -2; g <= 2; g++) {
            PbrPush bar = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, g * 0.27f, 0.34f), v3(0,0,PI_F * 0.5f), v3(0.022f, 3.04f, 0.022f))),
                                      v4(0.68f, 0.72f, 0.78f, 1.0f), v4(0.95f, 0.38f, 0.10f, 0.18f), 0.22f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &bar, 0);
        }
        Vec3 hwp = m4_mul_point(rm, v3(0, 0, 0.28f));
        GlowPush hg = { .centerAndSize = v4(hwp.x, hwp.y, hwp.z, 3.4f), .colorInner = v4(1.0f, 0.68f, 0.24f, 0.58f), .colorOuter = v4(0.98f, 0.22f, 0.04f, 0) };
        vk_engine_draw_glow(vk, &hg);
        // Heavy-duty TRUE 2-Wire Copper Supply & Return Conduits underneath carrying the ~200x current flood!
        for (int i = 0; i < 16; i++) {
            float x_out = lerpf(-1.7f, 1.7f, fmodf((float)i / 16.0f + lt * 0.68f, 1.0f));
            float x_ret = lerpf( 1.7f,-1.7f, fmodf((float)i / 16.0f + lt * 0.68f, 1.0f));
            sc_draw_electron_colored(vk, sc, rm, v3(x_out, -1.24f + sinf(i * 2.1f) * 0.06f, 0.06f), 0.78f, v3(1.0f, 0.85f, 0.55f), v3(0.98f, 0.32f, 0.12f), 0.95f);
            sc_draw_electron_colored(vk, sc, rm, v3(x_ret, -1.62f + cosf(i * 2.1f) * 0.06f, 0.06f), 0.78f, v3(1.0f, 0.82f, 0.62f), v3(0.96f, 0.42f, 0.16f), 0.90f);
        }
        PbrPush r_cord1 = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, -1.24f, 0.06f), v3(0, 0, PI_F * 0.5f), v3(0.16f, 3.7f, 0.16f))),
                                      v4(0.96f, 0.44f, 0.22f, 0.32f), v4(1.0f, 0.28f, 0.08f, 0.45f), 0.18f, 0.55f, 0, 0);
        PbrPush r_cord2 = sc_make_pbr(m4_mul(rm, m4_trs(v3(0, -1.62f, 0.06f), v3(0, 0, PI_F * 0.5f), v3(0.16f, 3.7f, 0.16f))),
                                      v4(0.96f, 0.44f, 0.22f, 0.32f), v4(1.0f, 0.34f, 0.12f, 0.38f), 0.18f, 0.55f, 0, 0);
        PbrPush r_tap1  = sc_make_pbr(m4_mul(rm, m4_trs(v3(-0.42f, -1.06f, 0.02f), v3(0, 0, 0), v3(0.085f, 0.36f, 0.085f))),
                                      v4(0.86f, 0.50f, 0.24f, 1.0f), v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        PbrPush r_tap2  = sc_make_pbr(m4_mul(rm, m4_trs(v3( 0.42f, -1.26f, 0.02f), v3(0, 0, 0), v3(0.085f, 0.72f, 0.085f))),
                                      v4(0.86f, 0.50f, 0.24f, 1.0f), v4(0,0,0,0), 0.24f, 0.88f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &r_tap1, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &r_tap2, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &r_cord1, 1);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &r_cord2, 1);
    }

    // -----------------------------------------------------------------------
    // 12..16: Delegate Knife Switch, Series Quiz, Parallel Quiz, Short Circuit, Fuse!
    // -----------------------------------------------------------------------
    else if (sid == YT_SWITCH) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.10f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.00f, 1.00f, 1.00f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -1.72f, -2.25f, 0.0f, 1.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.45f, -2.25f, 0.0f, 1.35f, 0.45f);
        float open_amt = smoothstepf(cues->switch_open, cues->switch_open + 0.75f, lt)
                       * (1.0f - smoothstepf(cues->switch_close, cues->switch_close + 0.75f, lt));
        float closed = 1.0f - open_amt;
        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.88f, 0.88f, 0.88f)));
        sc_draw_bulb_opaque(vk, sc, bm, closed * 0.95f, t, 0);

        // Real Knife Switch on top rail: dark slate insulated base + twin brass binding posts + hinged blade & red insulated handle!
        PbrPush sw_base = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.02f, 1.82f, -0.04f), v3(0,0,0), v3(1.68f, 0.18f, 0.44f))),
                                      v4(0.14f, 0.18f, 0.25f, 1.0f), v4(0,0,0,0), 0.42f, 0.35f, 0, 0);
        PbrPush post_l  = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.68f, 2.00f, 0), v3(0,0,0), v3(0.16f, 0.30f, 0.16f))),
                                      v4(0.92f, 0.72f, 0.24f, 1.0f), v4(0.4f, 0.25f, 0.05f, 0.25f), 0.20f, 0.92f, 0, 0);
        PbrPush post_r  = sc_make_pbr(m4_mul(gm, m4_trs(v3( 0.64f, 2.00f, 0), v3(0,0,0), v3(0.16f, 0.30f, 0.16f))),
                                      v4(0.92f, 0.72f, 0.24f, 1.0f), v4(0.4f, 0.25f, 0.05f, 0.25f), 0.20f, 0.92f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &sw_base, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &post_l, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &post_r, 0);

        Mat4 pivot = m4_mul(gm, m4_trs(v3(-0.68f, 2.02f, 0.04f), v3(0, 0, open_amt * 0.48f), v3(1, 1, 1)));
        PbrPush blade = sc_make_pbr(m4_mul(pivot, m4_trs(v3(0.68f, 0, 0), v3(0,0,0), v3(1.38f, 0.10f, 0.12f))),
                                    v4(0.96f, 0.74f, 0.22f, 1.0f), v4(0.55f, 0.35f, 0.06f, 0.28f), 0.20f, 0.92f, 0, 0);
        PbrPush knob  = sc_make_pbr(m4_mul(pivot, m4_trs(v3(1.42f, 0.02f, 0), v3(0,0,PI_F*0.5f), v3(0.11f, 0.32f, 0.11f))),
                                    v4(0.88f, 0.22f, 0.26f, 1.0f), v4(0.92f, 0.18f, 0.22f, 0.22f), 0.32f, 0.12f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_bevel_box, &blade, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &knob, 0);

        float t_open = cues->switch_open + 0.35f;
        float t_close = cues->switch_close + 0.35f;
        float eff_u = (lt < t_open) ? (lt * 0.16f) : (lt < t_close ? (t_open * 0.16f) : (t_open * 0.16f + (lt - t_close) * 0.16f));
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + eff_u, 1.0f);
            Vec3 ep = yt_hero_loop_eval(uu);
            // Never float electrons in empty air across the open knife-switch gap or stuck inside the dark glass bulb!
            if (open_amt > 0.15f && ep.y > 1.65f && ep.x > -0.66f && ep.x < 0.62f) continue;
            if (open_amt > 0.15f && ep.x > 0.90f && ep.x < 2.00f && ep.y > -0.65f && ep.y < 1.35f) continue;
            sc_draw_electron(vk, sc, gm, ep, 0.88f, 0.32f + 0.63f * closed);
        }
        // Crisp blue-white electrical disconnect/reconnect arc spark at right binding post while blade moves!
        float sw_spark = (open_amt > 0.04f && open_amt < 0.62f) ? sinf(clampf((open_amt - 0.04f) / 0.58f, 0.0f, 1.0f) * PI_F) : 0.0f;
        if (sw_spark > 0.05f) {
            Vec3 sp = m4_mul_point(gm, v3(0.64f, 2.16f, 0.06f));
            GlowPush ag = { .centerAndSize = v4(sp.x, sp.y, sp.z, 1.05f * sw_spark),
                            .colorInner = v4(0.92f, 0.98f, 1.0f, sw_spark),
                            .colorOuter = v4(0.24f, 0.80f, 1.0f, 0.0f) };
            vk_engine_draw_glow(vk, &ag);
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.34f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_low, &pw, 1);
        vk_engine_draw_mesh(vk, ys->m_yt_sw_up_l, &pw, 1);
        vk_engine_draw_mesh(vk, ys->m_yt_sw_up_r, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, closed * 0.95f, t, 0.0f);

        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.05f, 1.98f, 0)), 275.0f, -65.0f,
                       open_amt > 0.4f ? "Open Air Gap → Flow Halts!" : "Closed Loop → Current Flows", open_amt > 0.4f ? THEME_CORAL : THEME_GREEN, call_op);
    }

    // -----------------------------------------------------------------------
    // 13. YT_SERIES_QUIZ: Non-Spoiler Countdown -> Exact Audio-Locked Reveal!
    // -----------------------------------------------------------------------
    else if (sid == YT_SERIES_QUIZ) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.08f, lerpf(-0.08f, 0.08f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.30f);
        yt_draw_contact_shadow(vk, ys, gm, -1.95f, -2.30f, 0.0f, 1.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  0.32f, -2.30f, 0.0f, 1.05f, 0.38f);
        yt_draw_contact_shadow(vk, ys, gm,  2.05f, -2.30f, 0.0f, 1.15f, 0.42f);

        float reveal_t = cues->series_reveal;
        float q_dur = cues->series_q_dur;
        int broken = (lt >= reveal_t);
        float flash = broken ? fmaxf(0.0f, 1.0f - (lt - reveal_t) / 0.55f) : 0.0f;

        // Exact silent thinking pause countdown (starts right AFTER narrator finishes asking!)
        float q_start = reveal_t - q_dur;
        if (lt >= q_start && lt < reveal_t) {
            st->quiz_secs = reveal_t - lt;
            st->quiz_total_secs = q_dur;
            st->quiz_opacity = smoothstepf(q_start, q_start + 0.30f, lt) * (1.0f - smoothstepf(reveal_t - 0.15f, reveal_t, lt));
            st->quiz_prompt = "PREDICT: What happens if Bulb 1 breaks?";
        }

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-1.95f, -0.35f, 0), v3(0,0,0), v3(0.85f, 0.85f, 0.85f))), 1.0f, t);
        Mat4 b1 = m4_mul(gm, m4_trs(v3(0.32f,  0.42f, 0), v3(0,0,0), v3(0.74f, 0.74f, 0.74f)));
        Mat4 b2 = m4_mul(gm, m4_trs(v3(2.05f, -0.78f, 0), v3(0,0,0), v3(0.74f, 0.74f, 0.74f)));
        sc_draw_bulb_opaque(vk, sc, b1, broken ? 0.0f : 0.72f, t, broken);
        sc_draw_bulb_opaque(vk, sc, b2, broken ? 0.0f : 0.72f, t, 0);

        float ser_op = broken ? (1.0f - smoothstepf(reveal_t, reveal_t + 0.35f, lt)) : 1.0f;
        float eff_u = broken ? (reveal_t * 0.14f) : (lt * 0.14f);
        if (ser_op > 0.02f) {
            for (int i = 0; i < 20; i++) {
                float uu = fmodf((float)i / 20.0f + eff_u, 1.0f);
                Vec3 p = eval_poly_loop(sc->ser_loop, 19, uu);
                if (p.x < -1.65f && p.y > -1.32f && p.y < 0.78f) continue;
                sc_draw_electron(vk, sc, gm, p, 0.82f, 0.90f * ser_op);
            }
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
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(0.32f, 1.38f, 0)), -225.0f, -95.0f, broken ? "Bulb 1 Breaks!" : "Bulb 1", broken ? THEME_CORAL : THEME_GOLD, c_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(2.05f, 0.25f, 0)), 210.0f, -85.0f, broken ? "Bulb 2 Shuts Off!" : "Bulb 2", broken ? THEME_CORAL : THEME_GOLD, c_op);
    }

    // -----------------------------------------------------------------------
    // 14. YT_PARALLEL_QUIZ: Non-Spoiler Countdown -> Exact Audio-Locked Reveal!
    // -----------------------------------------------------------------------
    else if (sid == YT_PARALLEL_QUIZ) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.18f, 0), v3(0.08f, lerpf(-0.08f, 0.08f, u), 0), v3(0.96f, 0.96f, 0.96f));
        sc_draw_floor_grid(vk, sc, gm, -2.35f);
        yt_draw_contact_shadow(vk, ys, gm, -2.02f, -2.35f, 0.0f, 1.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.05f, -2.35f, 0.0f, 1.45f, 0.42f);

        float reveal_t = cues->parallel_reveal;
        float q_dur = cues->parallel_q_dur;
        int broken = (lt >= reveal_t);
        float flash = broken ? fmaxf(0.0f, 1.0f - (lt - reveal_t) / 0.55f) : 0.0f;

        float q_start = reveal_t - q_dur;
        if (lt >= q_start && lt < reveal_t) {
            st->quiz_secs = reveal_t - lt;
            st->quiz_total_secs = q_dur;
            st->quiz_opacity = smoothstepf(q_start, q_start + 0.30f, lt) * (1.0f - smoothstepf(reveal_t - 0.15f, reveal_t, lt));
            st->quiz_prompt = "PREDICT: Does Bulb 2 stay lit if Bulb 1 breaks?";
        }

        sc_draw_battery(vk, sc, m4_mul(gm, m4_trs(v3(-2.02f, -0.25f, 0), v3(0,0,0), v3(0.85f, 0.85f, 0.85f))), 1.0f, t);
        Mat4 b1 = m4_mul(gm, m4_trs(v3(1.05f,  1.02f, 0), v3(0,0,0), v3(0.56f, 0.56f, 0.56f)));
        Mat4 b2 = m4_mul(gm, m4_trs(v3(1.05f, -1.36f, 0), v3(0,0,0), v3(0.56f, 0.56f, 0.56f)));
        sc_draw_bulb_opaque(vk, sc, b1, broken ? 0.0f : 0.96f, t, broken);
        sc_draw_bulb_opaque(vk, sc, b2, 0.98f, t, 0);

        // Clean metallic brass T-junction connector nodes sealing the 4 parallel branch joints!
        const Vec3 jpts[4] = { v3(-0.34f, 0.44f, 0), v3(2.38f, 0.44f, 0), v3(-0.34f, -1.94f, 0), v3(2.38f, -1.94f, 0) };
        for (int j = 0; j < 4; j++) {
            PbrPush jn = sc_make_pbr(m4_mul(gm, m4_trs(jpts[j], v3(0, 0, 0), v3(0.15f, 0.15f, 0.15f))),
                                     v4(0.88f, 0.56f, 0.28f, 1.0f), v4(0.30f, 0.15f, 0.04f, 0.25f), 0.22f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &jn, 0);
        }

        // Constant-speed electrons climbing straight up both bulb lead wires into the glowing filaments!
        // When Branch 1 breaks, smoothly fade out Branch 1 electrons (zero stuck electrons inside dead Bulb 1!)
        static const Vec3 pt_exact[14] = {
            {-2.02f, -1.25f, 0}, {-2.02f, -1.98f, 0}, {-0.32f, -1.98f, 0}, {-0.32f, 0.38f, 0},
            { 0.86f,  0.38f, 0}, { 0.86f,  1.54f, 0}, { 1.05f,  1.67f, 0}, { 1.24f, 1.54f, 0},
            { 1.24f,  0.38f, 0}, { 2.35f,  0.38f, 0}, { 2.35f,  2.10f, 0}, { 0.20f, 2.18f, 0},
            {-2.02f,  2.10f, 0}, {-2.02f,  0.92f, 0},
        };
        static const Vec3 pb_exact[13] = {
            {-2.02f, -1.25f, 0}, {-2.02f, -1.98f, 0}, {-0.32f, -1.98f, 0}, { 0.86f, -1.98f, 0},
            { 0.86f, -0.84f, 0}, { 1.05f, -0.71f, 0}, { 1.24f, -0.84f, 0}, { 1.24f, -1.98f, 0},
            { 2.35f, -1.98f, 0}, { 2.35f,  2.10f, 0}, { 0.20f,  2.18f, 0}, {-2.02f,  2.10f, 0},
            {-2.02f,  0.92f, 0},
        };
        float b1_op = broken ? (1.0f - smoothstepf(reveal_t, reveal_t + 0.30f, lt)) : 1.0f;
        float eu1 = broken ? (reveal_t * 0.16f) : (lt * 0.16f);
        float eu2 = lt * 0.16f;
        for (int i = 0; i < 14; i++) {
            if (b1_op > 0.02f) {
                Vec3 p1 = poly_eval_arclen(pt_exact, 14, fmodf((float)i / 14.0f + eu1, 1.0f), 0);
                if (!(p1.x < -1.70f && p1.y > -1.25f && p1.y < 0.85f))
                    sc_draw_electron(vk, sc, gm, p1, 0.78f, 0.90f * b1_op);
            }
            Vec3 p2 = poly_eval_arclen(pb_exact, 13, fmodf((float)i / 14.0f + eu2, 1.0f), 0);
            if (!(p2.x < -1.70f && p2.y > -1.25f && p2.y < 0.85f))
                sc_draw_electron(vk, sc, gm, p2, 0.82f, 0.96f);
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
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.05f, 1.72f, 0)), 320.0f, -45.0f, broken ? "Branch 1 Broken" : "Independent Branch 1", broken ? THEME_CORAL : THEME_CYAN, c_op);
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(1.05f, -0.70f, 0)), 320.0f, 55.0f, broken ? "Branch 2 Still Flowing!" : "Independent Branch 2", THEME_GREEN, c_op);
    }

    // -----------------------------------------------------------------------
    // 15. YT_SHORT_CIRCUIT: Bypass Wire Overheating Red-Hot + Sparks!
    // -----------------------------------------------------------------------
    else if (sid == YT_SHORT_CIRCUIT) {
        const YtCueTimes *cues = yt_get_cues();
        Mat4 gm = m4_trs(v3(0, -0.05f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.02f, 1.02f, 1.02f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, -1.72f, -2.25f, 0.0f, 1.25f, 0.45f);
        yt_draw_contact_shadow(vk, ys, gm,  1.45f, -2.25f, 0.0f, 1.35f, 0.45f);

        float drop = smoothstepf(cues->short_drop, cues->short_drop + 1.15f, lt);
        float heat = smoothstepf(cues->short_drop + 1.15f, cues->short_drop + 8.0f, lt);
        sc_draw_battery(vk, sc, m4_mul(gm, m4_translate(v3(-1.72f, 0, 0))), 1.0f, t);
        Mat4 bm = m4_mul(gm, m4_trs(v3(1.45f, 0.15f, 0), v3(0,0,0), v3(0.88f, 0.88f, 0.88f)));
        sc_draw_bulb_opaque(vk, sc, bm, (1.0f - drop) * 0.90f, t, 0);

        // Cylindrical copper bypass wire + metallic contact clamps dropping vertically at x = -0.15!
        float byp_y = lerpf(2.8f, -0.03f, drop);
        PbrPush byp = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, byp_y, 0.04f), v3(0,0,0), v3(0.085f, 4.02f, 0.085f))),
                                  v4(lerpf(0.88f, 1.0f, heat), lerpf(0.48f, 0.20f, heat), lerpf(0.24f, 0.10f, heat), 1.0f),
                                  v4(1.0f, 0.24f, 0.06f, heat * 4.5f), 0.24f, 0.82f, 0, 0);
        vk_engine_draw_mesh(vk, sc->m_cyl_closed, &byp, 0);
        for (int s = -1; s <= 1; s += 2) {
            PbrPush clp = sc_make_pbr(m4_mul(gm, m4_trs(v3(-0.15f, byp_y + s * 2.00f, 0.04f), v3(0, 0, 0), v3(0.18f, 0.20f, 0.18f))),
                                      v4(0.76f, 0.80f, 0.86f, 1.0f), v4(1.0f, 0.35f, 0.10f, heat * 0.65f), 0.22f, 0.92f, 0, 0);
            vk_engine_draw_mesh(vk, ys->m_bevel_box, &clp, 0);
        }

        // Stampeding red-hot electrons aligned DEAD-CENTER along x = -0.15 bypass bar!
        static const Vec3 sh_exact[7] = {
            {-1.72f, -1.04f, 0.04f}, {-1.72f, -2.04f, 0.04f}, {-0.15f, -2.04f, 0.04f},
            {-0.15f,  0.00f, 0.04f}, {-0.15f,  2.00f, 0.04f}, {-1.72f,  2.00f, 0.04f},
            {-1.72f,  1.22f, 0.04f},
        };
        float spd = 0.15f + heat * 0.70f;
        for (int i = 0; i < 20; i++) {
            float uu = fmodf((float)i / 20.0f + lt * spd, 1.0f);
            Vec3 p = (drop > 0.8f) ? poly_eval_arclen(sh_exact, 7, uu, 0) : yt_hero_loop_eval(uu);
            sc_draw_electron_colored(vk, sc, gm, p, 0.90f, v3(1.0f, lerpf(0.95f, 0.45f, heat), lerpf(1.0f, 0.25f, heat)),
                                     v3(lerpf(0.15f, 1.0f, heat), lerpf(0.70f, 0.18f, heat), lerpf(0.96f, 0.06f, heat)), 0.95f);
        }
        // Flying hot sparks + rising thermal heat haze puffs off the overheating wire!
        if (heat > 0.25f) {
            for (int k = 0; k < 10; k++) {
                float a = fmodf(lt * 2.4f + k * 0.37f, 1.0f);
                Vec3 sp = v3(-0.15f + sinf(k * 2.9f) * a * 1.4f, 0.2f + cosf(k * 1.7f) * a * 1.2f - a * a * 0.8f, 0.25f);
                Vec3 sw = m4_mul_point(gm, sp);
                GlowPush sg = { .centerAndSize = v4(sw.x, sw.y, sw.z, 0.42f * (1.0f - a)), .colorInner = v4(1, 0.92f, 0.55f, (1.0f - a) * heat), .colorOuter = v4(1, 0.28f, 0.05f, 0) };
                vk_engine_draw_glow(vk, &sg);
            }
            for (int m = 0; m < 4; m++) {
                float hu = fmodf(lt * 0.55f + (float)m * 0.25f, 1.0f);
                Vec3 hp = m4_mul_point(gm, v3(-0.15f + sinf(t * 2.2f + m) * 0.22f, -0.6f + hu * 2.8f, 0.12f));
                GlowPush hg = { .centerAndSize = v4(hp.x, hp.y, hp.z, 1.15f * (0.4f + 0.6f * hu)),
                                .colorInner = v4(1.0f, 0.42f, 0.12f, 0.36f * heat * (1.0f - hu)),
                                .colorOuter = v4(0.85f, 0.12f, 0.04f, 0.0f) };
                vk_engine_draw_glow(vk, &hg);
            }
        }
        PbrPush pw = sc_make_pbr(gm, v4(0.85f, 0.47f, 0.27f, 0.32f), v4(0.23f, 0.11f, 0.05f, 0.32f), 0.18f, 0.50f, 0, 0);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_low, &pw, 1);
        vk_engine_draw_mesh(vk, ys->m_yt_circ_up, &pw, 1);
        sc_draw_bulb_glass_and_glow(vk, sc, bm, (1.0f - drop) * 0.90f, t, 0.0f);

        // Place callout cleanly top-left above the red-hot bypass bar (never crosses the lightbulb glass!)
        yt_add_callout(st, vp, vk->width, vk->height, m4_mul_point(gm, v3(-0.15f, 1.15f, 0.15f)), -360.0f, -150.0f, "Zero-Resistance Bypass → Fire Hazard!", THEME_CORAL, smoothstepf(cues->short_drop + 0.6f, cues->short_drop + 1.5f, lt) * fade_out);
    }

    // -----------------------------------------------------------------------
    // 16. YT_FUSE: Glass-Tube Fuse Melting Cleanly to Save the Home!
    // -----------------------------------------------------------------------
    else if (sid == YT_FUSE) {
        Mat4 gm = m4_trs(v3(0, 0.05f, 0), v3(0.08f, lerpf(-0.10f, 0.10f, u), 0), v3(1.06f, 1.06f, 1.06f));
        sc_draw_floor_grid(vk, sc, gm, -2.25f);
        yt_draw_contact_shadow(vk, ys, gm, 0.0f, -2.25f, 0.0f, 3.25f, 0.42f);

        float snap_t = yt_get_cues()->fuse_snap;
        int snapped = (lt >= snap_t);
        float surge = snapped ? 0.0f : smoothstepf(snap_t - 4.5f, snap_t, lt);
        float flash = snapped ? fmaxf(0.0f, 1.0f - (lt - snap_t) / 0.55f) : 0.0f;

        // Giant Hero 3D Glass Fuse Centered + Copper Lead Wires & Brass Rim Collars!
        for (int s = -1; s <= 1; s += 2) {
            PbrPush cap = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 2.65f, 0, 0), v3(0,0,PI_F*0.5f), v3(0.56f, 0.95f, 0.56f))),
                                      v4(0.86f, 0.90f, 0.96f, 1.0f), v4(0,0,0,0), 0.18f, 0.92f, 0, 0);
            PbrPush lead = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 3.85f, 0, 0), v3(0,0,PI_F*0.5f), v3(0.11f, 1.65f, 0.11f))),
                                       v4(0.88f, 0.48f, 0.22f, 1.0f), v4(0,0,0,0), 0.22f, 0.90f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &cap, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &lead, 0);
        }
        if (!snapped) {
            Vec3 fc = v3_lerp(v3(0.82f, 0.86f, 0.90f), v3(1.0f, 0.85f, 0.30f), surge);
            PbrPush fil = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0, 0), v3(0,0,PI_F*0.5f), v3(0.075f, 4.4f, 0.075f))),
                                      v4(fc.x, fc.y, fc.z, 1.0f), v4(1.0f, 0.38f, 0.08f, surge * 5.8f), 0.25f, 0.70f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_cyl_closed, &fil, 0);
            // Stream electrons across the ENTIRE fuse assembly (left copper lead -> fuse wire -> right copper lead!)
            for (int i = 0; i < 24; i++) {
                float x = lerpf(-4.55f, 4.55f, fmodf((float)i / 24.0f + lt * (0.14f + surge * 0.44f), 1.0f));
                if (fabsf(x) > 2.15f && fabsf(x) < 3.15f) continue; // hidden inside opaque steel end-caps
                sc_draw_electron_colored(vk, sc, gm, v3(x, 0, 0.12f), 0.84f, v3(1, 0.95f - surge * 0.4f, 1.0f - surge * 0.7f),
                                         v3(lerpf(0.15f, 1.0f, surge), lerpf(0.70f, 0.25f, surge), lerpf(0.96f, 0.06f, surge)), 0.95f);
            }
        } else {
            // Two separated melted stubs with dark molten metal beads + smoky glass scorch inside tube!
            for (int s = -1; s <= 1; s += 2) {
                PbrPush stub = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 1.45f, -0.05f, 0), v3(0,0,PI_F*0.5f - s * 0.14f), v3(0.07f, 1.5f, 0.07f))),
                                           v4(0.42f, 0.46f, 0.54f, 1.0f), v4(1.0f, 0.35f, 0.08f, flash * 2.5f), 0.45f, 0.60f, 0, 0);
                PbrPush bead = sc_make_pbr(m4_mul(gm, m4_trs(v3(s * 0.70f, 0.05f, 0), v3(0,0,0), v3(0.115f, 0.115f, 0.115f))),
                                           v4(0.20f, 0.22f, 0.26f, 1.0f), v4(1.0f, 0.32f, 0.06f, 0.18f + flash * 3.2f), 0.36f, 0.72f, 0, 0);
                vk_engine_draw_mesh(vk, sc->m_cyl_closed, &stub, 0);
                vk_engine_draw_mesh(vk, sc->m_sphere_hi, &bead, 0);
            }
            // Subtle dark smoky scorch puff lingering inside the glass tube at the snap point
            PbrPush scorch = sc_make_pbr(m4_mul(gm, m4_trs(v3(0, 0.12f, 0), v3(0,0,0), v3(0.75f, 0.48f, 0.48f))),
                                         v4(0.14f, 0.16f, 0.20f, 0.30f), v4(0.55f, 0.38f, 0.25f, 0.06f + flash * 0.8f), 0.90f, 0.0f, 0, 0);
            vk_engine_draw_mesh(vk, sc->m_sphere_hi, &scorch, 1);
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
