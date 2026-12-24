"""
Blender 4.0 HIGH-DETAIL (10x) builder for Environment 1: Living Forest Clearing + Ancient Sculpted Oak Tree
with 2,600+ REAL 7-lobed oak leaves, bark-displaced fluted trunk & recursive limbs, ferns, mossy boulders,
sculpted diamond-scaled hero acorn on a leafy oak twig, and coopered stave Van Helmont barrel & brass balance.
Exports videos/how-plants-grow/assets/oak_clearing.bmesh
"""
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Euler, Vector, noise

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))
sys.path.insert(0, str(SCRIPT_DIR))

from blender_utils import (
    append_box,
    append_cyl,
    clear_scene,
    create_lathe_object,
    export_bmesh,
    finalize_bm,
    make_mat,
)
from botanical_geo import (
    append_displaced_sphere,
    append_displaced_tube,
    append_fern_frond,
    append_oak_leaf,
)

OUT_BMESH = REPO_ROOT / "videos/how-plants-grow/assets/oak_clearing.bmesh"


def terrain_height(x: float, y: float) -> float:
    rad = math.hypot(x, y)
    hill_mask = max(0.0, (rad - 4.4) / 22.0)
    th = math.atan2(y, x)
    micro = 0.10 * noise.noise(Vector((x * 0.35, y * 0.35, 1.3))) * (1.0 - 0.6 * math.exp(-rad * rad * 0.2))
    # Gentle raised mossy root mound right under the ancient oak
    mound = 0.24 * math.exp(-rad * rad * 0.32)
    hills = hill_mask * hill_mask * (
        3.2 + 1.55 * math.sin(th * 3.0 + 0.5)
        + 0.85 * math.cos(th * 5.0 - 0.8)
        + 0.55 * noise.noise(Vector((x * 0.14, y * 0.14, 0.2)))
    )
    if y < -1.5 and abs(x) < 8.5:
        hills *= 0.20
    return mound + micro + hills


def build_terrain_mesh(name, mat, radius=27.0, rings=34, segs=56):
    bm = bmesh.new()
    center_v = bm.verts.new((0.0, 0.0, terrain_height(0.0, 0.0)))
    ring_verts = []
    for r_i in range(1, rings + 1):
        u = r_i / float(rings)
        rad = radius * (u ** 1.32)
        rv = []
        for s_i in range(segs):
            th = (s_i / float(segs)) * 2.0 * math.pi
            x, y = rad * math.cos(th), rad * math.sin(th)
            rv.append(bm.verts.new((x, y, terrain_height(x, y))))
        ring_verts.append(rv)

    for s_i in range(segs):
        sn = (s_i + 1) % segs
        bm.faces.new((center_v, ring_verts[0][s_i], ring_verts[0][sn]))
    for r_i in range(len(ring_verts) - 1):
        r0, r1 = ring_verts[r_i], ring_verts[r_i + 1]
        for s_i in range(segs):
            sn = (s_i + 1) % segs
            bm.faces.new((r0[s_i], r1[s_i], r1[sn], r0[sn]))

    return finalize_bm(name, bm, mat, auto_angle=65.0)


def build_hero_oak(mat_bark, mat_leaf_sun, mat_leaf_mid, mat_leaf_deep):
    """
    True gnarled European Oak (Quercus robur):
    - Fluted, bark-displaced trunk + 8 sinuous surface roots gripping the mossy mound
    - 4-level recursive gnarled branches & fine twigs
    - ~2,600 individual sculpted 7-lobed oak leaves arranged in realistic sunlit twig sprays!
    """
    rng = random.Random(42)
    bm_bark = bmesh.new()
    bm_lsun = bmesh.new()
    bm_lmid = bmesh.new()
    bm_ldeep = bmesh.new()

    # 1) Sculpted gnarled trunk with 7 vertical root buttress flutes & displaced bark fissures!
    trunk_pts = [
        (0.0, 0.0, -0.10),
        (0.01, -0.02, 0.30),
        (0.05, 0.00, 0.72),
        (0.08, 0.03, 1.18),
        (0.05, 0.05, 1.62),
        (0.00, 0.04, 2.05),
        (-0.04, 0.02, 2.48),
        (-0.02, 0.00, 2.86),
    ]
    trunk_rad = [0.64, 0.46, 0.38, 0.34, 0.31, 0.28, 0.24, 0.18]
    append_displaced_tube(bm_bark, trunk_pts, trunk_rad, segs=24,
                          bark_amp=0.11, bark_freq=5.2, flute_count=7, flute_amp=0.28, cap_ends=True)

    # 2) 8 gnarled surface roots snaking over the mossy mound
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0) + rng.uniform(-0.18, 0.18)
        ca, sa = math.cos(ang), math.sin(ang)
        pts = []
        rads = []
        for s in range(7):
            u = s / 6.0
            dist = 0.24 + u * 1.48
            wiggle = math.sin(u * 4.5 + k) * 0.14 * u
            rx = ca * dist - sa * wiggle
            ry = sa * dist + ca * wiggle
            rz = terrain_height(rx, ry) + (1.0 - u) ** 1.8 * 0.44 - 0.04 * u
            pts.append((rx, ry, rz))
            rads.append(0.16 * (1.0 - 0.82 * u))
        append_displaced_tube(bm_bark, pts, rads, segs=12, bark_amp=0.09, bark_freq=6.0, cap_ends=True)

    # Helper to add a natural radiating spray of real 7-lobed oak leaves around a twig tip!
    def add_leaf_spray(center: Vector, main_dir: Vector, count: int, spread_r: float):
        for _ in range(count):
            off = Vector((
                rng.uniform(-spread_r, spread_r),
                rng.uniform(-spread_r, spread_r),
                rng.uniform(-spread_r * 0.55, spread_r * 0.72),
            ))
            pos = center + off
            ldir = (main_dir * 0.45 + Vector((
                rng.uniform(-1.0, 1.0),
                rng.uniform(-1.0, 1.0),
                rng.uniform(-0.35, 0.65),
            ))).normalized()
            up_v = Vector((rng.uniform(-0.35, 0.35), rng.uniform(-0.35, 0.35), 1.0)).normalized()
            l_len = rng.uniform(0.26, 0.40)
            l_wid = l_len * rng.uniform(0.55, 0.66)
            curl = rng.uniform(0.12, 0.26)

            # Realistic sunlit canopy light stratification (sun comes from upper right!)
            sun_score = (pos.z - 2.6) * 0.48 + pos.x * 0.24 - pos.y * 0.12 + rng.uniform(-0.32, 0.32)
            if sun_score > 0.75:
                target = bm_lsun
            elif sun_score > 0.10:
                target = bm_lmid
            else:
                target = bm_ldeep
            append_oak_leaf(target, pos, ldir, up_v, length=l_len, width=l_wid, curl=curl, detail_steps=13)

    # 3) Primary gnarly oak boughs -> Secondary branches -> Tertiary leafy twigs!
    bough_specs = [
        # (az_deg, z0, spread, lift, r0)
        (12,  1.95, 2.45, 1.38, 0.155),
        (64,  2.15, 2.25, 1.65, 0.145),
        (118, 2.02, 2.35, 1.52, 0.150),
        (168, 1.90, 2.50, 1.32, 0.155),
        (215, 2.12, 2.15, 1.58, 0.140),
        (268, 2.25, 1.95, 1.62, 0.135),
        (318, 1.96, 2.40, 1.42, 0.150),
        (42,  2.55, 1.75, 1.88, 0.125),
        (145, 2.58, 1.80, 1.95, 0.125),
        (245, 2.62, 1.65, 1.92, 0.120),
        (345, 2.50, 1.72, 1.82, 0.122),
    ]

    for b_idx, (az_deg, z0, spread, lift, r0) in enumerate(bough_specs):
        az = math.radians(az_deg)
        ca, sa = math.cos(az), math.sin(az)
        w1 = rng.uniform(-0.32, 0.32)
        p0 = Vector((0.0, 0.0, z0))
        p1 = Vector((ca * spread * 0.32 - sa * w1, sa * spread * 0.32 + ca * w1, z0 + lift * 0.30))
        p2 = Vector((ca * spread * 0.66 + sa * w1 * 0.7, sa * spread * 0.66 - ca * w1 * 0.7, z0 + lift * 0.66))
        p3 = Vector((ca * spread, sa * spread, z0 + lift + rng.uniform(-0.12, 0.18)))
        append_displaced_tube(bm_bark, [p0, p1, p2, p3], [r0, r0 * 0.72, r0 * 0.44, r0 * 0.19],
                              segs=12, bark_amp=0.08, bark_freq=7.0, cap_ends=True)

        # Leaf sprays along outer primary bough
        b_dir = (p3 - p2).normalized()
        add_leaf_spray(p3, b_dir, count=48, spread_r=0.58)
        add_leaf_spray(p2.lerp(p3, 0.55) + Vector((0, 0, 0.16)), b_dir, count=36, spread_r=0.52)

        # 3 secondary crooked branches per bough
        for s_idx in range(3):
            side = -1.0 if s_idx == 0 else (1.0 if s_idx == 1 else rng.choice([-0.4, 0.4]))
            sub_az = az + side * rng.uniform(0.38, 0.78)
            cs, ss = math.cos(sub_az), math.sin(sub_az)
            s_start = p1.lerp(p2, 0.32 + s_idx * 0.32)
            s_len = rng.uniform(0.75, 1.25)
            s_lift = rng.uniform(0.35, 0.88)
            s_mid = s_start + Vector((cs * s_len * 0.52, ss * s_len * 0.52, s_lift * 0.42 + rng.uniform(-0.1, 0.15)))
            s_end = s_start + Vector((cs * s_len, ss * s_len, s_lift))
            append_displaced_tube(bm_bark, [s_start, s_mid, s_end], [r0 * 0.52, r0 * 0.28, r0 * 0.10],
                                  segs=8, bark_amp=0.06, bark_freq=8.0, cap_ends=True)
            s_dir = (s_end - s_mid).normalized()
            add_leaf_spray(s_end, s_dir, count=42, spread_r=0.54)

            # Fine tertiary twig
            tw_dir = (s_dir + Vector((rng.uniform(-0.5, 0.5), rng.uniform(-0.5, 0.5), rng.uniform(0.1, 0.5)))).normalized()
            t0 = s_mid
            t1 = t0 + tw_dir * rng.uniform(0.45, 0.72)
            append_displaced_tube(bm_bark, [t0, t0.lerp(t1, 0.5) + Vector((0, 0, 0.08)), t1],
                                  [r0 * 0.22, r0 * 0.12, r0 * 0.05], segs=6, cap_ends=True)
            add_leaf_spray(t1, tw_dir, count=28, spread_r=0.45)

    # Crown apex twigs & lush upper sunlit dome leaves
    for c_off in [
        Vector((0.0, 0.0, 4.55)),
        Vector((0.65, -0.35, 4.35)),
        Vector((-0.68, 0.30, 4.40)),
        Vector((0.20, 0.65, 4.30)),
        Vector((-0.25, -0.62, 4.25)),
    ]:
        append_displaced_tube(bm_bark, [Vector((-0.02, 0.0, 2.75)), c_off * 0.88, c_off],
                              [0.12, 0.065, 0.025], segs=8, cap_ends=True)
        add_leaf_spray(c_off, Vector((0, 0, 1)), count=65, spread_r=0.68)

    return [
        finalize_bm("oak_trunk", bm_bark, mat_bark, auto_angle=50.0),
        finalize_bm("oak_leaves_sun", bm_lsun, mat_leaf_sun, auto_angle=60.0),
        finalize_bm("oak_leaves_mid", bm_lmid, mat_leaf_mid, auto_angle=60.0),
        finalize_bm("oak_leaves_deep", bm_ldeep, mat_leaf_deep, auto_angle=60.0),
    ]


def build_background_forest(mat_bark, mat_leaf_bg_sun, mat_leaf_bg_deep):
    """Natural distant forest with multi-branch silhouettes and lush softly-rounded organic crowns."""
    rng = random.Random(108)
    bm_trunks = bmesh.new()
    bm_c1 = bmesh.new()
    bm_c2 = bmesh.new()

    for i in range(28):
        ang_deg = -34.0 + (i / 27.0) * 248.0 + rng.uniform(-3.5, 3.5)
        ang = math.radians(ang_deg)
        dist = rng.uniform(10.5, 21.5)
        x, y = dist * math.cos(ang), dist * math.sin(ang)
        hg = terrain_height(x, y) - 0.15
        sc = rng.uniform(0.88, 1.50)
        th = 2.8 * sc

        lean_x = rng.uniform(-0.22, 0.22) * sc
        lean_y = rng.uniform(-0.22, 0.22) * sc
        top = Vector((x + lean_x, y + lean_y, hg + th))
        append_displaced_tube(
            bm_trunks,
            [(x, y, hg), (x + lean_x * 0.4, y + lean_y * 0.4, hg + th * 0.5), top],
            [0.30 * sc, 0.19 * sc, 0.09 * sc],
            segs=8,
            bark_amp=0.06,
            cap_ends=True,
        )
        for b in range(3):
            ba = b * 2.1 + rng.uniform(-0.4, 0.4)
            b_end = top + Vector((math.cos(ba) * 0.90 * sc, math.sin(ba) * 0.90 * sc, rng.uniform(0.55, 1.10) * sc))
            append_displaced_tube(bm_trunks, [top - Vector((0, 0, 0.35 * sc)), b_end],
                                  [0.09 * sc, 0.035 * sc], segs=6, cap_ends=True)
            # Soft Perlin-displaced organic leaf clouds + real rounded oak leaves framing the edges
            for _ in range(3):
                cp = b_end + Vector((rng.uniform(-0.55, 0.55) * sc, rng.uniform(-0.55, 0.55) * sc, rng.uniform(-0.15, 0.55) * sc))
                tgt = bm_c1 if (cp.z > hg + th + 0.55 * sc) else bm_c2
                append_displaced_sphere(tgt, cp, rng.uniform(0.55, 0.82) * sc, subdiv=2,
                                        scale=(1.25, 1.25, 0.78), noise_amp=0.22, noise_freq=2.6,
                                        seed_off=(i * 1.3, b * 2.1, 0.4))
            for _ in range(18):
                lp = b_end + Vector((rng.uniform(-0.85, 0.85) * sc, rng.uniform(-0.85, 0.85) * sc, rng.uniform(-0.35, 0.65) * sc))
                ldir = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.2, 0.6))).normalized()
                tgt = bm_c1 if (lp.z > hg + th + 0.60 * sc) else bm_c2
                append_oak_leaf(tgt, lp, ldir, length=0.42 * sc, width=0.28 * sc, curl=0.16, detail_steps=11)

    return [
        finalize_bm("bg_forest_trunks", bm_trunks, mat_bark, auto_angle=50.0),
        finalize_bm("bg_forest_leaves_sun", bm_c1, mat_leaf_bg_sun, auto_angle=65.0),
        finalize_bm("bg_forest_leaves_deep", bm_c2, mat_leaf_bg_deep, auto_angle=65.0),
    ]


def build_clearing_undergrowth(mat_rock, mat_moss_cap, mat_fern, mat_grass, mat_fallen, mat_flower):
    """Chiseled mossy boulders, arching forest ferns, grass tufts, wildflowers, and fallen oak leaves."""
    rng = random.Random(77)
    bm_rocks = bmesh.new()
    bm_moss = bmesh.new()
    rock_spots = [
        (-2.55, -1.55, 0.44), (-1.95, -2.10, 0.25), (2.70, -1.15, 0.46),
        (3.45, 0.95, 0.58), (-3.50, 1.35, 0.62), (1.75, -2.85, 0.28),
    ]
    for idx, (rx, ry, rr) in enumerate(rock_spots):
        rz = terrain_height(rx, ry) + rr * 0.24
        append_displaced_sphere(bm_rocks, (rx, ry, rz), rr, subdiv=3,
                                scale=(1.35, 1.05, 0.62), noise_amp=0.22, noise_freq=2.6, seed_off=(idx * 3.1, 1.2, 0.7))
        # Velvet green moss pillow draped over the top of each rock!
        append_displaced_sphere(bm_moss, (rx, ry, rz + rr * 0.36), rr * 0.68, subdiv=2,
                                scale=(1.22, 0.94, 0.26), noise_amp=0.14, noise_freq=3.4, seed_off=(idx * 2.1, 4.0, 0.0))

    # Arching forest ferns clustered around the oak roots and rocks!
    bm_ferns = bmesh.new()
    fern_clusters = [
        (-1.55, -0.55), (-1.95, -1.15), (1.45, -0.65),
        (-2.95, 0.45), (2.35, 0.55), (0.85, 1.55), (-0.95, 1.65),
    ]
    for fx, fy in fern_clusters:
        fz = terrain_height(fx, fy) - 0.02
        for f_i in range(6):
            yaw = f_i * (2.0 * math.pi / 6.0) + rng.uniform(-0.25, 0.25)
            append_fern_frond(bm_ferns, (fx, fy, fz), yaw, length=rng.uniform(0.55, 0.85),
                              arch=rng.uniform(0.32, 0.50), pairs=9)

    # Rich meadow grass tufts
    bm_grass = bmesh.new()
    for _ in range(145):
        ang = rng.uniform(0.0, 2.0 * math.pi)
        rad = rng.uniform(1.05, 7.6)
        gx, gy = rad * math.cos(ang), rad * math.sin(ang)
        if abs(gx - 2.85) < 1.25 and abs(gy + 2.65) < 1.25:
            continue
        gz = terrain_height(gx, gy) - 0.03
        for _ in range(5):
            ba = rng.uniform(0, 2.0 * math.pi)
            bh = rng.uniform(0.18, 0.40)
            lean = rng.uniform(0.06, 0.16)
            p0 = (gx + math.cos(ba) * 0.04, gy + math.sin(ba) * 0.04, gz)
            p1 = (gx + math.cos(ba) * (0.04 + lean * 0.5), gy + math.sin(ba) * (0.04 + lean * 0.5), gz + bh * 0.58)
            p2 = (gx + math.cos(ba) * (0.04 + lean), gy + math.sin(ba) * (0.04 + lean), gz + bh)
            append_displaced_tube(bm_grass, [p0, p1, p2], [0.020, 0.012, 0.002], segs=4, cap_ends=False)

    # Scattered fallen golden-amber oak leaves on the forest floor
    bm_fallen = bmesh.new()
    for _ in range(36):
        ang = rng.uniform(0.0, 2.0 * math.pi)
        rad = rng.uniform(0.85, 5.2)
        lx, ly = rad * math.cos(ang), rad * math.sin(ang)
        lz = terrain_height(lx, ly) + 0.03
        ya = rng.uniform(0, 2.0 * math.pi)
        append_oak_leaf(bm_fallen, (lx, ly, lz), Vector((math.cos(ya), math.sin(ya), 0.08)),
                        length=rng.uniform(0.22, 0.34), width=0.18, curl=-0.12, detail_steps=7)

    # Delicate tiny forest wildflowers (daisies/buttercups)
    bm_flw = bmesh.new()
    for _ in range(28):
        ang = rng.uniform(0.0, 2.0 * math.pi)
        rad = rng.uniform(1.6, 5.8)
        fx, fy = rad * math.cos(ang), rad * math.sin(ang)
        if abs(fx - 2.85) < 1.25 and abs(fy + 2.65) < 1.25:
            continue
        fz = terrain_height(fx, fy) + rng.uniform(0.18, 0.32)
        append_displaced_sphere(bm_flw, (fx, fy, fz), 0.048, subdiv=1, scale=(1.2, 1.2, 0.45), noise_amp=0.10)

    return [
        finalize_bm("clearing_rocks", bm_rocks, mat_rock, auto_angle=45.0),
        finalize_bm("clearing_rock_moss", bm_moss, mat_moss_cap, auto_angle=60.0),
        finalize_bm("clearing_ferns", bm_ferns, mat_fern, auto_angle=55.0),
        finalize_bm("clearing_grass", bm_grass, mat_grass, auto_angle=55.0),
        finalize_bm("clearing_fallen_leaves", bm_fallen, mat_fallen, auto_angle=55.0),
        finalize_bm("clearing_wildflowers", bm_flw, mat_flower, auto_angle=55.0),
    ]


def build_hero_acorn(mat_shell, mat_cap, mat_leaf):
    """Museum-grade sculpted oak acorn: glossy ribbed nut + 3D diamond-scaled cupule + leafy oak twig!"""
    # Glossy nut with pointed umbo tip & subtle longitudinal striations
    nut_prof = [
        (0.001, -0.05), (0.015, 0.00), (0.06, 0.03), (0.16, 0.12),
        (0.24, 0.25), (0.28, 0.42), (0.285, 0.58), (0.255, 0.72),
        (0.18, 0.80), (0.001, 0.82),
    ]
    obj_nut = create_lathe_object("hero_acorn_nut", nut_prof, segs=44, mat=mat_shell, closed_profile=False)

    # Cupule base + 120 sculpted 3D overlapping imbricate diamond scales!
    bm_cap = bmesh.new()
    # Inner cup shell
    cap_rings = []
    cap_prof = [
        (0.285, 0.55), (0.312, 0.62), (0.308, 0.73),
        (0.250, 0.84), (0.145, 0.90), (0.045, 0.93),
    ]
    segs = 32
    for r, z in cap_prof:
        ring = [bm_cap.verts.new((r * math.cos(k * 2 * math.pi / segs), r * math.sin(k * 2 * math.pi / segs), z)) for k in range(segs)]
        cap_rings.append(ring)
    for i in range(len(cap_rings) - 1):
        for k in range(segs):
            kn = (k + 1) % segs
            bm_cap.faces.new((cap_rings[i][k], cap_rings[i][kn], cap_rings[i + 1][kn], cap_rings[i + 1][k]))

    # Sculpted overlapping diamond scales around the cupule!
    scale_rows = [(0.59, 0.305, 18), (0.66, 0.314, 18), (0.74, 0.296, 16), (0.81, 0.248, 14), (0.87, 0.175, 10)]
    for row_i, (sz, sr, cnt) in enumerate(scale_rows):
        for k in range(cnt):
            ang = (k + (0.5 if row_i % 2 else 0.0)) * (2.0 * math.pi / cnt)
            cx, cy = sr * math.cos(ang), sr * math.sin(ang)
            append_displaced_sphere(bm_cap, (cx, cy, sz), 0.048, subdiv=1,
                                    scale=(0.85, 0.85, 1.05), noise_amp=0.05)

    # Woody peduncle stem curving off the cap
    append_displaced_tube(bm_cap, [(0, 0, 0.91), (0.02, 0.0, 1.08), (0.08, 0.04, 1.24), (0.18, 0.06, 1.32)],
                          [0.042, 0.030, 0.024, 0.018], segs=10, bark_amp=0.06, cap_ends=True)

    # Two authentic small sculpted oak leaves sprouting from the acorn's twig!
    bm_al = bmesh.new()
    append_oak_leaf(bm_al, (0.08, 0.04, 1.22), Vector((0.85, -0.35, 0.42)), length=0.64, width=0.38, curl=0.20, detail_steps=22, add_midrib=True)
    append_oak_leaf(bm_al, (0.04, 0.02, 1.15), Vector((-0.65, -0.45, 0.58)), length=0.48, width=0.30, curl=0.18, detail_steps=22, add_midrib=True)

    return [
        obj_nut,
        finalize_bm("hero_acorn_cap", bm_cap, mat_cap, auto_angle=42.0),
        finalize_bm("hero_acorn_leaves", bm_al, mat_leaf, auto_angle=55.0),
    ]


def build_van_helmont_scale(mat_wood, mat_brass, mat_iron, mat_soil, mat_dial, mat_needle):
    """Coopered oak barrel planter (20 individual chamfered staves + riveted brass hoops) on a vintage weighing scale."""
    bm_wood = bmesh.new()
    bm_brass = bmesh.new()
    bm_iron = bmesh.new()
    bm_soil = bmesh.new()
    bm_dial = bmesh.new()
    bm_needle = bmesh.new()

    # Heavy cast-iron & brass scale platform with beveled base & corner feet
    append_box(bm_iron, 2.08, 2.08, 0.14, 0.0, 0.0, 0.08, bw=0.03, segs=2)
    append_box(bm_brass, 1.92, 1.92, 0.06, 0.0, 0.0, 0.17, bw=0.02, segs=2)
    for sx in (-0.88, 0.88):
        for sy in (-0.88, 0.88):
            append_cyl(bm_brass, 0.11, 0.09, 0.08, sx, sy, 0.03, segs=12)

    # Fluted brass dial column + vintage round gauge bezel + graduation ticks + red needle!
    append_cyl(bm_brass, 0.12, 0.085, 0.72, -1.16, -0.60, 0.42, segs=20)
    append_cyl(bm_brass, 0.40, 0.40, 0.12, -1.16, -0.60, 0.88, segs=36, rot_euler=(math.pi * 0.5, 0.0, 0.0))
    append_cyl(bm_dial, 0.33, 0.33, 0.04, -1.16, -0.655, 0.88, segs=36, rot_euler=(math.pi * 0.5, 0.0, 0.0))
    # 12 sculpted brass dial tick marks around gauge face
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        tx = -1.16 + math.cos(ang) * 0.265
        tz = 0.88 + math.sin(ang) * 0.265
        append_box(bm_iron, 0.016, 0.022, 0.052, tx, -0.678, tz, bw=0.002, rot_euler=(0.0, ang - math.pi * 0.5, 0.0), segs=1)
    # Crisp red indicator needle + central brass hub
    append_box(bm_needle, 0.024, 0.022, 0.25, -1.10, -0.688, 0.94, bw=0.004, rot_euler=(0.0, -0.46, 0.0), segs=1)
    append_cyl(bm_brass, 0.048, 0.048, 0.045, -1.16, -0.688, 0.88, segs=18, rot_euler=(math.pi * 0.5, 0.0, 0.0))

    # 20 Individual beveled oak barrel staves (authentic cooperage seams!)
    n_staves = 20
    for k in range(n_staves):
        ang = k * (2.0 * math.pi / n_staves)
        r_mid = 0.74
        cx, cy = r_mid * math.cos(ang), r_mid * math.sin(ang)
        append_box(bm_wood, 0.075, 0.21, 0.98, cx, cy, 0.66, bw=0.012,
                   rot_euler=(0.0, -0.10 * math.cos(ang), ang), segs=2)

    # Two riveted wrought-brass barrel hoops
    for hz, hr in [(0.40, 0.775), (0.86, 0.815)]:
        append_cyl(bm_brass, hr, hr + 0.012, 0.085, 0.0, 0.0, hz, segs=36, cap_ends=False)
        for r_i in range(12):
            ang = r_i * (2.0 * math.pi / 12.0)
            append_displaced_sphere(bm_iron, ((hr + 0.015) * math.cos(ang), (hr + 0.015) * math.sin(ang), hz),
                                    0.020, subdiv=1, noise_amp=0.0)

    # Rich clumpy displaced loam mound inside the oak barrel
    append_displaced_sphere(bm_soil, (0.0, 0.0, 1.02), 0.72, subdiv=3,
                            scale=(1.0, 1.0, 0.26), noise_amp=0.18, noise_freq=3.6, seed_off=(2.3, 1.1, 0.5))

    return [
        finalize_bm("scale_planter_wood", bm_wood, mat_wood, auto_angle=35.0),
        finalize_bm("scale_brass", bm_brass, mat_brass, auto_angle=32.0),
        finalize_bm("scale_iron", bm_iron, mat_iron, auto_angle=32.0),
        finalize_bm("scale_soil", bm_soil, mat_soil, auto_angle=55.0),
        finalize_bm("scale_dial_face", bm_dial, mat_dial, auto_angle=35.0),
        finalize_bm("scale_needle", bm_needle, mat_needle, auto_angle=35.0),
    ]


def main():
    clear_scene()

    mat_meadow = make_mat("Meadow", (0.25, 0.44, 0.14), roughness=0.88, glass_fresnel=3.2)
    mat_bark = make_mat("OakBark", (0.42, 0.29, 0.19), roughness=0.88, glass_fresnel=2.7)
    mat_leaf_sun = make_mat("OakLeafSun", (0.42, 0.68, 0.17), roughness=0.44, glass_fresnel=2.0)
    mat_leaf_mid = make_mat("OakLeafMid", (0.24, 0.50, 0.14), roughness=0.50, glass_fresnel=2.0)
    mat_leaf_deep = make_mat("OakLeafDeep", (0.13, 0.32, 0.10), roughness=0.58, glass_fresnel=2.0)
    mat_bg_sun = make_mat("ForestBgSun", (0.22, 0.46, 0.17), roughness=0.62, glass_fresnel=2.0)
    mat_bg_deep = make_mat("ForestBgDeep", (0.13, 0.30, 0.14), roughness=0.70, glass_fresnel=2.0)
    mat_rock = make_mat("MossRock", (0.45, 0.46, 0.42), roughness=0.84, glass_fresnel=3.2)
    mat_moss_cap = make_mat("RockMoss", (0.26, 0.52, 0.14), roughness=0.90, glass_fresnel=3.2)
    mat_fern = make_mat("ForestFern", (0.22, 0.54, 0.14), roughness=0.52, glass_fresnel=2.0)
    mat_grass = make_mat("GrassTuft", (0.32, 0.56, 0.16), roughness=0.56, glass_fresnel=2.0)
    mat_fallen = make_mat("FallenLeaf", (0.64, 0.36, 0.12), roughness=0.66, glass_fresnel=2.0)
    mat_flower = make_mat("Wildflower", (0.98, 0.94, 0.72), roughness=0.48, emissive=(0.98, 0.90, 0.55), emissive_strength=0.14)
    mat_acorn_shell = make_mat("AcornShell", (0.58, 0.32, 0.11), roughness=0.26, glass_fresnel=2.7)
    mat_acorn_cap = make_mat("AcornCap", (0.36, 0.25, 0.15), roughness=0.86, glass_fresnel=3.2)
    mat_wood = make_mat("PlanterWood", (0.48, 0.30, 0.15), roughness=0.72, glass_fresnel=2.7)
    mat_brass = make_mat("VintageBrass", (0.86, 0.68, 0.28), roughness=0.24, metallic=0.88)
    mat_iron = make_mat("CastIron", (0.22, 0.24, 0.26), roughness=0.52, metallic=0.72)
    mat_soil = make_mat("RichSoil", (0.22, 0.14, 0.08), roughness=0.94, glass_fresnel=3.2)
    mat_dial = make_mat("DialFace", (0.96, 0.94, 0.87), roughness=0.35)
    mat_needle = make_mat("DialNeedle", (0.88, 0.16, 0.12), roughness=0.28)

    objs = []
    objs.append(build_terrain_mesh("clearing_terrain", mat_meadow))
    objs.extend(build_hero_oak(mat_bark, mat_leaf_sun, mat_leaf_mid, mat_leaf_deep))
    objs.extend(build_background_forest(mat_bark, mat_bg_sun, mat_bg_deep))
    objs.extend(build_clearing_undergrowth(mat_rock, mat_moss_cap, mat_fern, mat_grass, mat_fallen, mat_flower))
    objs.extend(build_hero_acorn(mat_acorn_shell, mat_acorn_cap, mat_leaf_sun))
    objs.extend(build_van_helmont_scale(mat_wood, mat_brass, mat_iron, mat_soil, mat_dial, mat_needle))

    export_bmesh(objs, OUT_BMESH, axis_mode="z_to_y")
    print(f"Exported {len(objs)} HIGH-DETAIL parts -> {OUT_BMESH}")


if __name__ == "__main__":
    main()
