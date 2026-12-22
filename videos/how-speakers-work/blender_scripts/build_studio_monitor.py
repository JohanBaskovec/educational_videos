"""
Build ultra-detailed 2-Way Studio Monitor & Bass-Reflex Enclosure in Blender 4.0.
Outputs:
  - videos/how-speakers-work/blender_models/studio_monitor.blend
  - videos/how-speakers-work/assets/studio_monitor.bmesh
Includes:
  - Beveled matte-dark walnut/MDF studio cabinet (closed & cutaway side wall)
  - Front acoustic baffle with recessed waveguide for silk-dome tweeter + woofer cutout
  - 1-inch silk-dome tweeter (flange, waveguide, dome, rear magnet)
  - Internal Bass-Reflex flared Helmholtz port tube
  - Internal acoustic damping wool pad
  - Crossover PCB with copper air-core inductor coil, film capacitors & ceramic resistors
"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_export_utils import (
    assign_mat,
    clear_scene,
    create_lathe_object,
    export_bmesh,
    make_mat,
    set_smooth_weighted,
)

BASE_DIR = Path("/home/antigravity/JohanBaskovec/educational_videos/videos/how-speakers-work")
BLEND_OUT = BASE_DIR / "blender_models" / "studio_monitor.blend"
BMESH_OUT = BASE_DIR / "assets" / "studio_monitor.bmesh"


def make_beveled_box(name, size_xyz, loc=(0, 0, 0), bevel_w=0.04, segs=3, mat=None):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector(size_xyz), verts=bm.verts)
    if bevel_w > 0:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel_w, segments=segs,
                        affect='EDGES', clamp_overlap=True)
    bmesh.ops.translate(bm, vec=Vector(loc), verts=bm.verts)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if mat:
        assign_mat(obj, mat)
    set_smooth_weighted(obj, 38.0)
    return obj


def build_cabinet_shell(name, mat, cutaway=False):
    """Hollow studio monitor cabinet built from thick beveled wall panels (front at +Y)."""
    W, D, H = 2.1, 2.3, 3.4
    t = 0.14  # wall thickness
    bm = bmesh.new()

    def add_panel(sx, sy, sz, cx, cy, cz):
        ret = bmesh.ops.create_cube(bm, size=1.0)
        vs = ret["verts"]
        bmesh.ops.scale(bm, vec=Vector((sx, sy, sz)), verts=vs)
        edges = list({e for v in vs for e in v.link_edges})
        bmesh.ops.bevel(bm, geom=edges, offset=0.025, segments=2, affect='EDGES', clamp_overlap=True)
        # re-collect connected verts? Just translate all newly added via offset
        # Easier: create in sub-bmesh and copy
        pass

    bm.free()

    # Build cleanly by joining temporary panel bmeshes
    bm = bmesh.new()

    def append_box(sx, sy, sz, cx, cy, cz, bw=0.03):
        sub = bmesh.new()
        bmesh.ops.create_cube(sub, size=1.0)
        bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
        if bw > 0:
            bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=2, affect='EDGES', clamp_overlap=True)
        bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
        me = bpy.data.meshes.new("_tmp")
        sub.to_mesh(me)
        sub.free()
        bm.from_mesh(me)
        bpy.data.meshes.remove(me)

    # Top, bottom, back, left wall
    append_box(W, D, t, 0, 0, H * 0.5 - t * 0.5)
    append_box(W, D, t, 0, 0, -H * 0.5 + t * 0.5)
    append_box(W, t, H - 2 * t, 0, -D * 0.5 + t * 0.5, 0)
    append_box(t, D - t, H - 2 * t, -W * 0.5 + t * 0.5, t * 0.5, 0)
    if not cutaway:
        append_box(t, D - t, H - 2 * t, W * 0.5 - t * 0.5, t * 0.5, 0)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, 38.0)
    return obj


def build_front_baffle(name, mat):
    """Matte obsidian front baffle with recessed frame (located at y = +1.08)."""
    obj = make_beveled_box(name, (1.96, 0.14, 3.24), loc=(0, 1.08, 0), bevel_w=0.04, segs=3, mat=mat)
    return obj


def build_tweeter_assembly(mat_flange, mat_dome, mat_magnet):
    """1-inch Silk Dome Tweeter + sculpted acoustic waveguide (facing +Y)."""
    # Waveguide flange (lathe around Z, then rotated -90° around X so +Z -> +Y)
    wg_prof = [
        (0.24, 0.02), (0.34, 0.04), (0.48, 0.10), (0.58, 0.14),
        (0.62, 0.14), (0.62, 0.00), (0.24, 0.00)
    ]
    wg = create_lathe_object("tweeter_waveguide", wg_prof, segs=48, mat=mat_flange)
    wg.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    wg.location = (0.0, 1.09, 0.92)

    # Silk dome
    dome_prof = []
    for i in range(17):
        u = i / 16.0
        ang = u * 0.5 * math.pi
        dome_prof.append((0.005 + 0.235 * math.sin(ang), 0.03 + 0.11 * math.cos(ang)))
    for i in range(16, -1, -1):
        u = i / 16.0
        ang = u * 0.5 * math.pi
        dome_prof.append((0.005 + 0.22 * math.sin(ang), 0.015 + 0.10 * math.cos(ang)))
    dome = create_lathe_object("tweeter_dome", dome_prof, segs=44, mat=mat_dome)
    dome.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    dome.location = (0.0, 1.09, 0.92)

    # Compact neodymium tweeter magnet
    mag_prof = [(0.04, -0.26), (0.34, -0.26), (0.36, -0.22), (0.36, -0.02), (0.04, -0.02)]
    mag = create_lathe_object("tweeter_magnet", mag_prof, segs=40, mat=mat_magnet)
    mag.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    mag.location = (0.0, 1.09, 0.92)
    return [wg, dome, mag]


def build_bass_reflex_port(mat_port):
    """Flared Helmholtz Bass-Reflex port tube extending inside the cabinet from front bottom (+Y)."""
    prof_outer = []
    prof_inner = []
    n = 28
    for i in range(n + 1):
        u = i / float(n)  # 0=inner mouth, 1=front mouth
        z = -1.25 + u * 1.32
        # Exponential flare at both ends to prevent chuffing turbulence!
        flare = 0.0
        if u < 0.18:
            flare = 0.10 * ((0.18 - u) / 0.18) ** 2
        elif u > 0.80:
            flare = 0.14 * ((u - 0.80) / 0.20) ** 2
        r_in = 0.22 + flare
        prof_inner.append((r_in, z))
        prof_outer.append((r_in + 0.032, z))
    prof = prof_inner + list(reversed(prof_outer))
    port = create_lathe_object("bass_reflex_port", prof, segs=48, mat=mat_port)
    port.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    port.location = (0.0, 1.08, -1.18)
    return port


def build_crossover_pcb(mat_pcb, mat_copper, mat_cap, mat_res):
    """Internal 2-way Crossover network PCB mounted on the rear wall inside cabinet."""
    objs = []
    pcb = make_beveled_box("crossover_pcb", (1.20, 0.06, 0.82), loc=(0.0, -0.92, -0.25), bevel_w=0.012, segs=2, mat=mat_pcb)
    objs.append(pcb)

    # Air-core copper inductor coil (low-pass -> woofer)
    coil_prof = [(0.12, 0.0), (0.28, 0.0), (0.29, 0.03), (0.29, 0.19), (0.28, 0.22), (0.12, 0.22)]
    coil = create_lathe_object("crossover_inductor", coil_prof, segs=44, mat=mat_copper)
    coil.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    coil.location = (-0.28, -0.89, -0.22)
    objs.append(coil)

    # Yellow film capacitor (high-pass -> tweeter)
    cap = create_lathe_object(
        "crossover_capacitor",
        [(0.01, -0.20), (0.11, -0.20), (0.12, -0.18), (0.12, 0.18), (0.11, 0.20), (0.01, 0.20)],
        segs=32, mat=mat_cap
    )
    cap.rotation_euler = (0.0, math.pi * 0.5, 0.0)
    cap.location = (0.26, -0.78, -0.10)
    objs.append(cap)

    # Ceramic power resistor
    res = make_beveled_box("crossover_resistor", (0.36, 0.11, 0.11), loc=(0.26, -0.82, -0.44), bevel_w=0.015, segs=2, mat=mat_res)
    objs.append(res)
    return objs


def build_all():
    clear_scene()

    mat_wood = make_mat("WalnutCabinet", (0.34, 0.20, 0.11), roughness=0.42, metallic=0.05)
    mat_baffle = make_mat("MatteBaffle", (0.10, 0.11, 0.13), roughness=0.52, metallic=0.12)
    mat_wg = make_mat("WaveguideAlu", (0.20, 0.22, 0.26), roughness=0.30, metallic=0.75)
    mat_silk = make_mat("SilkDome", (0.08, 0.09, 0.11), roughness=0.28, metallic=0.18)
    mat_mag = make_mat("NeoMagnet", (0.58, 0.62, 0.68), roughness=0.25, metallic=0.92)
    mat_port = make_mat("PortPolymer", (0.12, 0.13, 0.16), roughness=0.38, metallic=0.15)
    mat_wool = make_mat("AcousticWool", (0.86, 0.82, 0.72), roughness=0.92, metallic=0.0)
    mat_pcb = make_mat("CrossoverPCB", (0.08, 0.36, 0.20), roughness=0.40, metallic=0.15)
    mat_copper = make_mat("InductorCopper", (0.94, 0.45, 0.16), roughness=0.22, metallic=0.95)
    mat_cap = make_mat("FilmCapYellow", (0.94, 0.76, 0.14), roughness=0.32, metallic=0.10)
    mat_res = make_mat("CeramicResistor", (0.88, 0.88, 0.86), roughness=0.55, metallic=0.05)

    objs = []
    objs.append(build_cabinet_shell("cabinet_full", mat_wood, cutaway=False))
    objs.append(build_cabinet_shell("cabinet_cut", mat_wood, cutaway=True))
    objs.append(build_front_baffle("front_baffle", mat_baffle))
    objs.extend(build_tweeter_assembly(mat_wg, mat_silk, mat_mag))
    objs.append(build_bass_reflex_port(mat_port))
    objs.extend(build_crossover_pcb(mat_pcb, mat_copper, mat_cap, mat_res))

    # Acoustic damping wool blocks inside sealed enclosure
    wool_back = make_beveled_box("acoustic_wool", (1.65, 0.55, 2.75), loc=(0.0, -0.68, 0.10), bevel_w=0.16, segs=3, mat=mat_wool)
    objs.append(wool_back)

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
