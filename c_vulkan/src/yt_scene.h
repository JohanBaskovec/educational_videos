#ifndef YT_SCENE_H
#define YT_SCENE_H

#include "scene.h"
#include "hud_16x9.h"

typedef enum {
    YT_HOOK = 0,
    YT_ATOM,
    YT_FREE_WIRE,
    YT_COND_INSUL,
    YT_MARBLE_SNAIL,
    YT_STATIC_LIGHT,
    YT_BATTERY,
    YT_WATER_ANALOGY,
    YT_VOLT_BULB,
    YT_BEN_FRANKLIN,
    YT_OHMS_LAW,
    YT_WATTS,
    YT_SWITCH,
    YT_SERIES_QUIZ,
    YT_PARALLEL_QUIZ,
    YT_SHORT_CIRCUIT,
    YT_FUSE,
    YT_OUTLET_GFCI,
    YT_CAPACITOR,
    YT_DIODE,
    YT_TRANSISTOR,
    YT_DC_VS_AC,
    YT_CHARGER_SCOPE,
    YT_GENERATOR,
    YT_MOTOR,
    YT_WAR_CURRENTS,
    YT_TRANSFORMER,
    YT_THREE_PHASE,
    YT_BIRD_SAFETY,
    YT_SOLAR_PANEL,
    YT_RECAP_4,
    YT_COUNT
} YtSceneId;

typedef struct {
    YtSceneId id;
    float start_s;
    float dur_s;
    const char *headline;
    const char *takeaway;
} YtBeatSpec;

typedef struct {
    ElectricityScene base;
    // Extra 16:9 widescreen procedural meshes
    int m_water_pipe_glass;   // Glass loop for Water Analogy (full)
    int m_water_pipe_open;    // Glass water loop with top gap for live-pinching flexible sleeve
    int m_cyl_open;           // Open-ended unit cylinder (no internal end-caps) for seamless glass sleeve
    int m_water_elec_low;     // Right-side Water Analogy electric lower copper wire
    int m_water_elec_up;      // Right-side Water Analogy electric upper copper wire
    Vec3 water_loop_pts[14];
    Vec3 water_elec_pts[17];
    int m_lightning_bolt;     // Forked fractal 3D lightning strike variant A
    int m_lightning_branch;   // Forked fractal 3D lightning strike variant B
    int m_storm_cloud;        // Marching-tetrahedra organic cumulonimbus cloud
    int m_bevel_box;          // Unit 1x1x1 rounded/beveled studio enclosure
    int m_snail_shell;        // True 3D logarithmic spiral snail shell
    int m_stator_arc_l;       // Curved C-shaped North stator magnet shoe
    int m_stator_arc_r;       // Curved C-shaped South stator magnet shoe
    int m_blade_fan;          // Aerodynamic tapered fan/impeller blade
    int m_blade_wind;         // Sleek tapered wind-turbine blade
    int m_gable_roof;         // Overhanging architectural pitched gable roof
    int m_bird_body;          // Seamless Marching-Tetrahedra sculpted songbird body+neck+head
    int m_bird_chest;         // Flush contoured breast plumage patch
    int m_bird_wing;          // Contoured folded songbird wing
    int m_bird_beak;          // Organic curved closed songbird beak
    int m_yt_circ_low;        // Zero-gap aligned bottom circuit wire (battery - -> bulb base)
    int m_yt_circ_up;         // Zero-gap aligned top circuit wire (bulb base -> battery +)
    int m_yt_sw_up_l;         // Switch top-left wire (stops cleanly at left binding post)
    int m_yt_sw_up_r;         // Switch top-right wire (starts cleanly at right binding post)
    int m_yt_diode_loop;      // Closed copper return loop for YT_DIODE
    int m_gen_coil_fine;      // Sleek 8-turn fine copper generator coil
    Vec3 gen_fine_pts[96];
    int m_gen_lead_top;       // Cleanly routed generator -> bulb base top lead
    int m_gen_lead_bot;       // Cleanly routed generator -> bulb base bottom lead
    int m_heater_coil_fine;   // Tight glowing nichrome spiral fitting inside heater cabinet
    int m_shadow_quad;        // Soft Gaussian floor contact-shadow disc quad
    int m_gfci_toroid;        // Toroidal sense coil for GFCI/RCD
    int m_war_wire_l;         // Straight thick cable for War of Currents
    int m_solar_wire;         // Solar panel external DC loop
    Vec3 solar_loop_pts[8];
    int m_yt_cap_tl1, m_yt_cap_tl2; // Split top-left capacitor charge wire (real switch 1 gap!)
    int m_yt_cap_tr1, m_yt_cap_tr2; // Split top-right capacitor discharge wire (real switch 2 gap!)
    int m_yt_cap_bl, m_yt_cap_br;   // Common bottom ground rail (Battery - <-> Right Plate <-> LED -)
    int m_ohm_low_2;                // True 2-battery series bottom wire for YT_OHMS_LAW
    int m_yt_3ph_line[3];     // Sagging catenary 3-phase high-voltage lines
    int m_tr_pri_coil;        // Precision-fitted 4-turn transformer primary coil (x=-1.55)
    int m_tr_sec_coil;        // Precision-fitted 12-turn transformer secondary coil (x=+1.55)
} YtScene;

// Helper for 16:9 callouts with generous widescreen safe margins
void yt_add_callout(YtHudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity);

// Reusable soft Gaussian floor contact shadow
void yt_draw_contact_shadow(VkEngine *vk, const YtScene *ys, Mat4 parent, float x, float floor_y, float z, float radius, float alpha);

// Reusable stylized 3D snail helper with true 3D spiral shell (used in YT_HOOK & YT_MARBLE_SNAIL)
void yt_draw_snail(VkEngine *vk, const YtScene *ys, Mat4 m, float t);

// Reusable architectural mini-house (used in YT_THREE_PHASE & YT_SOLAR_PANEL)
void yt_draw_house(VkEngine *vk, const YtScene *ys, Mat4 m, float lit_glow);

// Reusable 4-leg steel lattice pylon (used in YT_THREE_PHASE)
void yt_draw_lattice_pylon(VkEngine *vk, const ElectricityScene *sc, Mat4 base_m);

// Reusable LED dome helper
void yt_draw_led(VkEngine *vk, const ElectricityScene *sc, Mat4 m, float glow, Vec3 col_core, Vec3 col_halo);

// Reusable 3D embossed 'N'/'S' helper
void yt_draw_pole_letter(VkEngine *vk, const ElectricityScene *sc, Mat4 m, int is_north);

// Bilingual support (EN default / --lang fr) + audio-locked mid-scene cue timings
extern int g_yt_lang_fr;
#define YT_TR(en, fr) (g_yt_lang_fr ? (fr) : (en))

typedef struct {
    float hook_snail;
    float static_strike;
    float batt_recharge;
    float water_high_start;
    float water_narrow;
    float volt_stack;
    float ohm_2v;
    float ohm_2r;
    float switch_open;
    float switch_close;
    float series_reveal;
    float series_q_dur;
    float parallel_reveal;
    float parallel_q_dur;
    float short_drop;
    float fuse_snap;
    float gfci_fault;
    float gfci_ground;
    float gfci_part;
    float gfci_leak;
    float gfci_trip;
    float cap_flash;
    float diode_flip;
    float trans_on;
    float trans_and;
    float scope_step1;
    float scope_step2;
    float scope_step3;
    float recap_t[4];
} YtCueTimes;

// Scene table & lifecycle
extern const YtBeatSpec YT_BEATS[YT_COUNT];
extern const YtBeatSpec YT_BEATS_FR[YT_COUNT];
const YtBeatSpec *yt_get_beats(void);
const YtCueTimes *yt_get_cues(void);
void yt_translate_hud_fr(YtHudState *st);
float yt_get_total_duration(void);
int yt_scene_init(YtScene *ys, VkEngine *vk);
void yt_scene_render_frame(YtScene *ys, VkEngine *vk, YtHudCairo *hud, float t, uint8_t **out_rgba);

// Split implementation files
void yt_scenes_a_prepass(YtScene *ys, YtSceneId sid, float t, float lt, float dur, Vec3 *lpos, float *lint);
void yt_scenes_a_render(YtScene *ys, VkEngine *vk, YtHudState *st, Mat4 vp, YtSceneId sid, float t, float lt, float dur);

void yt_scenes_b_prepass(YtScene *ys, YtSceneId sid, float t, float lt, float dur, Vec3 *lpos, float *lint);
void yt_scenes_b_render(YtScene *ys, VkEngine *vk, YtHudState *st, Mat4 vp, YtSceneId sid, float t, float lt, float dur);

#endif // YT_SCENE_H
