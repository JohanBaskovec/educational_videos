/*
 * How Plants Grow ("Comment poussent vraiment les plantes ? — L'incroyable vie d'un chêne")
 * Full 12m33s (753.172s) Polished Cinema 2.5D Master v2 (113 Studio 1080p Plates · 126 Dynamic Beats)
 *
 * v2 Upgrades:
 *  - Clean uncluttered widescreen HUD (no right-side scale bar, no top-left chapter pill)
 *  - ZERO gratuitous floating glowing balls — pure studio photography + 7 meaningful scientific vector animations
 *  - True realistic scale for the 5 g acorn (in human palm -> tiny in 100 kg wooden barrel -> watering -> 4-stage oak growth)
 *  - 126 dynamic beats (~5.9s average, zero static holds!) across 113 distinct 1080p studio plates
 *  - Multi-frame pixel-matched animations: 4-stage oak growth, 3-stage acorn crack, 4-stage statoliths gravity roll,
 *    2-phase spinning ATP synthase turbine, 20-year 1.00m nail time-lapse, 3-stage hydraulic cell inflation, 6-beat finale montage!
 *  - 8 LIVE PIXEL-MATCHED LASER CUTAWAY WIPES + 2 interactive 3.5s Quiz pauses + 10 animated Cairo scientific widgets
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "math3d.h"
#include "vk_cinema.h"
#include "plt_hud.h"
#include "render_cli.h"

#define FULL_TOTAL_DUR 756.226f

typedef enum {
    // Original 78 plates
    PL_HAND_ACORN = 0,
    PL_ACORN_SCALE,
    PL_SAPLING_BARREL,
    PL_SCALE_CLOSEUP,
    PL_CANOPY_AIR,
    PL_ENV1_CLEARING,
    PL_ENV2_SUBSOIL,
    PL_ENV3_LEAF,
    PL_ENV4_CHLORO,
    PL_ACORN_CLOSED,
    PL_ACORN_CUTAWAY,
    PL_STARCH_MICRO,
    PL_SPRING_RAIN,
    PL_OSMOSIS_CRACK,
    PL_ROOT_CURVE,
    PL_ROOT_OUTER,
    PL_STATOLITHS,

    PL_SC05A_HOOK,
    PL_SC05B_UNFURL,
    PL_SC05C_EMPTY,

    PL_SC06A_MINERALS,
    PL_SC06B_HAIRS,
    PL_SC06C_ROOT_OUT,
    PL_SC06D_ROOT_CUT,
    PL_SC07A_MYCO_NET,
    PL_SC07B_MYCO_TRADE,
    PL_SC07C_FOREST_WEB,
    PL_SC08A_TALL_OAK,
    PL_SC08B_WATER_COL,
    PL_SC09A_STOMA_OPEN,
    PL_SC09B_XYLEM_TUBE,
    PL_SC09C_SOLAR_PULL,
    PL_SC09D_CAVITATION,

    PL_SC10A_LEAF_INT,
    PL_SC10B_LEAF_CUT,
    PL_SC10C_STOMA_BAL,
    PL_SC11A_CHLORO_CELL,
    PL_SC11B_SPECTRUM,
    PL_SC11C_EMERALD,
    PL_SC12A_CHLORO_CUT,
    PL_SC12B_WATER_SPLIT,
    PL_SC12C_PROTON_DAM,
    PL_SC12D_ATP_TURB,
    PL_SC13A_GLUCOSE,
    PL_SC13B_RESPIR,
    PL_SC13C_CELLULOSE,

    PL_SC14A_BRANCH_OUT,
    PL_SC14B_BRANCH_CUT,
    PL_SC14C_PHLOEM,
    PL_SC15A_NAIL,
    PL_SC15B_BUD,
    PL_SC15C_MERISTEM,
    PL_SC16A_TURGOR,
    PL_SC16B_ELONG,
    PL_SC16C_ASPHALT,
    PL_SC17A_TRUNK_OUT,
    PL_SC17B_TRUNK_CUT,
    PL_SC17C_RINGS,
    PL_SC17D_HEARTWOOD,

    PL_SC18A_SAPLING,
    PL_SC19A_STEM_OUT,
    PL_SC19B_STEM_CUT,
    PL_SC19C_MARCH,
    PL_SC20A_DROUGHT,
    PL_SC20B_INSECT,
    PL_SC20C_ETHYLENE,

    PL_SC21A_AUTUMN,
    PL_SC21B_LEAF_GRN,
    PL_SC21C_LEAF_GLD,
    PL_SC21D_DROP,
    PL_SC22A_WINTER,
    PL_SC22B_ANTIFREEZE,
    PL_SC22C_SPRING,
    PL_SC23A_CATKINS,
    PL_SC23B_POLLEN,
    PL_SC23C_NEW_ACORN,
    PL_SC23D_MOSS_DROP,
    PL_SC24A_VALLEY,

    // 35 New v2 True-Scale & Multi-Frame Animation Plates (Total: 113)
    PL_SC01_HAND_PALM,
    PL_SC01A_BARREL_TRUE,
    PL_SC01A_WATERING,
    PL_SC01B_SEEDLING_BARREL,
    PL_SC01B_BIG_OAK_BARREL,
    PL_SC01B_VAN_HELMONT,
    PL_SC01D_ADULT_OAK,
    PL_SC01C_SUNBEAMS_WOOD,
    PL_SC02C_EMBRYO_CLOSE,
    PL_SC03B_ACORN_SWELL,
    PL_SC03C_RADICLE_PUSH,
    PL_SC03D_ENZYME_SCISS,
    PL_SC04C_STATO_BOT,
    PL_SC04D_STATO_ROLL,
    PL_SC04E_ROOT_BEND,
    PL_SC06E_CASPARIAN_GATE,
    PL_SC06F_ROOT_XYLEM_UP,
    PL_SC08C_PUMP_10M,
    PL_SC09E_COHESION_CHAIN,
    PL_SC09F_EVAP_MENISCUS,
    PL_SC09G_BARK_CLICK,
    PL_SC10D_PALISADE_SUN,
    PL_SC12E_ATP_SPIN2,
    PL_SC12F_ATP_BATTERIES,
    PL_SC13D_CALVIN_ASSEM,
    PL_SC14D_PHLOEM_LOAD,
    PL_SC15A_NAIL_YOUNG,
    PL_SC16A_CELL_SMALL,
    PL_SC17E_SPRING_SUMMER,
    PL_SC18B_CANOPY_GAP,
    PL_SC19D_TIP_PHOTO,
    PL_SC20D_DROUGHT_ROOTS,
    PL_SC20E_NEIGHBOR_OAK,
    PL_SC21E_FROST_THREAT,
    PL_SC21F_CHLORO_DRAIN,
    PL_SC13E_WOOD_FROM_AIR,

    PL_COUNT
} PlateId;

static const char *PLATE_PATHS[PL_COUNT] = {
    "../videos/how-plants-grow/plates/plate_sc01_hand_acorn.ctex",
    "../videos/how-plants-grow/plates/plate_sc01a_acorn_scale.ctex",
    "../videos/how-plants-grow/plates/plate_sc01b_sapling_barrel.ctex",
    "../videos/how-plants-grow/plates/plate_sc01b_scale_closeup.ctex",
    "../videos/how-plants-grow/plates/plate_sc01c_canopy_air.ctex",
    "../videos/how-plants-grow/plates/plate_env1_oak_clearing.ctex",
    "../videos/how-plants-grow/plates/plate_env2_subsoil_myco.ctex",
    "../videos/how-plants-grow/plates/plate_env3_leaf_interior.ctex",
    "../videos/how-plants-grow/plates/plate_env4_chloroplast_atp.ctex",
    "../videos/how-plants-grow/plates/plate_sc02a_acorn_closed.ctex",
    "../videos/how-plants-grow/plates/plate_sc02_acorn_cutaway.ctex",
    "../videos/how-plants-grow/plates/plate_sc02b_starch_micro.ctex",
    "../videos/how-plants-grow/plates/plate_sc03a_spring_rain.ctex",
    "../videos/how-plants-grow/plates/plate_sc03_osmosis_crack.ctex",
    "../videos/how-plants-grow/plates/plate_sc04a_root_curve.ctex",
    "../videos/how-plants-grow/plates/plate_sc04b_root_outer.ctex",
    "../videos/how-plants-grow/plates/plate_sc04_statoliths_tip.ctex",

    "../videos/how-plants-grow/plates/p_sc05a_shoot_hook.ctex",
    "../videos/how-plants-grow/plates/p_sc05b_shoot_unfurl.ctex",
    "../videos/how-plants-grow/plates/p_sc05c_empty_acorn.ctex",

    "../videos/how-plants-grow/plates/p_sc06a_soil_minerals.ctex",
    "../videos/how-plants-grow/plates/p_sc06b_root_hairs.ctex",
    "../videos/how-plants-grow/plates/p_sc06c_root_outer.ctex",
    "../videos/how-plants-grow/plates/p_sc06d_root_cutaway.ctex",
    "../videos/how-plants-grow/plates/p_sc07a_myco_network.ctex",
    "../videos/how-plants-grow/plates/p_sc07b_myco_trade.ctex",
    "../videos/how-plants-grow/plates/p_sc07c_forest_web.ctex",
    "../videos/how-plants-grow/plates/p_sc08a_tall_oak_hero.ctex",
    "../videos/how-plants-grow/plates/p_sc08b_water_column.ctex",
    "../videos/how-plants-grow/plates/p_sc09a_stoma_open.ctex",
    "../videos/how-plants-grow/plates/p_sc09b_xylem_tube.ctex",
    "../videos/how-plants-grow/plates/p_sc09c_solar_pull.ctex",
    "../videos/how-plants-grow/plates/p_sc09d_cavitation_bubble.ctex",

    "../videos/how-plants-grow/plates/p_sc10a_leaf_intact.ctex",
    "../videos/how-plants-grow/plates/p_sc10b_leaf_cutaway.ctex",
    "../videos/how-plants-grow/plates/p_sc10c_stoma_balance.ctex",
    "../videos/how-plants-grow/plates/p_sc11a_chlorophyll_cells.ctex",
    "../videos/how-plants-grow/plates/p_sc11b_prism_spectrum.ctex",
    "../videos/how-plants-grow/plates/p_sc11c_emerald_forest.ctex",
    "../videos/how-plants-grow/plates/p_sc12a_chloroplast_cut.ctex",
    "../videos/how-plants-grow/plates/p_sc12b_water_split.ctex",
    "../videos/how-plants-grow/plates/p_sc12c_proton_dam.ctex",
    "../videos/how-plants-grow/plates/p_sc12d_atp_turbine.ctex",
    "../videos/how-plants-grow/plates/p_sc13a_co2_glucose.ctex",
    "../videos/how-plants-grow/plates/p_sc13b_plant_respiration.ctex",
    "../videos/how-plants-grow/plates/p_sc13c_cellulose_wood.ctex",

    "../videos/how-plants-grow/plates/p_sc14a_branch_outer.ctex",
    "../videos/how-plants-grow/plates/p_sc14b_branch_cutaway.ctex",
    "../videos/how-plants-grow/plates/p_sc14c_phloem_pressure.ctex",
    "../videos/how-plants-grow/plates/p_sc15a_nail_trunk.ctex",
    "../videos/how-plants-grow/plates/p_sc15b_oak_bud_macro.ctex",
    "../videos/how-plants-grow/plates/p_sc15c_meristem_dome.ctex",
    "../videos/how-plants-grow/plates/p_sc16a_cell_turgor.ctex",
    "../videos/how-plants-grow/plates/p_sc16b_cell_elongate.ctex",
    "../videos/how-plants-grow/plates/p_sc16c_sprout_asphalt.ctex",
    "../videos/how-plants-grow/plates/p_sc17a_trunk_outer.ctex",
    "../videos/how-plants-grow/plates/p_sc17b_trunk_cutaway.ctex",
    "../videos/how-plants-grow/plates/p_sc17c_rings_closeup.ctex",
    "../videos/how-plants-grow/plates/p_sc17d_heartwood_shell.ctex",

    "../videos/how-plants-grow/plates/p_sc18a_shaded_sapling.ctex",
    "../videos/how-plants-grow/plates/p_sc19a_stem_outer.ctex",
    "../videos/how-plants-grow/plates/p_sc19b_stem_cutaway.ctex",
    "../videos/how-plants-grow/plates/p_sc19c_march_curve.ctex",
    "../videos/how-plants-grow/plates/p_sc20a_drought_stoma.ctex",
    "../videos/how-plants-grow/plates/p_sc20b_insect_alert.ctex",
    "../videos/how-plants-grow/plates/p_sc20c_ethylene_apples.ctex",

    "../videos/how-plants-grow/plates/p_sc21a_autumn_forest.ctex",
    "../videos/how-plants-grow/plates/p_sc21b_leaf_green_fall.ctex",
    "../videos/how-plants-grow/plates/p_sc21c_leaf_gold_reveal.ctex",
    "../videos/how-plants-grow/plates/p_sc21d_abscission_fall.ctex",
    "../videos/how-plants-grow/plates/p_sc22a_winter_oak.ctex",
    "../videos/how-plants-grow/plates/p_sc22b_winter_antifreeze.ctex",
    "../videos/how-plants-grow/plates/p_sc22c_spring_burst.ctex",
    "../videos/how-plants-grow/plates/p_sc23a_oak_catkins.ctex",
    "../videos/how-plants-grow/plates/p_sc23b_pollen_tube.ctex",
    "../videos/how-plants-grow/plates/p_sc23c_new_acorn_branch.ctex",
    "../videos/how-plants-grow/plates/p_sc23d_acorn_moss_drop.ctex",
    "../videos/how-plants-grow/plates/p_sc24a_valley_finale.ctex",

    "../videos/how-plants-grow/plates/p_sc01_hand_palm.ctex",
    "../videos/how-plants-grow/plates/p_sc01a_barrel_true_scale.ctex",
    "../videos/how-plants-grow/plates/p_sc01a_watering.ctex",
    "../videos/how-plants-grow/plates/p_sc01b_seedling_barrel.ctex",
    "../videos/how-plants-grow/plates/p_sc01b_big_oak_barrel.ctex",
    "../videos/how-plants-grow/plates/p_sc01b_van_helmont_willow.ctex",
    "../videos/how-plants-grow/plates/p_sc01d_adult_oak.ctex",
    "../videos/how-plants-grow/plates/p_sc01c_sunbeams_wood.ctex",
    "../videos/how-plants-grow/plates/p_sc02c_embryo_closeup.ctex",
    "../videos/how-plants-grow/plates/p_sc03b_acorn_swelling.ctex",
    "../videos/how-plants-grow/plates/p_sc03c_radicle_push.ctex",
    "../videos/how-plants-grow/plates/p_sc03d_enzyme_scissors.ctex",
    "../videos/how-plants-grow/plates/p_sc04c_statoliths_bottom.ctex",
    "../videos/how-plants-grow/plates/p_sc04d_statoliths_rolled.ctex",
    "../videos/how-plants-grow/plates/p_sc04e_root_bend_down.ctex",
    "../videos/how-plants-grow/plates/p_sc06e_casparian_gate.ctex",
    "../videos/how-plants-grow/plates/p_sc06f_root_xylem_up.ctex",
    "../videos/how-plants-grow/plates/p_sc08c_suction_pump_10m.ctex",
    "../videos/how-plants-grow/plates/p_sc09e_cohesion_chain.ctex",
    "../videos/how-plants-grow/plates/p_sc09f_evap_meniscus.ctex",
    "../videos/how-plants-grow/plates/p_sc09g_bark_microphone.ctex",
    "../videos/how-plants-grow/plates/p_sc10d_palisade_sun.ctex",
    "../videos/how-plants-grow/plates/p_sc12e_atp_spin2.ctex",
    "../videos/how-plants-grow/plates/p_sc12f_atp_batteries.ctex",
    "../videos/how-plants-grow/plates/p_sc13d_calvin_assembly.ctex",
    "../videos/how-plants-grow/plates/p_sc14d_phloem_loading.ctex",
    "../videos/how-plants-grow/plates/p_sc15a_nail_young.ctex",
    "../videos/how-plants-grow/plates/p_sc16a_cell_small.ctex",
    "../videos/how-plants-grow/plates/p_sc17e_spring_summer_wood.ctex",
    "../videos/how-plants-grow/plates/p_sc18b_canopy_gap.ctex",
    "../videos/how-plants-grow/plates/p_sc19d_tip_photoreceptor.ctex",
    "../videos/how-plants-grow/plates/p_sc20d_drought_roots.ctex",
    "../videos/how-plants-grow/plates/p_sc20e_neighbor_oak.ctex",
    "../videos/how-plants-grow/plates/p_sc21e_frost_threat.ctex",
    "../videos/how-plants-grow/plates/p_sc21f_chlorophyll_drain.ctex",
    "../videos/how-plants-grow/plates/p_sc13e_wood_from_air.ctex",
};

typedef enum {
    TR_CROSSFADE    = 0,
    TR_ZOOM_DIVE    = 1,
    TR_ZOOM_OUT     = 2,
    TR_CUTAWAY_H    = 3,
    TR_CUTAWAY_V    = 4,
    TR_GOLD_SWEEP   = 5,
} TransType;

typedef struct {
    float t0, t1;
    int plate_idx;
    float env_mode;
    TransType tr_in;
    float tr_dur;
    float focus_u, focus_v;
    float z0, z1;
    float px0, px1;
    float py0, py1;
    const char *headline;
} DocBeat;

// 126 ultra-dynamic beats (~5.9s average, ZERO sleepy holds, true scale & multi-stage animations!)
static const DocBeat BEATS[] = {
    // ======================== OUVERTURE (0.00 -> 68.89s) ========================
    // 0: Realistic tiny 2cm oak acorn nestled in open human palm! (0.00 -> 4.90s)
    {     0.000f,     4.142f, PL_SC01_HAND_PALM,       0.0f, TR_CROSSFADE,  0.00f, 0.50f, 0.52f,
        1.02f, 1.13f,  0.000f,  0.006f,  0.004f, -0.006f,
        "Un simple gland de <span foreground='#fde047'>5 grammes</span> au creux de votre main" },
    // 1: Tiny realistic acorn centered in massive 100 kg wooden barrel on scale! (4.90 -> 9.10s)
    {     4.142f,     7.693f, PL_SC01A_BARREL_TRUE,    0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.34f,
        1.08f, 1.02f,  0.000f,  0.000f, -0.015f,  0.006f,
        "Planté dans exactement <span foreground='#38bdf8'>100 kg de terre</span>…" },
    // 2: Vintage watering can pouring water onto the 100 kg soil barrel! (9.10 -> 12.61s)
    {     7.693f,   10.730f, PL_SC01A_WATERING,       0.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.45f,
        1.02f, 1.11f, -0.006f,  0.006f,  0.004f, -0.006f,
        "…et arrosé pendant des années" },
    // 3: 4-STAGE TIME-LAPSE #1: Tiny sprout emerging from EXACT same barrel! (12.61 -> 16.00s)
    {   10.730f,   14.074f, PL_SC01B_SEEDLING_BARREL,0.0f, TR_CROSSFADE,  0.75f, 0.50f, 0.35f,
        1.02f, 1.09f,  0.000f,  0.000f,  0.006f, -0.006f,
        "Peu à peu, une jeune tige s'élève…" },
    // 4: 4-STAGE TIME-LAPSE #2: Young 2m oak sapling bursting from barrel! (16.00 -> 19.60s)
    {   14.074f,   17.626f, PL_SAPLING_BARREL,       0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.42f,
        1.02f, 1.11f,  0.000f,  0.004f,  0.012f, -0.010f,
        "Un tronc massif s'élève, des <span foreground='#4ade80'>branches s'étendent</span>…" },
    // 5: 4-STAGE TIME-LAPSE #3: Big leafy oak dwarfing the wooden barrel on scale! (19.60 -> 23.40s)
    {   17.626f,   21.375f, PL_SC01B_BIG_OAK_BARREL, 0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.45f,
        1.12f, 1.02f,  0.000f,  0.000f,  0.010f, -0.008f,
        "Votre chêne pèse désormais <span foreground='#4ade80'>plusieurs centaines de kilos</span>" },
    // 6: 4-STAGE TIME-LAPSE #4: Clean monumental adult oak in sunlit forest clearing! (23.40 -> 27.00s)
    {   21.375f,   24.927f, PL_SC01D_ADULT_OAK,      0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.48f,
        1.03f, 1.12f, -0.006f,  0.006f,  0.006f, -0.006f,
        "Pesez à nouveau la terre : l'arbre a dû la manger…" },
    // 7: Dramatic close-up on brass scale: 99,9 kg untouched soil! (27.00 -> 35.80s)
    {   24.927f,   33.608f, PL_SCALE_CLOSEUP,        0.0f, TR_ZOOM_DIVE,  0.70f, 0.50f, 0.58f,
        1.03f, 1.15f, -0.010f,  0.010f,  0.004f, -0.008f,
        "La balance affiche toujours <span foreground='#38bdf8'>99,9 kg</span> : la terre n'a presque rien perdu !" },
    // 8: Historical 17th-century Flemish courtyard: Van Helmont's actual willow experiment! (35.80 -> 44.37s)
    {   33.608f,   42.070f, PL_SC01B_VAN_HELMONT,    0.0f, TR_CROSSFADE,  0.80f, 0.45f, 0.50f,
        1.02f, 1.12f, -0.008f,  0.008f,  0.005f, -0.005f,
        "Van Helmont (XVIIᵉ s.) a vraiment mené cette expérience avec un <span foreground='#fde047'>jeune saule</span>" },
    // 9: Backlit summer canopy: >90% dry matter from invisible air + water! (44.37 -> 50.80s)
    {   42.070f,   48.473f, PL_CANOPY_AIR,           0.0f, TR_ZOOM_DIVE,  0.75f, 0.48f, 0.30f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.012f, -0.012f,
        "Plus de 90 % du bois vient de <span foreground='#fde047'>l'air invisible et d'un peu d'eau</span>…" },
    // 10: Golden sunbeams hitting oak branch & leaves: air sculpted by light! (50.80 -> 56.50s)
    {   48.473f,   54.149f, PL_SC01C_SUNBEAMS_WOOD,  0.0f, TR_CROSSFADE,  0.70f, 0.45f, 0.45f,
        1.02f, 1.13f, -0.010f,  0.010f, -0.004f,  0.006f,
        "Un arbre est littéralement <span foreground='#fde047'>de l'air sculpté par la lumière</span>" },
    // 11: Preview zoom-dive -> acorn on moss (56.50 -> 59.80s)
    {   54.149f,   57.435f, PL_HAND_ACORN,           0.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.50f,
        1.03f, 1.14f,  0.000f,  0.006f,  0.004f, -0.004f,
        "Depuis ce petit gland tombé sur la mousse…" },
    // 12: Preview zoom-dive -> Subsoil roots & mycorrhizae (59.80 -> 62.90s)
    {   57.435f,   60.522f, PL_ENV2_SUBSOIL,         1.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.58f,
        1.03f, 1.14f,  0.000f,  0.006f,  0.000f,  0.010f,
        "…des réseaux souterrains…" },
    // 13: Preview zoom-dive -> Leaf factory (62.90 -> 65.90s)
    {   60.522f,   63.509f, PL_ENV3_LEAF,            2.0f, TR_ZOOM_DIVE,  0.60f, 0.52f, 0.46f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.000f, -0.004f,
        "…à l'intérieur des feuilles…" },
    // 14: Preview zoom-dive -> Chloroplast molecular world (65.90 -> 68.89s)
    {   63.509f,   66.490f, PL_ENV4_CHLORO,          3.0f, TR_ZOOM_DIVE,  0.60f, 0.54f, 0.48f,
        1.03f, 1.15f, -0.006f,  0.008f,  0.004f, -0.006f,
        "…jusqu'au <span foreground='#fde047'>cœur invisible de ses cellules</span> !" },

    // ======================== ACTE 1 : LE RÉVEIL DU GLAND (68.89 -> 188.61s) ========================
    // 15: Dormant winter acorn under damp moss (68.89 -> 75.50s)
    {   66.490f,   72.221f, PL_ACORN_CLOSED,         1.0f, TR_CROSSFADE,  0.75f, 0.50f, 0.50f,
        1.03f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Pendant l'hiver sous la mousse… <span foreground='#fde047'>ouvrons-le en deux</span>" },
    // 16: LASER CUTAWAY #1 (Horizontal wipe slicing acorn open!) (75.50 -> 82.80s)
    {   72.221f,   78.550f, PL_ACORN_CUTAWAY,        1.0f, TR_CUTAWAY_H,  1.65f, 0.50f, 0.50f,
        1.07f, 1.13f,  0.000f,  0.005f,  0.000f, -0.004f,
        "Deux énormes réserves crème : une <span foreground='#fde047'>batterie d'amidon</span>" },
    // 17: Zoom-dive into microscopic golden starch grains (82.80 -> 90.20s)
    {   78.550f,   84.965f, PL_STARCH_MICRO,         3.0f, TR_ZOOM_DIVE,  0.65f, 0.48f, 0.45f,
        1.03f, 1.15f, -0.008f,  0.010f,  0.006f, -0.006f,
        "De l'<span foreground='#fde047'>amidon</span> : un sucre compacté en milliards de grains" },
    // 18: Extreme macro closeup of the pale-emerald oak embryo (root + shoot tip!) (90.20 -> 96.50s)
    {   84.965f,   90.427f, PL_SC02C_EMBRYO_CLOSE,   2.0f, TR_ZOOM_DIVE,  0.65f, 0.65f, 0.50f,
        1.02f, 1.14f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Au bout sommeille l'<span foreground='#4ade80'>embryon</span> : ébauche de racine et de tige" },
    // 19: Pull-back on dormant acorn resting quietly in cool humus (96.50 -> 102.19s)
    {   90.427f,  95.420f, PL_ACORN_CUTAWAY,        1.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.14f, 1.03f,  0.006f, -0.006f,  0.000f,  0.004f,
        "Au frais sous la mousse, il tient des mois presque sans dépenser d'énergie" },
    // 20: Spring rain soaking emerald forest moss (102.19 -> 109.80s)
    {  95.420f, 103.612f, PL_SPRING_RAIN,          0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.008f, -0.008f,  0.008f,
        "Au printemps, l'eau pénètre les cellules par <span foreground='#38bdf8'>osmose</span>" },
    // 21: 3-STAGE GERMINATION #1: Pixel-matched swollen acorn taut just before crack! (109.80 -> 114.20s)
    { 103.612f, 108.349f, PL_SC03B_ACORN_SWELL,    1.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.55f,
        1.02f, 1.08f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Gorgé d'eau, le gland gonfle comme une éponge…" },
    // 22: 3-STAGE GERMINATION #2: CRACK! Shell splits open + micro-shake @ 114.20s! (114.20 -> 117.60s)
    { 108.349f, 112.009f, PL_OSMOSIS_CRACK,        1.0f, TR_CROSSFADE,  0.30f, 0.50f, 0.55f,
        1.08f, 1.11f,  0.000f,  0.000f,  0.000f,  0.000f,
        "…jusqu'à faire <span foreground='#fde047'>craquer sa coque</span> !" },
    // 23: 3-STAGE GERMINATION #3: Pixel-matched radicle pushing 3x deeper into soil! (117.60 -> 120.80s)
    { 112.009f, 115.454f, PL_SC03C_RADICLE_PUSH,   1.0f, TR_CROSSFADE,  0.55f, 0.50f, 0.65f,
        1.11f, 1.15f,  0.000f,  0.000f,  0.000f,  0.006f,
        "La première racine s'élance dans l'humus" },
    // 24: Molecular emerald enzyme scissors snipping golden starch chains into glucose fuel! (120.80 -> 127.87s)
    { 115.454f, 123.030f, PL_SC03D_ENZYME_SCISS,   3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.15f, -0.010f,  0.010f,  0.005f, -0.005f,
        "Des ciseaux chimiques découpent l'amidon en <span foreground='#fde047'>sucres carburant</span>" },
    // 25: Upside-down acorn in dark earth curving 90 deg downward (+ Root Bend vector arrows!) (127.87 -> 136.80s)
    { 123.030f, 131.691f, PL_ROOT_CURVE,           1.0f, TR_ZOOM_OUT,   0.65f, 0.55f, 0.55f,
        1.03f, 1.13f, -0.010f,  0.010f, -0.008f,  0.010f,
        "Dans le noir absolu, la racine <span foreground='#4ade80'>plonge toujours vers le sol</span>" },
    // 26: Zoom-dive onto intact moist root tip (136.80 -> 140.50s)
    { 131.691f, 135.280f, PL_ROOT_OUTER,           2.0f, TR_ZOOM_DIVE,  0.60f, 0.61f, 0.85f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Regardons à l'intérieur de sa <span foreground='#fde047'>toute petite pointe</span>…" },
    // 27: LASER CUTAWAY #2 (Vertical wipe into translucent root cap!) (140.50 -> 147.20s)
    { 135.280f, 141.778f, PL_STATOLITHS,           3.0f, TR_CUTAWAY_V,  1.65f, 0.50f, 0.45f,
        1.07f, 1.13f,  0.000f,  0.004f,  0.000f, -0.004f,
        "Des billes d'amidon très lourdes : les <span foreground='#fde047'>statolithes</span>" },
    // 28: 4-STAGE GRAVITY ANIM #2: Close-up 3 clear cells with marbles resting on flat bottom! (147.20 -> 153.80s)
    { 141.778f, 148.179f, PL_SC04C_STATO_BOT,      3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.02f, 1.09f, -0.004f,  0.004f,  0.004f, -0.004f,
        "Un véritable <span foreground='#fde047'>niveau à billes</span> sensible à la gravité" },
    // 29: 4-STAGE GRAVITY ANIM #3: Same 3 cells tilted sideways -> golden marbles rolled to corner! (153.80 -> 162.80s)
    { 148.179f, 156.908f, PL_SC04D_STATO_ROLL,     3.0f, TR_CROSSFADE,  0.85f, 0.50f, 0.50f,
        1.03f, 1.12f,  0.004f, -0.006f,  0.000f,  0.004f,
        "La <span foreground='#38bdf8'>gravité</span> fait rouler les billes contre la paroi du dessous !" },
    // 30: 4-STAGE GRAVITY ANIM #4: Macro root bending 90 deg straight down into deep earth! (162.80 -> 169.81s)
    { 156.908f, 163.721f, PL_SC04E_ROOT_BEND,      1.0f, TR_ZOOM_OUT,   0.65f, 0.55f, 0.50f,
        1.03f, 1.14f, -0.010f,  0.010f, -0.006f,  0.010f,
        "Les cellules du dessus s'allongent → la racine <span foreground='#4ade80'>se recourbe vers le bas</span>" },
    // 31: Newborn stem arched "en crosse" piercing moss (169.81 -> 176.20s)
    { 163.721f, 169.983f, PL_SC05A_HOOK,           0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.55f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.010f, -0.010f,
        "La tige pousse <span foreground='#4ade80'>courbée en crosse</span> pour protéger ses jeunes feuilles" },
    // 32: First two translucent green oak leaves unfurling in sunbeam (176.20 -> 182.60s)
    { 169.983f, 176.254f, PL_SC05B_UNFURL,         0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.42f,
        1.03f, 1.14f,  0.006f, -0.006f,  0.008f, -0.010f,
        "Au contact du soleil, elle déplie ses <span foreground='#4ade80'>deux premières feuilles</span>" },
    // 33: Empty hollow spent acorn underground (182.60 -> 188.61s)
    { 176.254f, 182.161f, PL_SC05C_EMPTY,          1.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.56f,
        1.02f, 1.13f, -0.006f,  0.006f, -0.006f,  0.010f,
        "La réserve du gland est vide : notre jeune chêne doit <span foreground='#fde047'>se nourrir seul</span>" },

    // ======================== ACTE 2 : BOIRE ET MANGER SOUS TERRE (188.61 -> 328.75s) ========================
    // 34: Damp subsoil minerals (N, P, K, Mg) + water films (188.61 -> 197.50s)
    { 182.161f, 190.737f, PL_SC06A_MINERALS,       1.0f, TR_ZOOM_DIVE,  0.70f, 0.50f, 0.62f,
        1.03f, 1.14f, -0.010f,  0.010f,  0.006f, -0.006f,
        "Le sol fournit <span foreground='#38bdf8'>l'eau</span> et des <span foreground='#fde047'>sels minéraux</span> vitaux (N, P, K, Mg)" },
    // 35: Zoom-dive into thousands of gossamer glowing root hairs (197.50 -> 205.50s)
    { 190.737f, 198.454f, PL_SC06B_HAIRS,          1.0f, TR_ZOOM_DIVE,  0.65f, 0.52f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.008f, -0.005f,  0.006f,
        "Des milliers de <span foreground='#fde047'>poils absorbants</span> multiplient la surface par dix" },
    // 36: Intact cylindrical young root in moist dark earth (205.50 -> 209.50s)
    { 198.454f, 202.313f, PL_SC06C_ROOT_OUT,       1.0f, TR_CROSSFADE,  0.60f, 0.50f, 0.50f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Passons cette jeune racine <span foreground='#38bdf8'>en coupe</span>…" },
    // 37: LASER CUTAWAY #3 (Horizontal wipe -> Casparian strip + xylem!) (209.50 -> 216.20s)
    { 202.313f, 208.776f, PL_SC06D_ROOT_CUT,       1.0f, TR_CUTAWAY_H,  1.65f, 0.50f, 0.50f,
        1.07f, 1.14f,  0.000f,  0.008f,  0.000f, -0.004f,
        "Au centre : un <span foreground='#fde047'>anneau étanche</span> qui filtre l'eau et les minéraux" },
    // 38: Extreme confocal zoom onto the Casparian customs gate blocking toxins! (216.20 -> 222.50s)
    { 208.776f, 214.854f, PL_SC06E_CASPARIAN_GATE, 3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.02f, 1.13f, -0.008f,  0.010f,  0.004f, -0.004f,
        "Un vrai <span foreground='#fde047'>poste de douane</span> : bloque les indésirables, garde les nutriments" },
    // 39: Central root xylem core surging upward with water + minerals! (222.50 -> 228.12s)
    { 214.854f, 220.291f, PL_SC06F_ROOT_XYLEM_UP,  3.0f, TR_ZOOM_DIVE,  0.65f, 0.68f, 0.50f,
        1.03f, 1.14f,  0.000f,  0.000f,  0.012f, -0.012f,
        "Les bons nutriments rejoignent aussitôt les <span foreground='#38bdf8'>vaisseaux centraux</span>" },
    // 40: Golden-ivory mycorrhizal fungal web weaving around oak roots (228.12 -> 235.80s)
    { 220.291f, 228.631f, PL_SC07A_MYCO_NET,       1.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.010f,  0.010f,  0.006f, -0.006f,
        "Neuf plantes sur dix s'allient à des <span foreground='#fde047'>champignons microscopiques</span>" },
    // 41: Microscopic water/P <-> sugar trade! (235.80 -> 244.00s)
    { 228.631f, 237.535f, PL_SC07B_MYCO_TRADE,     3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.008f, -0.006f,  0.006f,
        "<span foreground='#38bdf8'>Eau et phosphore</span> vers l'arbre ↔ <span foreground='#fde047'>sucres</span> vers le champignon" },
    // 42: Wide cutaway of 3 oaks interconnected by underground mycorrhizae! (244.00 -> 251.44s)
    { 237.535f, 245.571f, PL_SC07C_FOREST_WEB,     1.0f, TR_ZOOM_OUT,   0.80f, 0.50f, 0.55f,
        1.14f, 1.02f,  0.008f, -0.008f,  0.006f, -0.004f,
        "Un réseau souterrain qui <span foreground='#fde047'>relie parfois les arbres d'une forêt</span>" },
    // 43: Towering 30-meter ancient oak low-angle hero! (251.44 -> 260.20s)
    { 245.571f, 254.568f, PL_SC08A_TALL_OAK,       0.0f, TR_CROSSFADE,  0.75f, 0.50f, 0.45f,
        1.03f, 1.14f,  0.000f,  0.004f,  0.018f, -0.018f,
        "Chaque jour d'été, <span foreground='#38bdf8'>des centaines de litres d'eau</span> grimpent à 30 m" },
    // 44: Glass 10m suction pump tower boiling into vacuum beside the towering 30m oak! (260.20 -> 268.20s)
    { 254.568f, 262.784f, PL_SC08C_PUMP_10M,       0.0f, TR_ZOOM_OUT,   0.75f, 0.45f, 0.45f,
        1.02f, 1.11f, -0.008f,  0.008f,  0.006f, -0.006f,
        "Une pompe aspirante plafonne à <span foreground='#f87171'>10 mètres</span> : au-delà, la colonne casse !" },
    // 45: Side-profile 30m oak with sapphire veins (268.20 -> 275.10s)
    { 262.784f, 269.871f, PL_SC08B_WATER_COL,      0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.48f,
        1.02f, 1.10f, -0.004f,  0.004f,  0.004f, -0.004f,
        "Comment le chêne monte-t-il l'eau <span foreground='#fde047'>trois fois plus haut</span> ?" },
    // 46: QUIZ 1 PAUSE (3.50s non-spoiler countdown!) (275.10 -> 278.60s)
    { 269.871f, 273.371f, PL_SC08B_WATER_COL,      0.0f, TR_CROSSFADE,  0.01f, 0.50f, 0.48f,
        1.10f, 1.13f,  0.004f,  0.004f, -0.004f, -0.004f,
        "Comment le chêne hisse-t-il l'eau <span foreground='#fde047'>trois fois plus haut</span> ?" },
    // 47: QUIZ 1 REVEAL -> Water surges 10m -> 30m (+ animated rising blue chevrons!) (278.60 -> 287.00s)
    { 273.371f, 281.883f, PL_SC08B_WATER_COL,      0.0f, TR_CROSSFADE,  0.01f, 0.50f, 0.35f,
        1.13f, 1.24f,  0.004f,  0.000f, -0.004f, -0.040f,
        "L'eau n'est pas poussée : elle est <span foreground='#fde047'>tirée d'en haut</span> en câble tendu !" },
    // 48: Inside spiral-reinforced wooden xylem pipe (+ rising blue chevrons!) (287.00 -> 293.00s)
    { 281.883f, 287.963f, PL_SC09B_XYLEM_TUBE,     3.0f, TR_ZOOM_DIVE,  0.70f, 0.50f, 0.45f,
        1.03f, 1.14f,  0.000f,  0.004f,  0.012f, -0.012f,
        "Dans les tubes microscopiques du <span foreground='#38bdf8'>xylème</span> : zéro bulle d'air" },
    // 49: Atomic-scale H2O cohesion chain holding hands via glowing cyan bonds! (293.00 -> 298.80s)
    { 287.963f, 293.841f, PL_SC09E_COHESION_CHAIN, 3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.02f, 1.14f,  0.000f,  0.000f,  0.014f, -0.014f,
        "Les molécules d'eau s'agrippent comme un <span foreground='#38bdf8'>câble tendu</span> sur 30 m !" },
    // 50: Microscopic open stoma breathing sunlit vapor (298.80 -> 305.20s)
    { 293.841f, 300.326f, PL_SC09A_STOMA_OPEN,     2.0f, TR_ZOOM_OUT,   0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.006f,  0.006f,  0.005f, -0.005f,
        "Sous chaque feuille : des milliers de <span foreground='#4ade80'>stomates</span> microscopiques" },
    // 51: Evaporating curved water meniscus pulling the liquid column taut! (305.20 -> 311.50s)
    { 300.326f, 306.710f, PL_SC09F_EVAP_MENISCUS,  2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.006f,  0.006f,  0.008f, -0.008f,
        "Chaque molécule évaporée <span foreground='#38bdf8'>tire la suivante</span> jusqu'aux racines !" },
    // 52: Backlit summer oak canopy solar transpiration conveyor belt (311.50 -> 318.20s)
    { 306.710f, 313.500f, PL_SC09C_SOLAR_PULL,     0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.45f,
        1.14f, 1.03f, -0.008f,  0.008f,  0.010f, -0.010f,
        "Un tapis roulant solaire qui ne coûte <span foreground='#4ade80'>pas une calorie</span> à l'arbre" },
    // 53: Drought xylem cavitation bubble snapping! (318.20 -> 323.80s)
    { 313.500f, 319.174f, PL_SC09D_CAVITATION,     3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.13f,  0.000f,  0.004f,  0.004f, -0.004f,
        "Lors d'une sécheresse, le câble d'eau peut <span foreground='#fde047'>céder en bulle d'air</span>…" },
    // 54: Dry oak bark acoustic click ripples + micro-shake & flash @ 324.20s! (323.80 -> 328.752s)
    { 319.174f, 324.181f, PL_SC09G_BARK_CLICK,    0.0f, TR_ZOOM_OUT,   0.55f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.004f,  0.004f,  0.004f, -0.004f,
        "…un vrai petit <span foreground='#fde047'>clic acoustique</span> audible sur l'écorce !" },

    // ======================== ACTE 3 : LA PHOTOSYNTHÈSE (328.752 -> 453.632s) ========================
    // 55: Intact glossy sunlit oak leaf (328.752 -> 332.80s)
    { 324.181f, 328.306f, PL_SC10A_LEAF_INT,      2.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.50f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "À quoi sert toute cette eau ? <span foreground='#4ade80'>Tranchons une feuille en deux</span>" },
    // 56: LASER CUTAWAY #4 (Horizontal wipe slicing oak leaf open!) (332.80 -> 339.80s)
    { 328.306f, 335.439f, PL_SC10B_LEAF_CUT,       2.0f, TR_CUTAWAY_H,  1.65f, 0.50f, 0.50f,
        1.07f, 1.14f,  0.000f,  0.006f,  0.000f, -0.004f,
        "Une <span foreground='#4ade80'>usine solaire</span> d'une précision remarquable" },
    // 57: Close-up waxy cuticle + emerald palisade cell columns bathing in sunbeams! (339.80 -> 345.20s)
    { 335.439f, 340.942f, PL_SC10D_PALISADE_SUN,   2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.42f,
        1.02f, 1.14f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Vernis de cire dessus, <span foreground='#4ade80'>colonnes de cellules solaires</span> dessous" },
    // 58: Full leaf interior cutaway: water veins + open stomata (345.20 -> 350.50s)
    { 340.942f, 346.343f, PL_ENV3_LEAF,            2.0f, TR_ZOOM_OUT,   0.65f, 0.50f, 0.50f,
        1.03f, 1.13f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Les nervures livrent l'<span foreground='#38bdf8'>eau</span>, les stomates accueillent le <span foreground='#fde047'>CO₂</span>" },
    // 59: Stomata grand dilemma (+ animated CO2-in vs H2O-out vector arrows!) (350.50 -> 358.622s)
    { 346.343f, 354.611f, PL_SC10C_STOMA_BAL,     2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.65f,
        1.03f, 1.14f,  0.000f,  0.006f,  0.005f, -0.005f,
        "Un numéro d'équilibriste permanent entre <span foreground='#38bdf8'>boire</span> et <span foreground='#4ade80'>manger</span>" },
    // 60: Confocal zoom into emerald palisade cells packed with chloroplasts (358.622 -> 365.50s)
    { 354.611f, 361.514f, PL_SC11A_CHLORO_CELL,   2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.42f,
        1.03f, 1.14f, -0.008f,  0.008f, -0.006f,  0.006f,
        "Ces cellules regorgent d'un pigment célèbre : la <span foreground='#4ade80'>chlorophylle</span>" },
    // 61: White sunbeam hitting oak leaf + Chlorophyll Absorption Spectrum widget! (365.50 -> 375.20s)
    { 361.514f, 371.249f, PL_SC11B_SPECTRUM,       0.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.50f,
        1.03f, 1.13f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Elle absorbe le <span foreground='#38bdf8'>bleu</span> et le <span foreground='#f87171'>rouge</span>… et renvoie le <span foreground='#4ade80'>vert</span> !" },
    // 62: Majestic sunlit emerald forest canopy aerial (375.20 -> 381.112s)
    { 371.249f, 377.181f, PL_SC11C_EMERALD,       0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.45f,
        1.14f, 1.02f, -0.010f,  0.010f,  0.006f, -0.006f,
        "Le vert de la nature est la couleur dont les plantes se servent <span foreground='#4ade80'>le moins</span> !" },
    // 63: Zoom-dive into cutaway oval chloroplast with stacked grana disks (381.112 -> 390.50s)
    { 377.181f, 385.773f, PL_SC12A_CHLORO_CUT,    3.0f, TR_ZOOM_DIVE,  0.70f, 0.50f, 0.50f,
        1.03f, 1.15f, -0.008f,  0.008f,  0.005f, -0.005f,
        "Dans le <span foreground='#4ade80'>chloroplaste</span> : des piles de disques solaires" },
    // 64: Light photons splitting water -> releasing O2 bubbles! (390.50 -> 399.50s)
    { 385.773f, 394.010f, PL_SC12B_WATER_SPLIT,    3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.006f, -0.008f,
        "La lumière casse l'eau et libère <span foreground='#38bdf8'>l'oxygène que nous respirons</span> !" },
    // 65: Cyan protons accumulating behind biological lipid dam (399.50 -> 406.00s)
    { 394.010f, 399.958f, PL_SC12C_PROTON_DAM,     3.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.55f,
        1.03f, 1.14f, -0.010f,  0.010f,  0.006f, -0.006f,
        "Des particules chargées s'accumulent comme <span foreground='#38bdf8'>derrière un barrage</span>" },
    // 66: SPINNING ATP SYNTHASE PHASE 1 (406.00 -> 410.00s)
    { 399.958f, 403.619f, PL_SC12D_ATP_TURB,       3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.45f,
        1.03f, 1.09f, -0.004f,  0.002f,  0.004f, -0.002f,
        "La micro-turbine <span foreground='#fde047'>ATP synthase</span> tourne des dizaines de fois par seconde !" },
    // 67: SPINNING ATP SYNTHASE PHASE 2 (pixel-matched advanced spin shooting golden ATP orbs!) (410.00 -> 414.40s)
    { 403.619f, 407.646f, PL_SC12E_ATP_SPIN2,      3.0f, TR_CROSSFADE,  0.45f, 0.50f, 0.45f,
        1.09f, 1.15f,  0.002f,  0.006f, -0.002f, -0.006f,
        "La micro-turbine <span foreground='#fde047'>ATP synthase</span> tourne des dizaines de fois par seconde !" },
    // 68: Freshly charged golden ATP energy orbs floating into chloroplast stroma! (414.40 -> 418.822s)
    { 407.646f, 411.731f, PL_SC12F_ATP_BATTERIES, 3.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.30f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.004f, -0.004f,
        "À chaque tour, elle recharge des <span foreground='#fde047'>batteries chimiques</span> prêtes à l'emploi" },
    // 69: RuBisCO enzymes using golden ATP sparks to weld CO2! (418.822 -> 424.50s)
    { 411.731f, 417.529f, PL_SC13D_CALVIN_ASSEM,  3.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.004f, -0.004f,
        "La cellule attrape le <span foreground='#38bdf8'>CO₂ de l'air</span> grâce à ces batteries…" },
    // 70: Gleaming hexagonal golden glucose rings assembled! (424.50 -> 429.80s)
    { 417.529f, 422.942f, PL_SC13A_GLUCOSE,        3.0f, TR_CROSSFADE,  0.65f, 0.52f, 0.50f,
        1.03f, 1.14f, -0.010f,  0.010f,  0.004f, -0.004f,
        "…et le soude en un sucre pur : le <span foreground='#fde047'>glucose</span>" },
    // 71: Twilight oak branch glowing gently inside: plants breathe day & night! (429.80 -> 438.50s)
    { 422.942f, 431.826f, PL_SC13B_RESPIR,         0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.13f, -0.008f,  0.008f, -0.005f,  0.005f,
        "Les plantes <span foreground='#fde047'>respirent aussi, jour et nuit</span>, en brûlant du sucre !" },
    // 72: Glucose rings braiding into cellulose ropes -> solid oak wood! (438.50 -> 446.50s)
    { 431.826f, 439.996f, PL_SC13C_CELLULOSE,      3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.15f, -0.014f,  0.014f,  0.000f,  0.000f,
        "Le reste s'enchaîne en <span foreground='#fde047'>cellulose</span> pour bâtir le bois du tronc" },
    // 73: Callback to our clean grand adult oak: canned air & sunlight! (446.50 -> 453.632s)
    { 439.996f, 447.261f, PL_SC13E_WOOD_FROM_AIR,     0.0f, TR_ZOOM_OUT,   0.75f, 0.50f, 0.45f,
        1.14f, 1.02f,  0.006f, -0.006f, -0.006f,  0.006f,
        "Chaque bûche de chêne est <span foreground='#fde047'>de l'air et du soleil mis en conserve</span> !" },

    // ======================== ACTE 4 : DISTRIBUER ET GRANDIR (453.632 -> 575.572s) ========================
    // 74: Intact sunlit young oak branch (453.632 -> 458.80s)
    { 447.261f, 453.511f, PL_SC14A_BRANCH_OUT,    0.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Comment nourrir le tronc et les racines ? <span foreground='#fde047'>Ouvrons une branche en coupe</span>" },
    // 75: LASER CUTAWAY #5 (+ animated two-way xylem/phloem vector arrows!) (458.80 -> 466.00s)
    { 453.511f, 462.217f, PL_SC14B_BRANCH_CUT,     0.0f, TR_CUTAWAY_H,  1.65f, 0.50f, 0.50f,
        1.07f, 1.14f,  0.000f,  0.006f,  0.000f, -0.004f,
        "<span foreground='#38bdf8'>Xylème</span> vers le haut  ·  <span foreground='#fde047'>Phloème</span> sucré sous pression" },
    // 76: Leaf vein sugar loading drawing blue water sideways to build pressure! (466.00 -> 471.60s)
    { 462.217f, 468.989f, PL_SC14D_PHLOEM_LOAD,    3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.54f,
        1.02f, 1.13f, -0.006f,  0.006f,  0.004f, -0.004f,
        "Le sucre concentré attire l'eau et met la <span foreground='#fde047'>sève sous pression</span>" },
    // 77: Zoom-dive down perforated golden phloem sieve plates! (471.60 -> 477.162s)
    { 468.989f, 475.621f, PL_SC14C_PHLOEM,        3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.55f,
        1.03f, 1.15f,  0.000f,  0.004f, -0.012f,  0.012f,
        "Cette sève dorée file partout où l'arbre <span foreground='#fde047'>grandit ou fait des réserves</span>" },
    // 78: 20-YEAR NAIL TIME-LAPSE #1: Nail driven at 1,00 m into YOUNG slender trunk! (+ 1,00m fixed line!) (477.162 -> 482.20s)
    { 475.621f, 480.927f, PL_SC15A_NAIL_YOUNG,    0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.10f, -0.004f,  0.004f,  0.000f,  0.000f,
        "Plantez un clou à <span foreground='#fde047'>1 m du sol</span> dans un jeune chêne…" },
    // 79: 20-YEAR NAIL TIME-LAPSE #2: 20 years later — massive trunk, nail STILL at exact 1,00 m! (482.20 -> 486.60s)
    { 480.927f, 485.560f, PL_SC15A_NAIL,           0.0f, TR_CROSSFADE,  0.80f, 0.50f, 0.50f,
        1.03f, 1.11f,  0.004f, -0.004f,  0.000f,  0.000f,
        "20 ans plus tard : il est toujours exactement à <span foreground='#fde047'>1 m du sol</span> !" },
    // 80: Macro copper-brown oak terminal bud at twig tip (486.60 -> 492.60s)
    { 485.560f, 491.879f, PL_SC15B_BUD,            0.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.35f,
        1.03f, 1.14f,  0.000f,  0.004f,  0.008f, -0.008f,
        "En hauteur, un arbre ne pousse qu'au <span foreground='#4ade80'>bout de ses branches</span>" },
    // 81: Zoom-dive into glowing emerald dividing meristem dome! (492.60 -> 500.012s)
    { 491.879f, 499.661f, PL_SC15C_MERISTEM,      2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.55f,
        1.03f, 1.15f, -0.006f,  0.006f,  0.008f, -0.008f,
        "Au cœur du bourgeon : des ateliers de <span foreground='#4ade80'>cellules neuves</span> qui se divisent" },
    // 82: 3-STAGE HYDRAULIC INFLATION #1: Compact young cell with small vacuole! (500.012 -> 506.80s)
    { 499.661f, 505.973f, PL_SC16A_CELL_SMALL,    2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.09f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Chaque jeune cellule possède une poche d'eau prête à gonfler…" },
    // 83: 3-STAGE HYDRAULIC INFLATION #2: Same cell swollen tight at 8 bars! (+ 8-bar Gauge!) (506.80 -> 516.00s)
    { 505.973f, 514.527f, PL_SC16A_TURGOR,         2.0f, TR_CROSSFADE,  0.85f, 0.50f, 0.50f,
        1.09f, 1.15f,  0.000f,  0.004f,  0.000f, -0.004f,
        "L'eau afflue jusqu'à <span foreground='#38bdf8'>8 bars</span> — plus fort qu'un pneu de vélo !" },
    // 84: 3-STAGE HYDRAULIC INFLATION #3: Same cell stretched 3.5x vertically by cellulose hoops! (516.00 -> 527.50s)
    { 514.527f, 525.221f, PL_SC16B_ELONG,          2.0f, TR_CROSSFADE,  0.90f, 0.50f, 0.50f,
        1.02f, 1.14f,  0.000f,  0.004f,  0.012f, -0.012f,
        "Cerclée de cellulose comme un tonneau, elle <span foreground='#4ade80'>s'étire jusqu'à 10×</span> en hauteur" },
    // 85: Determined green oak sprout cracking straight through grey asphalt! (527.50 -> 536.672s)
    { 525.221f, 533.781f, PL_SC16C_ASPHALT,       0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.52f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.010f, -0.010f,
        "Sans muscles, cette pression d'eau peut <span foreground='#fde047'>fissurer du bitume</span> !" },
    // 86: Massive ancient furrowed oak trunk intact (536.672 -> 540.60s)
    { 533.781f, 537.389f, PL_SC17A_TRUNK_OUT,     0.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.50f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Comment le tronc s'épaissit-il ? <span foreground='#4ade80'>Scions virtuellement ce tronc</span>…" },
    // 87: LASER CUTAWAY #6 (Horizontal wipe splitting massive trunk open!) (540.60 -> 548.20s)
    { 537.389f, 544.370f, PL_SC17B_TRUNK_CUT,      0.0f, TR_CUTAWAY_H,  1.65f, 0.50f, 0.50f,
        1.07f, 1.14f,  0.000f,  0.006f,  0.000f, -0.006f,
        "Sous l'écorce court un anneau vivant très mince : le <span foreground='#4ade80'>cambium</span>" },
    // 88: Microscopic springwood huge pores vs dense dark summerwood fibers! (548.20 -> 555.00s)
    { 544.370f, 550.616f, PL_SC17E_SPRING_SUMMER,  3.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.52f,
        1.02f, 1.14f, -0.008f,  0.008f,  0.006f, -0.006f,
        "Gros tuyaux clairs au printemps · <span foreground='#fde047'>Bois sombre et dense</span> en été" },
    // 89: Top-down dendrochronology oak rings macro + Rings Climate Key widget! (555.00 -> 564.50s)
    { 550.616f, 559.342f, PL_SC17C_RINGS,          0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.15f, -0.008f,  0.010f,  0.005f, -0.005f,
        "Large = année pluvieuse, étroit = sécheresse : <span foreground='#fde047'>l'histoire du climat</span>" },
    // 90: Sculptural dead heartwood core skeleton vs glowing thin green cambium! (564.50 -> 575.572s)
    { 559.342f, 569.581f, PL_SC17D_HEARTWOOD,     0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.14f,  0.008f, -0.008f,  0.006f, -0.006f,
        "Tout le cœur est du <span foreground='#fde047'>bois mort</span> : la vie n'est qu'une fine enveloppe !" },

    // ======================== ACTE 5 : UN « CERVEAU » SANS NEURONES (575.572 -> 653.302s) ========================
    // 91: Atmospheric forest floor looking up toward bright golden canopy gap! (575.572 -> 581.80s)
    { 569.581f, 575.457f, PL_SC18B_CANOPY_GAP,    0.0f, TR_CROSSFADE,  0.75f, 0.50f, 0.40f,
        1.02f, 1.13f, -0.008f,  0.008f,  0.008f, -0.008f,
        "Qui pilote tout ce chantier, <span foreground='#fde047'>sans cerveau ni yeux</span> ?" },
    // 92: Young oak sapling curving rightward toward diagonal sunbeam (581.80 -> 589.00s)
    { 575.457f, 582.249f, PL_SC18A_SAPLING,        0.0f, TR_ZOOM_DIVE,  0.65f, 0.56f, 0.62f,
        1.03f, 1.14f, -0.008f,  0.010f,  0.005f, -0.005f,
        "Cette jeune pousse <span foreground='#fde047'>se courbe droit vers la lumière</span>" },
    // 93: Close-up curving young oak shoot: shaded left vs sunlit right (589.00 -> 598.552s)
    { 582.249f, 591.261f, PL_SC19A_STEM_OUT,      0.0f, TR_ZOOM_DIVE,  0.65f, 0.45f, 0.50f,
        1.03f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Quel côté grandit le plus vite : <span foreground='#fde047'>au soleil</span> ou <span foreground='#38bdf8'>à l'ombre</span> ?" },
    // 94: QUIZ 2 PAUSE (3.50s non-spoiler countdown!) (598.552 -> 602.052s)
    { 591.261f, 594.761f, PL_SC19A_STEM_OUT,     0.0f, TR_CROSSFADE,  0.01f, 0.45f, 0.50f,
        1.07f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Côté au soleil ou côté à l'ombre ? <span foreground='#fde047'>3 secondes…</span>" },
    // 95: QUIZ 2 REVEAL (602.052 -> 606.20s)
    { 594.761f, 598.675f, PL_SC19A_STEM_OUT,      0.0f, TR_CROSSFADE,  0.01f, 0.45f, 0.50f,
        1.07f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "C'est le <span foreground='#fde047'>côté à l'ombre</span> qui grandit plus vite !" },
    // 96: LASER CUTAWAY #7 (Horizontal wipe revealing amber auxin on shaded left + vector curve arrows!) (606.20 -> 612.80s)
    { 598.675f, 604.902f, PL_SC19B_STEM_CUT,       2.0f, TR_CUTAWAY_H,  1.65f, 0.45f, 0.55f,
        1.07f, 1.15f,  0.000f, -0.006f,  0.000f,  0.005f,
        "L'hormone <span foreground='#fde047'>auxine</span> glisse sur la face à l'ombre" },
    // 97: Shoot apex photoreceptors sensing right sunbeam & sending auxin down left! (612.80 -> 618.40s)
    { 604.902f, 610.185f, PL_SC19D_TIP_PHOTO,      2.0f, TR_ZOOM_DIVE,  0.65f, 0.55f, 0.35f,
        1.02f, 1.14f,  0.006f, -0.006f, -0.006f,  0.006f,
        "Au sommet, des capteurs dirigent l'<span foreground='#fde047'>auxine</span> vers le côté ombragé" },
    // 98: Asymmetric cell columns: long shaded cells pushing stem rightward! (618.40 -> 624.622s)
    { 610.185f, 616.081f, PL_SC19C_MARCH,         2.0f, TR_ZOOM_DIVE,  0.65f, 0.42f, 0.55f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.006f, -0.006f,
        "La file de gauche fait de <span foreground='#fde047'>plus grands pas</span> → tout tourne vers le soleil !" },
    // 99: Dry cracked summer soil roots sending amber drought signal upward! (624.622 -> 629.40s)
    { 616.081f, 621.240f, PL_SC20D_DROUGHT_ROOTS, 1.0f, TR_CROSSFADE,  0.70f, 0.50f, 0.50f,
        1.03f, 1.14f,  0.000f,  0.000f,  0.012f, -0.012f,
        "En cas de sécheresse, les racines envoient un <span foreground='#fde047'>signal d'alerte</span>…" },
    // 100: Tightly clamped-shut drought stoma saving water (629.40 -> 634.40s)
    { 621.240f, 626.639f, PL_SC20A_DROUGHT,        2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.006f,  0.006f, -0.004f,  0.004f,
        "…qui <span foreground='#38bdf8'>referme aussitôt les stomates</span> pour économiser l'eau" },
    // 101: Caterpillar nibbling oak leaf -> emerald-gold volatile defense alert cloud! (634.40 -> 639.60s)
    { 626.639f, 632.254f, PL_SC20B_INSECT,         0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.008f,  0.010f,  0.004f, -0.004f,
        "Attaqué par des insectes, l'arbre libère des <span foreground='#4ade80'>parfums d'alerte</span>…" },
    // 102: Neighboring oak receiving drifting airborne alert wisps across forest gap! (639.60 -> 644.40s)
    { 632.254f, 637.437f, PL_SC20E_NEIGHBOR_OAK,   0.0f, TR_CROSSFADE,  0.65f, 0.55f, 0.50f,
        1.03f, 1.13f, -0.010f,  0.010f,  0.000f,  0.000f,
        "…que ses autres branches — et même les <span foreground='#4ade80'>arbres voisins</span> — peuvent capter !" },
    // 103: Crimson ripe apple releasing ethylene gas mist in orchard basket (644.40 -> 653.302s)
    { 637.437f, 646.981f, PL_SC20C_ETHYLENE,      0.0f, TR_CROSSFADE,  0.75f, 0.50f, 0.48f,
        1.03f, 1.14f,  0.006f, -0.006f,  0.006f, -0.006f,
        "L'<span foreground='#38bdf8'>éthylène</span> fait mûrir les fruits… et prépare l'arbre à l'automne" },

    // ======================== ACTE 6 : SAISONS & LA BOUCLE EST BOUCLÉE (653.302 -> 753.172s) ========================
    // 104: Blazing golden-copper October oak forest (653.302 -> 658.00s)
    { 646.981f, 652.501f, PL_SC21A_AUTUMN,        0.0f, TR_CROSSFADE,  0.80f, 0.50f, 0.48f,
        1.02f, 1.12f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Quand les nuits rallongent, le chêne sent <span foreground='#fbbf24'>l'hiver approcher</span>" },
    // 105: Frost-edged autumn oak leaves facing frozen soil & winter cold! (658.00 -> 662.60s)
    { 652.501f, 657.906f, PL_SC21E_FROST_THREAT,   0.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.50f,
        1.02f, 1.13f,  0.006f, -0.006f,  0.004f, -0.004f,
        "Sol gelé et vent glacé : garder ses feuilles serait un piège" },
    // 106: Lush green oak leaf on mossy twig in autumn bokeh (662.60 -> 667.20s)
    { 657.906f, 663.310f, PL_SC21B_LEAF_GRN,       0.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.50f,
        1.04f, 1.07f,  0.000f,  0.000f,  0.000f,  0.000f,
        "Mais rien n'est gaspillé : il démonte sa <span foreground='#4ade80'>chlorophylle verte</span>…" },
    // 107: LASER CUTAWAY #8 (Golden chlorophyll-drain sweep -> radiant autumn gold!) (667.20 -> 672.50s)
    { 663.310f, 669.537f, PL_SC21C_LEAF_GLD,       0.0f, TR_GOLD_SWEEP, 1.75f, 0.50f, 0.50f,
        1.07f, 1.13f,  0.000f,  0.005f,  0.000f, -0.004f,
        "…révélant les <span foreground='#fbbf24'>pigments jaunes et orangés</span> cachés dessous !" },
    // 108: Microscopic leaf midrib showing green chlorophyll draining backward (+ retreat arrows!) (672.50 -> 677.20s)
    { 669.537f, 675.060f, PL_SC21F_CHLORO_DRAIN,   2.0f, TR_ZOOM_DIVE,  0.65f, 0.45f, 0.50f,
        1.02f, 1.13f,  0.008f, -0.008f,  0.000f,  0.000f,
        "Ses précieux minéraux sont <span foreground='#4ade80'>rapatriés dans le tronc</span> avant l'hiver" },
    // 109: Clean corky abscission scar as golden leaf floats away (677.20 -> 683.992s)
    { 675.060f, 682.961f, PL_SC21D_DROP,          0.0f, TR_ZOOM_OUT,   0.70f, 0.55f, 0.45f,
        1.03f, 1.14f, -0.008f,  0.010f, -0.006f,  0.008f,
        "Un bouchon cicatrisant scelle le pétiole : la feuille <span foreground='#fbbf24'>tombe proprement</span>" },
    // 110: Frosted sculptural bare winter oak in mist (683.992 -> 688.60s)
    { 682.961f, 688.079f, PL_SC22A_WINTER,        0.0f, TR_ZOOM_OUT,   0.80f, 0.50f, 0.48f,
        1.02f, 1.11f, -0.008f,  0.008f,  0.004f, -0.004f,
        "Tout l'hiver, le chêne dort dans le <span foreground='#38bdf8'>givre</span>" },
    // 111: Warm amber liquid sugar antifreeze inside frost-rimmed cells (688.60 -> 693.00s)
    { 688.079f, 692.966f, PL_SC22B_ANTIFREEZE,     3.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.50f,
        1.03f, 1.15f,  0.000f,  0.006f,  0.004f, -0.004f,
        "Des <span foreground='#fde047'>sucres concentrés</span> protègent ses cellules comme un antigel" },
    // 112: Explosive April spring buds bursting translucent emerald green! (693.00 -> 697.322s)
    { 692.966f, 697.716f, PL_SC22C_SPRING,        0.0f, TR_ZOOM_OUT,   0.65f, 0.50f, 0.48f,
        1.03f, 1.14f, -0.008f,  0.008f,  0.008f, -0.008f,
        "Au printemps, des milliers de bourgeons <span foreground='#4ade80'>relancent la centrale solaire</span> !" },
    // 113: Drooping golden oak catkins releasing shimmering pollen clouds (697.322 -> 704.00s)
    { 697.716f, 704.862f, PL_SC23A_CATKINS,       0.0f, TR_CROSSFADE,  0.70f, 0.48f, 0.55f,
        1.03f, 1.14f, -0.010f,  0.012f,  0.004f, -0.004f,
        "Après <span foreground='#fde047'>20 à 40 ans</span>, ses fleurs confient leur pollen au vent" },
    // 114: Zoom-dive into glowing golden pollen tube reaching pearlescent ovule! (704.00 -> 710.80s)
    { 704.862f, 712.139f, PL_SC23B_POLLEN,         2.0f, TR_ZOOM_DIVE,  0.65f, 0.50f, 0.52f,
        1.03f, 1.16f, -0.006f,  0.006f, -0.008f,  0.008f,
        "Un grain de <span foreground='#fde047'>pollen</span> pousse un fin tube jusqu'à l'ovule" },
    // 115: Glossy plump new acorn ripening on late-summer branch (710.80 -> 716.00s)
    { 712.139f, 717.703f, PL_SC23C_NEW_ACORN,      0.0f, TR_ZOOM_OUT,   0.70f, 0.50f, 0.52f,
        1.03f, 1.14f, -0.006f,  0.008f,  0.006f, -0.006f,
        "Tout l'été, l'arbre y concentre <span foreground='#fde047'>eau, minéraux et amidon</span>" },
    // 116: Full-circle fallen acorn on dewy emerald moss, mother oak behind! (716.00 -> 721.132s)
    { 717.703f, 723.146f, PL_SC23D_MOSS_DROP,     0.0f, TR_CROSSFADE,  0.75f, 0.44f, 0.62f,
        1.02f, 1.13f, -0.008f,  0.008f,  0.006f, -0.006f,
        "Un nouveau gland tombe sur la mousse… <span foreground='#4ade80'>la boucle est bouclée</span>" },

    // ======================== GRAND FINALE MONTAGE (721.132 -> 753.172s — 6 beats!) ========================
    // 117: Intro to the 4 secrets: grand sunlit adult oak (721.132 -> 725.50s)
    { 723.146f, 727.668f, PL_SC01D_ADULT_OAK,     0.0f, TR_ZOOM_OUT,   0.80f, 0.50f, 0.48f,
        1.14f, 1.03f,  0.000f,  0.000f,  0.006f, -0.004f,
        "Souvenez-vous de ses <span foreground='#fde047'>quatre grands secrets</span>…" },
    // 118: Pillar 1 Montage -> Chloroplast ATP turbine (725.50 -> 730.80s)
    { 727.668f, 733.154f, PL_SC12E_ATP_SPIN2,      3.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.45f,
        1.03f, 1.14f, -0.006f,  0.006f,  0.004f, -0.004f,
        "1 · <span foreground='#fde047'>Air, eau et lumière</span> transformés en sucre et en bois" },
    // 119: Pillar 2 Montage -> 30m oak water column (730.80 -> 736.20s)
    { 733.154f, 738.744f, PL_SC08B_WATER_COL,      0.0f, TR_ZOOM_OUT,   0.65f, 0.50f, 0.48f,
        1.12f, 1.03f,  0.004f, -0.004f,  0.006f, -0.006f,
        "2 · <span foreground='#38bdf8'>Eau et minéraux</span> hissés sans pompe jusqu'à 30 m" },
    // 120: Pillar 3 Montage -> Elongated cell & concentric trunk rings (736.20 -> 741.20s)
    { 738.744f, 743.921f, PL_SC17B_TRUNK_CUT,      0.0f, TR_ZOOM_DIVE,  0.60f, 0.50f, 0.50f,
        1.03f, 1.14f, -0.006f,  0.006f,  0.004f, -0.004f,
        "3 · <span foreground='#4ade80'>Pression d'eau</span> pour grandir et empiler ses cernes" },
    // 121: Pillar 4 Montage -> Blazing golden autumn forest (741.20 -> 745.80s)
    { 743.921f, 748.682f, PL_SC21A_AUTUMN,         0.0f, TR_CROSSFADE,  0.65f, 0.50f, 0.48f,
        1.03f, 1.13f, -0.008f,  0.008f,  0.004f, -0.004f,
        "4 · Un <span foreground='#fbbf24'>langage chimique</span> pour suivre le soleil et les saisons" },
    // 122: Grand soaring valley pullback with all 4 pillars glowing! (745.80 -> 753.172s)
    { 748.682f, 756.226f, PL_SC24A_VALLEY,        0.0f, TR_ZOOM_OUT,   0.95f, 0.50f, 0.55f,
        1.20f, 1.01f,  0.000f,  0.000f,  0.022f, -0.012f,
        "Les plantes : les plus grands <span foreground='#fde047'>ingénieurs solaires</span> de notre planète" },
};

#define FULL_NUM_BEATS ((int)(sizeof(BEATS) / sizeof(BEATS[0])))

typedef struct {
    VkCinema *vk;
    PltHudCairo *hud;
    int plates[PL_COUNT];
    uint8_t *blend_buf;
    int width, height;
} PltFullCtx;

static int ensure_plate_loaded(PltFullCtx *ctx, int plate_idx) {
    if (plate_idx < 0 || plate_idx >= PL_COUNT) return 0;
    if (ctx->plates[plate_idx] < 0) {
        int id = vk_cinema_load_backdrop(ctx->vk, PLATE_PATHS[plate_idx]);
        if (id < 0) {
            fprintf(stderr, "FATAL: failed to load studio plate [%d] %s\n", plate_idx, PLATE_PATHS[plate_idx]);
            exit(1);
        }
        ctx->plates[plate_idx] = id;
    }
    return ctx->plates[plate_idx];
}

static float fade_window(float t, float in0, float in1, float out0, float out1) {
    return smoothstepf(in0, in1, t) * (1.0f - smoothstepf(out0, out1, t));
}

// Gentle live gravity tilt on beat 29 (cells tilted sideways with rolled statoliths!)
static float get_beat_rotation(int beat_idx, float t_sec) {
    if (beat_idx != 29) return 0.0f;
    float t0 = BEATS[29].t0, t1 = BEATS[29].t1;
    float a = smoothstepf(t0 + 0.4f, t0 + 2.4f, t_sec) * (1.0f - smoothstepf(t1 - 1.5f, t1 - 0.1f, t_sec));
    float sway = -0.14f * sinf(clampf((t_sec - (t0 + 0.4f)) / fmaxf(t1 - t0 - 1.0f, 1.0f), 0.0f, 1.0f) * M_PI);
    return sway * a;
}

static void plate_uv_to_screen(float u, float v, float zoom, float pan_x, float pan_y, float rot,
                               int W, int H, float *sx, float *sy) {
    float du = (u - pan_x - 0.5f) * zoom;
    float dv = (v - pan_y - 0.5f) * zoom;
    if (fabsf(rot) > 0.0005f) {
        float ca = cosf(-rot), sa = sinf(-rot);
        float dx = du * (16.0f / 9.0f);
        float rx = ca * dx - sa * dv;
        float ry = sa * dx + ca * dv;
        du = rx * (9.0f / 16.0f);
        dv = ry;
    }
    *sx = (du + 0.5f) * (float)W;
    *sy = (dv + 0.5f) * (float)H;
}

static void add_callout_uv(PltHudState *hud, float u, float v,
                           float zoom, float pan_x, float pan_y, float rot, int W, int H,
                           float box_x, float box_y, const char *text, CalloutTheme theme, float op) {
    if (op <= 0.02f || hud->callout_count >= PLT_MAX_CALLOUTS) return;
    float ax = 0, ay = 0;
    plate_uv_to_screen(u, v, zoom, pan_x, pan_y, rot, W, H, &ax, &ay);
    PltCallout *c = &hud->callouts[hud->callout_count++];
    c->anchor_x = ax; c->anchor_y = ay;
    c->box_x = box_x; c->box_y = box_y;
    c->text = text; c->theme = theme;
    c->opacity = op;
}

// Pure studio 3D plate pass — ZERO gratuitous floating glowing balls!
static uint8_t *render_beat_visual(PltFullCtx *ctx, int beat_idx, float t_sec,
                                   float extra_zoom, float extra_px, float extra_py,
                                   float radial_blur, float blur_cx, float blur_cy,
                                   float *out_zoom, float *out_px, float *out_py, float *out_rot) {
    const DocBeat *b = &BEATS[beat_idx];
    int W = ctx->width, H = ctx->height;
    float aspect = (float)W / (float)H;
    float u_t = clampf((t_sec - b->t0) / fmaxf(b->t1 - b->t0, 0.01f), 0.0f, 1.0f);
    float e = u_t * u_t * (3.0f - 2.0f * u_t);

    float zoom  = (b->z0  + (b->z1  - b->z0)  * e) * extra_zoom;
    float pan_x = (b->px0 + (b->px1 - b->px0) * e) + extra_px;
    float pan_y = (b->py0 + (b->py1 - b->py0) * e) + extra_py;
    float rot   = get_beat_rotation(beat_idx, t_sec);

    if (fabsf(rot) > 0.0001f) {
        float ar = fabsf(rot);
        zoom *= (cosf(ar) + (aspect + 0.08f) * sinf(ar));
    }

    // Kinetic micro-shake + flash bursts synced to shell crack (114.20s) & xylem cavitation click (324.20s)!
    float flash_str = 0.0f;
    Vec4 flash_col = v4(1.0f, 0.90f, 0.48f, 1.0f);
    float flash_u = 0.50f, flash_v = 0.50f;
    if (beat_idx == 22 && t_sec >= BEATS[22].t0 - 0.05f && t_sec <= BEATS[22].t0 + 0.90f) {
        float dt = fmaxf(t_sec - (BEATS[22].t0 - 0.05f), 0.0f);
        float env = expf(-dt * 7.5f);
        pan_x += sinf(dt * 95.0f) * 0.0085f * env;
        pan_y += cosf(dt * 82.0f) * 0.0070f * env;
        zoom  *= (1.0f + 0.025f * env);
        flash_str = 0.52f * expf(-dt * 6.0f);
        flash_v = 0.48f;
    } else if (beat_idx == 54 && t_sec >= BEATS[54].t0 + 0.35f && t_sec <= BEATS[54].t0 + 1.30f) {
        float dt = fmaxf(t_sec - (BEATS[54].t0 + 0.35f), 0.0f);
        float env = expf(-dt * 9.0f);
        pan_x += sinf(dt * 120.0f) * 0.0095f * env;
        pan_y += cosf(dt * 105.0f) * 0.0080f * env;
        zoom  *= (1.0f + 0.032f * env);
        flash_str = 0.55f * expf(-dt * 7.0f);
        flash_col = v4(0.85f, 0.95f, 1.0f, 1.0f);
    }

    if (out_zoom) *out_zoom = zoom;
    if (out_px)   *out_px   = pan_x;
    if (out_py)   *out_py   = pan_y;
    if (out_rot)  *out_rot  = rot;

    int bg_id = ensure_plate_loaded(ctx, b->plate_idx);

    CinFrameUBO ubo;
    memset(&ubo, 0, sizeof(ubo));
    ubo.viewProj = m4_ortho_vk(-aspect, aspect, -1.0f, 1.0f, -10.0f, 10.0f);
    ubo.camPos   = v4(pan_x, pan_y, zoom, rot);
    ubo.camRight = v4(1.0f, 0.0f, 0.0f, 0.0f);
    ubo.camUp    = v4(0.0f, 1.0f, 0.0f, 0.0f);
    ubo.sunDir   = v4(blur_cx, blur_cy, 0.0f, radial_blur);
    ubo.dofParams = v4(-1.0f, 1.0f, 0.0f, 0.14f);
    ubo.envParams = v4(b->env_mode, 0.0f, 0.0f, t_sec);
    if (flash_str > 0.005f) {
        ubo.pointLight = v4(flash_u, flash_v, 0.0f, flash_str);
        ubo.pointColor = flash_col;
    }

    vk_cinema_begin_frame_25d(ctx->vk, &ubo, bg_id);
    return vk_cinema_finish_post_readback(ctx->vk);
}

static void populate_hud_for_beat(PltHudState *hs, int beat_idx, float t_sec,
                                  float zoom, float pan_x, float pan_y, float rot, int W, int H) {
    const DocBeat *b = &BEATS[beat_idx];
    hs->headline  = b->headline;
    hs->headline_alpha = fade_window(t_sec, b->t0 + 0.10f, b->t0 + 0.42f, b->t1 - 0.30f, b->t1 - 0.04f);
    if (beat_idx == 122) hs->headline_alpha = smoothstepf(b->t0 + 0.2f, b->t0 + 1.0f, t_sec);
    hs->progress = clampf(t_sec / FULL_TOTAL_DUR, 0.0f, 1.0f);

    // Discreet 4.4s Act chapter landmark badge at the opening of each of the 6 Acts
    static const struct { int start_beat; const char *label; } ACTS[6] = {
        {  15, "ACTE 1 · LE RÉVEIL DU GLAND" },
        {  34, "ACTE 2 · RACINES & ASCENSION DE L'EAU" },
        {  55, "ACTE 3 · LA PHOTOSYNTHÈSE" },
        {  74, "ACTE 4 · DISTRIBUER ET GRANDIR" },
        {  91, "ACTE 5 · UN CERVEAU SANS NEURONES" },
        { 104, "ACTE 6 · SAISONS & REPRODUCTION" },
    };
    for (int i = 0; i < 6; i++) {
        float a0 = BEATS[ACTS[i].start_beat].t0;
        if (t_sec >= a0 + 0.15f && t_sec <= a0 + 4.85f) {
            hs->act_label = ACTS[i].label;
            hs->act_alpha = fade_window(t_sec, a0 + 0.20f, a0 + 0.75f, a0 + 4.10f, a0 + 4.75f);
            break;
        }
    }

    // 9 Meaningful Animated Scientific Vector Overlays!
    hs->anim = PLT_ANIM_NONE;
    hs->anim_time = t_sec;
    if (beat_idx == 25 || beat_idx == 30) {
        hs->anim = PLT_ANIM_ROOT_BEND;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 0.5f, b->t0 + 1.1f, b->t1 - 0.5f, b->t1 - 0.1f);
    } else if (beat_idx == 39 || beat_idx == 47 || beat_idx == 48 || beat_idx == 49) {
        hs->anim = PLT_ANIM_FLOW_UP_BLUE;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 0.4f, b->t0 + 0.9f, b->t1 - 0.4f, b->t1 - 0.1f);
    } else if (beat_idx == 59) {
        hs->anim = PLT_ANIM_STOMA_EXCHANGE;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 0.4f, b->t0 + 0.9f, b->t1 - 0.4f, b->t1 - 0.1f);
    } else if (beat_idx == 61) {
        hs->anim = PLT_ANIM_CHLORO_ABSORB;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 0.6f, b->t0 + 1.2f, b->t1 - 0.5f, b->t1 - 0.1f);
    } else if (beat_idx == 66 || beat_idx == 67) {
        hs->anim = PLT_ANIM_ATP_SPIN;
        hs->anim_alpha = fade_window(t_sec, BEATS[66].t0 + 0.4f, BEATS[66].t0 + 0.95f, BEATS[67].t1 - 0.45f, BEATS[67].t1 - 0.1f);
    } else if (beat_idx == 75) {
        hs->anim = PLT_ANIM_TWO_WAY_SAP;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 1.7f, b->t0 + 2.3f, b->t1 - 0.5f, b->t1 - 0.1f);
    } else if (beat_idx == 78 || beat_idx == 79) {
        hs->anim = PLT_ANIM_NAIL_HEIGHT;
        hs->anim_alpha = fade_window(t_sec, BEATS[78].t0 + 0.5f, BEATS[78].t0 + 1.1f, BEATS[79].t1 - 0.5f, BEATS[79].t1 - 0.1f);
    } else if (beat_idx == 96) {
        hs->anim = PLT_ANIM_AUXIN_CURVE;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 1.6f, b->t0 + 2.2f, b->t1 - 0.5f, b->t1 - 0.1f);
    } else if (beat_idx == 108) {
        hs->anim = PLT_ANIM_CHLORO_DRAIN;
        hs->anim_alpha = fade_window(t_sec, b->t0 + 0.4f, b->t0 + 0.9f, b->t1 - 0.4f, b->t1 - 0.1f);
    }

    // 10 Bespoke Animated Scientific Motion-Graphics Widgets (all beat-relative!)
    if (beat_idx >= 3 && beat_idx <= 8) {
        hs->widget = PLT_WIDGET_VAN_HELMONT;
        hs->widget_alpha = fade_window(t_sec, BEATS[3].t0 + 0.4f, BEATS[3].t0 + 1.1f, BEATS[8].t1 - 1.0f, BEATS[8].t1 - 0.25f);
        float grow = smoothstepf(BEATS[3].t0 + 0.2f, BEATS[6].t0 + 1.5f, t_sec);
        hs->w_val1 = 0.005f + 449.995f * grow * grow;
        hs->w_val2 = 100.0f - 0.1f * smoothstepf(BEATS[7].t0 + 0.2f, BEATS[7].t0 + 3.2f, t_sec);
    } else if (beat_idx == 9 || beat_idx == 10) {
        hs->widget = PLT_WIDGET_AIR_WOOD;
        hs->widget_alpha = fade_window(t_sec, BEATS[9].t0 + 0.7f, BEATS[9].t0 + 1.5f, BEATS[10].t1 - 0.8f, BEATS[10].t1 - 0.2f);
        hs->w_val1 = smoothstepf(BEATS[9].t0 + 1.0f, BEATS[9].t1 - 0.6f, t_sec);
    } else if (beat_idx == 73) {
        // Narrative callback closing the Van Helmont opening mystery!
        hs->widget = PLT_WIDGET_AIR_WOOD;
        hs->widget_alpha = fade_window(t_sec, b->t0 + 0.55f, b->t0 + 1.15f, b->t1 - 0.65f, b->t1 - 0.15f);
        hs->w_val1 = smoothstepf(b->t0 + 0.6f, b->t0 + 2.8f, t_sec);
    } else if (beat_idx == 17) {
        hs->widget = PLT_WIDGET_STARCH_BAT;
        hs->widget_alpha = fade_window(t_sec, b->t0 + 0.4f, b->t0 + 1.0f, b->t1 - 0.8f, b->t1 - 0.2f);
        hs->w_val1 = 0.20f + 0.80f * smoothstepf(b->t0 + 0.5f, b->t0 + 3.8f, t_sec);
    } else if (beat_idx == 24) {
        hs->widget = PLT_WIDGET_STARCH_BAT;
        hs->widget_alpha = fade_window(t_sec, b->t0 + 0.4f, b->t0 + 0.9f, b->t1 - 0.8f, b->t1 - 0.2f);
        hs->w_val1 = 1.0f - 0.42f * smoothstepf(b->t0 + 0.6f, b->t1 - 0.6f, t_sec);
    } else if (beat_idx == 28 || beat_idx == 29) {
        hs->widget = PLT_WIDGET_GRAVITY_LEVEL;
        hs->widget_alpha = fade_window(t_sec, BEATS[28].t0 + 0.5f, BEATS[28].t0 + 1.2f, BEATS[29].t1 - 0.9f, BEATS[29].t1 - 0.2f);
        hs->w_val1 = (beat_idx == 28) ? 0.0f : (-0.28f * smoothstepf(BEATS[29].t0 + 0.2f, BEATS[29].t0 + 2.2f, t_sec));
    } else if (beat_idx == 43 || beat_idx == 44 || beat_idx == 45 || beat_idx == 47) {
        hs->widget = PLT_WIDGET_WATER_HEIGHT;
        hs->widget_alpha = fade_window(t_sec, BEATS[43].t0 + 0.7f, BEATS[43].t0 + 1.4f, BEATS[47].t1 - 0.9f, BEATS[47].t1 - 0.2f);
        if (beat_idx == 43) {
            hs->w_val1 = 30.0f * smoothstepf(BEATS[43].t0 + 1.0f, BEATS[43].t1 - 1.5f, t_sec);
            hs->w_val2 = 0.0f;
        } else if (beat_idx == 44 || beat_idx == 45) {
            hs->w_val1 = 10.0f * smoothstepf(BEATS[44].t0 + 0.2f, BEATS[44].t0 + 4.5f, t_sec);
            hs->w_val2 = 0.0f;
        } else {
            hs->w_val1 = 10.0f + 20.0f * smoothstepf(BEATS[47].t0 + 0.4f, BEATS[47].t0 + 5.6f, t_sec);
            hs->w_val2 = 1.0f;
        }
    } else if (beat_idx == 46) {
        hs->widget = PLT_WIDGET_QUIZ;
        hs->widget_alpha = fade_window(t_sec, b->t0, b->t0 + 0.25f, b->t1 - 0.28f, b->t1 - 0.02f);
        hs->w_val1 = b->t1 - t_sec;
        hs->w_val2 = 1.0f;
    } else if (beat_idx == 61) {
        hs->widget = PLT_WIDGET_SPECTRUM;
        hs->widget_alpha = fade_window(t_sec, b->t0 + 0.5f, b->t0 + 1.1f, b->t1 - 0.45f, b->t1 - 0.08f);
        hs->w_val1 = smoothstepf(b->t0 + 0.7f, b->t0 + 4.8f, t_sec);
    } else if (beat_idx == 82 || beat_idx == 83 || beat_idx == 84) {
        hs->widget = PLT_WIDGET_TURGOR_GAUGE;
        hs->widget_alpha = fade_window(t_sec, BEATS[82].t0 + 0.8f, BEATS[82].t0 + 1.5f, BEATS[84].t1 - 0.9f, BEATS[84].t1 - 0.2f);
        hs->w_val1 = 1.0f + 7.0f * smoothstepf(BEATS[82].t0 + 2.0f, BEATS[83].t1 - 1.2f, t_sec);
    } else if (beat_idx == 89) {
        hs->widget = PLT_WIDGET_RINGS_CLIMATE;
        hs->widget_alpha = fade_window(t_sec, b->t0 + 0.6f, b->t0 + 1.2f, b->t1 - 0.8f, b->t1 - 0.2f);
        hs->w_val1 = 1.0f;
    } else if (beat_idx == 94) {
        hs->widget = PLT_WIDGET_QUIZ;
        hs->widget_alpha = fade_window(t_sec, b->t0, b->t0 + 0.25f, b->t1 - 0.28f, b->t1 - 0.02f);
        hs->w_val1 = b->t1 - t_sec;
        hs->w_val2 = 2.0f;
    } else if (beat_idx >= 118 && beat_idx <= 122) {
        hs->widget = PLT_WIDGET_FINALE_PILLARS;
        hs->widget_alpha = smoothstepf(BEATS[118].t0 + 0.1f, BEATS[118].t0 + 0.9f, t_sec);
        float p1 = smoothstepf(BEATS[118].t0 + 0.1f, BEATS[118].t0 + 1.1f, t_sec);
        float p2 = smoothstepf(BEATS[119].t0 + 0.1f, BEATS[119].t0 + 1.1f, t_sec);
        float p3 = smoothstepf(BEATS[120].t0 + 0.1f, BEATS[120].t0 + 1.1f, t_sec);
        float p4 = smoothstepf(BEATS[121].t0 + 0.1f, BEATS[121].t0 + 1.1f, t_sec);
        hs->w_val1 = p1 + p2 + p3 + p4;
    }

    // Clean, sparse, high-value anatomy callouts (all beat-relative & scientifically verified!)
    float op = fade_window(t_sec, b->t0 + 0.55f, b->t0 + 1.10f, b->t1 - 0.50f, b->t1 - 0.10f);
    float op_cut = fade_window(t_sec, b->t0 + 1.75f, b->t0 + 2.40f, b->t1 - 0.55f, b->t1 - 0.12f);
    switch (beat_idx) {
        case 0:  add_callout_uv(hs, 0.50f, 0.52f, zoom, pan_x, pan_y, rot, W, H, 1460, 260, "Gland de chêne · 5 g", THEME_GOLD, op); break;
        case 1:
            add_callout_uv(hs, 0.50f, 0.33f, zoom, pan_x, pan_y, rot, W, H, 260, 220, "Gland · 5 g", THEME_GOLD, op);
            add_callout_uv(hs, 0.62f, 0.56f, zoom, pan_x, pan_y, rot, W, H, 1520, 560, "Bac de terre · 100,0 kg", THEME_CYAN, op);
            break;
        case 7:  add_callout_uv(hs, 0.36f, 0.35f, zoom, pan_x, pan_y, rot, W, H, 1480, 260, "Terre du bac : 99,9 kg (−0,1 kg !)", THEME_CYAN, op); break;
        case 16: add_callout_uv(hs, 0.49f, 0.38f, zoom, pan_x, pan_y, rot, W, H, 1480, 240, "Réserves crème d'amidon", THEME_GOLD, op_cut); break;
        case 18:
            add_callout_uv(hs, 0.37f, 0.66f, zoom, pan_x, pan_y, rot, W, H, 280, 740, "Future racine (radicule)", THEME_GREEN, op);
            add_callout_uv(hs, 0.65f, 0.38f, zoom, pan_x, pan_y, rot, W, H, 1490, 240, "Future tige & feuilles", THEME_GOLD, op);
            break;
        case 23: add_callout_uv(hs, 0.54f, 0.72f, zoom, pan_x, pan_y, rot, W, H, 1480, 760, "Première racine (radicule)", THEME_GREEN, op); break;
        case 27: add_callout_uv(hs, 0.51f, 0.44f, zoom, pan_x, pan_y, rot, W, H, 1480, 280, "Statolithes · Billes d'amidon", THEME_GOLD, op_cut); break;
        case 37: add_callout_uv(hs, 0.42f, 0.46f, zoom, pan_x, pan_y, rot, W, H, 310, 250, "Anneau étanche (poste de douane)", THEME_GOLD, op_cut); break;
        case 38:
            add_callout_uv(hs, 0.26f, 0.48f, zoom, pan_x, pan_y, rot, W, H, 290, 240, "Substances indésirables bloquées", THEME_GOLD, op);
            add_callout_uv(hs, 0.74f, 0.52f, zoom, pan_x, pan_y, rot, W, H, 1480, 740, "Eau & minéraux filtrés → xylème", THEME_CYAN, op);
            break;
        case 41:
            add_callout_uv(hs, 0.38f, 0.44f, zoom, pan_x, pan_y, rot, W, H, 280, 250, "Eau & phosphore → chêne", THEME_CYAN, op);
            add_callout_uv(hs, 0.60f, 0.54f, zoom, pan_x, pan_y, rot, W, H, 1470, 760, "Jusqu'à 25 % des sucres → champignon", THEME_GOLD, op);
            break;
        case 44: add_callout_uv(hs, 0.30f, 0.36f, zoom, pan_x, pan_y, rot, W, H, 1480, 240, "Limite physique d'aspiration : 10 m", THEME_GOLD, op); break;
        case 56: add_callout_uv(hs, 0.50f, 0.52f, zoom, pan_x, pan_y, rot, W, H, 1480, 740, "Nervure d'eau + cellules solaires", THEME_CYAN, op_cut); break;
        case 59:
            add_callout_uv(hs, 0.45f, 0.32f, zoom, pan_x, pan_y, rot, W, H, 280, 240, "CO₂ entre pour nourrir", THEME_GREEN, op);
            add_callout_uv(hs, 0.55f, 0.74f, zoom, pan_x, pan_y, rot, W, H, 1480, 760, "Vapeur d'eau s'échappe", THEME_CYAN, op);
            break;
        case 66:
        case 67: add_callout_uv(hs, 0.50f, 0.38f, zoom, pan_x, pan_y, rot, W, H, 1490, 250, "ATP synthase · Micro-turbine rotative", THEME_GOLD,
                                fade_window(t_sec, BEATS[66].t0 + 0.55f, BEATS[66].t0 + 1.15f, BEATS[67].t1 - 0.55f, BEATS[67].t1 - 0.12f)); break;
        case 75:
            // Concentric woody branch: sapphire xylem inner core + golden phloem outer ring under bark
            add_callout_uv(hs, 0.46f, 0.51f, zoom, pan_x, pan_y, rot, W, H, 310, 240, "Xylème (cœur) · Eau vers le haut", THEME_CYAN, op_cut);
            add_callout_uv(hs, 0.56f, 0.57f, zoom, pan_x, pan_y, rot, W, H, 1470, 760, "Phloème (sous l'écorce) · Sucre sous pression", THEME_GOLD, op_cut);
            break;
        case 79: add_callout_uv(hs, 0.48f, 0.52f, zoom, pan_x, pan_y, rot, W, H, 1470, 320, "Toujours à 1,00 m · 20 ans plus tard !", THEME_GOLD, op); break;
        case 83: add_callout_uv(hs, 0.50f, 0.50f, zoom, pan_x, pan_y, rot, W, H, 1480, 250, "Vacuole · Poche d'eau sous pression", THEME_CYAN, op); break;
        case 87: add_callout_uv(hs, 0.58f, 0.52f, zoom, pan_x, pan_y, rot, W, H, 1470, 330, "Cambium · Anneau vivant sous l'écorce", THEME_GREEN, op_cut); break;
        case 90:
            add_callout_uv(hs, 0.48f, 0.48f, zoom, pan_x, pan_y, rot, W, H, 300, 260, "Cœur du tronc · Bois mort squelette", THEME_GOLD, op);
            add_callout_uv(hs, 0.701f, 0.425f, zoom, pan_x, pan_y, rot, W, H, 1480, 660, "Cambium vivant · Fine enveloppe", THEME_GREEN, op);
            break;
        case 96: add_callout_uv(hs, 0.39f, 0.62f, zoom, pan_x, pan_y, rot, W, H, 290, 560, "Auxine accumulée côté ombre !", THEME_GOLD, op_cut); break;
        case 98:
            add_callout_uv(hs, 0.36f, 0.55f, zoom, pan_x, pan_y, rot, W, H, 290, 310, "Côté ombre · Cellules allongées", THEME_GOLD, op);
            add_callout_uv(hs, 0.62f, 0.48f, zoom, pan_x, pan_y, rot, W, H, 1480, 650, "Côté soleil · Cellules courtes", THEME_GREEN, op);
            break;
        case 109: add_callout_uv(hs, 0.43f, 0.64f, zoom, pan_x, pan_y, rot, W, H, 290, 360, "Bouchon cicatrisant étanche", THEME_GOLD, op); break;
        case 114: add_callout_uv(hs, 0.55f, 0.65f, zoom, pan_x, pan_y, rot, W, H, 1480, 660, "Tube pollinique → ovule", THEME_GOLD, op); break;
        default: break;
    }
}

static void render_full_frame(void *userdata, float t_sec, uint8_t **out_rgba) {
    PltFullCtx *ctx = (PltFullCtx *)userdata;
    int W = ctx->width, H = ctx->height;
    size_t nbytes = (size_t)W * (size_t)H * 4;

    int cur = FULL_NUM_BEATS - 1;
    for (int i = 0; i < FULL_NUM_BEATS; i++) {
        if (t_sec < BEATS[i].t1) { cur = i; break; }
    }
    const DocBeat *bc = &BEATS[cur];
    float local_t = t_sec - bc->t0;

    float zoom = 1.0f, px = 0.0f, py = 0.0f, rot = 0.0f;
    uint8_t *rgba = NULL;

    if (cur > 0 && bc->tr_dur > 0.05f && local_t < bc->tr_dur) {
        float raw_w = clampf(local_t / bc->tr_dur, 0.0f, 1.0f);
        float w = raw_w * raw_w * (3.0f - 2.0f * raw_w);

        if (bc->tr_in == TR_CUTAWAY_H || bc->tr_in == TR_CUTAWAY_V || bc->tr_in == TR_GOLD_SWEEP) {
            int vertical = (bc->tr_in == TR_CUTAWAY_V);
            int gold_mode = (bc->tr_in == TR_GOLD_SWEEP);
            uint8_t *prev_rgba = render_beat_visual(ctx, cur - 1, t_sec, 1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, NULL, NULL, NULL, NULL);
            memcpy(ctx->blend_buf, prev_rgba, nbytes);
            uint8_t *curr_rgba = render_beat_visual(ctx, cur, t_sec, 1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, &zoom, &px, &py, &rot);

            float line_pos = -0.06f + w * 1.12f;
            float feather = gold_mode ? 0.065f : 0.032f;
            float glow_w  = gold_mode ? 0.026f : 0.018f;
            float gr = gold_mode ? 255.0f : 155.0f;
            float gg = gold_mode ? 210.0f : 255.0f;
            float gb = gold_mode ?  60.0f : 165.0f;

            for (int y = 0; y < H; y++) {
                float ny = (float)y / (float)H;
                for (int x = 0; x < W; x++) {
                    float nx = (float)x / (float)W;
                    float coord = vertical ? ny : (nx + (ny - 0.5f) * 0.06f);
                    float dist = line_pos - coord;
                    float m = clampf(dist / feather + 0.5f, 0.0f, 1.0f);
                    m = m * m * (3.0f - 2.0f * m);

                    size_t idx = ((size_t)y * (size_t)W + (size_t)x) * 4;
                    float r = ctx->blend_buf[idx + 0] * (1.0f - m) + curr_rgba[idx + 0] * m;
                    float g = ctx->blend_buf[idx + 1] * (1.0f - m) + curr_rgba[idx + 1] * m;
                    float b = ctx->blend_buf[idx + 2] * (1.0f - m) + curr_rgba[idx + 2] * m;

                    float edge = expf(-(dist * dist) / (glow_w * glow_w * 0.35f));
                    if (edge > 0.01f) {
                        float gs = edge * (gold_mode ? 0.72f : 0.86f);
                        r = fminf(255.0f, r + gr * gs);
                        g = fminf(255.0f, g + gg * gs);
                        b = fminf(255.0f, b + gb * gs);
                    }
                    curr_rgba[idx + 0] = (uint8_t)r;
                    curr_rgba[idx + 1] = (uint8_t)g;
                    curr_rgba[idx + 2] = (uint8_t)b;
                }
            }
            rgba = curr_rgba;
        } else {
            float blur_peak = sinf(raw_w * M_PI);
            float p_ez = 1.0f, c_ez = 1.0f, p_px = 0.0f, p_py = 0.0f, p_rb = 0.0f, c_rb = 0.0f;
            if (bc->tr_in == TR_ZOOM_DIVE) {
                p_ez = 1.0f + 0.56f * (raw_w * raw_w);
                p_px = (bc->focus_u - 0.5f) * 0.40f * raw_w;
                p_py = (bc->focus_v - 0.5f) * 0.40f * raw_w;
                p_rb = 0.70f * blur_peak;
                c_ez = 0.88f + 0.12f * w;
                c_rb = 0.42f * blur_peak * (1.0f - w);
            } else if (bc->tr_in == TR_ZOOM_OUT) {
                p_ez = 1.0f - 0.14f * raw_w;
                c_ez = 1.18f - 0.18f * w;
                p_rb = 0.34f * blur_peak;
                c_rb = 0.24f * blur_peak * (1.0f - w);
            }
            uint8_t *prev_rgba = render_beat_visual(ctx, cur - 1, t_sec, p_ez, p_px, p_py, p_rb, bc->focus_u, bc->focus_v, NULL, NULL, NULL, NULL);
            memcpy(ctx->blend_buf, prev_rgba, nbytes);
            uint8_t *curr_rgba = render_beat_visual(ctx, cur, t_sec, c_ez, 0.0f, 0.0f, c_rb, 0.5f, 0.5f, &zoom, &px, &py, &rot);

            int iw = (int)(w * 256.0f + 0.5f);
            int inv = 256 - iw;
            for (size_t i = 0; i < nbytes; i += 4) {
                curr_rgba[i + 0] = (uint8_t)((ctx->blend_buf[i + 0] * inv + curr_rgba[i + 0] * iw) >> 8);
                curr_rgba[i + 1] = (uint8_t)((ctx->blend_buf[i + 1] * inv + curr_rgba[i + 1] * iw) >> 8);
                curr_rgba[i + 2] = (uint8_t)((ctx->blend_buf[i + 2] * inv + curr_rgba[i + 2] * iw) >> 8);
            }
            rgba = curr_rgba;
        }
    } else {
        rgba = render_beat_visual(ctx, cur, t_sec, 1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, &zoom, &px, &py, &rot);
    }

    if (t_sec < 0.55f) {
        int fi = (int)(clampf(t_sec / 0.55f, 0.0f, 1.0f) * 256.0f);
        for (size_t i = 0; i < nbytes; i += 4) {
            rgba[i+0] = (uint8_t)((rgba[i+0] * fi) >> 8);
            rgba[i+1] = (uint8_t)((rgba[i+1] * fi) >> 8);
            rgba[i+2] = (uint8_t)((rgba[i+2] * fi) >> 8);
        }
    } else if (t_sec > FULL_TOTAL_DUR - 1.4f) {
        int fo = (int)(clampf((FULL_TOTAL_DUR - t_sec) / 1.4f, 0.0f, 1.0f) * 256.0f);
        for (size_t i = 0; i < nbytes; i += 4) {
            rgba[i+0] = (uint8_t)((rgba[i+0] * fo) >> 8);
            rgba[i+1] = (uint8_t)((rgba[i+1] * fo) >> 8);
            rgba[i+2] = (uint8_t)((rgba[i+2] * fo) >> 8);
        }
    }

    PltHudState hs;
    memset(&hs, 0, sizeof(hs));
    populate_hud_for_beat(&hs, cur, t_sec, zoom, px, py, rot, W, H);
    plt_hud_draw_and_composite(ctx->hud, rgba, &hs);

    *out_rgba = rgba;
}

int main(int argc, char **argv) {
    double t_start = render_cli_now_sec();
    RenderCliOpts opts = {
        .label = "How Plants Grow — Polished v3 Master (114 Plates / 123 Beats)",
        .out_path = "../videos/how-plants-grow/output/how_plants_grow_full_v3_video.mp4",
        .keyframes_arg = NULL,
        .preview_dir = "../videos/how-plants-grow/preview_keyframes_v2_master",
        .keyframe_prefix = "m2_",
        .fps = 30,
        .width = 1920,
        .height = 1080,
        .msaa_num = 1,
        .crf = 19,
        .maxrate_kbps = 5500,
        .start_frame = 0,
        .end_frame = -1,
    };
    render_cli_parse_common(&opts, argc, argv);

    VkCinema vk;
    if (vk_cinema_init(&vk, (uint32_t)opts.width, (uint32_t)opts.height) != 0) {
        fprintf(stderr, "FATAL: vk_cinema_init failed\n");
        return 1;
    }

    PltHudCairo hud;
    plt_hud_init(&hud, opts.width, opts.height);

    PltFullCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.vk = &vk;
    ctx.hud = &hud;
    ctx.width = opts.width;
    ctx.height = opts.height;
    for (int i = 0; i < PL_COUNT; i++) ctx.plates[i] = -1;
    ctx.blend_buf = (uint8_t *)malloc((size_t)opts.width * (size_t)opts.height * 4);

    int rc = 0;
    if (opts.keyframes_arg) {
        rc = render_cli_run_keyframes(&opts, render_full_frame, &ctx, t_start);
    } else {
        VkEngine vk_stub;
        memset(&vk_stub, 0, sizeof(vk_stub));
        vk_stub.msaa = VK_SAMPLE_COUNT_1_BIT;
        rc = render_cli_run_video(&opts, &vk_stub, FULL_TOTAL_DUR, render_full_frame, &ctx, t_start);
    }

    free(ctx.blend_buf);
    plt_hud_destroy(&hud);
    vk_cinema_destroy(&vk);
    return rc;
}
