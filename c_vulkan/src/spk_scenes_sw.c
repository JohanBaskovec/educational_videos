#include "spk_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define in_span_frac spk_in_span_frac

static int parse_scenes_json(SpkScene *s, const char *path) {
    FILE *f = vk_fopen_exe_rel(path, "rb");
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
    snprintf(p, sizeof(p), "%s/context_pack.bmesh", assets_dir);
    if (bmesh_load(vk, &s->ctx, p) != 0) return -1;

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
    s->drv_term       = bmesh_find(&s->drv, "terminals");
    s->drv_term_cut   = bmesh_find(&s->drv, "terminals_cut");
    s->drv_tinsel     = bmesh_find(&s->drv, "tinsel_leads");
    s->drv_tinsel_cut = bmesh_find(&s->drv, "tinsel_leads_cut");

    s->mon_hw         = bmesh_find(&s->mon, "monitor_hardware");
    s->elec_ferrite   = bmesh_find(&s->elec, "pcb_ferrite_core");
    s->elec_conns     = bmesh_find(&s->elec, "pcb_connectors");
    s->elec_smd       = bmesh_find(&s->elec, "pcb_smd_array");
    s->elec_head      = bmesh_find(&s->elec, "spatial_head");
    s->elec_ears      = bmesh_find(&s->elec, "spatial_ears");

    // Cache headphones_pack sub-mesh indices (zero per-frame string lookups!)
    s->hp_iem_shell      = bmesh_find(&s->hp, "iem_shell_cut");
    s->hp_iem_tip        = bmesh_find(&s->hp, "iem_tip_cut");
    s->hp_ear_drum       = bmesh_find(&s->hp, "ear_drum");
    s->hp_ear_canal      = bmesh_find(&s->hp, "ear_canal_cut");
    s->hp_planar_frame   = bmesh_find(&s->hp, "planar_frame");
    s->hp_planar_mag_f   = bmesh_find(&s->hp, "planar_magnets_front");
    s->hp_planar_mag_b   = bmesh_find(&s->hp, "planar_magnets_back");
    s->hp_planar_trace   = bmesh_find(&s->hp, "planar_trace");
    s->hp_planar_film    = bmesh_find(&s->hp, "planar_diaphragm");
    s->hp_ba_shell       = bmesh_find(&s->hp, "ba_shell");
    s->hp_ba_mags        = bmesh_find(&s->hp, "ba_magnets");
    s->hp_ba_coil        = bmesh_find(&s->hp, "ba_coil");
    s->hp_ba_arm         = bmesh_find(&s->hp, "ba_armature");
    s->hp_ba_mem         = bmesh_find(&s->hp, "ba_diaphragm");
    s->hp_earpad_cut     = bmesh_find(&s->hp, "hp_earpad_cut");
    s->hp_cup_closed_cut = bmesh_find(&s->hp, "hp_cup_closed_cut");
    s->hp_cup_open_cut   = bmesh_find(&s->hp, "hp_cup_open_cut");
    s->hp_open_grille_cut= bmesh_find(&s->hp, "hp_open_grille_cut");
    s->hp_baffle_cut     = bmesh_find(&s->hp, "hp_baffle_cut");
    s->hp_anc_dsp        = bmesh_find(&s->hp, "hp_anc_dsp");
    s->hp_bt_batt        = bmesh_find(&s->hp, "hp_bt_battery");
    s->hp_mic_ext        = bmesh_find(&s->hp, "hp_mic_ext");
    s->hp_mic_int        = bmesh_find(&s->hp, "hp_mic_int");

    // Cache context_pack sub-mesh indices
    s->ctx_hp_band     = bmesh_find(&s->ctx, "full_hp_headband");
    s->ctx_hp_cushion  = bmesh_find(&s->ctx, "full_hp_cushion");
    s->ctx_hp_yokes    = bmesh_find(&s->ctx, "full_hp_yokes");
    s->ctx_hp_lshell   = bmesh_find(&s->ctx, "full_hp_left_shell");
    s->ctx_hp_lpad     = bmesh_find(&s->ctx, "full_hp_left_pad");
    s->ctx_hp_lring    = bmesh_find(&s->ctx, "full_hp_left_ring");
    s->ctx_hp_rshell   = bmesh_find(&s->ctx, "full_hp_right_shell");
    s->ctx_hp_rpad     = bmesh_find(&s->ctx, "full_hp_right_pad");
    s->ctx_hp_rring    = bmesh_find(&s->ctx, "full_hp_right_ring");
    s->ctx_hp_rbaffle  = bmesh_find(&s->ctx, "full_hp_right_baffle");
    s->ctx_lap_base    = bmesh_find(&s->ctx, "laptop_base");
    s->ctx_lap_deck    = bmesh_find(&s->ctx, "laptop_deck");
    s->ctx_lap_keys    = bmesh_find(&s->ctx, "laptop_keys");
    s->ctx_lap_lid     = bmesh_find(&s->ctx, "laptop_lid");
    s->ctx_lap_scr     = bmesh_find(&s->ctx, "laptop_screen");
    s->ctx_lap_scr_ui  = bmesh_find(&s->ctx, "laptop_screen_ui");
    s->ctx_lap_mobo    = bmesh_find(&s->ctx, "laptop_mobo");
    s->ctx_lap_chips   = bmesh_find(&s->ctx, "laptop_chips");
    s->ctx_lap_cooling = bmesh_find(&s->ctx, "laptop_cooling");
    s->ctx_lap_traces  = bmesh_find(&s->ctx, "laptop_traces");
    s->ctx_phone_body  = bmesh_find(&s->ctx, "phone_body");
    s->ctx_phone_scr   = bmesh_find(&s->ctx, "phone_screen");
    s->ctx_phone_scr_ui= bmesh_find(&s->ctx, "phone_screen_ui");
    s->ctx_phone_cams  = bmesh_find(&s->ctx, "phone_cameras");
    s->ctx_phone_pcb   = bmesh_find(&s->ctx, "phone_board");
    s->ctx_phone_chips = bmesh_find(&s->ctx, "phone_chips");
    s->ctx_wheel_tire  = bmesh_find(&s->ctx, "wheel_tire");
    s->ctx_wheel_rim   = bmesh_find(&s->ctx, "wheel_rim");
    s->ctx_wheel_brake = bmesh_find(&s->ctx, "wheel_brake");
    s->ctx_wheel_caliper = bmesh_find(&s->ctx, "wheel_caliper");

    MeshData m;
    mesh_init(&m); mesh_gen_sphere(&m, 1.0f, 18, 12); s->m_sphere = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_box(&m, 1.0f, 1.0f, 1.0f); s->m_box = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_cylinder(&m, 1.0f, 1.0f, 1.0f, 24, 0, 0.0f, 2.0f * (float)M_PI); s->m_cyl = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_cone(&m, 1.0f, 1.0f, 22); s->m_cone = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_torus(&m, 1.0f, 0.065f, 36, 12); s->m_torus = vk_engine_upload_mesh(vk, &m); mesh_free(&m);
    mesh_init(&m); mesh_gen_plane(&m, 1.0f, 1.0f); s->m_plane = vk_engine_upload_mesh(vk, &m); mesh_free(&m);

    printf("Loaded 5 Blender .bmesh packs (%d+%d+%d+%d+%d = %d parts) + 6 primitives, total_dur=%.2fs\n",
           s->drv.count, s->mon.count, s->hp.count, s->elec.count, s->ctx.count,
           s->drv.count + s->mon.count + s->hp.count + s->elec.count + s->ctx.count, s->total_dur);
    return 0;
}

void spk_draw_prim(VkEngine *vk, int mesh_id, Mat4 model, Vec4 col, Vec4 emis, Vec4 matp) {
    PbrPush p;
    p.model = model;
    p.baseColor = col;
    p.emissive = emis;
    p.matParams = matp;
    int trans = (col.w < 0.99f || matp.z > 0.5f || matp.z < -2.5f) ? 1 : 0;
    vk_engine_draw_mesh(vk, mesh_id, &p, trans);
}

void spk_draw_studio_floor(VkEngine *vk, const SpkScene *s, float y_pos) {
    // Seamless infinite cyclorama studio floor (matParams.z = -2.0 triggers pbr.frag radial horizon fog fade!)
    Mat4 fm = mat4_mul(mat4_translate(v3(0, y_pos, 0)), mat4_scale(v3(28.0f, 1.0f, 28.0f)));
    spk_draw_prim(vk, s->m_plane, fm, v4(0.028f, 0.042f, 0.082f, 1.0f), v4(0, 0, 0, 0), v4(0.72f, 0.06f, -2.0f, 0.0f));
    // Soft center studio contact shadow grounding hero models onto the cyclorama!
    Mat4 sm = mat4_mul(mat4_translate(v3(0, y_pos + 0.004f, 0)), mat4_scale(v3(9.0f, 1.0f, 9.0f)));
    spk_draw_prim(vk, s->m_plane, sm, v4(0.008f, 0.014f, 0.032f, 0.62f), v4(0.0f, 0.0f, 0.0f, 3.6f), v4(0.9f, 0.0f, -3.0f, 1.0f));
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
            for (int h = 1; h <= 5; h++) {
                float g = clampf(param - (float)(h - 1), 0.0f, 1.0f);
                val += (g / (float)h) * sinf(u * freq * h * 2.0f * (float)M_PI + phase * h);
            }
            val *= 0.72f;
        } else if (mode == 2) {
            float raw = sinf(u * freq * 2.0f * (float)M_PI + phase);
            float half_l = fmaxf(1.5f, param * 0.5f);
            val = roundf(raw * half_l) / half_l;
        } else if (mode == 3) {
            val = clampf(param * sinf(u * freq * 2.0f * (float)M_PI + phase), -1.0f, 1.0f);
        }
        float y = origin.y + amp * val;
        Mat4 m = mat4_mul(mat4_translate(v3(x, y, origin.z)), mat4_scale(v3(rad, rad, rad)));
        spk_draw_prim(vk, s->m_sphere, m, col, em, mp);
    }
}

void spk_draw_speaker_driver(VkEngine *vk, const SpkScene *s, Mat4 base_xf, int cutaway,
                             float excursion, float explode, float highlight_coil) {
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
    int itm = cutaway ? s->drv_term_cut  : s->drv_term;
    int itn = cutaway ? s->drv_tinsel_cut: s->drv_tinsel;

    bmesh_draw_part(vk, &s->drv, ip,  mat4_mul(base_xf, mat4_translate(v3(0, -1.35f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, im,  mat4_mul(base_xf, mat4_translate(v3(0, -0.85f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, it,  mat4_mul(base_xf, mat4_translate(v3(0, -0.35f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ib,  mat4_mul(base_xf, mat4_translate(v3(0,  0.10f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ibo, mat4_mul(base_xf, mat4_translate(v3(0,  0.22f * explode, 0))), 1.0f);
    if (itm >= 0) bmesh_draw_part(vk, &s->drv, itm, mat4_mul(base_xf, mat4_translate(v3(0, 0.10f * explode, 0))), 1.0f);
    if (itn >= 0) bmesh_draw_part(vk, &s->drv, itn, mat4_mul(base_xf, mat4_translate(v3(0, excursion * 0.45f + 0.55f * explode, 0))), 1.0f);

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

    bmesh_draw_part(vk, &s->drv, isp, mat4_mul(base_xf, mat4_translate(v3(0, excursion * 0.60f + 0.95f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, ic,  mat4_mul(base_xf, mat4_translate(v3(0, excursion + 1.45f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, isr, mat4_mul(base_xf, mat4_translate(v3(0, excursion * 0.55f + 1.85f * explode, 0))), 1.0f);
    bmesh_draw_part(vk, &s->drv, idc, mat4_mul(base_xf, mat4_translate(v3(0, excursion + 2.25f * explode, 0))), 1.0f);
}

void spk_draw_audio_pcb(VkEngine *vk, const SpkScene *s, Mat4 pcb_xf, float die_lift) {
    for (int k = 3; k < 14; k++) {
        if (k == 8 && die_lift > 0.001f) {
            bmesh_draw_part(vk, &s->elec, k, mat4_mul(pcb_xf, mat4_translate(v3(0, die_lift, 0))), 1.0f);
        } else {
            bmesh_draw_part(vk, &s->elec, k, pcb_xf, 1.0f);
        }
    }
    if (s->elec_ferrite >= 0) bmesh_draw_part(vk, &s->elec, s->elec_ferrite, pcb_xf, 1.0f);
    if (s->elec_conns >= 0)   bmesh_draw_part(vk, &s->elec, s->elec_conns, pcb_xf, 1.0f);
    if (s->elec_smd >= 0)     bmesh_draw_part(vk, &s->elec, s->elec_smd, pcb_xf, 1.0f);
}

void spk_draw_full_headphones(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float open_right, float excursion) {
    // Draw full sculpted headband, inner cushion, curved non-clipping yokes, and left earcup
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_band, base_xf, 1.0f);
    if (s->ctx_hp_cushion >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_hp_cushion, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_yokes, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_lshell, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_lpad, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_lring, base_xf, 1.0f);

    // Right earcup pad + internal acoustic baffle stay on yoke, while outer shell + trim ring slide outward (+X) & fade!
    bmesh_draw_part(vk, &s->ctx, s->ctx_hp_rpad, base_xf, 1.0f);
    if (s->ctx_hp_rbaffle >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_hp_rbaffle, base_xf, 1.0f);
    float shell_alpha = clampf(1.0f - open_right * 0.82f, 0.0f, 1.0f);
    Mat4 open_xf = mat4_mul(base_xf, mat4_mul(mat4_translate(v3(open_right * 1.45f, open_right * 0.15f, 0.0f)),
                                              mat4_rotate_z(-open_right * 0.35f)));
    if (shell_alpha > 0.04f) {
        bmesh_draw_part(vk, &s->ctx, s->ctx_hp_rshell, open_xf, shell_alpha);
        bmesh_draw_part(vk, &s->ctx, s->ctx_hp_rring, open_xf, shell_alpha);
    }

    // Real Blender electrodynamic speaker driver mounted RIGHT INSIDE the right earcup baffle (facing -X inward)!
    if (open_right > 0.05f) {
        Mat4 drv_xf = mat4_mul(base_xf, mat4_mul(mat4_translate(v3(1.12f, -0.45f, 0.0f)),
                               mat4_mul(mat4_rotate_z((float)M_PI * 0.5f), mat4_scale(v3(0.32f, 0.32f, 0.32f)))));
        spk_draw_speaker_driver(vk, s, drv_xf, 0, excursion, 0.0f, 0.45f);
    }
}

void spk_draw_laptop(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float open_deck, float ram_glow) {
    // Base aluminum chassis, hinged screen lid + dark glass + 3D DAW UI, motherboard, cooling heatpipe & chips
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_base, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_lid, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_scr, base_xf, 1.0f);
    if (s->ctx_lap_scr_ui >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_lap_scr_ui, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_mobo, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_chips, base_xf, 1.0f);
    if (s->ctx_lap_cooling >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_lap_cooling, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_lap_traces, base_xf, 1.0f);

    // Seated DDR5 RAM DIMM module installed flat inside the laptop's motherboard slot (z = +0.52 in Vulkan!)
    Mat4 ram_xf = mat4_mul(base_xf, mat4_mul(mat4_translate(v3(0.10f, 0.165f, 0.52f)),
                           mat4_mul(mat4_rotate_x(-(float)M_PI * 0.5f), mat4_scale(v3(0.48f, 0.48f, 0.48f)))));
    bmesh_draw_part(vk, &s->elec, 0, ram_xf, 1.0f); // ram_pcb
    bmesh_draw_part(vk, &s->elec, 1, ram_xf, 1.0f); // ram_gold_pins
    if (ram_glow > 0.05f) {
        bmesh_draw_part_tint(vk, &s->elec, 2, ram_xf,
                             v4(0.14f, 0.22f, 0.32f, 1.0f),
                             v4(0.22f, 0.80f, 1.0f, 1.15f * ram_glow), 1.0f);
    } else {
        bmesh_draw_part(vk, &s->elec, 2, ram_xf, 1.0f);
    }

    // Removable Keyboard Deck + Keys smoothly lift up & dissolve when open_deck goes 0 -> 1!
    float deck_alpha = clampf(1.0f - open_deck * 1.15f, 0.0f, 1.0f);
    if (deck_alpha > 0.03f) {
        Mat4 d_xf = mat4_mul(base_xf, mat4_translate(v3(0.0f, open_deck * 1.05f, 0.0f)));
        bmesh_draw_part(vk, &s->ctx, s->ctx_lap_deck, d_xf, deck_alpha);
        bmesh_draw_part(vk, &s->ctx, s->ctx_lap_keys, d_xf, deck_alpha);
    }
}

void spk_draw_smartphone(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float cutaway_back) {
    float body_a = clampf(1.0f - cutaway_back * 0.72f, 0.28f, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_phone_pcb, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_phone_chips, base_xf, 1.0f);
    bmesh_draw_part(vk, &s->ctx, s->ctx_phone_scr, base_xf, 1.0f);
    if (s->ctx_phone_scr_ui >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_phone_scr_ui, base_xf, 1.0f);
    if (s->ctx_phone_cams >= 0)   bmesh_draw_part(vk, &s->ctx, s->ctx_phone_cams, base_xf, body_a);
    bmesh_draw_part(vk, &s->ctx, s->ctx_phone_body, base_xf, body_a);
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
    c->anchor_y = (ndc_y * 0.5f + 0.5f) * (float)H;
    c->box_x = box_x;
    c->box_y = box_y;
    c->text = text;
    c->theme = theme;
    c->opacity = opacity;
}

static void draw_studio_floor(VkEngine *vk, const SpkScene *s, float y_pos) {
    spk_draw_studio_floor(vk, s, y_pos);
}

// ============================================================================
// SOFTWARE & SIGNAL SCENES (SC00 .. SC13) — DYNAMIC MULTI-BEAT CHOREOGRAPHY
// ============================================================================
void spk_render_sw_scene(const SpkScene *s, VkEngine *vk, SpkHudState *hud,
                         int sc_idx, float lt, float dur, float sec,
                         Mat4 *out_vp, Vec3 *out_cam, Vec3 *out_tgt) {
    float fade_in = smoothstepf(0.0f, 0.60f, lt);
    int W = 1920, H = 1080;

    Vec3 cam = v3(0.0f, 1.4f, 6.2f);
    Vec3 tgt = v3(0.0f, 0.1f, 0.0f);

    if (sc_idx == 0) {
        // SC00_HOOK (0..39.4s): 5 tightly synced beats following every single spoken phrase!
        if (lt < 8.8f) {
            // Beat 1 (0..8.8s): "Lancez un morceau dans votre casque... voix, guitare, basse, cymbales"
            float u = lt / 8.8f;
            float ang = -0.35f + 0.85f * u;
            cam = v3(5.4f * sinf(ang), 0.95f + 0.25f * sinf(u * (float)M_PI), 5.4f * cosf(ang));
            tgt = v3(0.0f, 0.15f, 0.0f);
        } else if (lt < 18.8f) {
            // Beat 2 (8.8..18.8s): "Pourtant, ouvrez un haut-parleur... juste une simple membrane avant/arrière"
            float u = smoothstepf(8.8f, 14.2f, lt);
            cam = v3_lerp(v3(2.8f, 0.55f, 4.4f), v3(1.35f, 0.05f, 2.35f), u);
            tgt = v3_lerp(v3(0.55f, -0.25f, 0.0f), v3(0.88f, -0.38f, 0.0f), u);
        } else if (lt < 25.8f) {
            // Beat 3 (18.8..25.8s): "Plus fou encore, dans la mémoire de votre téléphone ou de votre ordinateur..."
            // Frames Laptop + Smartphone cleanly below headline, lifts keyboard deck open, zooms onto RAM DIMM!
            float dive = smoothstepf(20.2f, 24.2f, lt);
            cam = v3_lerp(v3(-1.30f, 2.80f, 5.65f), v3(-0.70f, 2.25f, 3.60f), dive);
            tgt = v3_lerp(v3(-0.15f, -0.55f, 0.15f), v3(0.15f, -1.00f, 0.45f), dive);
        } else if (lt < 31.9f) {
            // Beat 4 (25.8..31.9s): "Comment une suite de chiffres et un simple cône collé à un aimant..."
            float u = (lt - 25.8f) / 6.1f;
            cam = v3(-0.4f + 0.8f * u, 1.55f, 6.2f - 0.5f * u);
            tgt = v3(0.0f, 0.05f, 0.0f);
        } else {
            // Beat 5 (31.9..39.4s): "Suivons le voyage complet... zéros et uns -> vibrations -> tympan"
            float u = clampf((lt - 31.9f) / fmaxf(dur - 31.9f, 1.0f), 0.0f, 1.0f);
            float tx = -4.0f + 8.0f * u;
            cam = v3(tx, 1.55f, 4.7f);
            tgt = v3(tx + 0.5f, 0.05f, 0.0f);
        }
    } else if (sc_idx == 1) {
        // SC01: Glide along pressure wave, then zoom closer to the golden witness molecule!
        float z_m = smoothstepf(12.0f, 17.5f, lt);
        cam = v3_lerp(v3(-0.6f, 1.2f, 7.0f), v3(0.85f, 0.85f, 5.4f), z_m);
        tgt = v3_lerp(v3(0.4f, 0.0f, 0.0f), v3(0.85f, -0.05f, 0.0f), z_m);
    } else if (sc_idx == 2) {
        // SC02: Slight dynamic pull-in during Amplitude swell!
        float amp_t = smoothstepf(12.5f, 16.0f, lt);
        cam = v3(0.0f, 1.05f + 0.15f * amp_t, 7.3f - 0.55f * amp_t);
        tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 3) {
        float orb = 0.28f * sinf(lt * 0.25f);
        cam = v3(-1.2f + orb, 1.45f, 6.5f); tgt = v3(0.8f, 0.0f, 0.0f);
    } else if (sc_idx == 4) {
        // SC04: Pan smoothly right when "Trop lent / aliasing / roue de voiture" begins (~78% of scene)!
        float al = smoothstepf(dur * 0.77f, dur * 0.86f, lt);
        cam = v3(-0.8f - 0.55f * al, 1.15f, 6.4f + 0.4f * al);
        tgt = v3(0.75f - 0.25f * al, 0.05f, 0.0f);
    } else if (sc_idx == 5) {
        cam = v3(-0.9f + 0.35f * sinf(lt * 0.3f), 1.05f, 6.1f); tgt = v3(0.8f, 0.0f, 0.0f);
    } else if (sc_idx == 6) {
        // SC06: Glide over open Blender Laptop motherboard into seated RAM DIMM (clears top headline cleanly)
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-1.40f + 0.85f * u, 2.55f - 0.35f * u, 4.25f - 0.45f * u);
        tgt = v3(0.35f, -0.22f, 0.45f);
    } else if (sc_idx == 7) {
        // SC07: Sweeping orbit around FLAC blocks & 3D FFT skyline during psychoacoustic masking!
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-1.8f + 0.9f * u, 2.05f, 6.5f - 0.5f * sinf(u * (float)M_PI));
        tgt = v3(0.65f, 0.1f, 0.0f);
    } else if (sc_idx == 8) {
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-1.05f + 0.3f * sinf(u * 3.14f), 1.35f, 6.4f);
        tgt = v3(0.75f, 0.05f, 0.0f);
    } else if (sc_idx == 9) {
        // SC09: Dynamic orbit + subtle glitch shake on buffer underrun!
        float underrun = smoothstepf(dur * 0.65f, dur * 0.80f, lt);
        float shake = (underrun > 0.5f) ? 0.06f * sinf(sec * 65.0f) * underrun : 0.0f;
        cam = v3(0.85f * sinf(lt * 0.32f) + shake, 2.85f + shake, 5.2f);
        tgt = v3(0.0f, 0.0f, 0.0f);
    } else if (sc_idx == 10) {
        // SC10: Low macro fly-along the I2S traces from Quartz to DAC!
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-2.4f + 1.2f * u, 1.85f, 3.5f);
        tgt = v3(-1.2f + 0.6f * u, -0.1f, -0.1f);
    } else if (sc_idx == 11) {
        float u = clampf(lt / fmaxf(dur, 1.0f), 0.0f, 1.0f);
        cam = v3(-1.0f + 0.8f * u, 2.15f - 0.25f * u, 4.4f);
        tgt = v3(0.55f, 0.10f, 0.0f);
    } else if (sc_idx == 12) {
        cam = v3(0.55f + 0.35f * sinf(lt * 0.4f), 1.85f, 4.4f);
        tgt = v3(0.45f, 0.15f, 0.0f);
    } else if (sc_idx == 13) {
        // SC13: Wide clean framing showing full cutaway Smartphone (left) + PCB MOSFETs/LC + PWM Lab (right)
        cam = v3(-0.05f, 2.15f, 5.75f);
        tgt = v3(0.55f, 0.08f, 0.0f);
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
    ubo.bulbLight = v4(0.0f, 2.8f, 2.6f, 2.3f);
    vk_engine_begin_frame(vk, &ubo);

    draw_studio_floor(vk, s, -1.65f);

    if (sc_idx == 0) {
        // ====================================================================
        // SC00_HOOK: 5 DYNAMIC NARRATION-LOCKED BEATS!
        // ====================================================================
        hud->act_badge = "OUVERTURE";

        if (lt < 18.8f) {
            // Beats 1 & 2: Full Blender Over-Ear Headphones -> Right Earcup Physically OPENS revealing single cone!
            float open_t = smoothstepf(8.8f, 11.6f, lt);
            float exc = 0.22f * sinf(sec * 5.2f);
            hud->headline_markup = (lt < 8.8f)
                ? "Un morceau entier dans <span foreground='#38BDF8'>votre casque</span>"
                : "À l'intérieur : une <span foreground='#FBBF24'>seule membrane</span>";
            hud->sub_pill_text = (lt < 8.8f)
                ? "Voix, guitare, basse et cymbales jouées exactement au même instant"
                : "Ni cordes, ni tambour, ni flûte : un cône qui avance et recule";

            Mat4 hp_xf = mat4_mul(mat4_translate(v3(0.0f, 0.22f, 0.0f)), mat4_scale(v3(1.12f, 1.12f, 1.12f)));
            spk_draw_full_headphones(vk, s, hp_xf, open_t, exc);

            if (lt < 9.0f) {
                // 4 musical instrument frequency ribbons appearing on their exact spoken words!
                float g_vox  = smoothstepf(2.8f, 3.6f, lt) * (1.0f - open_t);
                float g_gtr  = smoothstepf(4.0f, 4.8f, lt) * (1.0f - open_t);
                float g_bass = smoothstepf(5.1f, 5.9f, lt) * (1.0f - open_t);
                float g_cym  = smoothstepf(6.8f, 7.5f, lt) * (1.0f - open_t);
                if (g_vox > 0.02f) {
                    spk_draw_wave_3d(vk, s, v3(0.0f, 1.35f, 0.9f), 3.6f, 0.22f * g_vox, 2.5f, -sec * 4.0f, 36, 0.036f,
                                     v4(0.22f, 0.78f, 0.98f, g_vox), 0.95f, 0, 0);
                    spk_add_callout(hud, vp, W, H, v3(-1.3f, 1.40f, 0.9f), 390, 230, "Voix", THEME_CYAN, g_vox);
                }
                if (g_gtr > 0.02f) {
                    spk_draw_wave_3d(vk, s, v3(0.0f, 0.65f, 1.1f), 3.6f, 0.18f * g_gtr, 4.0f, -sec * 5.5f, 38, 0.032f,
                                     v4(0.98f, 0.75f, 0.14f, g_gtr), 0.95f, 0, 0);
                    spk_add_callout(hud, vp, W, H, v3(1.4f, 0.65f, 1.1f), 1520, 310, "Guitare", THEME_GOLD, g_gtr);
                }
                if (g_bass > 0.02f) {
                    spk_draw_wave_3d(vk, s, v3(0.0f, -0.95f, 1.0f), 3.8f, 0.30f * g_bass, 1.2f, -sec * 2.6f, 34, 0.045f,
                                     v4(0.98f, 0.44f, 0.52f, g_bass), 0.95f, 0, 0);
                    spk_add_callout(hud, vp, W, H, v3(-1.4f, -0.95f, 1.0f), 390, 760, "Basse profonde", THEME_CORAL, g_bass);
                }
                if (g_cym > 0.02f) {
                    spk_draw_wave_3d(vk, s, v3(0.0f, -0.20f, 1.25f), 3.4f, 0.13f * g_cym, 7.5f, -sec * 9.0f, 44, 0.026f,
                                     v4(0.29f, 0.92f, 0.55f, g_cym), 0.95f, 0, 0);
                    spk_add_callout(hud, vp, W, H, v3(1.45f, -0.20f, 1.25f), 1520, 680, "Cymbales brillantes", THEME_GREEN, g_cym);
                }
            } else {
                // Inside opened earcup: bidirectional motion arrow framed clearly to the left of the cone (no earpad clip!)
                float arr_op = smoothstepf(12.6f, 14.2f, lt);
                if (arr_op > 0.02f) {
                    float dir_s = (exc >= 0.0f) ? 1.0f : -1.0f;
                    spk_draw_arrow(vk, s, v3(0.40f, -0.36f, 0.45f), v3(0.40f - 0.48f * dir_s, -0.36f, 0.45f),
                                   0.036f, v4(0.98f, 0.78f, 0.18f, arr_op), 1.3f);
                    spk_add_callout(hud, vp, W, H, v3(1.05f, -0.28f, 0.10f), 430, 300, "Membrane unique : avance / recule", THEME_GOLD, arr_op);
                }
            }
        } else if (lt < 25.8f) {
            // Beat 3 (18.8..25.8s): Aluminum Laptop + Smartphone on desk -> Laptop deck OPENS -> Zoom INSIDE RAM!
            float open_deck = smoothstepf(19.8f, 22.0f, lt);
            float ram_glow  = smoothstepf(21.2f, 23.0f, lt);
            hud->headline_markup = "Dans la mémoire de <span foreground='#38BDF8'>votre ordinateur</span>";
            hud->sub_pill_text = "Toute la chanson n'est qu'une simple liste de nombres en RAM";

            Mat4 lap_xf = mat4_translate(v3(-0.35f, -1.62f, 0.0f));
            spk_draw_laptop(vk, s, lap_xf, open_deck, ram_glow);

            // Smartphone placed cleanly on the LEFT of the laptop so Signal Lab panel on the right never covers it!
            Mat4 ph_xf = mat4_mul(mat4_translate(v3(-2.85f, -0.78f, 0.45f)),
                                  mat4_mul(mat4_rotate_y(0.42f), mat4_scale(v3(0.86f, 0.86f, 0.86f))));
            spk_draw_smartphone(vk, s, ph_xf, open_deck * 0.6f);

            // Glowing waveform preview floating right in front of the laptop screen
            spk_draw_wave_3d(vk, s, v3(-0.35f, -0.35f, -1.35f), 2.8f, 0.32f, 3.0f, -sec * 4.0f, 44, 0.036f,
                             v4(0.22f, 0.85f, 1.0f, 0.95f), 1.1f, 0, 0);

            // Rising glowing binary data pulses emerging straight out of the seated RAM inside the laptop!
            if (ram_glow > 0.05f) {
                for (int i = 0; i < 14; i++) {
                    float prog = fmodf(sec * 0.95f + i / 14.0f, 1.0f);
                    float bx = -1.10f + (i % 7) * 0.28f;
                    float by = -1.42f + prog * 1.15f;
                    Vec4 col = (i % 2 == 0) ? v4(0.22f, 0.82f, 1.0f, (1.0f - prog) * ram_glow)
                                            : v4(0.98f, 0.78f, 0.18f, (1.0f - prog) * ram_glow);
                    spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(bx, by, 0.52f)), mat4_scale(v3(0.08f, 0.08f, 0.08f))),
                                  col, v4(col.x, col.y, col.z, 1.3f), v4(0.2f, 0.2f, 0, 0));
                }
                hud->lab.enabled = 1; hud->lab.opacity = ram_glow;
                hud->lab.mode = LAB_PCM_HEX;
                hud->lab.phase = sec * 3.0f;
                hud->lab.title = "MÉMOIRE RAM · LISTE DE NOMBRES";
                hud->lab.badge = "48 000 / SEC";
                hud->lab.footer = "Des entiers stockés dans la RAM de votre PC";
            }
            spk_add_callout(hud, vp, W, H, v3(-0.25f, -1.35f, 0.52f), 430, 740, "Mémoire vive (RAM) dans le PC", THEME_CYAN, ram_glow);
        } else if (lt < 31.9f) {
            // Beat 4 (25.8..31.9s): Open Laptop (left) wired by glowing golden signal stream -> Cutaway Speaker (right)!
            hud->headline_markup = "Des <span foreground='#FBBF24'>chiffres</span> à un <span foreground='#38BDF8'>orchestre entier</span>";
            hud->sub_pill_text = "Comment une liste de nombres et un aimant créent-ils la musique ?";

            Mat4 lap_xf = mat4_mul(mat4_translate(v3(-2.35f, -1.62f, 0.0f)),
                                   mat4_mul(mat4_rotate_y(0.32f), mat4_scale(v3(0.68f, 0.68f, 0.68f))));
            spk_draw_laptop(vk, s, lap_xf, 1.0f, 1.0f);

            // Glowing signal pulses racing from laptop into speaker coil!
            for (int k = 0; k < 10; k++) {
                float u = fmodf(sec * 0.85f + k / 10.0f, 1.0f);
                float px = -1.1f + u * 2.5f;
                float py = -0.85f + 0.85f * smoothstepf(0.0f, 1.0f, u) + 0.14f * sinf(u * 12.0f - sec * 6.0f);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(px, py, 0.25f)), mat4_scale(v3(0.08f, 0.08f, 0.08f))),
                              v4(1.0f, 0.82f, 0.20f, 1.0f), v4(1.0f, 0.78f, 0.15f, 1.5f), v4(0.2f, 0.2f, 0, 0));
            }

            float exc = 0.20f * sinf(sec * 6.5f);
            Mat4 spk_xf = mat4_mul(mat4_translate(v3(2.15f, 0.05f, 0.0f)),
                                   mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.88f, 0.88f, 0.88f))));
            spk_draw_speaker_driver(vk, s, spk_xf, 1, exc, 0.0f, 0.65f);
            spk_add_callout(hud, vp, W, H, v3(-2.2f, -1.2f, 0.3f), 410, 260, "Suite de nombres en RAM", THEME_GOLD, 1.0f);
            spk_add_callout(hud, vp, W, H, v3(2.1f, 0.85f, 0.0f), 1460, 260, "Cône + aimant permanent", THEME_CYAN, 1.0f);
        } else {
            // Beat 5 (31.9..39.4s): Tracking shot following golden pulse: Laptop RAM -> Speaker -> Air -> Eardrum!
            hud->headline_markup = "Le <span foreground='#4ADE80'>voyage complet</span> d'un son";
            hud->sub_pill_text = "Des zéros et des uns en mémoire… jusqu'à votre tympan";

            Mat4 lap_xf = mat4_mul(mat4_translate(v3(-4.2f, -1.62f, 0.0f)), mat4_scale(v3(0.58f, 0.58f, 0.58f)));
            spk_draw_laptop(vk, s, lap_xf, 1.0f, 1.0f);

            Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-1.3f, -1.25f, 0.0f)), mat4_scale(v3(0.52f, 0.52f, 0.52f)));
            spk_draw_audio_pcb(vk, s, pcb_xf, 0.0f);

            float exc = 0.20f * sinf(sec * 6.0f);
            Mat4 spk_xf = mat4_mul(mat4_translate(v3(1.55f, 0.0f, 0.0f)),
                                   mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.76f, 0.76f, 0.76f))));
            spk_draw_speaker_driver(vk, s, spk_xf, 1, exc, 0.0f, 0.55f);

            // Translucent ear canal + pulsing eardrum on the right at x = +4.4!
            Mat4 ear_xf = mat4_mul(mat4_translate(v3(3.6f, 0.0f, 0.0f)),
                                   mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.88f, 0.88f, 0.88f))));
            bmesh_draw_part(vk, &s->hp, s->hp_ear_drum,
                            mat4_mul(ear_xf, mat4_translate(v3(0, 0.08f * sinf(sec * 6.0f), 0))), 1.0f);
            bmesh_draw_part(vk, &s->hp, s->hp_ear_canal, ear_xf, 1.0f);

            // Blazing golden pulse racing along the whole journey!
            float u = clampf((lt - 31.9f) / fmaxf(dur - 31.9f, 1.0f), 0.0f, 1.0f);
            float gx = -4.2f + 9.4f * u;
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(gx, 0.1f * sinf(sec * 10.0f), 0.45f)), mat4_scale(v3(0.20f, 0.20f, 0.20f))),
                          v4(1.0f, 0.88f, 0.25f, 1.0f), v4(1.0f, 0.82f, 0.15f, 1.9f), v4(0.2f, 0.2f, 0, 0));
        }
    } else if (sc_idx == 1) {
        // SC01_AIR_MOLECULES: Dynamic longitudinal compression wave + locked witness molecule with anchor brackets!
        hud->act_badge = "ACTE 1 · PHYSIQUE";
        hud->headline_markup = "Le son : une <span foreground='#38BDF8'>vague de pression</span> dans l'air";
        hud->sub_pill_text = "Les molécules vibrent sur place — l'onde file à 343 m/s";

        float k_wave = 2.6f, omega = 5.5f;
        float exc = 0.24f * sinf(omega * sec);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-3.3f, 0.0f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.0f);

        for (int i = 0; i < 210; i++) {
            float u = (float)(i % 26) / 25.0f;
            int ring = i / 26;
            float ang = ring * 2.39996f + (i % 7) * 0.45f;
            float r = 0.18f + 0.96f * sqrtf((float)(ring + 1) / 9.0f);
            float x0 = -2.0f + u * 6.0f;
            float phase = omega * sec - k_wave * (x0 + 2.0f);
            float dx = 0.28f * sinf(phase);
            float press = cosf(phase);

            int is_gold = (i == 92);
            Vec3 p = v3(x0 + dx, r * sinf(ang), r * cosf(ang));
            float rad = is_gold ? 0.15f : 0.062f;
            Vec4 col = is_gold
                ? v4(0.99f, 0.84f, 0.18f, 1.0f)
                : v4(0.28f + 0.66f * fmaxf(0.0f, press), 0.56f - 0.14f * fabsf(press), 0.96f - 0.54f * fmaxf(0.0f, press), 0.92f);
            Vec4 em = is_gold ? v4(1.0f, 0.82f, 0.15f, 1.4f) : v4(col.x, col.y, col.z, 0.42f);
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(p), mat4_scale(v3(rad, rad, rad))),
                          col, em, v4(0.25f, 0.15f, 0, 0));
            if (is_gold) {
                // Vertical glowing equilibrium anchor line proving it never travels across the room!
                float gop = smoothstepf(9.0f, 12.0f, lt);
                if (gop > 0.02f) {
                    spk_draw_prim(vk, s->m_cyl, mat4_mul(mat4_translate(v3(x0, p.y, p.z)), mat4_scale(v3(0.015f, 0.85f, 0.015f))),
                                  v4(0.99f, 0.84f, 0.18f, 0.55f * gop), v4(0.99f, 0.84f, 0.18f, 0.9f), v4(0.2f, 0.2f, 0, 0));
                }
                spk_add_callout(hud, vp, W, H, p, 1080, 230, "Molécule témoin : oscille sur place !", THEME_GOLD, smoothstepf(9.0f, 11.5f, lt));
            }
        }
        spk_draw_wave_3d(vk, s, v3(1.0f, -1.42f, 0.2f), 5.8f, 0.34f, 2.5f, -omega * sec, 60, 0.045f,
                         v4(0.29f, 0.87f, 0.50f, 1.0f), 0.72f, 0, 0.0f);
        hud->formula_banner = "Vitesse du son dans l'air (20 °C)  =  343 m/s  (≈ 1 235 km/h)";
        hud->formula_opacity = smoothstepf(5.0f, 6.8f, lt);
        hud->formula_theme = THEME_CYAN;
    } else if (sc_idx == 2) {
        // SC02_FREQ_AMP: First half Frequency split -> Second half dynamic Amplitude swell with 3D dB towers!
        float amp_beat = smoothstepf(12.2f, 15.0f, lt);
        float swell = 1.0f + amp_beat * (0.45f + 0.55f * sinf(sec * 2.4f));

        hud->act_badge = "ACTE 1 · PHYSIQUE";
        hud->headline_markup = (amp_beat < 0.5f)
            ? "<span foreground='#38BDF8'>Fréquence (Hz)</span> : graves lents vs aigus rapides"
            : "<span foreground='#FBBF24'>Amplitude (dB)</span> : force de la poussée";
        hud->sub_pill_text = "Oreille humaine : 20 Hz → 20 000 Hz · Volume mesuré en décibels (dB)";

        hud->split.enabled = 1; hud->split.opacity = fade_in;
        hud->split.left_title = "BASSE FRÉQUENCE · 60 Hz";
        hud->split.left_sub = "Oscillations lentes · Grand débattement";
        hud->split.left_theme = THEME_CORAL;
        hud->split.right_title = "HAUTE FRÉQUENCE · 4 000 Hz";
        hud->split.right_sub = "Oscillations rapides · Vagues serrées";
        hud->split.right_theme = THEME_CYAN;

        float exc_l = 0.22f * swell * sinf(sec * 3.2f);
        Mat4 xf_l = mat4_mul(mat4_translate(v3(-2.85f, 0.1f, 0.0f)),
                             mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.74f, 0.74f, 0.74f))));
        spk_draw_speaker_driver(vk, s, xf_l, 0, exc_l, 0.0f, 0.0f);
        spk_draw_wave_3d(vk, s, v3(-1.35f, -1.05f, 0.3f), 2.5f, 0.34f * swell, 1.3f, -sec * 3.2f, 44, 0.045f,
                         v4(0.98f, 0.44f, 0.52f, 1.0f), 0.80f, 0, 0.0f);

        float exc_r = 0.08f * swell * sinf(sec * 22.0f);
        Mat4 xf_r = mat4_mul(mat4_translate(v3(1.05f, 0.1f, 0.0f)),
                             mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.46f, 0.46f, 0.46f))));
        spk_draw_speaker_driver(vk, s, xf_r, 0, exc_r, 0.0f, 0.0f);
        spk_draw_wave_3d(vk, s, v3(2.45f, -1.05f, 0.3f), 2.5f, 0.22f * swell, 6.2f, -sec * 12.0f, 58, 0.038f,
                         v4(0.22f, 0.74f, 0.97f, 1.0f), 0.80f, 0, 0.0f);

        // Rising 3D glowing dB amplitude level bars when "amplitude" is explained!
        if (amp_beat > 0.05f) {
            for (int b = 0; b < 6; b++) {
                float h = (0.28f + b * 0.28f) * clampf(swell - 0.55f, 0.25f, 1.35f) * amp_beat;
                Vec4 col = (b < 4) ? v4(0.29f, 0.92f, 0.52f, 0.9f) : v4(0.98f, 0.75f, 0.14f, 0.95f);
                spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(-0.35f + b * 0.14f, -1.55f + h * 0.5f, 0.8f)),
                              mat4_scale(v3(0.10f, h, 0.12f))), col, v4(col.x, col.y, col.z, 0.9f), v4(0.25f, 0.2f, 0, 0));
            }
        }
    } else if (sc_idx == 3) {
        // SC03_FOURIER_SUPERPOSITION + LIVE DEMO 1: Harmonics physically drop & merge into sum curve!
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo1, sec, &demo_on);
        float nh = demo_on ? (1.0f + dprog * 4.5f) : (1.0f + 3.0f * smoothstepf(2.0f, 9.0f, lt));

        hud->act_badge = "ACTE 1 · FOURIER";
        hud->headline_markup = "Superposition : <span foreground='#FBBF24'>plusieurs sons, une seule onde</span>";
        hud->sub_pill_text = "Les pressions s'additionnent : le timbre naît des harmoniques";

        float exc = 0.16f * sinf(sec * 5.0f) + 0.08f * sinf(sec * 10.0f) * clampf(nh - 1.0f, 0.0f, 1.0f)
                  + 0.05f * sinf(sec * 15.0f) * clampf(nh - 2.0f, 0.0f, 1.0f);
        Mat4 spk_xf = mat4_mul(mat4_translate(v3(-2.6f, 0.05f, 0.0f)),
                               mat4_mul(mat4_rotate_z(-(float)M_PI * 0.5f), mat4_scale(v3(0.85f, 0.85f, 0.85f))));
        spk_draw_speaker_driver(vk, s, spk_xf, 0, exc, 0.0f, 0.25f);

        spk_draw_wave_3d(vk, s, v3(0.2f, 1.05f, -0.4f), 3.6f, 0.26f, 2.0f, -sec * 4.0f, 48, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.88f), 0.75f, 0, 0.0f);
        float g2 = clampf(nh - 1.2f, 0.0f, 1.0f);
        if (g2 > 0.02f)
            spk_draw_wave_3d(vk, s, v3(0.2f, 0.35f + 0.5f * (1.0f - g2), -0.4f), 3.6f, 0.17f * g2, 4.0f, -sec * 8.0f, 52, 0.032f,
                             v4(0.98f, 0.75f, 0.14f, 0.88f * g2), 0.80f, 0, 0.0f);
        float g3 = clampf(nh - 2.2f, 0.0f, 1.0f);
        if (g3 > 0.02f)
            spk_draw_wave_3d(vk, s, v3(0.2f, -0.25f + 0.5f * (1.0f - g3), -0.4f), 3.6f, 0.12f * g3, 6.0f, -sec * 12.0f, 56, 0.028f,
                             v4(0.98f, 0.44f, 0.52f, 0.88f * g3), 0.80f, 0, 0.0f);

        // Downward glowing merge arrows feeding into the green sum curve!
        spk_draw_arrow(vk, s, v3(0.2f, 0.05f, -0.1f), v3(0.2f, -0.58f, 0.1f), 0.038f, v4(0.29f, 0.95f, 0.55f, 0.9f), 1.2f);
        spk_draw_wave_3d(vk, s, v3(0.2f, -1.05f, 0.2f), 3.6f, 0.44f, 2.0f, -sec * 4.0f, 68, 0.052f,
                         v4(0.29f, 0.92f, 0.55f, 1.0f), 1.0f, 1, nh);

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
        // SC04_SAMPLING_NYQUIST: Sweeping 3D laser sampler + Blender spinning Car Wheel aliasing demo!
        hud->act_badge = "ACTE 2 · SOFTWARE";
        hud->headline_markup = "Échantillonnage : <span foreground='#FBBF24'>44 100</span> mesures / seconde";
        hud->sub_pill_text = "Théorème de Nyquist-Shannon : f_échantillonnage ≥ 2 × f_max";

        // Sync aliasing switch cleanly to "Trop lent / aliasing / roue de voiture" (~78%..87% of scene)
        float alias_t = smoothstepf(dur * 0.78f, dur * 0.87f, lt);
        float n_samps = 24.0f - 18.5f * alias_t;

        // Sweeping vertical golden laser beam physically scanning across the wave!
        float scan_u = fmodf(sec * 0.42f, 1.0f);
        float scan_x = -1.1f + (scan_u - 0.5f) * 4.4f;
        spk_draw_prim(vk, s->m_cyl, mat4_mul(mat4_translate(v3(scan_x, 0.15f, 0.0f)), mat4_scale(v3(0.022f, 2.5f, 0.022f))),
                      v4(1.0f, 0.85f, 0.25f, 0.65f), v4(1.0f, 0.85f, 0.20f, 1.5f), v4(0.2f, 0.2f, 0, 1.0f));

        spk_draw_wave_3d(vk, s, v3(-1.1f, 0.15f, 0.0f), 4.4f, 0.92f, 3.0f, -sec * 2.2f, 72, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.55f), 0.65f, 0, 0.0f);
        int ns_int = (int)roundf(n_samps);
        for (int k = 0; k <= ns_int; k++) {
            float u = (float)k / (float)ns_int;
            float x = -1.1f + (u - 0.5f) * 4.4f;
            float y = 0.15f + 0.92f * sinf(u * 3.0f * 2.0f * (float)M_PI - sec * 2.2f);
            float h = fabsf(y - 0.15f);
            if (h > 0.03f) {
                spk_draw_prim(vk, s->m_cyl, mat4_mul(mat4_translate(v3(x, 0.15f + (y - 0.15f) * 0.5f, 0.0f)),
                              mat4_scale(v3(0.025f, h, 0.025f))), v4(0.98f, 0.75f, 0.14f, 0.85f),
                              v4(0.98f, 0.75f, 0.14f, 0.65f), v4(0.3f, 0.4f, 0, 0));
            }
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(x, y, 0.0f)), mat4_scale(v3(0.075f, 0.075f, 0.075f))),
                          v4(1.0f, 0.85f, 0.22f, 1.0f), v4(1.0f, 0.85f, 0.22f, 1.1f), v4(0.2f, 0.2f, 0, 0));
        }

        // Blender 5-spoke Alloy Car Wheel rising when "roue de voiture qui tourne à l'envers" is explained!
        if (alias_t > 0.05f) {
            float strobe_step = floorf(sec * 9.0f) * (-0.42f);
            Mat4 wh_base = mat4_mul(mat4_translate(v3(-2.75f, -0.30f + 0.55f * alias_t, 0.45f)),
                                    mat4_scale(v3(0.84f * alias_t, 0.84f * alias_t, 0.84f * alias_t)));
            Mat4 wh_xf = mat4_mul(wh_base, mat4_rotate_z(strobe_step));
            bmesh_draw_part(vk, &s->ctx, s->ctx_wheel_tire, wh_xf, 1.0f);
            bmesh_draw_part(vk, &s->ctx, s->ctx_wheel_rim, wh_xf, 1.0f);
            if (s->ctx_wheel_brake >= 0)   bmesh_draw_part(vk, &s->ctx, s->ctx_wheel_brake, wh_xf, 1.0f);
            if (s->ctx_wheel_caliper >= 0) bmesh_draw_part(vk, &s->ctx, s->ctx_wheel_caliper, wh_base, 1.0f);
            spk_add_callout(hud, vp, W, H, v3(-2.75f, 0.88f, 0.45f), 420, 230, "Effet stroboscopique (Aliasing !)", THEME_CORAL, alias_t);
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_SAMPLING_ALIAS;
        hud->lab.phase = -sec * 2.2f;
        hud->lab.param1 = n_samps;
        hud->lab.title = alias_t > 0.5f ? "ALIASING (SOUS-ÉCHANTILLONNÉ)" : "ÉCHANTILLONNAGE NYQUIST";
        hud->lab.badge = alias_t > 0.5f ? "6 kHz ⚠" : "44,1 kHz ✓";
        hud->lab.footer = alias_t > 0.5f ? "Fausses basses créées par repliement !" : "44 100 Hz > 2 × 20 000 Hz";
    } else if (sc_idx == 5) {
        // SC05_QUANTIZATION_BITS + LIVE DEMO 2
        int demo_on = 0;
        float dprog = in_span_frac(s->ev_demo2, sec, &demo_on);
        int demo_alias = (demo_on && dprog >= 0.333f && dprog < 0.666f);
        float levels = 8.0f;
        if (!demo_on) {
            if (lt < dur * 0.35f) levels = 8.0f;
            else if (lt < dur * 0.68f) levels = 18.0f;
            else levels = 32.0f;
        } else {
            if (dprog < 0.333f) levels = 32.0f;
            else if (dprog < 0.666f) levels = 16.0f;
            else levels = 6.0f;
        }

        hud->act_badge = "ACTE 2 · SOFTWARE";
        hud->headline_markup = "Quantification : <span foreground='#FB7185'>8-bit</span> vs <span foreground='#4ADE80'>16-bit</span> vs <span foreground='#38BDF8'>24-bit</span>";
        hud->sub_pill_text = "16-bit = 65 536 niveaux (-32 768 à +32 767)";

        int n_sh = (levels < 10.0f) ? 6 : 12;
        for (int j = 0; j < n_sh; j++) {
            float y = -0.95f + 1.90f * ((float)j / (float)(n_sh - 1));
            spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(-1.1f, y, -0.35f)), mat4_scale(v3(4.4f, 0.016f, 0.65f))),
                          v4(0.98f, 0.75f, 0.14f, 0.28f), v4(0.98f, 0.75f, 0.14f, 0.25f), v4(0.3f, 0.1f, 0, 0));
        }
        // Smooth reference wave (ghost cyan) behind quantized staircase wave (coral)
        spk_draw_wave_3d(vk, s, v3(-1.1f, 0.0f, -0.10f), 4.4f, 0.95f, 2.0f, -sec * 2.5f, 64, 0.028f,
                         v4(0.22f, 0.74f, 0.97f, 0.45f), 0.5f, 0, 0.0f);
        spk_draw_wave_3d(vk, s, v3(-1.1f, 0.0f, 0.08f), 4.4f, 0.95f, 2.0f, -sec * 2.5f, 72, 0.054f,
                         v4(0.98f, 0.44f, 0.52f, 1.0f), 0.90f, 2, levels);

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = demo_alias ? LAB_SAMPLING_ALIAS : LAB_QUANTIZATION;
        hud->lab.phase = -sec * 2.5f;
        hud->lab.param1 = demo_alias ? 6.0f : levels;
        if (demo_alias) {
            hud->lab.title = "ALIASING (SOUS-ÉCHANTILLONNÉ)";
            hud->lab.badge = "6 kHz ⚠";
            hud->lab.footer = "Repliement : les aigus deviennent métalliques";
        } else if (demo_on && dprog < 0.333f) {
            hud->lab.title = "QUALITÉ STUDIO (RÉFÉRENCE)";
            hud->lab.badge = "48 kHz · 16-BIT";
            hud->lab.footer = "Signal complet, aucune dégradation audible";
        } else {
            hud->lab.title = "QUANTIFICATION NUMÉRIQUE";
            hud->lab.badge = (levels < 10.0f) ? "3-BIT (8 NIV)" : (levels < 22.0f ? "8-BIT (256)" : "16-BIT (65 536)");
            hud->lab.footer = "Plus de bits = moins de bruit de quantification";
        }

        if (demo_on) {
            hud->demo_active = 1; hud->demo_opacity = 1.0f; hud->demo_progress = dprog;
            hud->demo_title = "DÉMO AUDIO EN DIRECT · DÉGRADATION NUMÉRIQUE";
            if (dprog < 0.333f) hud->demo_stage_label = "1. Qualité Studio : 48 kHz / 16-bit (Cristallin)";
            else if (dprog < 0.666f) hud->demo_stage_label = "2. Sous-échantillonné : 6 kHz (Aliasing métallique !)";
            else hud->demo_stage_label = "3. Écrasé en 3-bit : seulement 8 niveaux (Grésillement !)";
        }
    } else if (sc_idx == 6) {
        // SC06_PCM_MEMORY: Seated inside the OPEN BLENDER LAPTOP motherboard (NO floating RAM stick!)
        hud->act_badge = "ACTE 2 · MÉMOIRE";
        hud->headline_markup = "Le format <span foreground='#38BDF8'>PCM brut (WAV)</span> en RAM";
        hud->sub_pill_text = "Un tableau d'entiers entrelacés [G, D, G, D…] — 10 Mo / min";

        Mat4 lap_xf = mat4_translate(v3(-0.95f, -0.58f, 0.0f));
        spk_draw_laptop(vk, s, lap_xf, 1.0f, 1.0f);

        // Interleaved [G][D] glowing data blocks rising straight out of the motherboard's seated RAM!
        for (int i = 0; i < 12; i++) {
            float u = fmodf((float)i / 12.0f + sec * 0.32f, 1.0f);
            float x = -1.95f + u * 2.35f;
            int is_L = (i % 2 == 0);
            float h = 0.20f + 0.32f * fabsf(sinf(i * 0.9f + sec * 3.0f));
            Vec4 col = is_L ? v4(0.22f, 0.78f, 0.98f, 0.95f) : v4(0.98f, 0.75f, 0.14f, 0.95f);
            spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(x, -0.28f + h * 0.5f, 0.52f)), mat4_scale(v3(0.16f, h, 0.16f))),
                          col, v4(col.x, col.y, col.z, 0.75f), v4(0.3f, 0.3f, 0, 0));
        }

        hud->lab.enabled = 1; hud->lab.opacity = fade_in;
        hud->lab.mode = LAB_PCM_HEX;
        hud->lab.phase = sec * 2.5f;
        hud->lab.title = "MÉMOIRE RAM · PCM STÉRÉO int16_t";
        hud->lab.badge = "44,1 kHz · 16-bit";
        hud->lab.footer = "≈ 10 Mo / minute (WAV qualité CD)";
        spk_add_callout(hud, vp, W, H, v3(-0.85f, -0.42f, 0.65f), 460, 815, "Barrette RAM sur la carte mère", THEME_CYAN, fade_in);
    } else if (sc_idx == 7) {
        // SC07_COMPRESSION_MP3: Beat 1 FLAC lossless block array -> Beat 2 3D FFT Spectrum + Crisp Golden Masking Curve!
        float psycho = smoothstepf(8.4f, 10.4f, lt);
        float mask_p = smoothstepf(14.5f, 25.0f, lt);
        hud->act_badge = "ACTE 2 · COMPRESSION";
        hud->headline_markup = (psycho < 0.5f)
            ? "Compression sans perte : <span foreground='#4ADE80'>FLAC (÷ 2)</span>"
            : "Psychoacoustique : <span foreground='#FB7185'>MP3 / AAC / Opus (÷ 10)</span>";
        hud->sub_pill_text = (psycho < 0.5f)
            ? "FLAC exploite les régularités mathématiques sans perdre un seul bit"
            : "La psychoacoustique supprime 90 % des données inaudibles";

        if (psycho < 0.5f) {
            // Beat 1: Sleek 12-slab PCM data array compressing cleanly to 50% width (FLAC lossless!)
            float comp = smoothstepf(2.0f, 6.8f, lt);
            float spacing = 0.29f * (1.0f - 0.50f * comp);
            float slab_w = 0.21f * (1.0f - 0.45f * comp);
            for (int i = 0; i < 12; i++) {
                float sx = -0.35f + ((float)i - 5.5f) * spacing;
                float sh = 0.55f + 0.72f * fabsf(sinf(i * 0.75f + 0.4f));
                Vec4 col = v4(0.22f + 0.09f * comp, 0.78f + 0.10f * comp, 0.96f - 0.44f * comp, 0.94f);
                spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(sx, -0.65f + sh * 0.5f, 0.0f)),
                              mat4_scale(v3(slab_w, sh, 0.36f))),
                              col, v4(col.x, col.y, col.z, 0.65f), v4(0.25f, 0.35f, 0, 0));
            }
            float edge = 6.0f * spacing + 0.25f;
            spk_draw_arrow(vk, s, v3(-0.35f - edge - 1.15f, 0.05f, 0.0f), v3(-0.35f - edge, 0.05f, 0.0f), 0.055f, v4(0.98f, 0.78f, 0.18f, 1.0f), 1.1f);
            spk_draw_arrow(vk, s, v3(-0.35f + edge + 1.15f, 0.05f, 0.0f), v3(-0.35f + edge, 0.05f, 0.0f), 0.055f, v4(0.98f, 0.78f, 0.18f, 1.0f), 1.1f);
            spk_add_callout(hud, vp, W, H, v3(-0.35f, 0.75f, 0.0f), 860, 240, comp > 0.5f ? "FLAC : 5 Mo · 0 bit perdu !" : "PCM brut : 10 Mo", THEME_GREEN, 1.0f);
        } else {
            // Beat 2: Crisp 3D FFT Spectrum bars + sleek glowing 3D golden psychoacoustic masking curve!
            for (int i = 0; i < 20; i++) {
                float x = -3.2f + i * 0.24f;
                float hr = 0.38f + 0.30f * fabsf(sinf(i * 1.4f + sec * 2.2f));
                if (i == 6) hr = 2.45f;
                else if (i == 14) hr = 1.60f;
                float dist6 = fabsf((float)(i - 6));
                float dist14 = fabsf((float)(i - 14));
                float thresh = fmaxf(2.25f * expf(-dist6 * 0.32f), 1.42f * expf(-dist14 * 0.38f));
                int masked = (i != 6 && i != 14 && hr < thresh);
                float h = masked ? hr * (1.0f - 0.88f * mask_p) : hr;
                Vec4 col = masked ? v4(0.98f, 0.44f, 0.52f, 0.90f - 0.65f * mask_p) : v4(0.22f, 0.74f, 0.97f, 0.98f);
                spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(x, -1.2f + h * 0.5f, 0.0f)), mat4_scale(v3(0.17f, fmaxf(0.05f, h), 0.25f))),
                              col, v4(col.x, col.y, col.z, masked ? 0.35f : 0.80f), v4(0.25f, 0.35f, 0, 0));
            }
            // Crisp 3D golden masking threshold ribbon floating cleanly in front of the FFT skyline!
            float curve_op = smoothstepf(11.0f, 14.5f, lt);
            if (curve_op > 0.04f) {
                for (int k = 0; k < 38; k++) {
                    float fi = (float)k * (19.0f / 37.0f);
                    float x = -3.2f + fi * 0.24f;
                    float th = fmaxf(2.28f * expf(-fabsf(fi - 6.0f) * 0.32f), 1.45f * expf(-fabsf(fi - 14.0f) * 0.38f));
                    float y = -1.2f + th * curve_op;
                    spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(x, y, 0.24f)), mat4_scale(v3(0.052f, 0.052f, 0.052f))),
                                  v4(0.99f, 0.82f, 0.18f, 0.95f * curve_op), v4(1.0f, 0.78f, 0.14f, 1.35f), v4(0.2f, 0.2f, 0, 0));
                    if (k % 3 == 0 && th > 0.35f) {
                        spk_draw_prim(vk, s->m_cyl, mat4_mul(mat4_translate(v3(x, -1.2f + th * 0.5f * curve_op, 0.22f)),
                                      mat4_scale(v3(0.012f, th * curve_op, 0.012f))),
                                      v4(0.99f, 0.78f, 0.18f, 0.24f * curve_op), v4(0.99f, 0.78f, 0.18f, 0.5f), v4(0.2f, 0.2f, 0, 1.0f));
                    }
                }
                spk_add_callout(hud, vp, W, H, v3(-3.2f + 6.0f * 0.24f, 1.15f, 0.24f), 500, 235, "Seuil de masquage (sons cachés)", THEME_GOLD, curve_op);
            }
        }

        // Only show Psychoacoustic Signal Lab once Beat 2 begins (never contradicts FLAC Beat 1!)
        float lab_op = smoothstepf(8.8f, 11.0f, lt);
        if (lab_op > 0.02f) {
            hud->lab.enabled = 1; hud->lab.opacity = lab_op;
            hud->lab.mode = LAB_FFT_MASKING;
            hud->lab.phase = sec * 2.0f;
            hud->lab.param1 = mask_p;
            hud->lab.title = "MASQUAGE PSYCHOACOUSTIQUE";
            hud->lab.badge = mask_p > 0.5f ? "10 Mo → 1 Mo" : "SPECTRE FFT";
            hud->lab.footer = "Les sons masqués sont supprimés (MP3 / Opus)";
        }
    } else if (sc_idx == 8) {
        // SC08_OS_MIXER_QUIZ1: 3 app waves flowing into OS Mixer + Glowing Red Clipping Laser Ceiling!
        int q_on = 0;
        float qprog = in_span_frac(s->ev_quiz1, sec, &q_on);
        int revealed = (sec > s->ev_quiz1.end);

        hud->act_badge = "ACTE 2 · MIXEUR OS";
        hud->headline_markup = "Mixage audio : <span foreground='#38BDF8'>addition de tableaux float32</span>";
        hud->sub_pill_text = revealed ? "Dépassement de +1,0 → Écrêtage numérique (Clipping) !" : "Musique + Jeu + Appel = simple somme échantillon par échantillon";

        float gain = revealed ? 1.62f : (q_on ? 1.0f + 0.45f * qprog : 0.88f);
        spk_draw_wave_3d(vk, s, v3(-1.3f, 1.15f, -0.3f), 3.6f, 0.28f, 2.0f, -sec * 3.0f, 44, 0.036f,
                         v4(0.22f, 0.74f, 0.97f, 0.88f), 0.7f, 0, 0.0f);
        spk_draw_wave_3d(vk, s, v3(-1.3f, 0.42f, -0.3f), 3.6f, 0.28f, 3.0f, -sec * 4.5f, 44, 0.036f,
                         v4(0.98f, 0.75f, 0.14f, 0.88f), 0.7f, 0, 0.0f);
        // Red glowing "+1.0 MAX" physical laser ceiling bar slicing the combined wave on reveal!
        if (q_on || revealed) {
            spk_draw_prim(vk, s->m_box, mat4_mul(mat4_translate(v3(-1.3f, -0.22f, 0.2f)), mat4_scale(v3(3.9f, 0.045f, 0.35f))),
                          v4(0.98f, 0.22f, 0.32f, 0.90f), v4(1.0f, 0.20f, 0.30f, 1.5f), v4(0.2f, 0.2f, 0, 1.0f));
        }
        spk_draw_wave_3d(vk, s, v3(-1.3f, -0.75f, 0.2f), 3.6f, 0.52f, 2.0f, -sec * 3.0f, 64, 0.052f,
                         revealed ? v4(0.98f, 0.36f, 0.44f, 1.0f) : v4(0.29f, 0.87f, 0.50f, 1.0f),
                         1.0f, revealed ? 3 : 0, gain);

        spk_add_callout(hud, vp, W, H, v3(-3.0f, 1.15f, -0.3f), 340, 240, "Musique + Jeu + Appel", THEME_CYAN, fade_in);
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
        // SC09_RING_BUFFER_DMA: Glowing 3D Memory Carousel with CPU write arm & DMA read laser + Underrun strobe!
        hud->act_badge = "ACTE 2 · RING BUFFER";
        hud->headline_markup = "Tampon circulaire (<span foreground='#38BDF8'>Ring Buffer</span>) &amp; DMA";
        hud->sub_pill_text = "Le relais entre un CPU irrégulier et une carte son métronomique";

        int slots = 24;
        float r_ring = 2.05f;
        float underrun = smoothstepf(dur * 0.65f, dur * 0.82f, lt);
        float dma_ang = fmodf(sec * 1.25f, 2.0f * (float)M_PI);
        float lead = (1.0f - 0.92f * underrun) * 1.45f + 0.28f * sinf(sec * 4.8f) * (1.0f - underrun);
        float cpu_ang = fmodf(dma_ang + lead, 2.0f * (float)M_PI);

        for (int i = 0; i < slots; i++) {
            float a = (float)i / (float)slots * 2.0f * (float)M_PI;
            float diff = fmodf(a - dma_ang + 4.0f * (float)M_PI, 2.0f * (float)M_PI);
            int filled = (diff < lead);
            Vec3 p = v3(r_ring * cosf(a), 0.0f, r_ring * sinf(a));
            Mat4 bm = mat4_mul(mat4_translate(p), mat4_mul(mat4_rotate_y(-a), mat4_scale(v3(0.32f, filled ? 0.38f : 0.14f, 0.42f))));
            Vec4 col = filled ? v4(0.22f, 0.78f, 0.98f, 0.95f)
                              : (underrun > 0.6f && diff < 0.55f ? v4(0.98f, 0.22f, 0.30f, 0.98f) : v4(0.16f, 0.20f, 0.28f, 0.78f));
            spk_draw_prim(vk, s->m_box, bm, col, v4(col.x, col.y, col.z, filled ? 0.70f : (underrun > 0.6f ? 0.8f : 0.12f)), v4(0.3f, 0.35f, 0, 0));
        }
        Vec3 p_cpu = v3((r_ring + 0.68f) * cosf(cpu_ang), 0.42f, (r_ring + 0.68f) * sinf(cpu_ang));
        Vec3 p_dma = v3((r_ring - 0.68f) * cosf(dma_ang), 0.42f, (r_ring - 0.68f) * sinf(dma_ang));
        spk_draw_arrow(vk, s, p_cpu, v3(r_ring * cosf(cpu_ang), 0.18f, r_ring * sinf(cpu_ang)), 0.045f, v4(0.98f, 0.75f, 0.14f, 1.0f), 1.3f);
        spk_draw_arrow(vk, s, v3(r_ring * cosf(dma_ang), 0.18f, r_ring * sinf(dma_ang)), p_dma, 0.045f, v4(0.29f, 0.92f, 0.52f, 1.0f), 1.3f);

        spk_add_callout(hud, vp, W, H, p_cpu, 1480, 290, "Écriture CPU (par rafales)", THEME_GOLD, fade_in);
        spk_add_callout(hud, vp, W, H, p_dma, 420, 310, "Lecture DMA (cadence fixe 48 kHz)", THEME_GREEN, fade_in);
        if (underrun > 0.6f) {
            hud->formula_banner = "BUFFER UNDERRUN : anneau vide → clic / grésillement audio !";
            hud->formula_opacity = smoothstepf(0.6f, 0.85f, underrun);
            hud->formula_theme = THEME_CORAL;
        }
    } else if (sc_idx == 10 || sc_idx == 11) {
        // SC10_I2S_CLOCK & SC11_DAC_RECONSTRUCTION: Animated Quartz pulse + DAC lid opening + 3D Reconstruction wave!
        hud->act_badge = "ACTE 3 · DAC";
        hud->headline_markup = (sc_idx == 10)
            ? "Bus série <span foreground='#FBBF24'>I²S</span> &amp; horloge à quartz"
            : "Dans le <span foreground='#38BDF8'>DAC</span> : numérique → onde analogique lisse";
        hud->sub_pill_text = (sc_idx == 10)
            ? "BCLK · LRCLK · DATA cadencés à la microseconde"
            : "Mythe brisé : le filtre de reconstruction gomme tout effet d'escalier !";

        Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-0.6f, -0.35f, 0.0f)), mat4_scale(v3(0.95f, 0.95f, 0.95f)));
        float die_lift = (sc_idx == 11) ? 0.25f * smoothstepf(1.0f, 3.0f, lt) : 0.0f;
        spk_draw_audio_pcb(vk, s, pcb_xf, die_lift);

        // Pulsing quartz glow ring on SC10
        float q_pulse = 0.5f + 0.5f * sinf(sec * 18.0f);
        spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(-2.15f, -0.10f, -0.82f)), mat4_scale(v3(0.14f + 0.06f * q_pulse, 0.14f, 0.14f))),
                      v4(0.99f, 0.85f, 0.25f, 0.65f), v4(1.0f, 0.85f, 0.20f, 1.8f * q_pulse), v4(0.2f, 0.2f, 0, 1.0f));

        // Racing I2S bit pulses along the 3 gold lanes!
        for (int b = 0; b < 12; b++) {
            float u = fmodf((float)b / 12.0f + sec * 1.15f, 1.0f);
            float bx = -2.75f + u * 1.50f;
            float bz = (b % 3 - 1) * 0.33f;
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(bx, -0.22f, bz)), mat4_scale(v3(0.065f, 0.065f, 0.065f))),
                          v4(0.99f, 0.85f, 0.25f, 1.0f), v4(1.0f, 0.82f, 0.15f, 1.5f), v4(0.2f, 0.2f, 0, 0));
        }

        if (sc_idx == 10) {
            spk_add_callout(hud, vp, W, H, v3(-2.15f, -0.15f, -0.82f), 420, 260, "Horloge à Quartz", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(-1.95f, -0.15f, 0.10f), 430, 680, "Bus série I²S (bits 0 / 1)", THEME_CYAN, fade_in);
            spk_add_callout(hud, vp, W, H, v3(-0.92f, -0.05f, 0.0f), 1180, 280, "Puce DAC", THEME_GREEN, fade_in);
        } else {
            float smooth = smoothstepf(dur * 0.42f, dur * 0.72f, lt);
            // Floating 3D wave above the DAC physically morphing from coral staircase -> smooth emerald sine!
            spk_draw_wave_3d(vk, s, v3(-0.65f, 0.82f, 0.0f), 2.4f, 0.38f, 2.0f, -sec * 3.0f, 44, 0.042f,
                             smooth > 0.5f ? v4(0.29f, 0.92f, 0.52f, 1.0f) : v4(0.98f, 0.44f, 0.52f, 1.0f),
                             1.1f, smooth > 0.5f ? 0 : 2, 7.0f);

            hud->lab.enabled = 1; hud->lab.opacity = fade_in;
            hud->lab.mode = LAB_DAC_RECONSTRUCT;
            hud->lab.phase = -sec * 2.5f;
            hud->lab.param1 = smooth;
            hud->lab.title = "FILTRE DE RECONSTRUCTION DAC";
            hud->lab.badge = smooth > 0.5f ? "ONDE LISSE ✓" : "R-2R / ΔΣ";
            hud->lab.footer = "Le passe-bas à 20 kHz efface les marches !";
            spk_add_callout(hud, vp, W, H, v3(-0.92f, 0.15f, 0.0f), 460, 270, "Cœur DAC (R-2R / Sigma-Delta)", THEME_CYAN, fade_in);
        }
    } else if (sc_idx == 12 || sc_idx == 13) {
        // SC12_AMP_CLASS_AB (rising red heat particles off heatsinks!) & SC13_AMP_CLASS_D (Smartphone + flashing PWM MOSFETs!)
        hud->act_badge = "ACTE 3 · AMPLIFICATEUR";
        hud->headline_markup = (sc_idx == 12)
            ? "L'amplificateur : <span foreground='#FBBF24'>sculpter la puissance</span>"
            : "Amplificateur <span foreground='#38BDF8'>Classe D</span> : PWM &amp; rendement &gt; 90 %";
        hud->sub_pill_text = (sc_idx == 12)
            ? "Un petit signal de 1 V pilote des transistors — en Classe A-B, l'excès chauffe"
            : "Transistors ON/OFF à 400 kHz + filtre bobine-condensateur (LC)";

        Mat4 pcb_xf = mat4_mul(mat4_translate(v3(-0.6f, -0.40f, 0.0f)), mat4_scale(v3(0.95f, 0.95f, 0.95f)));
        spk_draw_audio_pcb(vk, s, pcb_xf, 0.0f);

        if (sc_idx == 12) {
            // Small blue 1V input wave on left -> Giant gold amplified wave on right + rising orange heat particles!
            spk_draw_wave_3d(vk, s, v3(-0.3f, 0.35f, 0.1f), 1.0f, 0.12f, 2.0f, -sec * 4.0f, 22, 0.03f,
                             v4(0.22f, 0.78f, 0.98f, 0.95f), 1.0f, 0, 0);
            spk_draw_wave_3d(vk, s, v3(1.55f, 0.55f, 0.1f), 1.4f, 0.48f, 2.0f, -sec * 4.0f, 28, 0.048f,
                             v4(0.98f, 0.78f, 0.18f, 1.0f), 1.2f, 0, 0);
            // Rising thermal heat embers drifting upward from the aluminum heatsinks!
            for (int h = 0; h < 14; h++) {
                float u = fmodf(sec * 0.65f + h / 14.0f, 1.0f);
                float hx = 0.38f + 0.18f * sinf(h * 2.4f + sec * 2.0f);
                float hy = 0.05f + u * 1.45f;
                float hz = ((h % 2 == 0) ? 0.48f : -0.48f) + 0.12f * cosf(h * 1.9f);
                spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(hx, hy, hz)), mat4_scale(v3(0.065f, 0.065f, 0.065f))),
                              v4(1.0f, 0.38f, 0.14f, (1.0f - u) * 0.85f), v4(1.0f, 0.32f, 0.10f, 1.4f), v4(0.2f, 0.2f, 0, 0));
            }
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.05f, 0.45f), 430, 270, "Transistors (Classe A-B)", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.85f, -0.45f), 1460, 280, "Pertes thermiques (chaleur)", THEME_CORAL, smoothstepf(4.0f, 6.0f, lt));
        } else {
            // Smartphone cutaway cleanly framed on left + flashing ON/OFF PWM MOSFETs -> Toroidal LC filter!
            Mat4 ph_xf = mat4_mul(mat4_translate(v3(-2.10f, 0.22f, 0.42f)),
                                  mat4_mul(mat4_rotate_y(0.42f), mat4_scale(v3(0.68f, 0.68f, 0.68f))));
            spk_draw_smartphone(vk, s, ph_xf, 0.85f);

            int sw_on = (sinf(sec * 24.0f) > 0.0f) ? 1 : 0;
            spk_draw_prim(vk, s->m_sphere, mat4_mul(mat4_translate(v3(0.42f, 0.08f, sw_on ? 0.48f : -0.48f)), mat4_scale(v3(0.14f, 0.14f, 0.14f))),
                          v4(1.0f, 0.82f, 0.18f, 0.95f), v4(1.0f, 0.80f, 0.15f, 1.8f), v4(0.2f, 0.2f, 0, 0));
            // Smooth cyan wave emerging out of the toroidal LC filter!
            spk_draw_wave_3d(vk, s, v3(1.18f, 0.65f, -0.35f), 1.45f, 0.36f, 2.0f, -sec * 3.8f, 28, 0.042f,
                             v4(0.22f, 0.82f, 1.0f, 1.0f), 1.2f, 0, 0);

            hud->lab.enabled = 1; hud->lab.opacity = fade_in;
            hud->lab.mode = LAB_CLASS_D_PWM;
            hud->lab.phase = -sec * 2.8f;
            hud->lab.title = "CLASSE D · PWM → FILTRE LC";
            hud->lab.badge = "RENDEMENT > 90 %";
            hud->lab.footer = "Impulsions PWM lissées par la bobine + condensateur";
            spk_add_callout(hud, vp, W, H, v3(0.42f, 0.08f, 0.48f), 640, 235, "MOSFETs ON / OFF (400 kHz)", THEME_GOLD, fade_in);
            spk_add_callout(hud, vp, W, H, v3(1.18f, 0.04f, -0.38f), 1070, 235, "Filtre LC (bobine + condo)", THEME_CYAN, fade_in);
        }
    }
}
