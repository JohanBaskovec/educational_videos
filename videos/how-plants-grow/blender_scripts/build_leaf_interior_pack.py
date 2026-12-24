"""
Blender 4.0 HIGH-DETAIL (10x) Histological Diorama for Environment 3: Translucent Anatomical Oak Leaf Cross-Section.
- Contoured wavy waxy cuticle + interlocking hexagonal/polygonal epidermis pavement cells
- SLICED-OPEN front Palisade Mesophyll cells revealing hollow cellulose cell walls, glowing translucent central vacuoles,
  lavender nuclei, and plump lens-shaped emerald chloroplasts lining the inner walls!
- Blender Metaball-fused organic lobed Spongy Mesophyll parenchyma enclosing CO2 air chambers
- Bundle-sheath encased Leaf Vein: lignified helical-spiral Xylem vessels + Phloem sieve tubes with perforated sieve plates!
- Hero anatomical Stoma with sculpted kidney guard cells, radiating microfibril ribs, and internal chloroplasts!
Exports videos/how-plants-grow/assets/leaf_interior.bmesh
"""
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector, noise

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

OUT_BMESH = REPO_ROOT / "videos/how-plants-grow/assets/leaf_interior.bmesh"


def append_cutaway_palisade_cell(bm_wall, cx, cy, z_bot, z_top, r_out=0.22, wall_t=0.036, open_front=True, segs=18):
    """
    Build a thick-walled hexagonal-rounded plant cell column.
    When open_front=True, the front 145 degrees (-Y face in Blender) is sliced cleanly open
    so you look right inside the living cell's vacuole, nucleus, and chloroplasts!
    """
    r_in = r_out - wall_t
    if open_front:
        # Leave front (-Y, angle = -pi/2) cleanly sliced open: span from -0.10*pi around back to +1.10*pi
        a_start = -0.10 * math.pi
        a_span = 1.20 * math.pi
        n_steps = segs
        n_pts = n_steps + 1
    else:
        a_start = 0.0
        a_span = 2.0 * math.pi
        n_steps = segs
        n_pts = segs

    def cell_r(ang, base_r):
        # Soft rounded-hexagonal plant cell cross-section!
        return base_r * (1.0 + 0.045 * math.cos(ang * 6.0))

    # Build 4 vertical rings (bottom outer, top outer, top inner, bottom inner)
    z_rings = [z_bot, z_bot + 0.07, z_top - 0.07, z_top]
    r_scales = [0.88, 1.0, 1.0, 0.88]

    outer_rings = []
    inner_rings = []
    for rz, rsc in zip(z_rings, r_scales):
        ro_ring, ri_ring = [], []
        for k in range(n_pts):
            ang = a_start + (k / float(n_steps)) * a_span
            ca, sa = math.cos(ang), math.sin(ang)
            ro = cell_r(ang, r_out) * rsc
            ri = cell_r(ang, r_in) * rsc
            ro_ring.append(bm_wall.verts.new((cx + ro * ca, cy + ro * sa, rz)))
            ri_ring.append(bm_wall.verts.new((cx + ri * ca, cy + ri * sa, rz)))
        outer_rings.append(ro_ring)
        inner_rings.append(ri_ring)

    # Outer & inner vertical wall skins
    for iz in range(len(z_rings) - 1):
        for k in range(n_steps):
            kn = (k + 1) % n_pts
            bm_wall.faces.new((outer_rings[iz][k], outer_rings[iz][kn], outer_rings[iz + 1][kn], outer_rings[iz + 1][k]))
            bm_wall.faces.new((inner_rings[iz][k], inner_rings[iz + 1][k], inner_rings[iz + 1][kn], inner_rings[iz][kn]))

    # Top & bottom rims bridging outer and inner wall thickness
    for k in range(n_steps):
        kn = (k + 1) % n_pts
        bm_wall.faces.new((outer_rings[-1][k], outer_rings[-1][kn], inner_rings[-1][kn], inner_rings[-1][k]))
        bm_wall.faces.new((inner_rings[0][k], inner_rings[0][kn], outer_rings[0][kn], outer_rings[0][k]))

    # Slice end-caps when cut open in front!
    if open_front:
        for iz in range(len(z_rings) - 1):
            bm_wall.faces.new((outer_rings[iz][0], inner_rings[iz][0], inner_rings[iz + 1][0], outer_rings[iz + 1][0]))
            bm_wall.faces.new((inner_rings[iz][-1], outer_rings[iz][-1], outer_rings[iz + 1][-1], inner_rings[iz + 1][-1]))


def main():
    clear_scene()
    rng = random.Random(55)

    # Rich botanical histology palette
    mat_cuticle = make_mat("WaxyCuticle", (0.72, 0.96, 0.56), roughness=0.12, alpha=0.38, glass_fresnel=1.0)
    mat_epi_wall = make_mat("EpidermisWall", (0.48, 0.78, 0.30), roughness=0.34, glass_fresnel=3.8)
    mat_pal_wall = make_mat("PalisadeCellWall", (0.22, 0.58, 0.17), roughness=0.40, glass_fresnel=2.0)
    mat_vacuole = make_mat("CentralVacuole", (0.42, 0.86, 0.96), roughness=0.16, alpha=0.44, glass_fresnel=1.0)
    mat_nucleus = make_mat("CellNucleus", (0.68, 0.42, 0.82), roughness=0.34, glass_fresnel=3.8)
    mat_spongy = make_mat("SpongyMesophyll", (0.28, 0.64, 0.22), roughness=0.42, glass_fresnel=2.0)
    mat_chloro = make_mat(
        "ChloroplastLens",
        (0.08, 0.46, 0.13),
        roughness=0.22,
        emissive=(0.14, 0.58, 0.16),
        emissive_strength=0.26,
        glass_fresnel=2.0,
    )
    mat_sheath = make_mat("BundleSheath", (0.38, 0.70, 0.32), roughness=0.42, glass_fresnel=3.8)
    mat_xylem = make_mat("XylemLignin", (0.26, 0.72, 0.98), roughness=0.28, glass_fresnel=3.8)
    mat_phloem = make_mat("PhloemSieve", (0.94, 0.70, 0.24), roughness=0.34, glass_fresnel=3.8)
    mat_guard = make_mat(
        "StomaGuard",
        (0.46, 0.86, 0.20),
        roughness=0.26,
        emissive=(0.20, 0.50, 0.08),
        emissive_strength=0.22,
        glass_fresnel=2.0,
    )
    mat_guard_rib = make_mat("StomaRibs", (0.76, 0.96, 0.46), roughness=0.34, glass_fresnel=3.8)

    # 1) Contoured wavy waxy cuticle sheet draped smoothly over the upper epidermis!
    bm_cut = bmesh.new()
    nx, ny = 34, 14
    top_v, bot_v = [], []
    for ix in range(nx):
        u = ix / float(nx - 1) - 0.5
        rt, rb = [], []
        for iy in range(ny):
            v = iy / float(ny - 1) - 0.5
            x = u * 6.0
            y = v * 2.5 + 0.25
            ripple = 0.032 * math.cos(x * 11.2) * math.cos(y * 11.2) + 0.02 * noise.noise(Vector((x, y, 0.5)))
            rt.append(bm_cut.verts.new((x, y, 1.40 + ripple)))
            rb.append(bm_cut.verts.new((x, y, 1.32 + ripple)))
        top_v.append(rt)
        bot_v.append(rb)
    for ix in range(nx - 1):
        for iy in range(ny - 1):
            bm_cut.faces.new((top_v[ix][iy], top_v[ix + 1][iy], top_v[ix + 1][iy + 1], top_v[ix][iy + 1]))
            bm_cut.faces.new((bot_v[ix][iy], bot_v[ix][iy + 1], bot_v[ix + 1][iy + 1], bot_v[ix + 1][iy]))
        bm_cut.faces.new((top_v[ix][0], bot_v[ix][0], bot_v[ix + 1][0], top_v[ix + 1][0]))

    # 2) Interlocking organic rounded-hexagonal Upper & Lower Epidermis cells
    bm_epi = bmesh.new()
    for ix in range(-5, 6):
        for iy in range(-1, 4):
            cx = ix * 0.54 + (0.27 if iy % 2 else 0.0)
            cy = iy * 0.48 - 0.05
            # Upper epidermis
            append_displaced_sphere(bm_epi, (cx, cy, 1.15), 0.285, subdiv=2,
                                    scale=(1.04, 0.98, 0.44), noise_amp=0.06, seed_off=(ix, iy, 0.3))
            # Lower epidermis — leave crisp generous cutaway pore chamber around x=0, y<0.65 for hero Stoma!
            if not (abs(cx) < 0.88 and cy < 0.72):
                append_displaced_sphere(bm_epi, (cx, cy, -1.16), 0.285, subdiv=2,
                                        scale=(1.04, 0.98, 0.42), noise_amp=0.06, seed_off=(ix, iy, 2.7))

    # 3) SLICED-OPEN Front Palisade Mesophyll Cells + Full Back Palisade Columns!
    bm_pal = bmesh.new()
    bm_vac = bmesh.new()
    bm_nuc = bmesh.new()
    bm_chl = bmesh.new()

    for ix in range(-5, 6):
        for iy in range(0, 3):
            cx = ix * 0.50 + (0.16 if iy % 2 else 0.0)
            cy = -0.35 + iy * 0.52
            # Leave vein corridor around x = -1.65..-1.25 clear in front row
            if iy == 0 and -1.85 < cx < -1.05:
                continue
            is_front = (iy == 0)
            append_cutaway_palisade_cell(bm_pal, cx, cy, -0.04, 0.96, r_out=0.225, wall_t=0.036, open_front=is_front, segs=18)

            if is_front:
                # INSIDE each sliced-open front palisade cell: translucent blue central vacuole + purple nucleus + chloroplasts!
                append_displaced_sphere(bm_vac, (cx, cy + 0.03, 0.46), 0.135, subdiv=2,
                                        scale=(0.88, 0.72, 2.55), noise_amp=0.05, seed_off=(ix * 1.3, 0.0, 0.5))
                append_displaced_sphere(bm_nuc, (cx + rng.uniform(-0.04, 0.04), cy + 0.08, 0.72 + rng.uniform(-0.08, 0.06)),
                                        0.068, subdiv=2, scale=(1.0, 0.85, 1.05), noise_amp=0.04)
                # 9 plump emerald lens-shaped chloroplasts hugging the inner wall of every sliced-open cell!
                for k in range(9):
                    ang = -0.02 * math.pi + (k / 8.0) * 1.04 * math.pi
                    ch_x = cx + math.cos(ang) * 0.155
                    ch_y = cy + math.sin(ang) * 0.155
                    ch_z = 0.08 + ((k * 0.29 + ix * 0.17) % 0.80)
                    append_displaced_sphere(bm_chl, (ch_x, ch_y, ch_z), 0.056, subdiv=2,
                                            scale=(1.25, 0.65, 0.72), noise_amp=0.04)
            else:
                # Chloroplasts along outer perimeter of deeper palisade cells
                for k in range(5):
                    ang = k * 1.25 + ix * 0.7
                    append_displaced_sphere(bm_chl, (cx + math.cos(ang) * 0.19, cy + math.sin(ang) * 0.19, 0.12 + k * 0.18),
                                            0.058, subdiv=1, scale=(1.2, 0.7, 0.65), noise_amp=0.04)

    # 4) METABALL-FUSED Organic Lobed Spongy Mesophyll Parenchyma (interconnected lobes enclosing CO2 caverns!)
    spongy_mb_els = [
        # Left cluster framing the vein & air spaces
        ((-2.35, -0.08, -0.45), 0.44), ((-2.02, 0.22, -0.60), 0.42), ((-2.42, 0.52, -0.36), 0.44),
        ((-1.10, -0.12, -0.68), 0.38), ((-0.86, 0.40, -0.58), 0.40), ((-1.22, 0.72, -0.40), 0.40),
        # Right cluster fused into continuous spongy lobes around the central substomatal CO2 chamber
        ((1.05, -0.14, -0.52), 0.42), ((1.42, 0.14, -0.60), 0.45), ((1.20, 0.52, -0.42), 0.44),
        ((1.82, -0.10, -0.42), 0.44), ((2.22, 0.18, -0.56), 0.46), ((2.02, 0.62, -0.36), 0.44),
        ((0.76, 0.62, -0.62), 0.38), ((2.45, -0.16, -0.66), 0.40),
    ]
    obj_spongy = create_metaball_mesh_object("leaf_spongy", spongy_mb_els, resolution=0.075, threshold=0.44, mat=mat_spongy)

    # Embed visible chloroplasts on the spongy mesophyll lobes too
    for (sx, sy, sz), sr in spongy_mb_els:
        for k in range(3):
            ang = k * 2.1 + sx
            append_displaced_sphere(bm_chl, (sx + math.cos(ang) * sr * 0.72, sy - sr * 0.45, sz + math.sin(ang) * sr * 0.55),
                                    0.052, subdiv=2, scale=(1.2, 0.65, 0.70), noise_amp=0.04)

    # 5) Ultra-Detailed Leaf Vein Vascular Bundle (x = -1.52, z = -0.12):
    #    Bundle-sheath ring + lignified helical-spiral Xylem vessels + perforated Sieve-Plate Phloem!
    bm_sheath = bmesh.new()
    vx_c, vz_c = -1.52, -0.12
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        bx = vx_c + math.cos(ang) * 0.52
        bz = vz_c + math.sin(ang) * 0.50
        for row_y in (-0.35, 0.25, 0.85):
            append_displaced_sphere(bm_sheath, (bx, row_y, bz), 0.16, subdiv=2,
                                    scale=(0.85, 1.55, 0.85), noise_amp=0.05)

    bm_xyl = bmesh.new()
    for vx, vz, vr in [(-1.66, 0.12, 0.135), (-1.38, 0.14, 0.125), (-1.52, -0.06, 0.115)]:
        # Hollow thick-walled xylem vessel tube
        append_cyl(bm_xyl, vr, vr, 2.25, vx, 0.15, vz, segs=22, rot_euler=(math.pi * 0.5, 0.0, 0.0), cap_ends=False)
        # Double helical lignin reinforcement spirals inside & outside vessel!
        helix_pts = []
        for s in range(64):
            u = s / 63.0
            hy = -0.95 + u * 2.15
            ang = u * 2.0 * math.pi * 7.0
            helix_pts.append((vx + (vr + 0.014) * math.cos(ang), hy, vz + (vr + 0.014) * math.sin(ang)))
        append_displaced_tube(bm_xyl, helix_pts, 0.018, segs=8, cap_ends=False)

    bm_phl = bmesh.new()
    for px, pz, pr in [(-1.64, -0.34, 0.095), (-1.40, -0.34, 0.095), (-1.52, -0.49, 0.088)]:
        append_cyl(bm_phl, pr, pr, 2.20, px, 0.15, pz, segs=18, rot_euler=(math.pi * 0.5, 0.0, 0.0), cap_ends=False)
        # Sculpted perforated SIEVE PLATE ring right near the cutaway front mouth!
        for k in range(6):
            ang = k * (2.0 * math.pi / 6.0)
            p0 = (px, -0.88, pz)
            p1 = (px + math.cos(ang) * pr, -0.88, pz + math.sin(ang) * pr)
            append_displaced_tube(bm_phl, [p0, p1], 0.014, segs=6, cap_ends=False)

    # 6) HERO ANATOMICAL STOMA (two turgid kidney guard cells + radial cellulose microfibril bands + internal chloroplasts!)
    bm_gl, bm_gr, bm_gribs = bmesh.new(), bmesh.new(), bmesh.new()
    for side, target_bm in ((-1.0, bm_gl), (1.0, bm_gr)):
        pts, rads = [], []
        for k in range(19):
            u = k / 18.0
            th = (u - 0.5) * math.pi * 0.94
            gx = side * (0.15 + 0.36 * math.cos(th))
            gy = 0.58 * math.sin(th)
            gz = -1.16
            pts.append((gx, gy, gz))
            rads.append(0.115 + 0.075 * math.cos(th))
        append_displaced_tube(target_bm, pts, rads, segs=18, cap_ends=True)

        # Radial cellulose micellae ribs banding around each guard cell (real botanical mechanics!)
        for r_i in range(2, 17, 2):
            p = Vector(pts[r_i])
            rr = rads[r_i] + 0.012
            rib_pts = []
            for s in range(13):
                phi = (s / 12.0) * 2.0 * math.pi
                rib_pts.append((p.x + rr * math.cos(phi) * 0.92, p.y, p.z + rr * math.sin(phi) * 0.92))
            append_displaced_tube(bm_gribs, rib_pts, 0.010, segs=6, cap_ends=False)
            # Visible chloroplasts nestled along the guard cell!
            if r_i % 4 == 0:
                append_displaced_sphere(bm_chl, (p.x, p.y - 0.06, p.z + 0.13), 0.048, subdiv=2, scale=(1.2, 0.7, 0.65))

    objs = [
        finalize_bm("leaf_cuticle", bm_cut, mat_cuticle, auto_angle=50.0),
        finalize_bm("leaf_epidermis", bm_epi, mat_epi_wall, auto_angle=55.0),
        finalize_bm("leaf_palisade", bm_pal, mat_pal_wall, auto_angle=45.0),
        finalize_bm("leaf_vacuoles", bm_vac, mat_vacuole, auto_angle=55.0),
        finalize_bm("leaf_nuclei", bm_nuc, mat_nucleus, auto_angle=55.0),
        obj_spongy,
        finalize_bm("leaf_chloroplasts", bm_chl, mat_chloro, auto_angle=55.0),
        finalize_bm("leaf_bundle_sheath", bm_sheath, mat_sheath, auto_angle=55.0),
        finalize_bm("leaf_xylem", bm_xyl, mat_xylem, auto_angle=45.0),
        finalize_bm("leaf_phloem", bm_phl, mat_phloem, auto_angle=45.0),
        finalize_bm("stoma_guard_left", bm_gl, mat_guard, auto_angle=55.0),
        finalize_bm("stoma_guard_right", bm_gr, mat_guard, auto_angle=55.0),
        finalize_bm("stoma_guard_ribs", bm_gribs, mat_guard_rib, auto_angle=50.0),
    ]
    export_bmesh(objs, OUT_BMESH, axis_mode="z_to_y")
    print(f"Exported {len(objs)} HIGH-DETAIL histological parts -> {OUT_BMESH}")


if __name__ == "__main__":
    main()
