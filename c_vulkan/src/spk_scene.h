#ifndef SPK_SCENE_H
#define SPK_SCENE_H

#include "vk_engine.h"
#include "bmesh_loader.h"
#include "spk_hud.h"

#define mat4_identity    m4_identity
#define mat4_mul         m4_mul
#define mat4_mul_v4      m4_mul_v4
#define mat4_translate   m4_translate
#define mat4_scale       m4_scale
#define mat4_rotate_x    m4_rot_x
#define mat4_rotate_y    m4_rot_y
#define mat4_rotate_z    m4_rot_z
#define mat4_perspective m4_perspective_vk
static inline Mat4 mat4_lookat(Vec3 eye, Vec3 tgt, Vec3 up) { return m4_look_at(eye, tgt, up, NULL, NULL); }

#define SPK_SCENE_COUNT 28

typedef struct {
    float start;
    float end;
    float dur;
} SpkTimeSpan;

static inline float spk_in_span_frac(SpkTimeSpan sp, float sec, int *active) {
    if (sp.dur > 0.05f && sec >= sp.start && sec <= sp.end) {
        if (active) *active = 1;
        return clampf((sec - sp.start) / sp.dur, 0.0f, 1.0f);
    }
    if (active) *active = 0;
    return 0.0f;
}

typedef struct {
    // 5 real Blender 4.0 .bmesh packs
    BmeshModel drv;   // speaker_driver.bmesh
    BmeshModel mon;   // studio_monitor.bmesh
    BmeshModel hp;    // headphones_pack.bmesh
    BmeshModel elec;  // electronics_pack.bmesh
    BmeshModel ctx;   // context_pack.bmesh

    // Cached part indices in speaker_driver.bmesh
    int drv_basket, drv_basket_cut;
    int drv_pole, drv_pole_cut;
    int drv_mag, drv_mag_cut;
    int drv_top, drv_top_cut;
    int drv_former, drv_former_cut;
    int drv_wire, drv_wire_cut;
    int drv_spider, drv_spider_cut;
    int drv_cone, drv_cone_cut;
    int drv_surr, drv_surr_cut;
    int drv_dust, drv_dust_cut;
    int drv_bolts, drv_bolts_cut;
    int drv_term, drv_term_cut;
    int drv_tinsel, drv_tinsel_cut;

    // Cached part indices in studio_monitor.bmesh & electronics_pack.bmesh
    int mon_hw;
    int elec_ferrite, elec_conns, elec_smd;
    int elec_head, elec_ears;

    // Cached part indices in headphones_pack.bmesh (zero per-frame string lookups!)
    int hp_iem_shell, hp_iem_tip, hp_ear_drum, hp_ear_canal;
    int hp_planar_frame, hp_planar_mag_f, hp_planar_mag_b, hp_planar_trace, hp_planar_film;
    int hp_ba_shell, hp_ba_mags, hp_ba_coil, hp_ba_arm, hp_ba_mem;
    int hp_earpad_cut, hp_cup_closed_cut, hp_cup_open_cut, hp_open_grille_cut, hp_baffle_cut;
    int hp_anc_dsp, hp_bt_batt, hp_mic_ext, hp_mic_int;

    // Cached part indices in context_pack.bmesh
    int ctx_hp_band, ctx_hp_cushion, ctx_hp_yokes;
    int ctx_hp_lshell, ctx_hp_lpad, ctx_hp_lring;
    int ctx_hp_rshell, ctx_hp_rpad, ctx_hp_rring, ctx_hp_rbaffle;
    int ctx_lap_base, ctx_lap_deck, ctx_lap_keys, ctx_lap_lid, ctx_lap_scr, ctx_lap_scr_ui;
    int ctx_lap_mobo, ctx_lap_chips, ctx_lap_cooling, ctx_lap_traces;
    int ctx_phone_body, ctx_phone_scr, ctx_phone_scr_ui, ctx_phone_cams, ctx_phone_pcb, ctx_phone_chips;
    int ctx_wheel_tire, ctx_wheel_rim, ctx_wheel_brake, ctx_wheel_caliper;

    // Shared procedural primitives for particles, 3D waves, arrows, rings
    int m_sphere;
    int m_box;
    int m_cyl;
    int m_cone;
    int m_torus;
    int m_plane;

    // Timeline loaded from scenes_fr.json
    SpkTimeSpan scenes[SPK_SCENE_COUNT];
    float total_dur;

    // Exact live audio demo & quiz windows from scenes_fr.json
    SpkTimeSpan ev_demo1;
    SpkTimeSpan ev_demo2;
    SpkTimeSpan ev_demo3;
    SpkTimeSpan ev_demo4;
    SpkTimeSpan ev_demo5;
    SpkTimeSpan ev_quiz1;
    SpkTimeSpan ev_quiz2;
} SpkScene;

int spk_scene_init(SpkScene *s, VkEngine *vk, const char *scenes_json_path, const char *assets_dir);
void spk_scene_render_frame(SpkScene *s, VkEngine *vk, SpkHudCairo *hud, float sec, uint8_t **out_rgba);

// Shared drawing helpers (implemented in spk_scenes_sw.c)
void spk_draw_prim(VkEngine *vk, int mesh_id, Mat4 model, Vec4 col, Vec4 emis, Vec4 matp);
void spk_draw_studio_floor(VkEngine *vk, const SpkScene *s, float y_pos);
void spk_draw_arrow(VkEngine *vk, const SpkScene *s, Vec3 from, Vec3 to, float rad, Vec4 col, float emis_i);
void spk_draw_wave_3d(VkEngine *vk, const SpkScene *s, Vec3 origin, float len, float amp, float freq,
                      float phase, int count, float rad, Vec4 col, float emis_i, int mode, float param);
void spk_draw_speaker_driver(VkEngine *vk, const SpkScene *s, Mat4 base_xf, int cutaway,
                             float excursion, float explode, float highlight_coil);
void spk_draw_audio_pcb(VkEngine *vk, const SpkScene *s, Mat4 pcb_xf, float die_lift);
void spk_draw_full_headphones(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float open_right, float excursion);
void spk_draw_laptop(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float open_deck, float ram_glow);
void spk_draw_smartphone(VkEngine *vk, const SpkScene *s, Mat4 base_xf, float cutaway_back);
void spk_add_callout(SpkHudState *hud, Mat4 viewProj, int W, int H,
                     Vec3 world_pt, float box_x, float box_y,
                     const char *text, CalloutTheme theme, float opacity);

// Scene dispatchers
void spk_render_sw_scene(const SpkScene *s, VkEngine *vk, SpkHudState *hud,
                         int sc_idx, float lt, float dur, float sec,
                         Mat4 *out_vp, Vec3 *out_cam, Vec3 *out_tgt);
void spk_render_hw_scene(const SpkScene *s, VkEngine *vk, SpkHudState *hud,
                         int sc_idx, float lt, float dur, float sec,
                         Mat4 *out_vp, Vec3 *out_cam, Vec3 *out_tgt);

#endif // SPK_SCENE_H
