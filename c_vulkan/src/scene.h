#ifndef SCENE_H
#define SCENE_H

#include "vk_engine.h"
#include "hud_cairo.h"

typedef struct {
    // Uploaded Vulkan GPU mesh IDs
    int m_sphere;
    int m_sphere_hi;
    int m_cyl_closed;
    int m_torus_orbit[3];
    int m_torus_ring;
    int m_torus_thread;
    int m_box;
    int m_cone;
    int m_plane;

    int m_wire_back;
    int m_wire_inner;
    int m_wire_front_glass;

    int m_bulb_glass;
    int m_bulb_lead_l;
    int m_bulb_lead_r;
    int m_bulb_filament;

    int m_circuit_wire_low;
    int m_circuit_core_low;
    int m_circuit_wire_up;
    int m_circuit_core_up;

    // Precomputed deterministic particle/atom positions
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

int scene_init(ElectricityScene *sc, VkEngine *vk);
void scene_render_frame(ElectricityScene *sc, VkEngine *vk, HudCairo *hud, float t, float duration, uint8_t **out_rgba);

#endif // SCENE_H
