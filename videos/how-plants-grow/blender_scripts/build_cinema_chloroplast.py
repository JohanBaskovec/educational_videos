"""
Blender 4.0 PHOTOREALISTIC CINEMA Pack 4: Cryo-EM Molecular Chloroplast Thylakoid & Rotary ATP Synthase.
- Every protein subunit (c14-ring, twisted gamma camshaft, alpha3/beta3 F1 crown, peripheral a/b/b'/delta stator,
  and dimeric Photosystem II supercomplex) is textured with our 2K Cryo-EM solvent-accessible `protein` Albedo + Normal Map
  AND baked with real Blender BVH Raytraced Ambient Occlusion in every molecular pocket!
- Organic fluid-mosaic phospholipid bilayer with kinked unsaturated double fatty-acid chains receiving real soft cast shadows!
Exports videos/how-plants-grow/assets/cinema_chloroplast.cmesh
"""
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))
sys.path.insert(0, str(SCRIPT_DIR))

from blender_utils import append_cyl, clear_scene, finalize_bm
from botanical_geo import append_displaced_sphere, append_displaced_tube, create_metaball_mesh_object
from cinema_export_utils import export_cmesh, make_cin_mat

OUT_CMESH = REPO_ROOT / "videos/how-plants-grow/assets/cinema_chloroplast.cmesh"


def main():
    clear_scene()
    rng = random.Random(99)

    mat_head  = make_cin_mat("LipidHead", mat_key="protein", base_color=(0.12, 0.64, 0.66), rough_scale=0.82, mode=3.0, uv_scale=-1.8)
    mat_tail  = make_cin_mat("LipidTail", mat_key="plain",   base_color=(0.08, 0.38, 0.44), rough_scale=0.75, mode=3.0)
    mat_ps2   = make_cin_mat("PSII",      mat_key="protein", base_color=(0.08, 0.68, 0.28), emissive=(0.04, 0.28, 0.12), emissive_strength=0.20, rough_scale=0.92, mode=3.0, uv_scale=-0.95)
    mat_ant   = make_cin_mat("ChlAnt",    mat_key="plain",   base_color=(0.24, 0.98, 0.32), emissive=(0.18, 0.92, 0.24), emissive_strength=1.15, rough_scale=0.35, mode=3.0)
    mat_rotor = make_cin_mat("ATPRotor",  mat_key="protein", base_color=(0.98, 0.64, 0.10), emissive=(0.80, 0.44, 0.04), emissive_strength=0.22, rough_scale=0.85, mode=3.0, uv_scale=-1.10)
    mat_ca    = make_cin_mat("CrownA",    mat_key="protein", base_color=(0.92, 0.36, 0.12), rough_scale=0.92, mode=3.0, uv_scale=-1.05)
    mat_cb    = make_cin_mat("CrownB",    mat_key="protein", base_color=(1.00, 0.78, 0.18), rough_scale=0.88, mode=3.0, uv_scale=-1.05)
    mat_stat  = make_cin_mat("Stator",    mat_key="protein", base_color=(0.12, 0.68, 0.96), rough_scale=0.88, mode=3.0, uv_scale=-1.05)
    mat_dock  = make_cin_mat("DockedATP", mat_key="plain",   base_color=(1.00, 0.92, 0.32), emissive=(1.00, 0.78, 0.16), emissive_strength=1.45, rough_scale=0.30, mode=3.0)

    # 1) Fluid-Mosaic Thylakoid Phospholipid Bilayer
    bm_heads, bm_tails = bmesh.new(), bmesh.new()
    for ix in range(-12, 13):
        for iy in range(-6, 7):
            x = ix * 0.33 + (0.16 if iy % 2 else 0.0) + rng.uniform(-0.045, 0.045)
            y = iy * 0.31 + rng.uniform(-0.045, 0.045)
            if math.hypot(x, y) < 0.82 or math.hypot(x - 0.86, y + 0.12) < 0.46 or math.hypot((x + 2.25) * 0.78, y - 0.15) < 0.88:
                continue
            wave = 0.09 * math.sin(x * 0.78 + 0.4) * math.cos(y * 0.85) + 0.04 * math.sin(x * 1.6 - y * 1.2)
            z_top = -0.10 + wave + rng.uniform(-0.02, 0.02)
            z_bot = -0.68 + wave + rng.uniform(-0.02, 0.02)
            append_displaced_sphere(bm_heads, (x, y, z_top), 0.108, subdiv=2, noise_amp=0.05)
            append_displaced_sphere(bm_heads, (x, y, z_bot), 0.108, subdiv=2, noise_amp=0.05)
            if y < 0.85:
                for sx in (-0.036, 0.036):
                    kx, ky = rng.uniform(-0.028, 0.028), rng.uniform(-0.024, 0.024)
                    append_displaced_tube(bm_tails, [(x + sx, y, z_top - 0.07), (x + sx + kx, y + ky, (z_top + z_bot) * 0.5 + 0.08),
                                                     (x + sx * 0.6 - kx * 0.5, y - ky, (z_top + z_bot) * 0.5 + 0.02)], [0.022, 0.020, 0.017], segs=5, cap_ends=False)
                    append_displaced_tube(bm_tails, [(x + sx, y, z_bot + 0.07), (x + sx - kx, y - ky, (z_top + z_bot) * 0.5 - 0.08),
                                                     (x + sx * 0.6 + kx * 0.5, y + ky, (z_top + z_bot) * 0.5 - 0.02)], [0.022, 0.020, 0.017], segs=5, cap_ends=False)

    # 2) Cryo-EM Photosystem II Dimeric Supercomplex + Chlorophyll Antenna Rings
    ps2_els = []
    px0, py0 = -2.25, 0.15
    for lobe_side in (-0.32, 0.32):
        lx = px0 + lobe_side
        ps2_els.extend([
            ((lx, py0, -0.68), 0.36), ((lx, py0, -0.38), 0.48), ((lx, py0, -0.08), 0.46),
            ((lx, py0, 0.22), 0.40), ((lx + lobe_side * 0.55, py0, -0.15), 0.36),
            ((lx, py0 + 0.22, -0.35), 0.36), ((lx, py0 - 0.20, -0.22), 0.34), ((lx, py0 + 0.10, 0.42), 0.32),
        ])
    ps2_els.extend([((px0, py0, -0.30), 0.42), ((px0, py0, 0.02), 0.36), ((px0, py0, -0.58), 0.34)])
    obj_ps2 = create_metaball_mesh_object("photosystem_ii", ps2_els, resolution=0.062, threshold=0.42, mat=mat_ps2)

    bm_ant = bmesh.new()
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        append_displaced_sphere(bm_ant, (px0 + math.cos(ang) * 0.68, py0 + math.sin(ang) * 0.46, -0.08 + 0.24 * math.sin(ang * 2.0)),
                                0.078, subdiv=2, scale=(1.1, 1.1, 0.42), noise_amp=0.05)

    # 3) Cryo-EM Rotary ATP Synthase (c14 + gamma + alpha3/beta3 + continuous peripheral stator)
    rotor_els = []
    for k in range(14):
        ang = k * (2.0 * math.pi / 14.0)
        rx, ry = math.cos(ang) * 0.50, math.sin(ang) * 0.50
        for rz in (-0.70, -0.52, -0.34, -0.16, 0.00):
            rotor_els.append(((rx, ry, rz), 0.195))
    for s in range(20):
        u = s / 19.0
        gz = -0.24 + u * 1.78
        wob = 0.11 * math.sin(u * math.pi * 2.1) * (1.0 - 0.35 * u)
        rotor_els.append(((wob * math.cos(u * 4.5), wob * math.sin(u * 4.5), gz), 0.38 if u < 0.18 else (0.28 - 0.08 * u)))
    obj_rotor = create_metaball_mesh_object("atp_rotor", rotor_els, resolution=0.058, threshold=0.42, mat=mat_rotor)

    alpha_els, beta_els = [], []
    bm_dock = bmesh.new()
    for k in range(6):
        ang = k * (2.0 * math.pi / 6.0)
        ca, sa = math.cos(ang), math.sin(ang)
        tgt = alpha_els if (k % 2 == 0) else beta_els
        tgt.extend([
            ((ca * 0.34, sa * 0.34, 1.76), 0.31), ((ca * 0.44, sa * 0.44, 1.52), 0.35),
            ((ca * 0.54, sa * 0.54, 1.26), 0.34), ((ca * 0.48, sa * 0.48, 1.02), 0.30),
            ((ca * 0.40, sa * 0.40, 0.84), 0.25), ((ca * 0.54 - sa * 0.14, sa * 0.54 + ca * 0.14, 1.36), 0.25),
        ])
        if k % 2 == 1:
            append_displaced_sphere(bm_dock, (ca * 0.68, sa * 0.68, 1.20), 0.092, subdiv=2, scale=(1.15, 0.85, 0.85), noise_amp=0.06)
    obj_ca = create_metaball_mesh_object("atp_crown_alpha", alpha_els, resolution=0.058, threshold=0.46, mat=mat_ca)
    obj_cb = create_metaball_mesh_object("atp_crown_beta", beta_els, resolution=0.058, threshold=0.46, mat=mat_cb)

    stator_els = [
        ((0.84, -0.10, -0.66), 0.32), ((0.88, -0.14, -0.44), 0.36), ((0.86, -0.12, -0.22), 0.34),
        ((0.92, -0.06, -0.02), 0.28), ((0.98, 0.04, -0.38), 0.28),
    ]
    ctrl = [Vector((0.92, -0.08, -0.04)), Vector((1.10, -0.06, 0.48)), Vector((1.14, 0.00, 1.05)),
            Vector((0.94, 0.02, 1.58)), Vector((0.52, 0.02, 1.92)), Vector((0.00, 0.00, 2.02))]
    for si in range(len(ctrl) - 1):
        for sub in range(5):
            u = sub / 5.0
            p = ctrl[si].lerp(ctrl[si + 1], u)
            stator_els.append(((p.x, p.y, p.z), 0.21 if si < 4 else (0.23 + 0.08 * u)))
    stator_els.extend([((0.22, 0.02, 2.00), 0.30), ((0.00, 0.00, 2.04), 0.34), ((-0.24, -0.02, 1.98), 0.28)])
    obj_stator = create_metaball_mesh_object("atp_stator", stator_els, resolution=0.058, threshold=0.42, mat=mat_stat)

    objs = [
        finalize_bm("membrane_heads", bm_heads, mat_head, auto_angle=55.0),
        finalize_bm("membrane_tails", bm_tails, mat_tail, auto_angle=50.0),
        obj_ps2,
        finalize_bm("ps2_chlorophyll_antenna", bm_ant, mat_ant, auto_angle=55.0),
        obj_rotor,
        obj_ca,
        obj_cb,
        finalize_bm("atp_docked_nucleotides", bm_dock, mat_dock, auto_angle=55.0),
        obj_stator,
    ]
    export_cmesh(objs, OUT_CMESH, axis_mode="z_to_y", ao_samples=12, ao_dist=1.45)


if __name__ == "__main__":
    main()
