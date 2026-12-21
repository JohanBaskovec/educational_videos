#ifndef SCENE_H
#define SCENE_H

#include "vk_engine.h"
#include "hud_cairo.h"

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

    // Beat 2: Cutaway copper wire
    int m_wire_back;
    int m_wire_inner;
    int m_wire_front_glass;

    // Reusable A19 Glass Light Bulb
    int m_bulb_glass;
    int m_bulb_lead_l;
    int m_bulb_lead_r;
    int m_bulb_filament;

    // Beats 3 & 4: Hero circuit wires
    int m_circuit_wire_low;
    int m_circuit_core_low;
    int m_circuit_wire_up;
    int m_circuit_core_up;

    // Beat 5: Voltage Compare (1.5V top vs 3.0V bottom)
    int m_vc_low_1, m_vc_up_1;
    int m_vc_low_2, m_vc_up_2;
    Vec3 vc_loop_1[14];
    Vec3 vc_loop_2[14];

    // Beat 6: Resistance bottleneck
    int m_res_pipe;
    int m_res_cone_l;
    int m_res_cone_r;
    int m_res_core;
    struct { float u0, lane_y, lane_z, phase; } res_e[32];

    // Beat 7: Conductors vs Insulators
    int m_ci_shell;
    struct { float u0, y, z, phase; } ci_free[18];

    // Beat 8: Mechanical Switch circuit
    int m_sw_low, m_sw_up_l, m_sw_up_r;
    Vec3 sw_loop[16];

    // Beat 9: Series circuit (2 bulbs)
    int m_ser_w1, m_ser_w2, m_ser_w3;
    Vec3 ser_loop[19];

    // Beat 10: Parallel circuit (2 independent lanes)
    int m_par_left, m_par_right;
    int m_par_t1, m_par_t2, m_par_b1, m_par_b2;
    Vec3 par_loop_top[11];
    Vec3 par_loop_bot[10];

    // Beat 11: Short circuit
    int m_sh_low, m_sh_up;
    Vec3 sh_loop_norm[10];
    Vec3 sh_loop_short[7];

    // Beats 12 & 13: DC vs AC
    int m_dcac_low, m_dcac_up;
    Vec3 dcac_loop[10];

    // Beat 14: Spinning Magnet Generator
    int m_gen_coil;
    int m_gen_w1, m_gen_w2;
    Vec3 gen_coil_pts[61];

    // Beat 15: Power Grid Diorama
    int m_grid_line;
    Vec3 grid_pts[7];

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

// Shared 3D draw helpers (used by both scene.c and scenes_ch3_5.c)
PbrPush sc_make_pbr(Mat4 model, Vec4 base, Vec4 emis, float rough, float metal, float glass, float unlit);
void sc_draw_electron(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, float glow_alpha);
void sc_draw_electron_colored(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, Vec3 local_pos, float scale, Vec3 inner_col, Vec3 outer_col, float glow_alpha);
void sc_draw_battery(VkEngine *vk, const ElectricityScene *sc, Mat4 batt_m, float power_on, float t);
void sc_draw_bulb_opaque(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, int broken);
void sc_draw_bulb_glass_and_glow(VkEngine *vk, const ElectricityScene *sc, Mat4 bulb_m, float heat, float t, float break_flash);
void sc_draw_floor_grid(VkEngine *vk, const ElectricityScene *sc, Mat4 parent, float floor_y);
void sc_add_callout(HudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity);

// Chapters 3–5 initialization & per-frame rendering
int scenes_ch3_5_init(ElectricityScene *sc, VkEngine *vk);
void scenes_ch3_5_prepass_light(ElectricityScene *sc, int beat_idx, float t, float lt, Vec3 *out_light_pos, float *out_light_intensity);
void scenes_ch3_5_render(ElectricityScene *sc, VkEngine *vk, HudState *st, Mat4 vp, int beat_idx, float t, float lt);

int scene_init(ElectricityScene *sc, VkEngine *vk);
void scene_render_frame(ElectricityScene *sc, VkEngine *vk, HudCairo *hud, float t, float duration, uint8_t **out_rgba);

#endif // SCENE_H
