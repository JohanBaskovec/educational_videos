#ifndef MESH_H
#define MESH_H

#include <stdint.h>
#include "math3d.h"

typedef struct {
    float px, py, pz;
    float nx, ny, nz;
} Vertex;

typedef struct {
    Vertex *verts;
    uint32_t *indices;
    uint32_t vert_count;
    uint32_t index_count;
    uint32_t vert_cap;
    uint32_t index_cap;
} MeshData;

void mesh_init(MeshData *m);
void mesh_free(MeshData *m);

void mesh_gen_sphere(MeshData *m, float radius, int segs_u, int segs_v);
void mesh_gen_cylinder(MeshData *m, float r_top, float r_bot, float height, int radial_segs, int open_ended, float theta_start, float theta_len);
void mesh_gen_torus(MeshData *m, float major_r, float minor_r, int segs_u, int segs_v);
void mesh_gen_box(MeshData *m, float sx, float sy, float sz);
void mesh_gen_beveled_box(MeshData *m, float sx, float sy, float sz, float bevel);
void mesh_gen_cone(MeshData *m, float radius, float height, int segs);
void mesh_gen_lathe(MeshData *m, const float *radii, const float *ys, int profile_count, int radial_segs);
void mesh_gen_tube_spline(MeshData *m, const Vec3 *ctrl_pts, int ctrl_count, int tubular_segs, float radius, int radial_segs, int closed);
void mesh_gen_plane(MeshData *m, float width, float depth);

// High-craft procedural 3D models
void mesh_gen_storm_cloud(MeshData *m);
void mesh_gen_lightning_tree(MeshData *m, int variant);
void mesh_gen_spiral_shell(MeshData *m, float turns, int segs_u, int segs_v);
void mesh_gen_curved_arc_box(MeshData *m, float r_inner, float r_outer, float depth, float ang_start, float ang_end, int segs);
void mesh_gen_tapered_blade(MeshData *m, float length, float root_w, float tip_w, float thick);
void mesh_gen_gable_roof(MeshData *m, float width, float depth, float height);
void mesh_gen_bird_body(MeshData *m);
void mesh_gen_bird_wing(MeshData *m);
void mesh_gen_bird_beak(MeshData *m);
void mesh_gen_bird_chest(MeshData *m);

#endif // MESH_H
