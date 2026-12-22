#include "spk_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float in_span_frac(SpkTimeSpan sp, float sec, int *active) {
    if (sp.dur > 0.05f && sec >= sp.start && sec <= sp.end) {
        if (active) *active = 1;
        return clampf((sec - sp.start) / sp.dur, 0.0f, 1.0f);
    }
    if (active) *active = 0;
    return 0.0f;
}

// Tiny JSON float extractor for scenes_fr.json (reliable, zero external deps)
static int parse_scenes_json(SpkScene *s, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "Failed to open %s\n", path); return -1; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return -1; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);

    char *p = strstr(buf, "\"total_dur\"");
    if (p) sscanf(p, "\"total_dur\"%*[^0-9]%f", &s->total_dur);

    const char *scene_ids[SPK_SCENE_COUNT] = {
        "SC00_HOOK", "SC01_AIR_MOLECULES", "SC02_FREQ_AMP", "SC03_FOURIER_SUPERPOSITION",
        "SC04_SAMPLING_NYQUIST", "SC05_QUANTIZATION_BITS", "SC06_PCM_MEMORY", "SC07_COMPRESSION_MP3",
        "SC08_OS_MIXER_QUIZ1", "SC09_RING_BUFFER_DMA", "SC10_I2S_CLOCK", "SC11_DAC_RECONSTRUCTION",
        "SC12_AMP_CLASS_AB", "SC13_AMP_CLASS_D", "SC14_SPEAKER_EXPLODED", "SC15_LORENTZ_VOICE_COIL",
        "SC16_SUSPENSION_CONE", "SC17_WOOFER_TWEETER_CROSSOVER", "SC18_ACOUSTIC_SHORT_QUIZ2",
        "SC19_ENCLOSURE_BASS_REFLEX", "SC20_PRESSURE_CHAMBER", "SC21_PLANAR_MAGNETIC",
        "SC22_BALANCED_ARMATURE", "SC23_OPEN_VS_CLOSED", "SC24_ANC_PHASE",
        "SC25_BLUETOOTH_CODECS", "SC26_SPATIAL_HRTF", "SC27_FINALE_JOURNEY"
    };

    for (int i = 0; i < SPK_SCENE_COUNT; i++) {
        char pat[64];
        snprintf(pat, sizeof(pat), "\"%s\"", scene_ids[i]);
        char *q = strstr(buf, pat);
        if (q) {
            char *st = strstr(q, "\"start\"");
            char *en = strstr(q, "\"end\"");
            char *du = strstr(q, "\"dur\"");
            if (st) sscanf(st, "\"start\"%*[^0-9]%f", &s->scenes[i].start);
            if (en) sscanf(en, "\"end\"%*[^0-9]%f", &s->scenes[i].end);
            if (du) sscanf(du, "\"dur\"%*[^0-9]%f", &s->scenes[i].dur);
        }
    }

    struct { const char *key; SpkTimeSpan *dst; } evs[] = {
        {"\"demo1_fourier_additive\"",  &s->ev_demo1},
        {"\"demo2_aliasing_bitcrush\"", &s->ev_demo2},
        {"\"demo3_crossover_split\"",   &s->ev_demo3},
        {"\"demo4_anc_cancellation\"",  &s->ev_demo4},
        {"\"demo5_binaural_360\"",      &s->ev_demo5},
        {"\"quiz1_clipping\"",          &s->ev_quiz1},
        {"\"quiz2_acoustic_short\"",    &s->ev_quiz2},
    };
    for (int i = 0; i < 7; i++) {
        char *q = strstr(buf, evs[i].key);
        if (q) {
            char *st = strstr(q, "\"start\"");
            char *en = strstr(q, "\"end\"");
            char *du = strstr(q, "\"dur\"");
            if (st) sscanf(st, "\"start\"%*[^0-9]%f", &evs[i].dst->start);
            if (en) sscanf(en, "\"end\"%*[^0-9]%f", &evs[i].dst->end);
            if (du) sscanf(du, "\"dur\"%*[^0-9]%f", &evs[i].dst->dur);
        }
    }

    free(buf);
    return 0;
}

int spk_scene_init(SpkScene *s, VkEngine *vk, const char *scenes_json_path, const char *assets_dir) {
    memset(s, 0, sizeof(*s));
    if (parse_scenes_json(s, scenes_json_path) != 0) return -1;

    char p[512];
    snprintf(p, sizeof(p), "%s/speaker_driver.bmesh", assets_dir);
    if (bmesh_load(vk, &s->drv, p) != 0) return -1;
    snprintf(p, sizeof(p), "%s/studio_monitor.bmesh", assets_dir);
    if (bmesh_load(vk, &s->mon, p) != 0) return -1;
    snprintf(p, sizeof(p), "%s/headphones_pack.bmesh", assets_dir);
    if (bmesh_load(vk, &s->hp, p) != 0) return -1;
    snprintf(p, sizeof(p), "%s/electronics_pack.bmesh", assets_dir);
    if (bmesh_load(vk, &s->elec, p) != 0) return -1;

    // Cache speaker_driver sub-mesh indices
    s->drv_basket     = bmesh_find(&s->drv, "basket");
    s->drv_basket_cut = bmesh_find(&s->drv, "basket_cut");
    s->drv_pole       = bmesh_find(&s->drv, "pole_yoke");
    s->drv_pole_cut   = bmesh_find(&s->drv, "pole_yoke_cut");
    s->drv_mag        = bmesh_find(&s->drv, "magnet");
    s->drv_mag_cut    = bmesh_find(&s->drv, "magnet_cut");
    s->drv_top        = bmesh_find(&s->drv, "top_plate");
    s->drv_top_cut    = bmesh_find(&s->drv, "top_plate_cut");
    s->drv_former     = bmesh_find(&s->drv, "coil_former");
    s->drv_former_cut = bmesh_find(&s->drv, "coil_former_cut");
    s->drv_wire       = bmesh_find(&s->drv, "coil_wire");
    s->drv_wire_cut   = bmesh_find(&s->drv, "coil_wire_cut");
    s->drv_spider     = bmesh_find(&s->drv, "spider");
    s->drv_spider_cut = bmesh_find(&s->drv, "spider_cut");
    s->drv_cone       = bmesh_find(&s->drv, "cone");
    s->drv_cone_cut   = bmesh_find(&s->drv, "cone_cut");
    s->drv_surr       = bmesh_find(&s->drv, "surround");
    s->drv_surr_cut   = bmesh_find(&s->drv, "surround_cut");
    s->drv_dust       = bmesh_find(&s->drv, "dustcap");
    s->drv_dust_cut   = bmesh_find(&s->drv, "dustcap_cut");
    s->drv_bolts      = bmesh_find(&s->drv, "bolts");
    s->drv_bolts_cut  = bmesh_find(&s->drv, "bolts_cut");

    // Procedural primitives
    MeshData m;
    mesh_init(&m); mesh_gen_sphere(&m, 1.0f, 12, 8); s->m_sphere = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_box(&m, 1.0f, 1.0f, 1.0f); s->m_box = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_cylinder(&m, 1.0f, 1.0f, 1.0f, 24, 0, 0.0f, 2.0f * (float)M_PI); s->m_cyl = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_cone(&m, 1.0f, 1.0f, 20); s->m_cone = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_torus(&m, 1.0f, 0.08f, 36, 12); s->m_torus = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_plane(&m, 1.0f, 1.0f); s->m_plane = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    printf("Loaded 4 Blender .bmesh packs (%d+%d+%d+%d = %d parts) + 6 primitives, total_dur=%.2fs\n",
           s->drv.count, s->mon.count, s->hp.count, s->elec.count,
           s->drv.count + s->mon.count + s->hp.count + s->elec.count, s->total_dur);
    return 0;
}

void spk_draw_prim(VkEngine *vk, int mesh_id, Mat4 model, Vec4 col, Vec4 emis, Vec4 matp) {
    PbrPush p;
    p.model = model;
    p.baseColor = col;
    p.emissive = emis;
    p.matParams = matp;
    int trans = (col.w < 0.99f || matp.z > 0.5f) ? 1 : 0;
    vk_engine_draw_mesh(vk, mesh_id, &p, trans);
}

static Mat4 align_y_to_dir(Vec3 pos, Vec3 dir, float sx, float sy, float sz) {
    Vec3 up = v3_norm(dir);
    Vec3 ref = (fabsf(up.y) < 0.95f) ? v3(0, 1, 0) : v3(1, 0, 0);
    Vec3 right = v3_norm(v3_cross(ref, up));
    Vec3 fwd = v3_cross(up, right);
    Mat4 m = mat4_identity();
    m.m[0] = right.x * sx; m.m[1] = right.y * sx; m.m[2] = right.z * sx;
    m.m[4] = up.x * sy;    m.m[5] = up.y * sy;    m.m[6] = up.z * sy;
    m.m[8] = fwd.x * sz;   m.m[9] = fwd.y * sz;   m.m[10] = fwd.z * sz;
    m.m[12] = pos.x;       m.m[13] = pos.y;       m.m[14] = pos.z;
    return m;
}

void spk_draw_arrow(VkEngine *vk, const SpkScene *s, Vec3 from, Vec3 to, float rad, Vec4 col, float emis_i) {
    Vec3 diff = v3_sub(to, from);
    float len = v3_len(diff);
    if (len < 0.01f) return;
    Vec3 dir = v3_scale(diff, 1.0f / len);
    float head_l = fminf(len * 0.36f, rad * 4.5f);
    float shaft_l = len - head_l;
    Vec4 em = v4(col.x, col.y, col.z, emis_i);
    Vec4 mp = v4(0.30f, 0.25f, 0.0f, 0.0f);
    if (shaft_l > 0.01f) {
        Vec3 mid = v3_add(from, v3_scale(dir, shaft_l * 0.5f));
        spk_draw_prim(vk, s->m_cyl, align_y_to_dir(mid, dir, rad, shaft_l, rad), col, em, mp);
    }
    Vec3 hpos = v3_add(from, v3_scale(dir, shaft_l + head_l * 0.5f));
    spk_draw_prim(vk, s->m_cone, align_y_to_dir(hpos, dir, rad * 2.3f, head_l, rad * 2.3f), col, em, mp);
}

void spk_draw_wave_3d(VkEngine *vk, const SpkScene *s, Vec3 origin, float len, float amp, float freq,
                      float phase, int count, float rad, Vec4 col, float emis_i, int mode, float param) {
    Vec4 em = v4(col.x, col.y, col.z, emis_i);
    Vec4 mp = v4(0.28f, 0.20f, 0.0f, 0.0f);
    for (int i = 0; i < count; i++) {
        float u = (float)i / (float)(count - 1);
        float x = origin.x + (u - 0.5f) * len;
        float val = 0.0f;
        if (mode == 0) {
            val = sinf(u * freq * 2.0f * (float)M_PI + phase);
        } else if (mode == 1) {
            // Fourier sum of param harmonics (1..5)
            for (int h = 1; h <= 5; h++) {
                float g = clampf(param - (float)(h - 1), 0.0f, 1.0f);
                val += (g / (float)h) * sinf(u * freq * h * 2.0f * (float)M_PI + phase * h);
            }
            val *= 0.72f;
        } else if (mode == 2) {
            // Quantized to param levels
            float raw = sinf(u * freq * 2.0f * (float)M_PI + phase);
            float half_l = fmaxf(1.5f, param * 0.5f);
            val = roundf(raw * half_l) / half_l;
        } else if (mode == 3) {
            // Clipped wave (param = gain)
            val = clampf(param * sinf(u * freq * 2.0f * (float)M_PI + phase), -1.0f, 1.0f);
        }
        float y = origin.y + amp * val;
        Mat4 m = mat4_mul(mat4_translate(v3(x, y, origin.z)), mat4_scale(v3(rad, rad, rad)));
        spk_draw_prim(vk, s->m_sphere, m, col, em, mp);
    }
}

void spk_draw_speaker_driver(VkEngine *vk, const SpkScene *s, Mat4 base_xf, int cutaway,
                             float excursion, float explode, float highlight_coil) {
    // In Vulkan Y-up coords, speaker axis is +Y (cone faces +Y)!
    // explode (0..1) separates every Blender component cleanly along Y!
    int ib = cutaway ? s->drv_basket_cut : s->drv_basket;
    int ip = cutaway ? s->drv_pole_cut   : s->drv_pole;
    int im = cutaway ? s->drv_mag_cut    : s->drv_mag;
    int it = cutaway ? s->drv_top_cut    : s->drv_top;
    int ifm = cutaway ? s->drv_former_cut: s->drv_former;
    int iw = cutaway ? s->drv_wire_cut   : s->drv_wire;
    int isp = cutaway ? s->drv_spider_cut: s->drv_spider;
    int ic = cutaway ? s->drv_cone_cut   : s->drv_cone;
    int isr = cutaway ? s->drv_surr_cut  : s->drv_surr;
    int idc = cutaway ? s->drv_dust_cut  : s->drv_dust;
    int ibo = cutaway ? s->drv_bolts_cut : s->drv_bolts;

    bmesh_draw_part(vk, &s->drv, ip,  mat4_mul(base_xf, mat4_translate(v3(0, -1.35f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, im,  mat4_mul(base_xf, mat4_translate(v3(0, -0.85f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, it,  mat4_mul(base_xf, mat4_translate(v3(0, -0.35f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ib,  mat4_mul(base_xf, mat4_translate(v3(0,  0.10f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ibo, mat4_mul(base_xf, mat4_translate(v3(0,  0.22f * explode, 0))), 1.0f);

    // Moving assembly (voice coil + spider + cone + surround + dustcap) moves by `excursion`!
    // Skip internal coil/former when assembled and closed (completely occluded by magnet/cone/dustcap!)
    if (cutaway || explode > 0.01f) {
        Mat4 m_coil = mat4_mul(base_xf, mat4_translate(v3(0, excursion + 0.55f * explode, 0)));
        bmesh_draw_part(vk, &s->drv, ifm, m_coil, 1.0f);
        if (highlight_coil > 0.01f) {
            Vec4 base = v4(0.96f, 0.50f, 0.16f, 1.0f);
            Vec4 emis = v4(1.0f, 0.55f, 0.12f, 0.90f * highlight_coil);
            bmesh_draw_part_tint(vk, &s->drv, iw, m_coil, base, emis, 1.0f);
        } else {
            bmesh_draw_part(vk, &s->drv, iw, m_coil, 1.0f);
        }
    }

    // Spider & Surround flex slightly with excursion
    bmesh_draw_part(vk, &s->drv, isp, mat4_mul(base_xf, mat4_translate(v3(0, excursion * 0.60f + 0.95f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ic,  mat4_mul(base_xf, mat4_translate(v3(0, excursion + 1.45f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, isr, mat4_mul(base_xf, mat4_translate(v3(0, excursion * 0.55f + 1.85f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, idc, mat4_mul(base_xf, mat4_translate(v3(0, excursion + 2.25f * explode, 0))), 1.0f);
}

void spk_add_callout(SpkHudState *hud, Mat4 viewProj, int W, int H,
                     Vec3 world_pt, float box_x, float box_y,
                     const char *text, CalloutTheme theme, float opacity) {
    if (hud->callout_count >= SPK_MAX_CALLOUTS || opacity <= 0.01f) return;
    Vec4 clip = mat4_mul_v4(viewProj, v4(world_pt.x, world_pt.y, world_pt.z, 1.0f));
    if (clip.w <= 0.01f) return;
    float ndc_x = clip.x / clip.w;
    float ndc_y = clip.y / clip.w;
    SpkCallout *c = &hud->callouts[hud->callout_count++];
    c->anchor_x = (ndc_x * 0.5f + 0.5f) * (float)W;
    c->anchor_y = (ndc_y * 0.5f + 0.5f) * (float)H; // Vulkan projection already flips Y
    c->box_x = box_x;
    c->box_y = box_y;
    c->text = text;
    c->theme = theme;
    c->opacity = opacity;
}

static void draw_studio_floor(VkEngine *vk, const SpkScene *s, float y_pos) {
    // Sleek dark reflective studio plinth
    Mat4 fm = mat4_mul(mat4_translate(v3(0, y_pos, 0)), mat4_scale(v3(32.0f, 1.0f, 32.0f)));
    spk_draw_prim(vk, s->m_plane, fm, v4(0.03f, 0.045f, 0.085f, 1.0f), v4(0, 0, 0, 0), v4(0.28f, 0.35f, 0.0f, 0.0f));
}

// ============================================================================
// SOFTWARE & SIGNAL SCENES (SC00 .. SC13)
// ============================================================================
void spk_render_sw_scene(const SpkScene *s, VkEngine *vk, SpkHudState *hud,
                         int sc_idx, float lt, float dur, float sec,
                         Mat4 *out_vp, Vec3 *out_cam, Vec3 *out_tgt) {
    float fade_in = smoothstepf(0.0f, 0.65f, lt);
    int W = 1920, H = 1080;

    // Default studio camera per scene
    Vec3 cam = v3(0.0f, 1.4f, 6.2f);
    Vec3 tgt = v3(0.0f, 0.1f, 0.0f);

    if (sc_idx == 0) {
        // SC00_HOOK: Macro oscillating Blender speaker driver -> pulls back to air waves + RAM matrix
        float pull = smoothstepf(0.0f, dur * 0.85f, lt);
        cam = v3(-1.4f + 2.8f * pull, 1.2f + 0.4f * pull, 4.2f + 2.2f * pull);
        tgt = v3(0.4f * pull, 0.0f, 0.0f);
    } else if (sc_idx == 1) {
        cam = v3(0.0f, 1.1f, 6.8f); tgt = v3(0.6f, 0.0f, 0.0f);
    } else if (sc_idx == 2) {
        cam = v3(0.0f, 1.0f, 7.2f); tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 3) {
        cam = v3(-1.2f, 1.4f, 6.6f); tgt = v3(0.8f, 0.0f, 0.0f);
    } else if (sc_idx == 4 || sc_idx == 5) {
        cam = v3(-0.8f, 1.0f, 6.2f); tgt = v3(0.8f, 0.0f, 0.0f);
    } else if (sc_idx == 6) {
        cam = v3(-1.0f + 0.8f * sinf(lt * 0.35f), 1.5f, 5.8f); tgt = v3(0.7f, 0.0f, 0.0f);
    } else if (sc_idx == 7) {
        cam = v3(-1.4f, 1.8f, 6.4f); tgt = v3(0.7f, 0.1f, 0.0f);
    } else if (sc_idx == 8) {
        cam = v3(-0.9f, 1.1f, 6.2f); tgt = v3(0.8f, 0.0f, 0.0f);
    } else if (sc_idx == 9) {
        cam = v3(0.4f * sinf(lt * 0.4f), 2.8f, 5.2f); tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 10 || sc_idx == 11) {
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-1.6f + 1.2f * u, 2.4f - 0.3f * u, 4.4f); tgt = v3(0.5f, 0.1f, 0.0f);
    } else if (sc_idx == 12 || sc_idx == 13) {
        cam = v3(0.8f, 2.2f, 4.8f); tgt = v3(1.1f, 0.1f, 0.0f);
    }

    Mat4 view = mat4_lookat(cam, tgt, v3(0, 1, 0));
    Mat4 proj = mat4_perspective(42.0f * (float)M_PI / 180.0f, (float)W / (float)H, 0.1f, 100.0f);
    Mat4 vp = mat4_mul(proj, view);
    *out_vp = vp; *out_cam = cam; *out_tgt = tgt;

    // Upload frame UBO and begin Vulkan render pass
    FrameUBO ubo;
    ubo.viewProj = vp;
    ubo.camPos = v4(cam.x, cam.y, cam.z, 1.0f);
    Vec3 fwd = v3_norm(v3_sub(tgt, cam));
    Vec3 right = v3_norm(v3_cross(fwd, v3(0, 1, 0)));
    Vec3 up = v3_cross(right, fwd);
    ubo.camRight = v4(right.x, right.y, right.z, 0.0f);
    ubo.camUp = v4(up.x, up.y, up.z, 0.0f);
    ubo.bulbLight = v4(0.0f, 2.6f, 2.5f, 2.2f);
    vk_engine_begin_frame(vk, &ubo);

    draw_studio_floor(vk, s, -2.25f);

    if (sc_idx == 0) {
        // SC00_HOOK
        hud->act_badge = "OUVERTURE";
        hud->headline_markup = "Le paradoxe de la <span foreground='#38BDF8'>membrane unique</span>";
        hud->sub_pill_text = "Comment une liste de nombres recrée tout un orchestre ?";

        float exc = 0.14f * sinf(sec * 7.5f) + 0.06f * sinf(sec * 19.0f);
        // Rotate Blender speaker so cone faces +X (toward air molecules on right)
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-1.8f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.95f, 0.95f, 0.95f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.25f);

        // Acoustic wave rings radiating forward (+X)
        for (int r = 0; r < 6; r++) {
            float prog = fmodf(sec * 0.9f + r / 6.0f, 1.0f);
            float rx = -0.65f + prog * 4.4f;
            float rad = 0.65f + prog * 1.35f;
            float a = (1.0f - prog) * 0.55f;
            Mat4 rm = mat4_mul(mat4_translate(v3(rx, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_y((float)M_PI * 0.5f), mat4_scale(v3(rad, rad, 1.0f))));
            spk_draw_prim(vk, s->m_torus, rm, v4(0.22f, 0.78f, 0.98f, a),
                          v4(0.22f, 0.78f, 0.98f, 0.9f), v4(0.25f, 0.1f, 0, 1.0f));
        }

        // Floating RAM stick in background right with DRAM chips facing camera!
        Mat4 ram_xf = mat4_mul(mat4_translate(v3(2.1f, -0.45f, -0.6f)),
                               mat4_mul(mat4_rotate_y((float)M_PI - 0.35f + 0.15f * sinf(sec * 0.6f)), mat4_scale(v3(0.68f, 0.68f, 0.68f))));
        for (int k = 0; k < 3; k++) bmesh_draw_part(vk, &s->elec, k, ram_xf, 1.0f);

        spk_add_callout(hud, vp, W, H, v3(-1.8f, 1.35f, 0.0f), 390, 250, "Membrane unique (avant / arrière)", THEME_CYAN, fade_in);
        spk_add_callout(hud, vp, W, H, v3(2.1f, -0.2f, -0.8f), 1460, 720, "Liste de nombres en mémoire", THEME_GOLD, smoothstepf(4.0f, 6.0f, lt));
    } else if (sc_idx == 1) {
        // SC01_AIR_MOLECULES: Longitudinal compression/rarefaction wave in 3D air particles!
        hud->act_badge = "ACTE 1 · PHYSIQUE";
        hud->headline_markup = "Le son : une <span foreground='#38BDF8'>vague de pression</span> dans l'air";
        hud->sub_pill_text = "Les molécules vibrent sur place — l'onde file à 343 m/s";

        float k_wave = 2.6f;
        float omega = 5.5f;
        float exc = 0.22f * sinf(omega * sec);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-3.3f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.0f);

        // 280 air molecules in a 3D cylindrical volume (x from -2.1 to +4.2)
        for (int i = 0; i < 280; i++) {
            float u = (float)(i % 28) / 27.0f;
            int ring = i / 28;
            float ang = ring * 2.39996f + (i % 7) * 0.45f;
            float r = 0.20f + 0.95f * sqrtf((float)(ring + 1) / 10.5f);
            float x0 = -2.0f + u * 6.0f;
            float phase = omega * sec - k_wave * (x0 + 2.0f);
            float dx = 0.26f * sinf(phase);
            float press = cosf(phase); // +1 compression (warm coral), -1 rarefaction (deep cyan)

            int is_gold = (i == 124); // Featured golden molecule oscillating in place!
            Vec3 p = v3(x0 + dx, r * sinf(ang), r * cosf(ang));
            float rad = is_gold ? 0.13f : 0.055f;
            Vec4 col = is_gold
                ? v4(0.99f, 0.82f, 0.18f, 1.0f)
                : v4(0.32f + 0.60f * fmaxf(0.0f, press), 0.58f - 0.15f * fabsf(press), 0.95f - 0.50f * fmaxf(0.0f, press), 0.92f);
            Vec4 em = is_gold ? v4(1.0f, 0.80f, 0.15f, 1.2f) : v4(col.x, col.y, col.z, 0.35f);
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(p), mat4_scale(v3(rad, rad, rad))),
                          col, em, v4(0.25f, 0.15f, 0, 0));
            if (is_gold) {
                spk_add_callout(hud, vp, W, H, p, 1080, 240, "Molécule témoin : oscille sur place !", THEME_GOLD, smoothstepf(6.0f, 8.0f, lt));
            }
        }
        // Synchronized pressure wave curve below
        spk_draw_wave_3d(vk, s, v3(1.0f, -1.55f, 0.2f), 5.8f, 0.35f, 2.5f, -omega * sec, 64, 0.045f,
                         v4(0.29f, 0.87f, 0.50f, 1.0f), 0.65f, 0, 0.0f);
        hud->formula_banner = "Vitesse du son dans l'air (20 °C)  =  343 m/s  (≈ 1 235 km/h)";
        hud->formula_opacity = smoothstepf(4.0f, 5.5f, lt);
        hud->formula_theme = THEME_CYAN;
    } else if (sc_idx == 2) {
        // SC02_FREQ_AMP: Split-screen Low Frequency (60 Hz) vs High Frequency (4 000 Hz)
        hud->act_badge = "ACTE 1 · PHYSIQUE";
        hud->headline_markup = "<span foreground='#38BDF8'>Fréquence (Hz)</span>  &amp;  <span foreground='#FBBF24'>Amplitude (dB)</span>";
        hud->sub_pill_text = "Oreille humaine : 20 Hz (graves) → 20 000 Hz (aigus)";

        hud->split.enabled = 1;
        hud->split.opacity = fade_in;
        hud->split.left_title = "BASSE FRÉQUENCE · 60 Hz";
        hud->split.left_sub = "Oscillations lentes · Grand débattement";
        hud->split.left_theme = THEME_CORAL;
        hud->split.right_title = "HAUTE FRÉQUENCE · 4 000 Hz";
        hud->split.right_sub = "Oscillations rapides · Vagues serrées";
        hud->split.right_theme = THEME_CYAN;

        // Left: slow large excursion driver + stretched wave
        float exc_l = 0.26f * sinf(sec * 3.0f);
        Mat4 xf_l = mat4_mul(mat4_translate(v3(-2.8f, 0.0f, 0.0f)),
                             mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.75f, 0.75f, 0.75f))));
        spk_draw_speaker_driver(vk, s, xf_l, 0, exc_l, 0.0f, 0.0f);
        spk_draw_wave_3d(vk, s, v3(-1.35f, -1.25f, 0.3f), 2.5f, 0.42f, 1.3f, -sec * 3.0f, 44, 0.045f,
                         v4(0.98f, 0.44f, 0.52f, 1.0f), 0.75f, 0, 0.0f);

        // Right: fast subtle excursion tweeter + tight wave
        float exc_r = 0.08f * sinf(sec * 22.0f);
        Mat4 xf_r = mat4_mul(mat4_translate(v3(1.1f, 0.0f, 0.0f)),
                             mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.45f, 0.45f, 0.45f))));
        spk_draw_speaker_driver(vk, s, xf_r, 0, exc_r, 0.0f, 0.0f);
        spk_draw_wave_3d(vk, s, v3(2.45f, -1.25f, 0.3f), 2.5f, 0.28f, 6.2f, -sec * 12.0f, 64, 0.038f,
                         v4(0.22f, 0.74f, 0.97f, 1.0f), 0.75f, 0, 0.0f);
    } else if (sc_idx == 3) {
        // SC03_FOURIER_SUPERPOSITION + LIVE DEMO 1!
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo1, sec, &demo_on);
        float nh = demo_on ? (1.0f + dprog * 4.5f) : (1.0f + 3.0f * smoothstepf(2.0f, 9.0f, lt));

        hud->act_badge = "ACTE 1 · FOURIER";
        hud->headline_markup = "Superposition : <span foreground='#FBBF24'>plusieurs instruments, une seule onde</span>";
        hud->sub_pill_text = "Les pressions s'additionnent : le timbre naît des harmoniques";

        // 3D stacked harmonic waves merging into the speaker driver on the left!
        float exc = 0.14f * sinf(sec * 5.0f) + 0.06f * sinf(sec * 10.0f) + 0.04f * sinf(sec * 15.0f);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-2.6f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.2f);

        spk_draw_wave_3d(vk, s, v3(0.2f, 1.05f, -0.4f), 3.6f, 0.26f, 2.0f, -sec * 4.0f, 52, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.85f), 0.7f, 0, 0.0f);
        if (nh > 1.5f)
            spk_draw_wave_3d(vk, s, v3(0.2f, 0.35f, -0.4f), 3.6f, 0.16f, 4.0f, -sec * 8.0f, 56, 0.032f,
                             v4(0.98f, 0.75f, 0.14f, 0.85f), 0.7f, 0, 0.0f);
        if (nh > 2.5f)
            spk_draw_wave_3d(vk, s, v3(0.2f, -0.25f, -0.4f), 3.6f, 0.11f, 6.0f, -sec * 12.0f, 60, 0.028f,
                             v4(0.98f, 0.44f, 0.52f, 0.85f), 0.7f, 0, 0.0f);
        // Combined sum wave in bold gold-green!
        spk_draw_wave_3d(vk, s, v3(0.2f, -1.05f, 0.2f), 3.6f, 0.42f, 2.0f, -sec * 4.0f, 72, 0.052f,
                         v4(0.29f, 0.92f, 0.55f, 1.0f), 0.95f, 1, nh);

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_FOURIER_ADDITIVE;
        hud->lab.phase = -sec * 3.5f;
        hud->lab.param1 = nh;
        hud->lab.title = "SYNTHÈSE ADDITIVE (FOURIER)";
        hud->lab.badge = demo_on ? "DÉMO LIVE" : "220 Hz + Hn";
        hud->lab.footer = "Onde somme = Fondamentale + Harmoniques";

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO EN DIRECT · SUPERPOSITION HARMONIQUE";
            if (dprog < 0.22f) hud->demo_stage_label = "1. Onde sinusoïdale pure (220 Hz)";
            else if (dprog < 0.48f) hud->demo_stage_label = "2. + Harmoniques 2 & 3 (timbre riche)";
            else if (dprog < 0.74f) hud->demo_stage_label = "3. + Harmoniques 4 & 5 (brillance)";
            else hud->demo_stage_label = "4. + Grosse caisse superposée sur la même courbe !";
        }
    } else if (sc_idx == 4) {
        // SC04_SAMPLING_NYQUIST: 3D laser sampler + aliasing demo
        hud->act_badge = "ACTE 2 · SOFTWARE";
        hud->headline_markup = "Échantillonnage : <span foreground='#FBBF24'>44 100</span> mesures / seconde";
        hud->sub_pill_text = "Théorème de Nyquist-Shannon : f_échantillonnage ≥ 2 × f_max";

        float alias_t = smoothstepf(dur * 0.62f, dur * 0.78f, lt);
        float n_samps = 24.0f - 18.5f * alias_t;

        // Continuous analog wave (cyan)
        spk_draw_wave_3d(vk, s, v3(-1.1f, 0.1f, 0.0f), 4.6f, 0.95f, 3.0f, -sec * 2.2f, 80, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.55f), 0.65f, 0, 0.0f);
        // Discrete vertical sample pillars (gold)
        int ns_int = (int)roundf(n_samps);
        for (int k = 0; k <= ns_int; k++) {
            float u = (float)k / (float)ns_int;
            float x = -1.1f + (u - 0.5f) * 4.6f;
            float y = 0.1f + 0.95f * sinf(u * 3.0f * 2.0f * (float)M_PI - sec * 2.2f);
            float h = fabsf(y - 0.1f);
            if (h > 0.03f) {
                Mat4 pm = mat4_mul(mat4_translate(v3(x, 0.1f + (y - 0.1f) * 0.5f, 0.0f)),
                                   mat4_scale(v3(0.025f, h, 0.025f)));
                spk_draw_prim(vk, s->m_cyl, pm, v4(0.98f, 0.75f, 0.14f, 0.85f), v4(0.98f, 0.75f, 0.14f, 0.6f), v4(0.3f, 0.4f, 0, 0));
            }
            Mat4 dm = mat4_mul(mat4_translate(v3(x, y, 0.0f)), mat4_scale(v3(0.075f, 0.075f, 0.075f)));
            spk_draw_prim(vk, s->m_sphere, dm, v4(1.0f, 0.85f, 0.22f, 1.0f), v4(1.0f, 0.85f, 0.22f, 1.1f), v4(0.2f, 0.2f, 0, 0));
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_SAMPLING_ALIAS;
        hud->lab.phase = -sec * 2.2f;
        hud->lab.param1 = n_samps;
        hud->lab.title = alias_t > 0.5f ? "ALIASING (SOUS-ÉCHANTILLONNÉ)" : "ÉCHANTILLONNAGE NYQUIST";
        hud->lab.badge = alias_t > 0.5f ? "6 kHz ⚠" : "44,1 kHz ✓";
        hud->lab.footer = alias_t > 0.5f ? "Fausses basses créées par repliement !" : "44 100 Hz > 2 × 20 000 Hz";
    } else if (sc_idx == 5) {
        // SC05_QUANTIZATION_BITS + LIVE DEMO 2 (48kHz/16-bit -> 6kHz -> 3-bit!)
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo2, sec, &demo_on);
        float levels = 8.0f;
        if (!demo_on) {
            if (lt < dur * 0.35f) levels = 8.0f;
            else if (lt < dur * 0.68f) levels = 18.0f;
            else levels = 32.0f;
        } else {
            if (dprog < 0.33f) levels = 32.0f;
            else if (dprog < 0.66f) levels = 16.0f;
            else levels = 6.0f;
        }

        hud->act_badge = "ACTE 2 · SOFTWARE";
        hud->headline_markup = "Quantification : <span foreground='#FB7185'>8-bit</span> vs <span foreground='#4ADE80'>16-bit</span> vs <span foreground='#38BDF8'>24-bit</span>";
        hud->sub_pill_text = "16-bit = 65 536 niveaux (-32 768 à +32 767)";

        // Horizontal 3D quantization glass shelves + quantized 3D waveform
        int n_sh = (levels < 10.0f) ? 6 : 12;
        for (int j = 0; j < n_sh; j++) {
            float y = -0.95f + 1.90f * ((float)j / (float)(n_sh - 1));
            Mat4 sm = mat4_mul(mat4_translate(v3(-1.1f, y, -0.35f)), mat4_scale(v3(4.4f, 0.015f, 0.6f)));
            spk_draw_prim(vk, s->m_box, sm, v4(0.98f, 0.75f, 0.14f, 0.25f), v4(0.98f, 0.75f, 0.14f, 0.2f), v4(0.3f, 0.1f, 0, 0));
        }
        spk_draw_wave_3d(vk, s, v3(-1.1f, 0.0f, 0.05f), 4.4f, 0.95f, 2.0f, -sec * 2.5f, 76, 0.052f,
                         v4(0.98f, 0.44f, 0.52f, 1.0f), 0.85f, 2, levels);

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = (demo_on && dprog >= 0.33f && dprog < 0.66f) ? LAB_SAMPLING_ALIAS : LAB_QUANTIZATION;
        hud->lab.phase = -sec * 2.5f;
        hud->lab.param1 = (demo_on && dprog >= 0.33f && dprog < 0.66f) ? 6.0f : levels;
        hud->lab.title = "QUANTIFICATION NUMÉRIQUE";
        hud->lab.badge = (levels < 10.0f) ? "3-BIT (8 NIV)" : (levels < 22.0f ? "8-BIT (256)" : "16-BIT (65 536)");
        hud->lab.footer = "Plus de bits = moins de bruit de quantification";

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO EN DIRECT · DÉGRADATION NUMÉRIQUE";
            if (dprog < 0.333f) hud->demo_stage_label = "1. Qualité Studio : 48 kHz / 16-bit (Cristallin)";
            else if (dprog < 0.666f) hud->demo_stage_label = "2. Sous-échantillonné : 6 kHz (Aliasing métallique !)";
            else hud->demo_stage_label = "3. Écrasé en 3-bit : seulement 8 niveaux (Grésillement !)";
        }
    } else if (sc_idx == 6) {
        // SC06_PCM_MEMORY: Blender RAM DIMM + glowing interleaved [L][R][L][R] data cubes!
        hud->act_badge = "ACTE 2 · MÉMOIRE";
        hud->headline_markup = "Le format <span foreground='#38BDF8'>PCM brut (WAV)</span> en RAM";
        hud->sub_pill_text = "Un tableau d'entiers entrelacés [G, D, G, D…] — 10 Mo / min";

        Mat4 ram_xf = mat4_mul(mat4_translate(v3(-1.3f, 0.45f, 0.0f)),
                               mat4_mul(mat4_rotate_y((float)M_PI + 0.25f + 0.12f * sinf(sec * 0.7f)),
                                        mat4_scale(v3(0.92f, 0.92f, 0.92f))));
        for (int k = 0; k < 3; k++) bmesh_draw_part(vk, &s->elec, k, ram_xf, 1.0f);

        // Interleaved L (cyan) & R (gold) sample blocks streaming below RAM
        for (int i = 0; i < 12; i++) {
            float u = fmodf((float)i / 12.0f + sec * 0.28f, 1.0f);
            float x = -3.4f + u * 4.4f;
            int is_L = (i % 2 == 0);
            float h = 0.25f + 0.35f * fabsf(sinf(i * 0.9f + sec * 3.0f));
            Vec4 col = is_L ? v4(0.22f, 0.74f, 0.97f, 0.95f) : v4(0.98f, 0.75f, 0.14f, 0.95f);
            spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(x, -1.05f + h * 0.5f, 0.5f)), mat4_scale(v3(0.26f, h, 0.26f))),
                          col, v4(col.x, col.y, col.z, 0.55f), v4(0.3f, 0.3f, 0, 0));
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_PCM_HEX;
        hud->lab.phase = sec * 2.5f;
        hud->lab.title = "MÉMOIRE RAM · PCM STÉRÉO int16_t";
        hud->lab.badge = "48 kHz · 16-bit";
        hud->lab.footer = "10 Mo / minute (WAV non compressé)";
    } else if (sc_idx == 7) {
        // SC07_COMPRESSION_MP3: 3D FFT Spectrum bars evaporating under psychoacoustic masking!
        hud->act_badge = "ACTE 2 · COMPRESSION";
        hud->headline_markup = "<span foreground='#4ADE80'>FLAC</span> vs <span foreground='#FB7185'>MP3 / AAC / Opus</span>";
        hud->sub_pill_text = "La psychoacoustique supprime 90 % des données inaudibles";

        float mask_p = smoothstepf(dur * 0.35f, dur * 0.80f, lt);
        for (int i = 0; i < 20; i++) {
            float x = -3.2f + i * 0.24f;
            float hr = 0.35f + 0.30f * fabsf(sinf(i * 1.4f + sec * 2.2f));
            if (i == 6) hr = 2.35f;
            else if (i == 14) hr = 1.55f;
            float dist = fabsf((float)(i - 6));
            int masked = (i != 6 && hr < 2.2f * expf(-dist * 0.32f));
            float h = masked ? hr * (1.0f - 0.88f * mask_p) : hr;
            Vec4 col = masked ? v4(0.98f, 0.44f, 0.52f, 0.90f - 0.65f * mask_p) : v4(0.22f, 0.74f, 0.97f, 0.98f);
            spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(x, -1.2f + h * 0.5f, 0.0f)), mat4_scale(v3(0.17f, fmaxf(0.05f, h), 0.25f))),
                          col, v4(col.x, col.y, col.z, masked ? 0.35f : 0.75f), v4(0.25f, 0.35f, 0, 0));
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_FFT_MASKING;
        hud->lab.phase = sec * 2.0f;
        hud->lab.param1 = mask_p;
        hud->lab.title = "MASQUAGE PSYCHOACOUSTIQUE";
        hud->lab.badge = mask_p > 0.5f ? "10 Mo → 1 Mo" : "SPECTRE FFT";
        hud->lab.footer = "Les sons masqués sont supprimés (MP3 / Opus)";
    } else if (sc_idx == 8) {
        // SC08_OS_MIXER_QUIZ1: 3 float32 streams summing -> Quiz 1 Clipping!
        int q_on = 0;
        float qprog = in_span_frac(s->ev_quiz1, sec, &q_on);
        int revealed = (sec > s->ev_quiz1.end);

        hud->act_badge = "ACTE 2 · MIXEUR OS";
        hud->headline_markup = "Mixage audio : <span foreground='#38BDF8'>addition de tableaux float32</span>";
        hud->sub_pill_text = revealed ? "Dépassement de +1,0 → Écrêtage numérique (Clipping) !" : "Musique + Jeu + Discord = simple somme échantillon par échantillon";

        float gain = revealed ? 1.55f : (q_on ? 1.0f + 0.45f * qprog : 0.85f);
        spk_draw_wave_3d(vk, s, v3(-1.3f, 0.95f, -0.3f), 3.6f, 0.32f, 2.0f, -sec * 3.0f, 48, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.85f), 0.6f, 0, 0.0f);
        spk_draw_wave_3d(vk, s, v3(-1.3f, 0.25f, -0.3f), 3.6f, 0.32f, 3.0f, -sec * 4.5f, 48, 0.036f,
                         v4(0.98f, 0.75f, 0.14f, 0.85f), 0.6f, 0, 0.0f);
        // Combined (clipped when revealed!)
        spk_draw_wave_3d(vk, s, v3(-1.3f, -0.75f, 0.2f), 3.6f, 0.52f, 2.0f, -sec * 3.0f, 64, 0.052f,
                         revealed ? v4(0.98f, 0.36f, 0.44f, 1.0f) : v4(0.29f, 0.87f, 0.50f, 1.0f),
                         0.95f, revealed ? 3 : 0, gain);

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_MIXER_CLIPPING;
        hud->lab.phase = -sec * 3.0f;
        hud->lab.param1 = gain;
        hud->lab.param2 = revealed ? 1.0f : 0.0f;
        hud->lab.title = revealed ? "ÉCRÊTAGE NUMÉRIQUE (CLIPPING)" : "MIXEUR OS (float32)";
        hud->lab.badge = revealed ? "SATURATION !" : "-1,0 .. +1,0";
        hud->lab.footer = revealed ? "Sommets coupés net → harmoniques stridentes" : "Somme = Piste 1 + Piste 2 + Piste 3";

        if (q_on) {
            hud->quiz_opacity = 1.0f;
            hud->quiz_secs = fmaxf(0.1f, s->ev_quiz1.end - sec);
            hud->quiz_prompt = "Somme > +1,0 : que fait la carte son ?";
        }
    } else if (sc_idx == 9) {
        // SC09_RING_BUFFER_DMA: 3D glowing circular buffer with erratic CPU write head & steady DMA read head!
        hud->act_badge = "ACTE 2 · RING BUFFER";
        hud->headline_markup = "Tampon circulaire (<span foreground='#38BDF8'>Ring Buffer</span>) &amp; DMA";
        hud->sub_pill_text = "Le relais entre un CPU irrégulier et une carte son métronomique";

        int slots = 24;
        float r_ring = 2.05f;
        float underrun = smoothstepf(dur * 0.65f, dur * 0.82f, lt);
        float dma_ang = fmodf(sec * 1.15f, 2.0f * (float)M_PI);
        float lead = (1.0f - 0.92f * underrun) * 1.45f + 0.25f * sinf(sec * 4.5f) * (1.0f - underrun);
        float cpu_ang = fmodf(dma_ang + lead, 2.0f * (float)M_PI);

        for (int i = 0; i < slots; i++) {
            float a = (float)i / (float)slots * 2.0f * (float)M_PI;
            float diff = fmodf(a - dma_ang + 4.0f * (float)M_PI, 2.0f * (float)M_PI);
            int filled = (diff < lead);
            Vec3 p = v3(r_ring * cosf(a), 0.0f, r_ring * sinf(a));
            Mat4 bm = mat4_mul(mat4_translate(p), mat4_mul(mat4_rotate_y(-a), mat4_scale(v3(0.32f, filled ? 0.36f : 0.14f, 0.42f))));
            Vec4 col = filled ? v4(0.22f, 0.78f, 0.98f, 0.95f)
                              : (underrun > 0.6f && diff < 0.45f ? v4(0.98f, 0.25f, 0.32f, 0.95f) : v4(0.16f, 0.20f, 0.28f, 0.75f));
            spk_draw_prim(vk, s->m_box, bm, col, v4(col.x, col.y, col.z, filled ? 0.65f : 0.12f), v4(0.3f, 0.35f, 0, 0));
        }
        // CPU write head (gold) & DMA read head (green)
        Vec3 p_cpu = v3((r_ring + 0.65f) * cosf(cpu_ang), 0.35f, (r_ring + 0.65f) * sinf(cpu_ang));
        Vec3 p_dma = v3((r_ring - 0.65f) * cosf(dma_ang), 0.35f, (r_ring - 0.65f) * sinf(dma_ang));
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(p_cpu), mat4_scale(v3(0.22f, 0.22f, 0.22f))),
                      v4(0.98f, 0.75f, 0.14f, 1.0f), v4(0.98f, 0.75f, 0.14f, 1.1f), v4(0.2f, 0.5f, 0, 0));
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(p_dma), mat4_scale(v3(0.22f, 0.22f, 0.22f))),
                      v4(0.29f, 0.87f, 0.50f, 1.0f), v4(0.29f, 0.87f, 0.50f, 1.1f), v4(0.2f, 0.5f, 0, 0));

        spk_add_callout(hud, vp, W, H, p_cpu, 1480, 290, "Écriture CPU (par rafales)", THEME_GOLD, fade_in);
        spk_add_callout(hud, vp, W, H, p_dma, 420, 310, "Lecture DMA (cadence fixe 48 kHz)", THEME_GREEN, fade_in);
        if (underrun > 0.6f) {
            hud->formula_banner = "BUFFER UNDERRUN : anneau vide → clic / grésillement audio !";
            hud->formula_opacity = smoothstepf(0.6f, 0.85f, underrun);
            hud->formula_theme = THEME_CORAL;
        }
    } else if (sc_idx == 10 || sc_idx == 11) {
        // SC10_I2S_CLOCK & SC11_DAC_RECONSTRUCTION: Blender Audio DAC PCB + flowing I2S bits + smooth analog output!
        hud->act_badge = "ACTE 3 · DAC";
        hud->headline_markup = (sc_idx == 10)
            ? "Bus série <span foreground='#FBBF24'>I²S</span> &amp; horloge à quartz"
            : "Dans le <span foreground='#38BDF8'>DAC</span> : numérique → onde analogique lisse";
        hud->sub_pill_text = (sc_idx == 10)
            ? "BCLK · LRCLK · DATA cadencés à la microseconde"
            : "Mythe brisé : le filtre de reconstruction gomme tout effet d'escalier !";

        Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-0.6f, -0.3f, 0.0f)), mat4_scale(v3(0.95f, 0.95f, 0.95f)));
        // Parts 3..15 in electronics_pack.bmesh are the Audio PCB!
        for (int k = 3; k < 14; k++) bmesh_draw_part(vk, &s->elec, k, pcb_xf, 1.0f);

        // Glowing I2S bit pulses flowing along the 3 left gold traces into the DAC!
        for (int b = 0; b < 9; b++) {
            float u = fmodf((float)b / 9.0f + sec * 0.85f, 1.0f);
            float bx = -2.75f + u * 1.45f;
            float bz = (b % 3 - 1) * 0.33f;
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(bx, -0.18f, bz)), mat4_scale(v3(0.065f, 0.065f, 0.065f))),
                          v4(0.99f, 0.85f, 0.25f, 1.0f), v4(1.0f, 0.82f, 0.15f, 1.4f), v4(0.2f, 0.2f, 0, 0));
        }

        if (sc_idx == 10) {
            spk_add_callout(hud, vp, W, H, v3(-2.15f, -0.15f, -0.82f), 420, 260, "Horloge à Quartz", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(-1.95f, -0.15f, 0.10f), 430, 680, "Bus série I²S (bits 0 / 1)", THEME_CYAN, fade_in);
            spk_add_callout(hud, vp, W, H, v3(-0.92f, -0.05f, 0.0f), 1100, 280, "Puce DAC", THEME_GREEN, fade_in);
        } else {
            float smooth = smoothstepf(dur * 0.42f, dur * 0.72f, lt);
            hud->lab.enabled = 1; hud->lab.opacity = fade_in;
            hud->lab.mode = LAB_DAC_RECONSTRUCT;
            hud->lab.phase = -sec * 2.5f;
            hud->lab.param1 = smooth;
            hud->lab.title = "FILTRE DE RECONSTRUCTION DAC";
            hud->lab.badge = smooth > 0.5f ? "ONDE LISSE ✓" : "R-2R / ΔΣ";
            hud->lab.footer = "Le passe-bas à 20 kHz efface les marches !";
            spk_add_callout(hud, vp, W, H, v3(-0.92f, -0.02f, 0.0f), 460, 270, "Cœur DAC (R-2R / Sigma-Delta)", THEME_CYAN, fade_in);
        }
    } else if (sc_idx == 12 || sc_idx == 13) {
        // SC12_AMP_CLASS_AB & SC13_AMP_CLASS_D: Zoom onto MOSFETs + Toroidal LC Inductor!
        hud->act_badge = "ACTE 3 · AMPLIFICATEUR";
        hud->headline_markup = (sc_idx == 12)
            ? "L'amplificateur : <span foreground='#FBBF24'>sculpter la puissance</span>"
            : "Amplificateur <span foreground='#38BDF8'>Classe D</span> : PWM &amp; rendement &gt; 90 %";
        hud->sub_pill_text = (sc_idx == 12)
            ? "Un petit signal de 1 V pilote des transistors branchés sur l'alimentation"
            : "Transistors ON/OFF à 400 kHz + filtre bobine-condensateur (LC)";

        Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-0.6f, -0.3f, 0.0f)), mat4_scale(v3(0.95f, 0.95f, 0.95f)));
        for (int k = 3; k < 14; k++) bmesh_draw_part(vk, &s->elec, k, pcb_xf, 1.0f);

        // Glowing energy pulses on MOSFETs and Toroidal LC Inductor!
        float pulse = 0.5f + 0.5f * sinf(sec * (sc_idx == 13 ? 28.0f : 6.0f));
        Vec3 mos_p = v3(0.42f, 0.02f, 0.48f);
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(mos_p), mat4_scale(v3(0.11f, 0.11f, 0.11f))),
                      v4(0.98f, 0.75f, 0.14f, 0.85f), v4(1.0f, 0.75f, 0.15f, 1.6f * pulse), v4(0.2f, 0.2f, 0, 0));

        if (sc_idx == 12) {
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.05f, 0.45f), 460, 270, "Transistors de puissance (Classe A-B)", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.25f, -0.45f), 460, 680, "Dissipateur thermique (chaleur)", THEME_CORAL, fade_in);
        } else {
            hud->lab.enabled = 1; hud->lab.opacity = fade_in;
            hud->lab.mode = LAB_CLASS_D_PWM;
            hud->lab.phase = -sec * 2.8f;
            hud->lab.title = "CLASSE D · PWM → FILTRE LC";
            hud->lab.badge = "RENDEMENT > 90 %";
            hud->lab.footer = "Impulsions PWM lissées par la bobine + condensateur";
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.05f, 0.48f), 430, 270, "MOSFETs ON / OFF (400 kHz)", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(1.18f, 0.02f, -0.40f), 440, 690, "Filtre LC (bobine toroïdale + condo)", THEME_CYAN, fade_in);
        }
    }
}
