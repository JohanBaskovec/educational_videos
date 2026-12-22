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
    int m_water_pipe_glass;   // Glass loop for Water Analogy (left half)
    Vec3 water_loop_pts[14];
    int m_lightning_bolt;     // Jagged 3D lightning main bolt
    int m_lightning_branch;   // Secondary lightning branch
    int m_gfci_toroid;        // Toroidal sense coil for GFCI/RCD
    int m_war_wire_l;         // Straight thick cable for War of Currents
    int m_solar_wire;         // Solar panel external DC loop
    Vec3 solar_loop_pts[8];
} YtScene;

// Helper for 16:9 callouts with generous widescreen safe margins
void yt_add_callout(YtHudState *hud, Mat4 vp, int W, int H, Vec3 world_pos, float off_x, float off_y,
                    const char *label, CalloutTheme theme, float opacity);

// Reusable stylized 3D snail helper (used in YT_HOOK & YT_MARBLE_SNAIL)
void yt_draw_snail(VkEngine *vk, const ElectricityScene *sc, Mat4 m);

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
    float batt_recharge;
    float series_reveal;
    float parallel_reveal;
    float gfci_part;
    float cap_flash;
    float diode_flip;
    float trans_on;
    float trans_and;
    float scope_step1;
    float scope_step2;
    float scope_step3;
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
