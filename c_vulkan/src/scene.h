#ifndef SCENE_H
#define SCENE_H

#include "vk_engine.h"
#include "hud_cairo.h"

typedef enum {
    SC_ATOM = 0,
    SC_FREE_WIRE,
    SC_MARBLE_INSTANT,
    SC_INSIDE_BATTERY,
    SC_HERO_VOLTAGE,
    SC_HERO_BULB,
    SC_CONV_VS_ELECTRON,
    SC_VOLTAGE_COMPARE,
    SC_RESISTOR,
    SC_OHMS_LAW,
    SC_WATTS_POWER,
    SC_COND_INSUL,
    SC_SWITCH,
    SC_SERIES_QUIZ,
    SC_PARALLEL_QUIZ,
    SC_SHORT_CIRCUIT,
    SC_FUSE,
    SC_CAPACITOR,
    SC_DIODE,
    SC_DC,
    SC_AC,
    SC_PHONE_CHARGER,
    SC_GENERATOR,
    SC_MOTOR,
    SC_TRANSFORMER,
    SC_POWER_GRID,
    SC_BIRD_SAFETY,
    SC_RECAP_4,
    SC_COUNT
} SceneId;

typedef struct {
    // Core reusable primitives
    int m_sphere;
    int m_sphere_hi;
    int m_cyl_closed;
    int m_torus_orbit[3];
    int m_torus_ring;
    int m_torus_thread;
    int m_torus_band; // Half-arch band for resistor color bands
    int m_box;
    int m_cone;
    int m_pylon;      // 4-sided tapered steel tower
    int m_roof;       // 4-sided pyramid roof
    int m_plane;

    // Cutaway copper wire
    int m_wire_back;
    int m_wire_inner;
    int m_wire_front_glass;

    // Reusable A19 Glass Light Bulb
    int m_bulb_glass;
    int m_bulb_lead_l;
    int m_bulb_lead_r;
    int m_bulb_filament;

    // Hero circuit wires
    int m_circuit_wire_low;
    int m_circuit_core_low;
    int m_circuit_wire_up;
    int m_circuit_core_up;

    // Voltage Compare (1.5V top vs 3.0V bottom)
    int m_vc_low_1, m_vc_up_1;
    int m_vc_low_2, m_vc_up_2;
    Vec3 vc_loop_1[14];
    Vec3 vc_loop_2[14];

    // Resistance bottleneck
    int m_res_pipe;
    int m_res_cone_l;
    int m_res_cone_r;
    int m_res_core;
    struct { float u0, lane_y, lane_z, phase; } res_e[32];

    // Conductors vs Insulators
    int m_ci_shell;
    struct { float u0, y, z, phase; } ci_free[18];

    // Mechanical Switch circuit
    int m_sw_low, m_sw_up_l, m_sw_up_r;
    Vec3 sw_loop[16];

    // Series circuit (2 bulbs)
    int m_ser_w1, m_ser_w2, m_ser_w3;
    Vec3 ser_loop[19];

    // Parallel circuit (2 independent lanes)
    int m_par_left, m_par_right;
    int m_par_t1, m_par_t2, m_par_b1, m_par_b2;
    Vec3 par_loop_top[11];
    Vec3 par_loop_bot[10];

    // Short circuit
    int m_sh_low, m_sh_up;
    Vec3 sh_loop_norm[10];
    Vec3 sh_loop_short[7];

    // DC vs AC
    int m_dcac_low, m_dcac_up;
    Vec3 dcac_loop[10];

    // Spinning Magnet Generator
    int m_gen_coil;
    int m_gen_w1, m_gen_w2;
    Vec3 gen_coil_pts[61];

    // Power Grid Diorama
    int m_grid_line;
    Vec3 grid_pts[7];

    // Extended 6-minute scenes (scenes_extended.c)
    int m_ext_glass_tube;       // Open glass cylinder for Marble & Fuse scenes
    int m_ext_batt_cut_back;    // Cutaway battery back shell
    int m_ext_batt_cut_glass;   // Cutaway battery front glass window
    int m_ext_batt_ext_wire;    // External loop wire for Inside Battery
    Vec3 ext_batt_loop[12];
    int m_ext_heater_coil;      // Thick helical nichrome heating coil (Watts scene)
    Vec3 ext_heater_pts[48];
    int m_ext_tr_pri_coil;      // Transformer 4-turn primary coil
    int m_ext_tr_sec_coil;      // Transformer 12-turn secondary coil
    Vec3 ext_tr_pri_pts[41];
    Vec3 ext_tr_sec_pts[85];
    int m_ext_motor_coil;       // Rectangular copper rotor coil
    int m_ext_cap_top_l;        // Battery (+) -> Switch 1 -> Left (+) Plate
    int m_ext_cap_bot_l;        // Battery (-) -> Bottom Bus -> Right (-) Plate
    int m_ext_cap_top_r;        // Left (+) Plate -> Switch 2 -> LED Top
    int m_ext_cap_bot_r;        // Right (-) Plate -> LED Bottom
    Vec3 ext_cap_chg_top[5];
    Vec3 ext_cap_chg_bot[5];
    Vec3 ext_cap_dis_top[5];
    Vec3 ext_cap_dis_bot[5];

    // Precomputed deterministic atom/wire particles
    Vec3 nucleons[22];
    int nucleon_is_proton[22];

    Vec3 copper_ions[36];
    float ion_phases[36];
    int ion_count;

    struct {
        float bx, by, bz;
        float ax, ay, az;
        float fx, fy, fz;
        float px, py, pz;
    } free_e[28];

    Vec3 circuit_loop_pts[22];
    int circuit_loop_count;
} ElectricityScene;

// Shared 3D draw helpers
PbrPush sc_make_pbr(Mat4 model, Vec4 base, Vec4 emis, float rough, float metal, float glass, float unlit);
void sc_draw_electron(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, float glow_alpha);
void sc_draw_electron_colored(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, Vec3 inner_col, Vec3 outer_col, float glow_alpha);
void sc_draw_battery(VkEngine *vk, const ElectricityScene *sc, Mat4 batt_m, float power_on, float t);
void sc_draw_bulb_opaque(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, int broken);
void sc_draw_bulb_glass_and_glow(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, float break_flash);
void sc_draw_floor_grid(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, float floor_y);
void sc_add_callout(HudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity);

// Existing Ch 3-5 scenes (updated for SceneId + variable beat_dur + non-spoiler quizzes)
int scenes_ch3_5_init(ElectricityScene *sc, VkEngine *vk);
void scenes_ch3_5_prepass_light(ElectricityScene *sc, SceneId sid, float t, float lt, float beat_dur, Vec3 *out_light_pos, float *out_light_intensity);
void scenes_ch3_5_render(ElectricityScene *sc, VkEngine *vk, HudState *st, Mat4 vp, SceneId sid, float t, float lt, float beat_dur);

// New 12 extended 3D scenes
int scenes_extended_init(ElectricityScene *sc, VkEngine *vk);
void scenes_extended_prepass_light(ElectricityScene *sc, SceneId sid, float t, float lt, float beat_dur, Vec3 *out_light_pos, float *out_light_intensity);
void scenes_extended_render(ElectricityScene *sc, VkEngine *vk, HudState *st, Mat4 vp, SceneId sid, float t, float lt, float beat_dur);

// 5-part Reels/TikTok episode helper: part 1..5 returns [start_sec, dur_sec]; part 0 returns full [0, 360]
void scene_set_beat_durs(const float *durs, int count);
void scene_set_narrated(int enabled);
void scene_get_part_range(int part, float *out_start, float *out_dur);

int scene_init(ElectricityScene *sc, VkEngine *vk);
void scene_render_frame(ElectricityScene *sc, VkEngine *vk, HudCairo *hud, float local_t, float part_start, float part_dur, uint8_t **out_rgba);

#endif // SCENE_H
