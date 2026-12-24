"""
Blender 4.0 HIGH-DETAIL (10x) Structural-Biology builder for Environment 4: Chloroplast Thylakoid & Cryo-EM ATP Synthase.
- Organic Fluid-Mosaic Phospholipid Bilayer (jittered undulating phosphate heads + wavy kinked double fatty-acid chains!)
- Interconnected Background Thylakoid Grana Stacks linked by sweeping Stroma Lamellae membrane bridges!
- Blender Metaball-sculpted Cryo-EM Photosystem II Dimeric Supercomplex studded with glowing emerald chlorophyll antenna rings!
- Blender Metaball-sculpted Cryo-EM Rotary ATP Synthase (PDB 6FKF architecture):
  * `atp_rotor`: 14-subunit transmembrane c14-ring + asymmetric twisted gamma-camshaft & epsilon footplate (spins live in C11!)
  * `atp_crown_alpha` & `atp_crown_beta`: 6 fused multi-domain globular catalytic subunits with nucleotide-binding clefts
  * `atp_stator`: transmembrane a-subunit proton half-channel + coiled b/b' peripheral stalk + delta/OSCP crown anchor!
Exports videos/how-plants-grow/assets/chloroplast_atp.bmesh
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

from blender_utils import (
    append_cyl,
    clear_scene,
    export_bmesh,
    finalize_bm,
    make_mat,
)
from botanical_geo import (
    append_displaced_sphere,
    append_displaced_tube,
    create_metaball_mesh_object,
)

OUT_BMESH = REPO_ROOT / "videos/how-plants-grow/assets/chloroplast_atp.bmesh"


def main():
    clear_scene()
    rng = random.Random(99)

    # Rich Cryo-EM / Pixar-Science structural biology palette
    mat_lipid_head = make_mat("LipidHead", (0.24, 0.80, 0.74), roughness=0.22, glass_fresnel=3.8)
    mat_lipid_tail = make_mat("LipidTail", (0.12, 0.44, 0.44), roughness=0.46, glass_fresnel=3.8)
    mat_grana = make_mat("ThylakoidGrana", (0.12, 0.56, 0.30), roughness=0.36, glass_fresnel=2.0)
    mat_ps2 = make_mat(
        "PhotosystemII",
        (0.14, 0.68, 0.38),
        roughness=0.26,
        emissive=(0.08, 0.42, 0.22),
        emissive_strength=0.26,
        glass_fresnel=3.8,
    )
    mat_chl_ant = make_mat(
        "ChlorophyllAntenna",
        (0.32, 0.96, 0.36),
        roughness=0.18,
        emissive=(0.24, 0.92, 0.30),
        emissive_strength=0.85,
        glass_fresnel=3.8,
    )
    mat_rotor = make_mat(
        "ATPRotor",
        (0.98, 0.76, 0.20),
        roughness=0.22,
        metallic=0.15,
        emissive=(0.92, 0.64, 0.10),
        emissive_strength=0.24,
        glass_fresnel=3.8,
    )
    mat_crown_a = make_mat("ATPCrownAlpha", (0.94, 0.50, 0.22), roughness=0.26, glass_fresnel=3.8)
    mat_crown_b = make_mat("ATPCrownBeta", (0.99, 0.84, 0.36), roughness=0.24, glass_fresnel=3.8)
    mat_stator = make_mat("ATPStator", (0.30, 0.80, 0.94), roughness=0.26, glass_fresnel=3.8)
    mat_atp_dock = make_mat(
        "DockedATP",
        (1.0, 0.92, 0.38),
        roughness=0.15,
        emissive=(1.0, 0.82, 0.22),
        emissive_strength=1.25,
        glass_fresnel=3.8,
    )

    # 1) Organic Fluid-Mosaic Thylakoid Phospholipid Bilayer (jittered organic spacing + kinked double fatty-acid tails!)
    bm_heads = bmesh.new()
    bm_tails = bmesh.new()
    for ix in range(-12, 13):
        for iy in range(-6, 7):
            # Organic fluid jitter (no rigid grid!)
            x = ix * 0.33 + (0.16 if iy % 2 else 0.0) + rng.uniform(-0.045, 0.045)
            y = iy * 0.31 + rng.uniform(-0.045, 0.045)
            # Clear smooth transmembrane pores for ATP Synthase (0,0), a-subunit (0.88,-0.12), and PSII dimer (-2.25, 0.15)
            if math.hypot(x, y) < 0.82:
                continue
            if math.hypot(x - 0.86, y + 0.12) < 0.44:
                continue
            if math.hypot((x + 2.25) * 0.78, y - 0.15) < 0.85:
                continue
            wave = 0.09 * math.sin(x * 0.78 + 0.4) * math.cos(y * 0.85) + 0.04 * math.sin(x * 1.6 - y * 1.2)
            z_top = -0.10 + wave + rng.uniform(-0.02, 0.02)
            z_bot = -0.68 + wave + rng.uniform(-0.02, 0.02)
            append_displaced_sphere(bm_heads, (x, y, z_top), 0.108, subdiv=2, noise_amp=0.05)
            append_displaced_sphere(bm_heads, (x, y, z_bot), 0.108, subdiv=2, noise_amp=0.05)

            # Wavy kinked unsaturated double fatty-acid chains in the cutaway front half!
            if y < 0.85:
                for sign_x in (-0.036, 0.036):
                    kx = rng.uniform(-0.028, 0.028)
                    ky = rng.uniform(-0.024, 0.024)
                    # Upper leaflet tail hanging down
                    append_displaced_tube(
                        bm_tails,
                        [(x + sign_x, y, z_top - 0.07), (x + sign_x + kx, y + ky, (z_top + z_bot) * 0.5 + 0.08),
                         (x + sign_x * 0.6 - kx * 0.5, y - ky, (z_top + z_bot) * 0.5 + 0.02)],
                        [0.022, 0.020, 0.017], segs=5, cap_ends=False,
                    )
                    # Lower leaflet tail rising up
                    append_displaced_tube(
                        bm_tails,
                        [(x + sign_x, y, z_bot + 0.07), (x + sign_x - kx, y - ky, (z_top + z_bot) * 0.5 - 0.08),
                         (x + sign_x * 0.6 + kx * 0.5, y + ky, (z_top + z_bot) * 0.5 - 0.02)],
                        [0.022, 0.020, 0.017], segs=5, cap_ends=False,
                    )

    # 2) Interconnected Background Thylakoid Grana Stacks + Helical Stroma Lamellae Bridges!
    bm_grana = bmesh.new()
    grana_stacks = [
        (-3.9, 3.8, -0.95, 6, 0.88),
        (-1.2, 4.6, -0.55, 5, 0.82),
        (2.5, 4.1, -0.85, 7, 0.90),
        (4.5, 3.1, -1.10, 5, 0.78),
    ]
    for gx, gy, gz, count, rad in grana_stacks:
        for k in range(count):
            zc = gz + k * 0.31
            append_cyl(bm_grana, rad * 0.94, rad * 0.94, 0.19, gx, gy, zc, segs=30)
            append_displaced_sphere(bm_grana, (gx, gy, zc), rad * 1.03, subdiv=2, scale=(1.0, 1.0, 0.14), noise_amp=0.03)
    # Sweeping stroma lamellae bridges linking adjacent grana stacks!
    bridges = [
        [(-3.1, 3.8, -0.35), (-2.1, 4.2, -0.15), (-1.2, 4.5, 0.05)],
        [(-0.5, 4.5, 0.35), (0.9, 4.3, 0.18), (2.0, 4.1, 0.02)],
        [(3.1, 4.0, -0.20), (3.8, 3.6, -0.42), (4.2, 3.2, -0.60)],
    ]
    for bpts in bridges:
        append_displaced_tube(bm_grana, bpts, [0.16, 0.14, 0.16], segs=12, cap_ends=True)

    # 3) METABALL CRYO-EM PHOTOSYSTEM II DIMERIC SUPERCOMPLEX + Glowing Chlorophyll Antenna Rings!
    ps2_els = []
    px0, py0 = -2.25, 0.15
    for lobe_side in (-0.32, 0.32):
        lx = px0 + lobe_side
        ps2_els.extend([
            ((lx, py0, -0.68), 0.36),
            ((lx, py0, -0.38), 0.48),
            ((lx, py0, -0.08), 0.46),
            ((lx, py0,  0.22), 0.40),
            ((lx + lobe_side * 0.55, py0, -0.15), 0.36),
            ((lx, py0 + 0.22, -0.35), 0.36),
            ((lx, py0 - 0.20, -0.22), 0.34),
            ((lx, py0 + 0.10,  0.42), 0.32),
        ])
    # Central dimer bridge fusing the two PSII monomers into a true dimeric supercomplex!
    ps2_els.extend([
        ((px0, py0, -0.30), 0.42),
        ((px0, py0,  0.02), 0.36),
        ((px0, py0, -0.58), 0.34),
    ])
    obj_ps2 = create_metaball_mesh_object("photosystem_ii", ps2_els, resolution=0.068, threshold=0.42, mat=mat_ps2)

    # Glowing emerald chlorophyll pigment discs nestled inside the PSII antenna lobes!
    bm_ant = bmesh.new()
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        ax = px0 + math.cos(ang) * 0.68
        ay = py0 + math.sin(ang) * 0.46
        az = -0.08 + 0.24 * math.sin(ang * 2.0)
        append_displaced_sphere(bm_ant, (ax, ay, az), 0.078, subdiv=2, scale=(1.1, 1.1, 0.42), noise_amp=0.05)

    # 4) CRYO-EM GRADE ROTARY ATP SYNTHASE (PDB 6FKF)!
    # Part A: Continuous fused c14-ring rotor + continuous asymmetric twisted gamma-camshaft & epsilon footplate!
    rotor_els = []
    n_csub = 14
    for k in range(n_csub):
        ang = k * (2.0 * math.pi / n_csub)
        rx, ry = math.cos(ang) * 0.50, math.sin(ang) * 0.50
        for rz in (-0.70, -0.52, -0.34, -0.16, 0.00):
            rotor_els.append(((rx, ry, rz), 0.195))
    # Continuous central hub + twisted gamma camshaft (densely sampled every 0.10 units -> 100% fused!)
    for s in range(20):
        u = s / 19.0
        gz = -0.24 + u * 1.78
        wobble = 0.11 * math.sin(u * math.pi * 2.1) * (1.0 - 0.35 * u)
        gx = wobble * math.cos(u * 4.5)
        gy = wobble * math.sin(u * 4.5)
        gr = 0.38 if u < 0.18 else (0.28 - 0.08 * u)
        rotor_els.append(((gx, gy, gz), gr))
    obj_rotor = create_metaball_mesh_object("atp_rotor", rotor_els, resolution=0.062, threshold=0.42, mat=mat_rotor)

    # Part B: Cryo-EM Multi-Domain F1 Catalytic Crown (3 sculpted Alpha + 3 sculpted Beta subunits!)
    alpha_els = []
    beta_els = []
    bm_dock = bmesh.new()
    for k in range(6):
        ang = k * (2.0 * math.pi / 6.0)
        ca, sa = math.cos(ang), math.sin(ang)
        target = alpha_els if (k % 2 == 0) else beta_els
        target.extend([
            ((ca * 0.34, sa * 0.34, 1.76), 0.31),
            ((ca * 0.44, sa * 0.44, 1.52), 0.35),
            ((ca * 0.54, sa * 0.54, 1.26), 0.34),
            ((ca * 0.48, sa * 0.48, 1.02), 0.30),
            ((ca * 0.40, sa * 0.40, 0.84), 0.25),
            ((ca * 0.54 - sa * 0.14, sa * 0.54 + ca * 0.14, 1.36), 0.25),
        ])
        if k % 2 == 1:
            append_displaced_sphere(bm_dock, (ca * 0.68, sa * 0.68, 1.20), 0.092, subdiv=2, scale=(1.15, 0.85, 0.85), noise_amp=0.06)

    obj_ca = create_metaball_mesh_object("atp_crown_alpha", alpha_els, resolution=0.062, threshold=0.46, mat=mat_crown_a)
    obj_cb = create_metaball_mesh_object("atp_crown_beta", beta_els, resolution=0.062, threshold=0.46, mat=mat_crown_b)

    # Part C: Continuous Cryo-EM Peripheral Stator (a-subunit proton dock + continuous arched b/b' stalk + OSCP cap!)
    stator_els = [
        # Transmembrane a-subunit proton half-channel fused solidly next to c14-ring
        ((0.84, -0.10, -0.66), 0.32),
        ((0.88, -0.14, -0.44), 0.36),
        ((0.86, -0.12, -0.22), 0.34),
        ((0.92, -0.06, -0.02), 0.28),
        ((0.98,  0.04, -0.38), 0.28),
    ]
    # Smoothly interpolated 22-node continuous arched b/b' peripheral stalk up to the OSCP crown cap!
    stalk_ctrl = [
        Vector((0.92, -0.08, -0.04)),
        Vector((1.10, -0.06,  0.48)),
        Vector((1.14,  0.00,  1.05)),
        Vector((0.94,  0.02,  1.58)),
        Vector((0.52,  0.02,  1.92)),
        Vector((0.00,  0.00,  2.02)),
    ]
    for seg_i in range(len(stalk_ctrl) - 1):
        p0, p1 = stalk_ctrl[seg_i], stalk_ctrl[seg_i + 1]
        for sub in range(5):
            u = sub / 5.0
            p = p0.lerp(p1, u)
            r = 0.21 if seg_i < 4 else (0.23 + 0.08 * u)
            stator_els.append(((p.x, p.y, p.z), r))
    # Sculpted delta/OSCP anchor crown cap fused smoothly on top of F1!
    stator_els.extend([
        (( 0.22,  0.02, 2.00), 0.30),
        (( 0.00,  0.00, 2.04), 0.34),
        ((-0.24, -0.02, 1.98), 0.28),
    ])
    obj_stator = create_metaball_mesh_object("atp_stator", stator_els, resolution=0.062, threshold=0.42, mat=mat_stator)

    objs = [
        finalize_bm("membrane_heads", bm_heads, mat_lipid_head, auto_angle=55.0),
        finalize_bm("membrane_tails", bm_tails, mat_lipid_tail, auto_angle=50.0),
        finalize_bm("bg_grana_stacks", bm_grana, mat_grana, auto_angle=50.0),
        obj_ps2,
        finalize_bm("ps2_chlorophyll_antenna", bm_ant, mat_chl_ant, auto_angle=55.0),
        obj_rotor,
        obj_ca,
        obj_cb,
        finalize_bm("atp_docked_nucleotides", bm_dock, mat_atp_dock, auto_angle=55.0),
        obj_stator,
    ]
    export_bmesh(objs, OUT_BMESH, axis_mode="z_to_y")
    print(f"Exported {len(objs)} HIGH-DETAIL Cryo-EM parts -> {OUT_BMESH}")


if __name__ == "__main__":
    main()
