#!/usr/bin/env python3
"""Compiles all 113 16:9 studio documentary plates from plates_src/ into 1920x1080 .ctex files for the Cinema 2.5D Vulkan engine."""
import argparse
import struct
from pathlib import Path
import numpy as np
from PIL import Image

BASE_DIR = Path(__file__).resolve().parents[1]
DEFAULT_SRC_DIR = BASE_DIR / "plates_src"
OUT_DIR = BASE_DIR / "plates"
OUT_DIR.mkdir(parents=True, exist_ok=True)

# (output .ctex basename, legacy artifact filename prefix)
PLATES = [
    # 17 verified Act 0 + Act 1 + Environment Hub plates
    ("plate_sc01_hand_acorn",       "plate_sc01_hand_acorn"),
    ("plate_sc01a_acorn_scale",     "plate_sc01a_acorn_scale"),
    ("plate_sc01b_sapling_barrel",  "plate_sc01b_sapling_barrel"),
    ("plate_sc01b_scale_closeup",   "plate_sc01b_scale_closeup"),
    ("plate_sc01c_canopy_air",      "plate_sc01c_canopy_air"),
    ("plate_env1_oak_clearing",     "plate_env1_oak_clearing"),
    ("plate_env2_subsoil_myco",     "plate_env2_subsoil_myco"),
    ("plate_env3_leaf_interior",    "plate_env3_leaf_interior"),
    ("plate_env4_chloroplast_atp",  "plate_env4_chloroplast_atp"),
    ("plate_sc02a_acorn_closed",    "plate_sc02a_acorn_closed"),
    ("plate_sc02_acorn_cutaway",    "plate_sc02_acorn_cutaway"),
    ("plate_sc02b_starch_micro",    "plate_sc02b_starch_micro"),
    ("plate_sc03a_spring_rain",     "plate_sc03a_spring_rain"),
    ("plate_sc03_osmosis_crack",    "plate_sc03_osmosis_crack"),
    ("plate_sc04a_root_curve",      "plate_sc04a_root_curve"),
    ("plate_sc04b_root_outer",      "plate_sc04b_root_outer"),
    ("plate_sc04_statoliths_tip",   "plate_sc04_statoliths_tip"),

    # Act 1 Finale: SC05
    ("p_sc05a_shoot_hook",          "p_sc05a_shoot_hook"),
    ("p_sc05b_shoot_unfurl",        "p_sc05b_shoot_unfurl"),
    ("p_sc05c_empty_acorn",         "p_sc05c_empty_acorn"),

    # Act 2: SC06 - SC09
    ("p_sc06a_soil_minerals",       "p_sc06a_soil_minerals"),
    ("p_sc06b_root_hairs",          "p_sc06b_root_hairs"),
    ("p_sc06c_root_outer",          "p_sc06c_root_outer"),
    ("p_sc06d_root_cutaway",        "p_sc06d_root_cutaway"),
    ("p_sc07a_myco_network",        "p_sc07a_myco_network"),
    ("p_sc07b_myco_trade",          "p_sc07b_myco_trade"),
    ("p_sc07c_forest_web",          "p_sc07c_forest_web"),
    ("p_sc08a_tall_oak_hero",       "p_sc08a_tall_oak_hero"),
    ("p_sc08b_water_column",        "p_sc08b_water_column"),
    ("p_sc09a_stoma_open",          "p_sc09a_stoma_open"),
    ("p_sc09b_xylem_tube",          "p_sc09b_xylem_tube"),
    ("p_sc09c_solar_pull",          "p_sc09c_solar_pull"),
    ("p_sc09d_cavitation_bubble",   "p_sc09d_cavitation_bubble"),

    # Act 3: SC10 - SC13
    ("p_sc10a_leaf_intact",         "p_sc10a_leaf_intact"),
    ("p_sc10b_leaf_cutaway",        "p_sc10b_leaf_cutaway"),
    ("p_sc10c_stoma_balance",       "p_sc10c_stoma_balance"),
    ("p_sc11a_chlorophyll_cells",   "p_sc11a_chlorophyll_cells"),
    ("p_sc11b_prism_spectrum",      "p_sc11b_prism_spectrum_v2"),
    ("p_sc11c_emerald_forest",      "p_sc11c_emerald_forest"),
    ("p_sc12a_chloroplast_cut",     "p_sc12a_chloroplast_cut"),
    ("p_sc12b_water_split",         "p_sc12b_water_split"),
    ("p_sc12c_proton_dam",          "p_sc12c_proton_dam"),
    ("p_sc12d_atp_turbine",         "p_sc12d_atp_turbine"),
    ("p_sc13a_co2_glucose",         "p_sc13a_co2_glucose"),
    ("p_sc13b_plant_respiration",   "p_sc13b_plant_respiration"),
    ("p_sc13c_cellulose_wood",      "p_sc13c_cellulose_wood"),

    # Act 4: SC14 - SC17
    ("p_sc14a_branch_outer",        "p_sc14a_branch_outer"),
    ("p_sc14b_branch_cutaway",      "p_sc14b_branch_cutaway"),
    ("p_sc14c_phloem_pressure",     "p_sc14c_phloem_pressure"),
    ("p_sc15a_nail_trunk",          "p_sc15a_nail_trunk"),
    ("p_sc15b_oak_bud_macro",       "p_sc15b_oak_bud_macro"),
    ("p_sc15c_meristem_dome",       "p_sc15c_meristem_dome"),
    ("p_sc16a_cell_turgor",         "p_sc16a_cell_turgor"),
    ("p_sc16b_cell_elongate",       "p_sc16b_cell_elongate"),
    ("p_sc16c_sprout_asphalt",      "p_sc16c_sprout_asphalt"),
    ("p_sc17a_trunk_outer",         "p_sc17a_trunk_outer"),
    ("p_sc17b_trunk_cutaway",       "p_sc17b_trunk_cutaway"),
    ("p_sc17c_rings_closeup",       "p_sc17c_rings_closeup"),
    ("p_sc17d_heartwood_shell",     "p_sc17d_heartwood_shell"),

    # Act 5: SC18 - SC20
    ("p_sc18a_shaded_sapling",      "p_sc18a_shaded_sapling"),
    ("p_sc19a_stem_outer",          "p_sc19a_stem_outer"),
    ("p_sc19b_stem_cutaway",        "p_sc19b_stem_cutaway"),
    ("p_sc19c_march_curve",         "p_sc19c_march_curve"),
    ("p_sc20a_drought_stoma",       "p_sc20a_drought_stoma"),
    ("p_sc20b_insect_alert",        "p_sc20b_insect_alert"),
    ("p_sc20c_ethylene_apples",     "p_sc20c_ethylene_apples"),

    # Act 6: SC21 - SC24
    ("p_sc21a_autumn_forest",       "p_sc21a_autumn_forest"),
    ("p_sc21b_leaf_green_fall",     "p_sc21b_leaf_green_fall"),
    ("p_sc21c_leaf_gold_reveal",    "p_sc21c_leaf_gold_reveal"),
    ("p_sc21d_abscission_fall",     "p_sc21d_abscission_fall"),
    ("p_sc22a_winter_oak",          "p_sc22a_winter_oak"),
    ("p_sc22b_winter_antifreeze",   "p_sc22b_winter_antifreeze"),
    ("p_sc22c_spring_burst",        "p_sc22c_spring_burst"),
    ("p_sc23a_oak_catkins",         "p_sc23a_oak_catkins"),
    ("p_sc23b_pollen_tube",         "p_sc23b_pollen_tube"),
    ("p_sc23c_new_acorn_branch",    "p_sc23c_new_acorn_branch"),
    ("p_sc23d_acorn_moss_drop",     "p_sc23d_acorn_moss_drop"),
    ("p_sc24a_valley_finale",       "p_sc24a_valley_finale"),

    # 35 New v2 True-Scale & Multi-Frame Animation Plates (Total: 113 plates!)
    ("p_sc01_hand_palm",            "p_sc01_hand_palm"),
    ("p_sc01a_barrel_true_scale",   "p_sc01a_barrel_true_scale"),
    ("p_sc01a_watering",            "p_sc01a_watering"),
    ("p_sc01b_seedling_barrel",     "p_sc01b_seedling_barrel"),
    ("p_sc01b_big_oak_barrel",      "p_sc01b_big_oak_barrel"),
    ("p_sc01b_van_helmont_willow",  "p_sc01b_van_helmont_willow"),
    ("p_sc01d_adult_oak",           "p_sc01d_adult_oak"),
    ("p_sc01c_sunbeams_wood",       "p_sc01c_sunbeams_wood"),
    ("p_sc02c_embryo_closeup",      "p_sc02c_embryo_closeup"),
    ("p_sc03b_acorn_swelling",      "p_sc03b_acorn_swelling"),
    ("p_sc03c_radicle_push",        "p_sc03c_radicle_push"),
    ("p_sc03d_enzyme_scissors",     "p_sc03d_enzyme_scissors"),
    ("p_sc04c_statoliths_bottom",   "p_sc04c_statoliths_bottom"),
    ("p_sc04d_statoliths_rolled",   "p_sc04d_statoliths_rolled"),
    ("p_sc04e_root_bend_down",      "p_sc04e_root_bend_down"),
    ("p_sc06e_casparian_gate",      "p_sc06e_casparian_gate"),
    ("p_sc06f_root_xylem_up",       "p_sc06f_root_xylem_up"),
    ("p_sc08c_suction_pump_10m",    "p_sc08c_suction_pump_10m"),
    ("p_sc09e_cohesion_chain",      "p_sc09e_cohesion_chain"),
    ("p_sc09f_evap_meniscus",       "p_sc09f_evap_meniscus"),
    ("p_sc09g_bark_microphone",     "p_sc09g_bark_microphone"),
    ("p_sc10d_palisade_sun",        "p_sc10d_palisade_sun"),
    ("p_sc12e_atp_spin2",           "p_sc12e_atp_spin2"),
    ("p_sc12f_atp_batteries",       "p_sc12f_atp_batteries"),
    ("p_sc13d_calvin_assembly",     "p_sc13d_calvin_assembly"),
    ("p_sc14d_phloem_loading",      "p_sc14d_phloem_loading"),
    ("p_sc15a_nail_young",          "p_sc15a_nail_young"),
    ("p_sc16a_cell_small",          "p_sc16a_cell_small"),
    ("p_sc17e_spring_summer_wood",  "p_sc17e_spring_summer_wood"),
    ("p_sc18b_canopy_gap",          "p_sc18b_canopy_gap"),
    ("p_sc19d_tip_photoreceptor",   "p_sc19d_tip_photoreceptor"),
    ("p_sc20d_drought_roots",       "p_sc20d_drought_roots"),
    ("p_sc20e_neighbor_oak",        "p_sc20e_neighbor_oak"),
    ("p_sc21e_frost_threat",        "p_sc21e_frost_threat"),
    ("p_sc21f_chlorophyll_drain",   "p_sc21f_chlorophyll_drain"),
    ("p_sc13e_wood_from_air",       "p_sc13e_wood_from_air"),
]


def find_src(src_dir: Path, out_name: str, legacy_prefix: str) -> Path:
    for ext in (".jpg", ".jpeg", ".png"):
        direct = src_dir / f"{out_name}{ext}"
        if direct.exists():
            return direct
    matches = sorted(src_dir.glob(f"{legacy_prefix}_*.jpg")) + sorted(src_dir.glob(f"{legacy_prefix}_*.png"))
    if not matches:
        raise FileNotFoundError(f"Missing plate source for {out_name} (prefix {legacy_prefix}) in {src_dir}")
    return matches[-1]


def compile_plate(src_dir: Path, out_name: str, legacy_prefix: str, w: int = 1920, h: int = 1080, force: bool = False):
    out_path = OUT_DIR / f"{out_name}.ctex"
    src_path = find_src(src_dir, out_name, legacy_prefix)
    if not force and out_path.exists() and out_path.stat().st_size == 12 + w * h * 4 and out_path.stat().st_mtime >= src_path.stat().st_mtime:
        return False
    img = Image.open(src_path).convert("RGB").resize((w, h), Image.Resampling.LANCZOS)
    rgb = np.asarray(img, dtype=np.uint8)
    rgba = np.dstack([rgb, np.full((h, w), 255, dtype=np.uint8)])
    with open(out_path, "wb") as f:
        f.write(b"CTEX")
        f.write(struct.pack("<II", w, h))
        f.write(rgba.tobytes())
    print(f"[PLATE] {out_path.name:32s} {w}x{h} ({out_path.stat().st_size / 1024:.0f} KB)")
    return True


def main():
    ap = argparse.ArgumentParser(description="Compile 113 Cinema 2.5D plates into 1920x1080 .ctex files.")
    ap.add_argument("--src-dir", type=Path, default=DEFAULT_SRC_DIR, help="Directory with source JPG/PNG plates")
    ap.add_argument("--force", action="store_true", help="Recompile all .ctex files even if cached")
    args = ap.parse_args()

    built = 0
    for out_name, legacy_prefix in PLATES:
        if compile_plate(args.src_dir, out_name, legacy_prefix, force=args.force):
            built += 1
    print(f"All {len(PLATES)} Cinema 2.5D studio plates ready! ({built} newly compiled, {len(PLATES) - built} cached)")


if __name__ == "__main__":
    main()
