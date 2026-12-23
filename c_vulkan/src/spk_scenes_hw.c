#include "spk_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define in_span_frac spk_in_span_frac

static void draw_studio_floor(VkEngine *vk, const SpkScene *s, float y_pos) {
    spk_draw_studio_floor(vk, s, y_pos);
}

// ============================================================================
// HARDWARE, ACOUSTICS & HEADPHONES SCENES (SC14 .. SC27) — DYNAMIC CHOREOGRAPHY
// ============================================================================
void spk_render_hw_scene(const SpkScene *s, VkEngine *vk, SpkHudState *hud,
                         int sc_idx, float lt, float dur, float sec,
                         Mat4 *out_vp, Vec3 *out_cam, Vec3 *out_tgt) {
    float fade_in = smoothstepf(0.0f, 0.60f, lt);
    int W = 1920, H = 1080;

    Vec3 cam = v3(0.0f, 1.4f, 6.2f);
    Vec3 tgt = v3(0.0f, 0.0f, 0.0f);

    if (sc_idx == 14) {
        // SC14_SPEAKER_EXPLODED: sweeping camera from rear magnet -> front dustcap, then closing into 180-deg cutaway
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        float ang = -0.55f + 1.05f * u;
        cam = v3(6.6f * sinf(ang), 1.55f - 0.35f * u, 6.6f * cosf(ang));
        tgt = v3(-0.3f + 0.5f * u, 0.1f, 0.0f);
    } else if (sc_idx == 15) {
        // SC15_LORENTZ_VOICE_COIL: smooth push-in into the air gap!
        float push = smoothstepf(0.0f, 8.0f, lt);
        cam = v3_lerp(v3(-0.9f, 0.75f, 5.2f), v3(-1.05f, 0.55f, 4.35f), push);
        tgt = v3(0.55f, -0.05f, 0.0f);
    } else if (sc_idx == 16) {
        // SC16_SUSPENSION_CONE: orbits from side spider/surround view -> front 3/4 Kevlar piston view!
        float u = smoothstepf(12.0f, 18.0f, lt);
        cam = v3_lerp(v3(-0.4f, 1.25f, 5.0f), v3(2.4f, 1.45f, 4.6f), u);
        tgt = v3(0.0f, 0.05f, 0.0f);
    } else if (sc_idx == 17) {
        // SC17_WOOFER_TWEETER_CROSSOVER: smooth orbit with extra headroom below Demo 3 banner!
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        float ang = 0.35f + 0.52f * sinf(u * (float)M_PI);
        cam = v3(6.15f * sinf(ang), 1.48f, 6.15f * cosf(ang));
        tgt = v3(0.0f, 0.16f, 0.0f);
    } else if (sc_idx == 18) {
        // SC18_ACOUSTIC_SHORT_QUIZ2: tracks the driver sliding OUT of the walnut cabinet onto the desk!
        float slide = smoothstepf(0.8f, 3.8f, lt);
        cam = v3_lerp(v3(-0.6f, 1.65f, 6.4f), v3(0.15f, 1.45f, 5.6f), slide);
        tgt = v3(0.1f, 0.0f, 0.0f);
    } else if (sc_idx == 19) {
        cam = v3(0.0f, 1.25f, 7.5f);
        tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 20) {
        // SC20_PRESSURE_CHAMBER: zooms cleanly into ear canal, then slightly tilts to spotlight silicone seal leak!
        float leak = smoothstepf(21.5f, 24.5f, lt);
        cam = v3_lerp(v3(0.0f, 0.95f, 5.1f), v3(-0.35f, 1.15f, 4.35f), leak);
        tgt = v3_lerp(v3(0.0f, 0.15f, 0.0f), v3(-0.15f, 0.20f, 0.0f), leak);
    } else if (sc_idx == 21) {
        float ang = 0.45f + 0.45f * sinf(lt * 0.38f);
        cam = v3(5.1f * sinf(ang), 1.85f, 5.1f * cosf(ang));
        tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 22) {
        float push = smoothstepf(0.0f, 5.0f, lt);
        cam = v3(0.45f * sinf(lt * 0.4f), 0.75f, 4.9f - 0.55f * push);
        tgt = v3(0.05f, 0.08f, 0.0f);
    } else if (sc_idx == 23) {
        cam = v3(0.0f, 1.15f + 0.20f * sinf(lt * 0.35f), 6.8f);
        tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 24) {
        cam = v3(-0.95f, 0.85f, 6.0f);
        tgt = v3(0.42f, 0.0f, 0.0f);
    } else if (sc_idx == 25) {
        // SC25_BLUETOOTH_CODECS: starts wide showing Smartphone beaming radio waves -> zooms into opened Headphone!
        float z = smoothstepf(5.5f, 12.0f, lt);
        cam = v3_lerp(v3(-0.3f, 1.35f, 6.2f), v3(1.1f, 1.25f, 4.4f), z);
        tgt = v3_lerp(v3(0.0f, 0.0f, 0.0f), v3(0.95f, 0.0f, 0.0f), z);
    } else if (sc_idx == 26) {
        // SC26: Elevated rear-top listener view so screen-right = head's RIGHT ear = radar RIGHT = stereo RIGHT!
        cam = v3(-0.35f, 2.75f, 5.75f);
        tgt = v3(0.55f, 0.05f, 0.0f);
    } else {
        // SC27_FINALE_JOURNEY: Sweeping continuous tracking shot along Open Laptop -> PCB -> Cutaway Speaker -> Air -> Eardrum!
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        float x_track = -4.6f + 9.4f * u;
        cam = v3(x_track, 1.55f, 5.1f - 0.5f * sinf(u * (float)M_PI));
        tgt = v3(x_track + 0.55f, 0.0f, 0.0f);
    }

    Mat4 view = mat4_lookat(cam, tgt, v3(0, 1, 0));
    Mat4 proj = mat4_perspective(42.0f * (float)M_PI / 180.0f, (float)W / (float)H, 0.1f, 100.0f);
    Mat4 vp = mat4_mul(proj, view);
    *out_vp = vp; *out_cam = cam; *out_tgt = tgt;

    FrameUBO ubo;
    ubo.viewProj = vp;
    ubo.camPos = v4(cam.x, cam.y, cam.z, 1.0f);
    Vec3 fwd = v3_norm(v3_sub(tgt, cam));
    Vec3 right = v3_norm(v3_cross(fwd, v3(0, 1, 0)));
    Vec3 up = v3_cross(right, fwd);
    ubo.camRight = v4(right.x, right.y, right.z, 0.0f);
    ubo.camUp = v4(up.x, up.y, up.z, 0.0f);
    ubo.bulbLight = v4(0.5f, 2.8f, 3.0f, 2.4f);
    vk_engine_begin_frame(vk, &ubo);

    draw_studio_floor(vk, s, -2.35f);

    if (sc_idx == 14) {
        // SC14_SPEAKER_EXPLODED: Explode sequentially, spotlight voice coil, then snap into 180-deg cutaway!
        hud->act_badge = "ACTE 4 · HARDWARE 3D";
        hud->headline_markup = "Anatomie d'un <span foreground='#FBBF24'>haut-parleur électrodynamique</span>";
        hud->sub_pill_text = "Aimant permanent · Entrefer · Bobine mobile · Spider · Cône";

        float explode = smoothstepf(0.4f, 3.2f, lt) * (1.0f - smoothstepf(dur - 4.5f, dur - 1.2f, lt));
        int cut = (lt > dur * 0.65f) ? 1 : 0;
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-0.35f, 0.1f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.95f, 0.95f, 0.95f))));
        spk_draw_speaker_driver(vk, s, spk_xf, cut, 0.08f * sinf(sec * 4.5f) * (1.0f - explode),
                                explode * 0.88f, smoothstepf(10.0f, 13.0f, lt));

        float cop = smoothstepf(1.8f, 3.2f, lt);
        spk_add_callout(hud, vp, W, H, v3(-1.35f - 0.85f * explode, 0.85f, 0.0f), 320, 260, "Aimant permanent", THEME_CORAL, cop);
        spk_add_callout(hud, vp, W, H, v3(-0.85f + 0.50f * explode, -0.45f, 0.0f), 500, 740, "Bobine mobile (cuivre)", THEME_GOLD, cop);
        spk_add_callout(hud, vp, W, H, v3(-0.15f + 0.90f * explode, 0.95f, 0.0f), 1120, 240, "Spider (centrage)", THEME_GOLD, cop);
        spk_add_callout(hud, vp, W, H, v3(0.45f + 1.40f * explode, 0.65f, 0.0f), 1520, 320, "Cône / Membrane", THEME_CYAN, cop);
    } else if (sc_idx == 15) {
        // SC15_LORENTZ_VOICE_COIL: Pulsing cyan B-field + reversing gold AC current dots + scaling emerald Lorentz arrows!
        hud->act_badge = "ACTE 4 · FORCE DE LORENTZ";
        hud->headline_markup = "Électromagnétisme : la <span foreground='#4ADE80'>force de Lorentz</span>";
        hud->sub_pill_text = "Le courant alternatif pousse et tire la bobine au micron près";

        float sig = 0.72f * sinf(sec * 4.2f) + 0.28f * sinf(sec * 10.5f);
        float exc = 0.24f * sig;
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-1.35f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.12f, 1.12f, 1.12f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 1, exc, 0.0f, 0.50f + 0.50f * fabsf(sig));

        // Radial B-field vectors across air gap
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            spk_draw_arrow(vk, s, v3(-1.78f, sgn * 0.34f, 0.06f), v3(-1.78f, sgn * 0.70f, 0.06f),
                           0.032f, v4(0.22f, 0.84f, 1.0f, 0.95f), 1.2f);
            // Animated golden current-direction dots pulsing on coil cross-section!
            float pulse_r = 0.055f + 0.035f * fabsf(sig);
            Vec4 ccol = (sig >= 0.0f) ? v4(1.0f, 0.82f, 0.18f, 1.0f) : v4(0.98f, 0.42f, 0.25f, 1.0f);
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(-1.62f + exc, sgn * 0.49f, 0.14f)),
                          mat4_scale(v3(pulse_r, pulse_r, pulse_r))), ccol, v4(ccol.x, ccol.y, ccol.z, 1.5f), v4(0.2f, 0.2f, 0, 0));
        }

        // Dynamic bidirectional Lorentz Force arrow!
        float f_len = 0.85f * sig;
        if (fabsf(f_len) > 0.08f) {
            spk_draw_arrow(vk, s, v3(-1.55f + exc, 0.0f, 0.16f), v3(-1.55f + exc + f_len, 0.0f, 0.16f),
                           0.058f, v4(0.29f, 0.95f, 0.52f, 1.0f), 1.4f);
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_LORENTZ_SYNC;
        hud->lab.phase = -sec * 4.2f;
        hud->lab.title = "COURANT I(t) ↔ FORCE & ONDE SONORE";
        hud->lab.badge = "F = I × L × B";
        hud->lab.footer = "2× plus de courant = 2× plus de force";

        spk_add_callout(hud, vp, W, H, v3(-1.78f, 0.62f, 0.08f), 430, 240, "Champ magnétique B (entrefer)", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-1.55f + exc, -0.49f, 0.12f), 460, 740, "Courant alternatif I (bobine)", THEME_GOLD, fade_in);
        hud->formula_banner = "Force de Lorentz :  F = I × L × B";
        hud->formula_opacity = fade_in;
        hud->formula_theme = THEME_GREEN;
    } else if (sc_idx == 16) {
        // SC16_SUSPENSION_CONE: Spider/Surround elastic centering -> Rigid Kevlar piston highlight
        hud->act_badge = "ACTE 4 · MÉCANIQUE";
        hud->headline_markup = "<span foreground='#FBBF24'>Spider</span>, <span foreground='#38BDF8'>Surround</span> &amp; rigidité du cône";
        hud->sub_pill_text = "Double ressort de centrage + membrane légère et ultra-rigide";

        float exc = 0.26f * sinf(sec * 4.0f);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-0.35f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_y(0.22f),
                                        mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.18f, 1.18f, 1.18f)))));
        spk_draw_speaker_driver(vk, s, spk_xf, 1, exc, 0.0f, 0.25f);

        // Glowing axial centering spring arrows on Spider & Surround!
        spk_draw_arrow(vk, s, v3(-0.62f, 0.72f, 0.25f), v3(-0.62f + exc * 1.4f, 0.72f, 0.25f),
                       0.036f, v4(0.98f, 0.78f, 0.18f, 0.9f), 1.2f);
        spk_draw_arrow(vk, s, v3(0.45f, 1.55f, 0.25f), v3(0.45f + exc * 1.4f, 1.55f, 0.25f),
                       0.036f, v4(0.22f, 0.80f, 0.98f, 0.9f), 1.2f);

        spk_add_callout(hud, vp, W, H, v3(-0.62f + exc * 0.6f, 0.72f, 0.1f), 460, 250, "Spider ondulé (centrage axial)", THEME_GOLD, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.45f + exc * 0.5f, 1.55f, 0.1f), 1440, 240, "Surround caoutchouc (suspension)", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.18f + exc, -0.85f, 0.1f), 1420, 760, "Cône Kevlar / Papier / Alu", THEME_GREEN, fade_in);
    } else if (sc_idx == 17) {
        // SC17_WOOFER_TWEETER_CROSSOVER + LIVE DEMO 3: Signal pulses tracing Crossover -> Woofer & Tweeter!
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo3, sec, &demo_on);
        int woofer_active = (!demo_on || dprog < 0.333f || dprog >= 0.666f);
        int tweeter_active = (!demo_on || dprog >= 0.333f);

        hud->act_badge = "ACTE 4 · 2 VOIES & FILTRE";
        hud->headline_markup = "<span foreground='#FB7185'>Woofer</span>, <span foreground='#38BDF8'>Tweeter</span> &amp; filtre Crossover";
        hud->sub_pill_text = "Bobine → graves vers le woofer · Condensateur → aigus vers le tweeter";

        Mat4 mon_xf = mat4_mul(mat4_translate(v3(-0.2f, -0.18f, 0.0f)), mat4_rotate_y(-0.82f));
        bmesh_draw_part(vk, &s->mon, 1, mon_xf, 1.0f);
        bmesh_draw_part(vk, &s->mon, 2, mon_xf, 0.36f);
        for (int k = 3; k <= 10; k++) bmesh_draw_part(vk, &s->mon, k, mon_xf, 1.0f);
        if (s->mon_hw >= 0) bmesh_draw_part(vk, &s->mon, s->mon_hw, mon_xf, 1.0f);

        float w_exc = woofer_active ? 0.22f * sinf(sec * 5.2f) : 0.0f;
        Mat4 woof_xf = mat4_mul(mon_xf, mat4_mul(mat4_translate(v3(0.0f, -0.22f, -1.06f)),
                                mat4_mul(mat4_rotate_x(-(float)M_PI * 0.5f), mat4_scale(v3(0.45f, 0.45f, 0.45f)))));
        spk_draw_speaker_driver(vk, s, woof_xf, 0, w_exc, 0.0f, woofer_active ? 0.7f : 0.0f);

        // Animated glowing energy orbs streaming INSIDE the cabinet from Crossover PCB -> Woofer (red) & Tweeter (cyan)!
        for (int p = 0; p < 4; p++) {
            float u = fmodf(sec * 1.15f + p * 0.25f, 1.0f);
            if (woofer_active) {
                Vec3 lp = v3(-0.25f * (1.0f - u), -0.22f, 0.85f - 1.65f * u);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mon_xf, mat4_mul(mat4_translate(lp), mat4_scale(v3(0.075f, 0.075f, 0.075f)))),
                              v4(0.98f, 0.36f, 0.46f, 1.0f), v4(1.0f, 0.35f, 0.45f, 1.5f), v4(0.2f, 0.2f, 0, 0));
            }
            if (tweeter_active) {
                Vec3 hp = v3(0.24f * (1.0f - u), -0.10f + 1.02f * u, 0.85f - 1.65f * u);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mon_xf, mat4_mul(mat4_translate(hp), mat4_scale(v3(0.065f, 0.065f, 0.065f)))),
                              v4(0.22f, 0.84f, 1.0f, 1.0f), v4(0.22f, 0.85f, 1.0f, 1.5f), v4(0.2f, 0.2f, 0, 0));
            }
        }

        if (woofer_active) {
            float prog = fmodf(sec * 1.1f, 1.0f);
            float r = 0.50f + prog * 0.58f;
            Mat4 wm = mat4_mul(mon_xf, mat4_mul(mat4_translate(v3(0.0f, -0.22f, -1.35f - prog * 1.45f)), mat4_scale(v3(r, r, 1.0f))));
            spk_draw_prim(vk, s->m_torus, wm, v4(0.98f, 0.44f, 0.52f, (1.0f - prog) * 0.8f),
                          v4(0.98f, 0.44f, 0.52f, 1.1f), v4(0.2f, 0.1f, 0, 1.0f));
        }
        if (tweeter_active) {
            float prog = fmodf(sec * 2.4f, 1.0f);
            float r = 0.25f + prog * 0.44f;
            Mat4 tm = mat4_mul(mon_xf, mat4_mul(mat4_translate(v3(0.0f, 0.92f, -1.35f - prog * 1.25f)), mat4_scale(v3(r, r, 1.0f))));
            spk_draw_prim(vk, s->m_torus, tm, v4(0.22f, 0.78f, 0.98f, (1.0f - prog) * 0.85f),
                          v4(0.22f, 0.78f, 0.98f, 1.1f), v4(0.2f, 0.1f, 0, 1.0f));
        }

        spk_add_callout(hud, vp, W, H, v3(0.65f, 0.77f, -0.75f), 1460, 290, "Tweeter dôme soie (> 2,5 kHz)", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.65f, -0.43f, -0.75f), 1460, 740, "Woofer (< 2,5 kHz)", THEME_CORAL, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-0.75f, -0.43f, 0.65f), 380, 560, "Filtre Crossover (Bobine + Condo)", THEME_GOLD, fade_in);

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO EN DIRECT · FILTRE CROSSOVER 2 VOIES";
            if (dprog < 0.333f) hud->demo_stage_label = "1. Woofer (Extrême grave < 250 Hz · Basses profondes)";
            else if (dprog < 0.666f) hud->demo_stage_label = "2. Tweeter seul (Passe-haut > 2,5 kHz · Aigus cristallins)";
            else hud->demo_stage_label = "3. Woofer + Tweeter réunis (Spectre complet !)";
        }
    } else if (sc_idx == 18) {
        // SC18_ACOUSTIC_SHORT_QUIZ2: Driver physically slides OUT of the walnut cabinet onto a studio table!
        int q_on = 0;
        in_span_frac(s->ev_quiz2, sec, &q_on);
        int revealed = (sec > s->ev_quiz2.end);

        hud->act_badge = "ACTE 4 · ACOUSTIQUE";
        hud->headline_markup = revealed
            ? "Le <span foreground='#FB7185'>court-circuit acoustique</span>"
            : "Énigme : un haut-parleur <span foreground='#FBBF24'>sans caisson</span>";
        hud->sub_pill_text = revealed
            ? "L'onde avant (+) contourne le bord et annule l'onde arrière (-)"
            : "Les basses sont-elles plus fortes… ou disparaissent-elles ?";

        // Walnut cabinet fades away to the left as the speaker slides out onto the open table!
        float out_t = smoothstepf(0.6f, 3.6f, lt);
        float cab_a = clampf(1.0f - smoothstepf(2.2f, 4.8f, lt), 0.0f, 1.0f);
        if (cab_a > 0.04f) {
            Mat4 cab_xf = mat4_mul(mat4_translate(v3(-1.4f - 1.8f * out_t, -0.1f, 0.0f)),
                                   mat4_mul(mat4_rotate_y(-(float)M_PI * 0.5f), mat4_scale(v3(0.82f, 0.82f, 0.82f))));
            bmesh_draw_part(vk, &s->mon, 0, cab_xf, cab_a);
        }

        // Studio wooden table slab under the bare speaker
        spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(0.0f, -1.92f, 0.0f)), mat4_scale(v3(6.8f, 0.18f, 3.4f))),
                      v4(0.22f, 0.16f, 0.12f, 1.0f), v4(0, 0, 0, 0), v4(0.45f, 0.05f, 0, 0));

        float exc = 0.22f * sinf(sec * 4.2f);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(0.2f * out_t, -0.05f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.02f, 1.02f, 1.02f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.25f);

        // Front (+) coral particles curving around rim into Rear (-) cyan depression & canceling!
        for (int i = 0; i < 18; i++) {
            float u = fmodf((float)i / 18.0f + sec * 0.72f, 1.0f);
            float sgn = (i % 2 == 0) ? 1.0f : -1.0f;
            float ang = u * (float)M_PI;
            float rx = 0.2f * out_t + 1.68f * cosf(ang);
            float ry = -0.05f + sgn * (0.35f + 1.55f * sinf(ang));
            Vec4 col = (u < 0.45f) ? v4(0.98f, 0.44f, 0.52f, 0.92f)
                                   : (revealed && u > 0.72f ? v4(1.0f, 1.0f, 1.0f, (1.0f - u) * 3.5f) : v4(0.22f, 0.74f, 0.97f, 0.92f));
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(rx, ry, 0.15f)), mat4_scale(v3(0.095f, 0.095f, 0.095f))),
                          col, v4(col.x, col.y, col.z, 1.15f), v4(0.2f, 0.2f, 0, 0));
        }

        spk_add_callout(hud, vp, W, H, v3(1.4f, 0.25f, 0.0f), 1480, 320, "Onde avant (+ surpression)", THEME_CORAL, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-1.2f, 0.25f, 0.0f), 430, 320, "Onde arrière (- dépression)", THEME_CYAN, fade_in);

        if (q_on) {
            hud->quiz_opacity = 1.0f;
            hud->quiz_secs = fmaxf(0.1f, s->ev_quiz2.end - sec);
            hud->quiz_prompt = "Sans caisson : basses plus fortes ou disparues ?";
        }
    } else if (sc_idx == 19) {
        // SC19_ENCLOSURE_BASS_REFLEX: Animated internal rear waves (absorbed in wool vs Helmholtz phase-flipped port!)
        hud->act_badge = "ACTE 4 · ENCEINTES";
        hud->headline_markup = "Caisson <span foreground='#38BDF8'>Clos</span>  vs  <span foreground='#4ADE80'>Bass-Reflex</span>";
        hud->sub_pill_text = "L'évent accordé (Helmholtz) retourne l'onde arrière pour booster les basses";

        hud->split.enabled = 1; hud->split.opacity = fade_in;
        hud->split.left_title = "ENCEINTE CLOSE";
        hud->split.left_sub = "Onde arrière absorbée par la laine acoustique";
        hud->split.left_theme = THEME_CYAN;
        hud->split.right_title = "BASS-REFLEX (HELMHOLTZ)";
        hud->split.right_sub = "L'évent renvoie l'onde arrière en phase !";
        hud->split.right_theme = THEME_GREEN;

        Mat4 left_xf = mat4_mul(mat4_translate(v3(-2.35f, -0.15f, 0.0f)),
                                mat4_mul(mat4_rotate_y(-1.05f), mat4_scale(v3(0.75f, 0.75f, 0.75f))));
        bmesh_draw_part(vk, &s->mon, 1, left_xf, 1.0f);
        bmesh_draw_part(vk, &s->mon, 2, left_xf, 0.35f);
        bmesh_draw_part(vk, &s->mon, 11, left_xf, 1.0f);
        Mat4 lw = mat4_mul(left_xf, mat4_mul(mat4_translate(v3(0.0f, -0.1f, -1.06f)),
                           mat4_mul(mat4_rotate_x(-(float)M_PI * 0.5f), mat4_scale(v3(0.45f, 0.45f, 0.45f)))));
        spk_draw_speaker_driver(vk, s, lw, 0, 0.18f * sinf(sec * 4.5f), 0.0f, 0.0f);

        // Animated coral rear waves radiating backward into the acoustic wool and damping out!
        for (int p = 0; p < 4; p++) {
            float prog = fmodf(sec * 1.05f + p / 4.0f, 1.0f);
            float fade = (1.0f - prog) * (1.0f - prog);
            float rad = 0.24f + prog * 0.30f;
            Mat4 am = mat4_mul(left_xf, mat4_mul(mat4_translate(v3(0.0f, -0.10f, -0.55f + prog * 1.45f)),
                               mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, am, v4(0.98f, 0.44f, 0.52f, fade * 0.85f),
                          v4(0.98f, 0.44f, 0.52f, 1.1f * fade), v4(0.2f, 0.1f, 0, 1.0f));
        }

        Mat4 right_xf = mat4_mul(mat4_translate(v3(2.25f, -0.15f, 0.0f)),
                                 mat4_mul(mat4_rotate_y(-1.25f), mat4_scale(v3(0.75f, 0.75f, 0.75f))));
        bmesh_draw_part(vk, &s->mon, 1, right_xf, 1.0f);
        bmesh_draw_part(vk, &s->mon, 2, right_xf, 0.35f);
        bmesh_draw_part(vk, &s->mon, 6, right_xf, 1.0f);
        Mat4 rw = mat4_mul(right_xf, mat4_mul(mat4_translate(v3(0.0f, -0.1f, -1.06f)),
                           mat4_mul(mat4_rotate_x(-(float)M_PI * 0.5f), mat4_scale(v3(0.45f, 0.45f, 0.45f)))));
        spk_draw_speaker_driver(vk, s, rw, 0, 0.20f * sinf(sec * 4.5f), 0.0f, 0.3f);

        // Animated green Helmholtz port wave rings firing out in lockstep with the right woofer!
        for (int p = 0; p < 5; p++) {
            float prog = fmodf(sec * 1.2f + p / 5.0f, 1.0f);
            float rad = 0.16f + prog * 0.45f;
            Mat4 rm = mat4_mul(mat4_translate(v3(3.15f + prog * 1.25f, -1.03f, 0.25f + prog * 0.35f)),
                               mat4_mul(mat4_rotate_y((float)M_PI * 0.42f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.29f, 0.92f, 0.52f, (1.0f - prog) * 0.88f),
                          v4(0.29f, 0.92f, 0.52f, 1.2f), v4(0.2f, 0.1f, 0, 1.0f));
        }
    } else if (sc_idx == 20) {
        // SC20_PRESSURE_CHAMBER: Sealed ear canal -> at "la moindre fuite d'air", silicone tip tilts & bass leaks out!
        float leak = smoothstepf(22.0f, 24.5f, lt);
        hud->act_badge = "ACTE 5 · CASQUES & IEM";
        hud->headline_markup = (leak < 0.5f)
            ? "Le secret des écouteurs : la <span foreground='#38BDF8'>chambre de pression</span>"
            : "La <span foreground='#FB7185'>moindre fuite d'air</span> coupe les basses !";
        hud->sub_pill_text = "Quelques millilitres d'air scellés suffisent pour descendre à 20 Hz !";

        Mat4 iem_xf = mat4_mul(mat4_translate(v3(-0.75f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.15f, 1.15f, 1.15f))));
        // When leaking, IEM + silicone tip slightly pull back & tilt so air visibly escapes!
        Mat4 tip_xf = mat4_mul(iem_xf, mat4_mul(mat4_translate(v3(0.0f, -0.28f * leak, 0.0f)), mat4_rotate_z(0.18f * leak)));
        float drum_flex = 0.08f * (1.0f - 0.85f * leak) * sinf(sec * 6.0f);

        bmesh_draw_part(vk, &s->hp, s->hp_iem_shell, tip_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_iem_tip, tip_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ear_drum,
                        mat4_mul(iem_xf, mat4_translate(v3(0, drum_flex, 0))), 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ear_canal, iem_xf, 1.0f);

        // Organic uncorrelated 3D air molecule cloud filling the sealed ear canal!
        for (int i = 0; i < 34; i++) {
            float h1 = fmodf(fabsf(sinf((float)(i + 1) * 12.9898f) * 43758.5453f), 1.0f);
            float h2 = fmodf(fabsf(sinf((float)(i + 1) * 78.233f) * 19341.123f), 1.0f);
            float h3 = fmodf(fabsf(sinf((float)(i + 1) * 39.425f) * 28411.731f), 1.0f);
            float ang = h2 * 2.0f * (float)M_PI;
            float r = 0.05f + 0.30f * sqrtf(h3);
            float px = 0.12f + h1 * 1.26f + 0.11f * (1.0f - 0.85f * leak) * sinf(sec * 6.0f - h1 * 1.6f);
            float py = r * sinf(ang) + 0.02f * sinf(sec * 3.1f + i);
            float pz = r * cosf(ang) + 0.02f * cosf(sec * 2.7f + i);
            if (leak > 0.2f && i < 8) {
                // Escaping bass pressure particles leaking out past the tilted silicone seal!
                float lu = fmodf(sec * 1.3f + i / 8.0f, 1.0f);
                px = -0.15f - lu * 1.35f;
                py = 0.52f + lu * 0.88f + 0.10f * sinf(i * 2.3f);
                pz = 0.14f * cosf(i * 1.9f);
            }
            float press = (0.5f + 0.5f * sinf(sec * 6.0f)) * (1.0f - 0.7f * leak);
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(px, py, pz)), mat4_scale(v3(0.054f, 0.054f, 0.054f))),
                          v4(0.25f + 0.72f * press, 0.72f, 0.98f - 0.5f * press, 0.92f),
                          v4(0.35f + 0.6f * press, 0.70f, 0.95f, 0.85f), v4(0.2f, 0.2f, 0, 0));
        }

        spk_add_callout(hud, vp, W, H, v3(-1.15f, 0.55f, 0.0f), 390, 260, "Écouteur 10 mm", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-0.15f, 0.62f, 0.0f), 820, 220, leak > 0.5f ? "Fuite d'air → perte des basses !" : "Embout silicone étanche", leak > 0.5f ? THEME_CORAL : THEME_GREEN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(1.55f, 0.45f, 0.0f), 1480, 290, "Tympan", THEME_CORAL, fade_in);
    } else if (sc_idx == 21) {
        // SC21_PLANAR_MAGNETIC: Peeling open magnets + current pulses racing along zigzag gold trace + uniform Lorentz vectors!
        hud->act_badge = "ACTE 5 · TRANSDUCTEURS";
        hud->headline_markup = "Technologie <span foreground='#FBBF24'>Planaire-Magnétique</span>";
        hud->sub_pill_text = "Un film plus fin qu'un cheveu entre deux grilles d'aimants : zéro déformation";

        float sep = 0.62f * smoothstepf(0.4f, 2.6f, lt);
        float pist = 0.16f * sinf(sec * 5.2f);
        Mat4 pl_xf = mat4_mul(mat4_rotate_x(0.35f), mat4_scale(v3(1.15f, 1.15f, 1.15f)));
        bmesh_draw_part(vk, &s->hp, s->hp_planar_frame, pl_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_planar_mag_f,
                        mat4_mul(pl_xf, mat4_translate(v3(0, sep, 0))), 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_planar_mag_b,
                        mat4_mul(pl_xf, mat4_translate(v3(0, -sep, 0))), 1.0f);
        Mat4 d_xf = mat4_mul(pl_xf, mat4_translate(v3(0, pist, 0)));
        bmesh_draw_part(vk, &s->hp, s->hp_planar_trace, d_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_planar_film, d_xf, 1.0f);

        // Uniform emerald Lorentz arrows pushing evenly across the whole flat surface!
        float f_dir = (pist >= 0.0f) ? 1.0f : -1.0f;
        for (int gx = -1; gx <= 1; gx++) {
            Vec3 p0 = v3(gx * 0.72f, pist, 0.25f);
            Vec3 p1 = v3(gx * 0.72f, pist + 0.45f * f_dir, 0.25f);
            spk_draw_arrow(vk, s, p0, p1, 0.035f, v4(0.29f, 0.95f, 0.52f, 0.95f), 1.2f);
        }

        spk_add_callout(hud, vp, W, H, v3(0.8f, 0.8f + sep, 0.0f), 1460, 260, "Grilles d'aimants néodyme", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-0.7f, pist, 0.4f), 430, 560, "Film ultra-fin + piste dorée", THEME_GOLD, fade_in);
    } else if (sc_idx == 22) {
        // SC22_BALANCED_ARMATURE: Rocking magnetic reed + acoustic rings popping out the top nozzle spout!
        hud->act_badge = "ACTE 5 · TRANSDUCTEURS";
        hud->headline_markup = "L'<span foreground='#38BDF8'>Armature Équilibrée</span> (Balanced Armature)";
        hud->sub_pill_text = "Un micro-transducteur grand comme un grain de riz (jusqu'à 8 par oreille)";

        float rock = 0.095f * sinf(sec * 7.5f);
        Mat4 ba_xf = mat4_scale(v3(1.15f, 1.15f, 1.15f));
        bmesh_draw_part(vk, &s->hp, s->hp_ba_shell, ba_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ba_mags, ba_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ba_coil, ba_xf, 1.0f);
        Mat4 reed_xf = mat4_mul(ba_xf, mat4_mul(mat4_translate(v3(-0.95f, -0.05f, 0)),
                       mat4_mul(mat4_rotate_z(rock), mat4_translate(v3(0.95f, 0.05f, 0)))));
        bmesh_draw_part(vk, &s->hp, s->hp_ba_arm, reed_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ba_mem,
                        mat4_mul(ba_xf, mat4_translate(v3(0, rock * 1.45f, 0))), 1.0f);

        // Acoustic wave rings emerging upward out of the top nozzle spout (x = +0.98, y = +1.35)!
        for (int r = 0; r < 3; r++) {
            float prog = fmodf(sec * 1.5f + r / 3.0f, 1.0f);
            float rad = 0.24f + prog * 0.45f;
            Mat4 rm = mat4_mul(mat4_translate(v3(0.98f, 1.38f + prog * 0.85f, 0.0f)),
                               mat4_mul(mat4_rotate_x((float)M_PI * 0.5f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.29f, 0.92f, 0.55f, (1.0f - prog) * 0.85f),
                          v4(0.29f, 0.92f, 0.55f, 1.2f), v4(0.2f, 0.1f, 0, 1.0f));
        }

        spk_add_callout(hud, vp, W, H, v3(-0.52f, -0.05f, 0.0f), 410, 290, "Micro-bobine de commande", THEME_GOLD, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.50f, 0.0f, 0.0f), 1460, 560, "Languette magnétique + aimants", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.25f, 0.56f, 0.0f), 1440, 240, "Micro-membrane", THEME_GREEN, fade_in);
    } else if (sc_idx == 23) {
        // SC23_OPEN_VS_CLOSED: Split-screen Closed vs Open-Back Blender headphone earcups!
        hud->act_badge = "ACTE 5 · ACOUSTIQUE CASQUE";
        hud->headline_markup = "Casque <span foreground='#FB7185'>Fermé</span>  vs  Casque <span foreground='#38BDF8'>Ouvert</span>";
        hud->sub_pill_text = "Isolation & basses marquées vs scène sonore naturelle et aérée";

        hud->split.enabled = 1; hud->split.opacity = fade_in;
        hud->split.left_title = "CASQUE FERMÉ";
        hud->split.left_sub = "Coque pleine · Isolation · Réflexions internes";
        hud->split.left_theme = THEME_CORAL;
        hud->split.right_title = "CASQUE OUVERT";
        hud->split.right_sub = "Grille ajourée · Onde arrière libre · Scène large";
        hud->split.right_theme = THEME_CYAN;

        Mat4 cl_xf = mat4_mul(mat4_translate(v3(-2.15f, -0.1f, 0.0f)),
                              mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.95f, 0.95f, 0.95f))));
        bmesh_draw_part(vk, &s->hp, s->hp_earpad_cut, cl_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_cup_closed_cut, cl_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_baffle_cut, cl_xf, 1.0f);
        spk_draw_speaker_driver(vk, s, mat4_mul(cl_xf, mat4_scale(v3(0.32f, 0.32f, 0.32f))), 1, 0.14f * sinf(sec * 5.0f), 0.0f, 0.2f);
        float bounce = fabsf(sinf(sec * 4.5f));
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(-2.45f - 0.35f * bounce, -0.1f, 0.1f)), mat4_scale(v3(0.12f, 0.12f, 0.12f))),
                      v4(0.98f, 0.44f, 0.52f, 0.92f), v4(0.98f, 0.44f, 0.52f, 1.2f), v4(0.2f, 0.2f, 0, 0));

        Mat4 op_xf = mat4_mul(mat4_translate(v3(2.35f, -0.1f, 0.0f)),
                              mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.95f, 0.95f, 0.95f))));
        bmesh_draw_part(vk, &s->hp, s->hp_earpad_cut, op_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_cup_open_cut, op_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_open_grille_cut, op_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_baffle_cut, op_xf, 1.0f);
        spk_draw_speaker_driver(vk, s, mat4_mul(op_xf, mat4_scale(v3(0.32f, 0.32f, 0.32f))), 1, 0.14f * sinf(sec * 5.0f), 0.0f, 0.2f);
        for (int r = 0; r < 3; r++) {
            float prog = fmodf(sec * 0.9f + r / 3.0f, 1.0f);
            float rad = 0.42f + prog * 0.60f;
            Mat4 rm = mat4_mul(mat4_translate(v3(1.55f - prog * 1.15f, -0.1f, 0.0f)),
                               mat4_mul(mat4_rotate_y((float)M_PI * 0.5f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.22f, 0.78f, 0.98f, (1.0f - prog) * 0.78f),
                          v4(0.22f, 0.78f, 0.98f, 1.1f), v4(0.2f, 0.1f, 0, 1.0f));
        }
    } else if (sc_idx == 24) {
        // SC24_ANC_PHASE + LIVE DEMO 4: Incoming Blue Noise + Red 180° Anti-Wave -> Flattens to Calm Green Line!
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo4, sec, &demo_on);
        float anc_mix = demo_on ? smoothstepf(0.35f, 0.56f, dprog) : smoothstepf(dur * 0.35f, dur * 0.62f, lt);

        hud->act_badge = "ACTE 6 · ANC";
        hud->headline_markup = "Réduction de Bruit Active (<span foreground='#4ADE80'>ANC · 180°</span>)";
        hud->sub_pill_text = "Onde bruit (+) + Anti-onde inversée (-) = Silence par interférence destructive";

        Mat4 cup_xf = mat4_mul(mat4_translate(v3(-1.35f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.12f, 1.12f, 1.12f))));
        bmesh_draw_part(vk, &s->hp, s->hp_earpad_cut, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_cup_closed_cut, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_baffle_cut, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_anc_dsp, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_mic_ext, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_mic_int, cup_xf, 1.0f);
        spk_draw_speaker_driver(vk, s, mat4_mul(cup_xf, mat4_scale(v3(0.34f, 0.34f, 0.34f))), 1, 0.14f * sinf(sec * 5.0f), 0.0f, 0.3f);

        // Incoming blue noise wave + Red 180-deg anti-wave inside earcup + Calm green sum!
        spk_draw_wave_3d(vk, s, v3(-3.2f, 0.0f, 0.2f), 1.65f, 0.42f, 2.0f, -sec * 4.5f, 32, 0.045f,
                         v4(0.22f, 0.74f, 0.97f, 0.95f), 0.95f, 0, 0.0f);
        if (anc_mix > 0.05f) {
            spk_draw_wave_3d(vk, s, v3(-0.35f, 0.0f, 0.15f), 1.25f, -0.34f * anc_mix, 2.0f, -sec * 4.5f, 24, 0.032f,
                             v4(0.98f, 0.36f, 0.46f, 0.78f * anc_mix), 1.0f, 0, 0.0f);
        }
        spk_draw_wave_3d(vk, s, v3(-0.35f, 0.0f, 0.28f), 1.25f, 0.38f * (1.0f - 0.92f * anc_mix), 2.0f, -sec * 4.5f, 24, 0.045f,
                         v4(0.29f, 0.92f, 0.52f, 0.98f), 1.1f, 0, 0.0f);

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_ANC_CANCEL;
        hud->lab.phase = -sec * 4.5f;
        hud->lab.param1 = anc_mix;
        hud->lab.title = "INTERFÉRENCE DESTRUCTIVE (ANC)";
        hud->lab.badge = anc_mix > 0.5f ? "ANC ACTIF ✓" : "BRUIT AVION";
        hud->lab.footer = "Bruit (bleu) + Anti-onde 180° (rouge) = 0 (vert)";

        spk_add_callout(hud, vp, W, H, v3(-2.30f, 0.15f, -0.5f), 420, 260, "Micro externe (Feedforward)", THEME_GOLD, fade_in);
        spk_add_callout(hud, vp, W, H, v3(-1.75f, 0.50f, -0.4f), 490, 740, "Puce DSP temps réel", THEME_GREEN, fade_in);

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO EN DIRECT · RÉDUCTION DE BRUIT ACTIVE";
            if (dprog < 0.36f) hud->demo_stage_label = "1. Bruit de cabine d'avion (ANC désactivé)";
            else if (dprog < 0.58f) hud->demo_stage_label = "2. Activation de l'anti-onde inversée à 180°…";
            else hud->demo_stage_label = "3. Interférence destructive : quasi-silence !";
        }
    } else if (sc_idx == 25) {
        // SC25_BLUETOOTH_CODECS: Blender Smartphone beaming radio waves -> Exploded Bluetooth Headphone!
        hud->act_badge = "ACTE 6 · SANS-FIL";
        hud->headline_markup = "L'ordinateur caché dans un <span foreground='#38BDF8'>casque Bluetooth</span>";
        hud->sub_pill_text = "Smartphone → Paquets radio (SBC/AAC/LDAC) → DSP + DAC + Classe D + Batterie";

        // Smartphone on the left transmitting wireless packets!
        Mat4 ph_xf = mat4_mul(mat4_translate(v3(-2.85f, -0.1f, 0.25f)), mat4_rotate_y(0.45f));
        spk_draw_smartphone(vk, s, ph_xf, 0.0f);

        float exp = 0.62f * smoothstepf(2.5f, 6.5f, lt);
        Mat4 cup_xf = mat4_mul(mat4_translate(v3(1.15f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(1.12f, 1.12f, 1.12f))));
        bmesh_draw_part(vk, &s->hp, s->hp_cup_closed_cut, mat4_mul(cup_xf, mat4_translate(v3(0, -exp, 0))), 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_anc_dsp, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_bt_batt, cup_xf, 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_baffle_cut, mat4_mul(cup_xf, mat4_translate(v3(0, exp * 0.4f, 0))), 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_earpad_cut, mat4_mul(cup_xf, mat4_translate(v3(0, exp * 0.7f, 0))), 1.0f);
        spk_draw_speaker_driver(vk, s, mat4_mul(cup_xf, mat4_mul(mat4_translate(v3(0, exp * 0.4f, 0)), mat4_scale(v3(0.35f, 0.35f, 0.35f)))), 1, 0.10f * sinf(sec * 5.0f), 0.0f, 0.25f);

        // Wireless Bluetooth radio arcs traveling from Smartphone (-2.2) -> Headphone (+0.2)!
        for (int r = 0; r < 5; r++) {
            float prog = fmodf(sec * 1.1f + r / 5.0f, 1.0f);
            float rx = -2.15f + prog * 2.15f;
            float rad = 0.28f + prog * 0.55f;
            Mat4 rm = mat4_mul(mat4_translate(v3(rx, 0.05f, 0.15f)),
                               mat4_mul(mat4_rotate_y((float)M_PI * 0.5f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.22f, 0.68f, 1.0f, (1.0f - prog * 0.4f) * 0.82f),
                          v4(0.22f, 0.68f, 1.0f, 1.2f), v4(0.2f, 0.1f, 0, 1.0f));
        }

        spk_add_callout(hud, vp, W, H, v3(-1.2f, 0.55f, 0.15f), 420, 260, "Paquets radio (SBC / AAC / LDAC)", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.80f, 0.55f, -0.4f), 1460, 250, "Puce DSP + DAC + Classe D", THEME_GREEN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(0.75f, -0.45f, -0.4f), 1460, 740, "Batterie Lithium", THEME_GOLD, fade_in);
    } else if (sc_idx == 26) {
        // SC26_SPATIAL_HRTF + LIVE DEMO 5: Orbiting sound orb pulsing acoustic wavefront rings to Left/Right pinnae!
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo5, sec, &demo_on);
        float az = demo_on ? (dprog * 2.0f * (float)M_PI) : fmodf(lt * 0.75f, 2.0f * (float)M_PI);

        hud->act_badge = "ACTE 6 · AUDIO SPATIAL";
        hud->headline_markup = "Audio Spatial &amp; <span foreground='#FBBF24'>Binaural (HRTF)</span>";
        hud->sub_pill_text = "ITD (micro-retard) · ILD (ombre tête) · Filtre du pavillon de l'oreille";

        // Rotate head 180 deg so it faces forward (-Z), matching listener perspective, radar, and stereo L/R audio!
        Mat4 head_xf = mat4_mul(mat4_translate(v3(-1.05f, -0.05f, 0.0f)),
                                mat4_mul(mat4_rotate_y((float)M_PI), mat4_scale(v3(1.15f, 1.15f, 1.15f))));
        bmesh_draw_part(vk, &s->elec, s->elec_head, head_xf, 1.0f);
        bmesh_draw_part(vk, &s->elec, s->elec_ears, head_xf, 1.0f);

        float r_orb = 2.05f;
        // az = 0 (front/-Z) -> +pi/2 (right/+X) -> pi (back/+Z) -> 3pi/2 (left/-X)
        Vec3 orb = v3(-1.05f + r_orb * sinf(az), 0.24f, -r_orb * cosf(az));
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(orb), mat4_scale(v3(0.24f, 0.24f, 0.24f))),
                      v4(1.0f, 0.84f, 0.22f, 1.0f), v4(1.0f, 0.82f, 0.20f, 1.8f), v4(0.2f, 0.2f, 0, 0));
        // Expanding glowing acoustic pulse ring around sound orb!
        float p_rad = 0.25f + fmodf(sec * 2.2f, 1.0f) * 0.75f;
        spk_draw_prim(vk, s->m_torus, mat4_mul(mat4_translate(orb), mat4_mul(mat4_rotate_x((float)M_PI * 0.5f), mat4_scale(v3(p_rad, p_rad, 1.0f)))),
                      v4(1.0f, 0.82f, 0.20f, (1.0f - (p_rad - 0.25f) / 0.75f) * 0.85f),
                      v4(1.0f, 0.82f, 0.20f, 1.3f), v4(0.2f, 0.1f, 0, 1.0f));

        Vec3 ear_L = v3(-1.05f - 0.96f, 0.18f, 0.0f);
        Vec3 ear_R = v3(-1.05f + 0.96f, 0.18f, 0.0f);
        float s_az = sinf(az);
        // Direct line-of-sight arrow to nearer ear; curved diffraction dots around head for shadowed ear (never pierces skull!)
        if (s_az >= -0.15f) {
            spk_draw_arrow(vk, s, orb, ear_R, 0.032f, v4(0.98f, 0.44f, 0.52f, 0.95f), 1.15f);
        } else {
            for (int k = 1; k < 8; k++) {
                float u = (float)k / 8.0f;
                Vec3 pt = v3_lerp(orb, ear_R, u);
                pt.y += 0.95f * sinf(u * (float)M_PI);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(pt), mat4_scale(v3(0.036f, 0.036f, 0.036f))),
                              v4(0.98f, 0.44f, 0.52f, 0.48f), v4(0.98f, 0.44f, 0.52f, 0.75f), v4(0.2f, 0.2f, 0, 0));
            }
        }
        if (s_az <= 0.15f) {
            spk_draw_arrow(vk, s, orb, ear_L, 0.032f, v4(0.22f, 0.78f, 0.98f, 0.95f), 1.15f);
        } else {
            for (int k = 1; k < 8; k++) {
                float u = (float)k / 8.0f;
                Vec3 pt = v3_lerp(orb, ear_L, u);
                pt.y += 0.95f * sinf(u * (float)M_PI);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(pt), mat4_scale(v3(0.036f, 0.036f, 0.036f))),
                              v4(0.22f, 0.78f, 0.98f, 0.48f), v4(0.22f, 0.78f, 0.98f, 0.75f), v4(0.2f, 0.2f, 0, 0));
            }
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_HRTF_POLAR;
        hud->lab.param1 = az;
        hud->lab.title = "RADAR BINAURAL (HRTF 360°)";
        hud->lab.badge = demo_on ? "CASQUE REQUIS" : "ITD + ILD";
        hud->lab.footer = "2 haut-parleurs recréent un espace 3D complet";

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO BINAURALE 360° · METTEZ UN CASQUE !";
            if (dprog < 0.25f) hud->demo_stage_label = "Position : DEVANT → DROITE (retard oreille gauche)";
            else if (dprog < 0.50f) hud->demo_stage_label = "Position : DROITE → DERRIÈRE (filtre pavillon arrière)";
            else if (dprog < 0.75f) hud->demo_stage_label = "Position : DERRIÈRE → GAUCHE (retard oreille droite)";
            else hud->demo_stage_label = "Position : GAUCHE → DEVANT (tour complet 360° !)";
        }
    } else {
        // SC27_FINALE_JOURNEY: Open Blender Laptop RAM -> DAC/Class-D PCB -> Cutaway Speaker -> Air -> Eardrum!
        hud->act_badge = "CONCLUSION";
        hud->headline_markup = "Des <span foreground='#38BDF8'>mathématiques</span> transformées en <span foreground='#FBBF24'>musique</span>";
        hud->sub_pill_text = "PC (RAM) → Ring Buffer → DAC → Ampli → Force de Lorentz → Air → Tympan";

        // 1) Open Aluminum Laptop at x = -4.8 (NO floating RAM stick!)
        Mat4 lap_xf = mat4_mul(mat4_translate(v3(-4.8f, -1.60f, 0.0f)), mat4_scale(v3(0.62f, 0.62f, 0.62f)));
        spk_draw_laptop(vk, s, lap_xf, 1.0f, 1.0f);

        // 2) Audio DAC + Class-D PCB at x = -1.2
        Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-1.2f, -0.35f, 0.0f)), mat4_scale(v3(0.62f, 0.62f, 0.62f)));
        spk_draw_audio_pcb(vk, s, pcb_xf, 0.0f);

        // 3) Cutaway Blender Speaker Driver at x = +2.3
        float exc = 0.20f * sinf(sec * 5.0f);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(2.3f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 1, exc, 0.0f, 0.55f);

        // 4) Eardrum & translucent ear canal at x = +5.2!
        Mat4 ear_xf = mat4_mul(mat4_translate(v3(4.5f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        bmesh_draw_part(vk, &s->hp, s->hp_ear_drum,
                        mat4_mul(ear_xf, mat4_translate(v3(0, 0.08f * sinf(sec * 5.0f), 0))), 1.0f);
        bmesh_draw_part(vk, &s->hp, s->hp_ear_canal, ear_xf, 1.0f);

        // 5) Blazing golden note particle riding through the entire chain!
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        float note_x = -5.0f + 10.8f * u;
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(note_x, 0.25f + 0.15f * sinf(sec * 8.0f), 0.55f)),
                      mat4_scale(v3(0.20f, 0.20f, 0.20f))),
                      v4(1.0f, 0.88f, 0.30f, 1.0f), v4(1.0f, 0.82f, 0.20f, 1.9f), v4(0.2f, 0.2f, 0, 0));

        // 6) Radiating acoustic wave rings between speaker and eardrum!
        for (int r = 0; r < 5; r++) {
            float prog = fmodf(sec * 0.9f + r / 5.0f, 1.0f);
            float rad = 0.45f + prog * 0.85f;
            Mat4 rm = mat4_mul(mat4_translate(v3(3.15f + prog * 1.95f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_y((float)M_PI * 0.5f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.29f, 0.87f, 0.50f, (1.0f - prog) * 0.78f),
                          v4(0.29f, 0.87f, 0.50f, 1.2f), v4(0.2f, 0.1f, 0, 1.0f));
        }
    }
}

void spk_scene_render_frame(SpkScene *s, VkEngine *vk, SpkHudCairo *hud, float sec, uint8_t **out_rgba) {
    int sc_idx = SPK_SCENE_COUNT - 1;
    for (int i = 0; i < SPK_SCENE_COUNT; i++) {
        if (sec < s->scenes[i].end || i == SPK_SCENE_COUNT - 1) {
            sc_idx = i;
            break;
        }
    }
    float lt = fmaxf(0.0f, sec - s->scenes[sc_idx].start);
    float dur = fmaxf(0.5f, s->scenes[sc_idx].dur);

    SpkHudState hst;
    memset(&hst, 0, sizeof(hst));
    hst.progress = clampf(sec / fmaxf(s->total_dur, 1.0f), 0.0f, 1.0f);
    hst.head_opacity = smoothstepf(0.0f, 0.45f, lt) * (1.0f - smoothstepf(dur - 0.35f, dur, lt));
    hst.sub_opacity = hst.head_opacity;

    float dim_in = 1.0f - smoothstepf(0.0f, 0.25f, lt);
    float dim_out = (sc_idx < SPK_SCENE_COUNT - 1) ? smoothstepf(dur - 0.25f, dur, lt) : smoothstepf(dur - 0.9f, dur, lt);
    hst.transition_dim = fmaxf(dim_in, dim_out) * 0.88f;

    Mat4 vp;
    Vec3 cam, tgt;
    if (sc_idx <= 13) {
        spk_render_sw_scene(s, vk, &hst, sc_idx, lt, dur, sec, &vp, &cam, &tgt);
    } else {
        spk_render_hw_scene(s, vk, &hst, sc_idx, lt, dur, sec, &vp, &cam, &tgt);
    }

    uint8_t *rgba = vk_engine_end_frame_readback(vk);
    spk_hud_draw_and_composite(hud, rgba, &hst);
    *out_rgba = rgba;
}
