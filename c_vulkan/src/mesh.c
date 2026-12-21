#include "mesh.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

void mesh_init(MeshData *m) {
    memset(m, 0, sizeof(*m));
}

void mesh_free(MeshData *m) {
    free(m->verts);
    free(m->indices);
    memset(m, 0, sizeof(*m));
}

static uint32_t add_vert(MeshData *m, Vec3 p, Vec3 n) {
    if (m->vert_count >= m->vert_cap) {
        m->vert_cap = m->vert_cap ? m->vert_cap * 2 : 256;
        m->verts = (Vertex *)realloc(m->verts, m->vert_cap * sizeof(Vertex));
    }
    n = v3_norm(n);
    m->verts[m->vert_count] = (Vertex){p.x, p.y, p.z, n.x, n.y, n.z};
    return m->vert_count++;
}

static void add_tri(MeshData *m, uint32_t a, uint32_t b, uint32_t c) {
    if (m->index_count + 3 > m->index_cap) {
        m->index_cap = m->index_cap ? m->index_cap * 2 : 512;
        if (m->index_cap < m->index_count + 3) m->index_cap = m->index_count + 3;
        m->indices = (uint32_t *)realloc(m->indices, m->index_cap * sizeof(uint32_t));
    }
    m->indices[m->index_count++] = a;
    m->indices[m->index_count++] = b;
    m->indices[m->index_count++] = c;
}

void mesh_gen_sphere(MeshData *m, float radius, int segs_u, int segs_v) {
    mesh_init(m);
    for (int j = 0; j <= segs_v; j++) {
        float v = (float)j / segs_v;
        float phi = v * PI_F;
        for (int i = 0; i <= segs_u; i++) {
            float u = (float)i / segs_u;
            float theta = u * 2.0f * PI_F;
            Vec3 n = v3(sinf(phi) * cosf(theta), cosf(phi), sinf(phi) * sinf(theta));
            add_vert(m, v3_scale(n, radius), n);
        }
    }
    int stride = segs_u + 1;
    for (int j = 0; j < segs_v; j++) {
        for (int i = 0; i < segs_u; i++) {
            uint32_t a = (uint32_t)(j * stride + i);
            uint32_t b = a + 1;
            uint32_t c = (uint32_t)((j + 1) * stride + i);
            uint32_t d = c + 1;
            add_tri(m, a, c, b);
            add_tri(m, b, c, d);
        }
    }
}

void mesh_gen_cylinder(MeshData *m, float r_top, float r_bot, float height, int radial_segs, int open_ended, float theta_start, float theta_len) {
    mesh_init(m);
    float half_h = height * 0.5f;
    float slope = (r_bot - r_top) / height;

    for (int i = 0; i <= radial_segs; i++) {
        float u = (float)i / radial_segs;
        float th = theta_start + u * theta_len;
        float s = sinf(th), c = cosf(th);
        Vec3 n = v3_norm(v3(s, slope, c));
        add_vert(m, v3(r_top * s,  half_h, r_top * c), n);
        add_vert(m, v3(r_bot * s, -half_h, r_bot * c), n);
    }
    for (int i = 0; i < radial_segs; i++) {
        uint32_t a = (uint32_t)(i * 2);
        uint32_t b = a + 1;
        uint32_t c = a + 2;
        uint32_t d = a + 3;
        add_tri(m, a, b, c);
        add_tri(m, c, b, d);
    }

    if (!open_ended) {
        // Top cap
        uint32_t tc = add_vert(m, v3(0, half_h, 0), v3(0, 1, 0));
        uint32_t base_top = m->vert_count;
        for (int i = 0; i <= radial_segs; i++) {
            float th = theta_start + ((float)i / radial_segs) * theta_len;
            add_vert(m, v3(r_top * sinf(th), half_h, r_top * cosf(th)), v3(0, 1, 0));
        }
        for (int i = 0; i < radial_segs; i++) add_tri(m, tc, base_top + i, base_top + i + 1);

        // Bottom cap
        uint32_t bc = add_vert(m, v3(0, -half_h, 0), v3(0, -1, 0));
        uint32_t base_bot = m->vert_count;
        for (int i = 0; i <= radial_segs; i++) {
            float th = theta_start + ((float)i / radial_segs) * theta_len;
            add_vert(m, v3(r_bot * sinf(th), -half_h, r_bot * cosf(th)), v3(0, -1, 0));
        }
        for (int i = 0; i < radial_segs; i++) add_tri(m, bc, base_bot + i + 1, base_bot + i);
    }
}

void mesh_gen_torus(MeshData *m, float major_r, float minor_r, int segs_u, int segs_v) {
    mesh_init(m);
    for (int i = 0; i <= segs_u; i++) {
        float u = ((float)i / segs_u) * 2.0f * PI_F;
        float cu = cosf(u), su = sinf(u);
        for (int j = 0; j <= segs_v; j++) {
            float v = ((float)j / segs_v) * 2.0f * PI_F;
            float cv = cosf(v), sv = sinf(v);
            float r = major_r + minor_r * cv;
            Vec3 p = v3(r * cu, r * su, minor_r * sv);
            Vec3 n = v3(cv * cu, cv * su, sv);
            add_vert(m, p, n);
        }
    }
    int stride = segs_v + 1;
    for (int i = 0; i < segs_u; i++) {
        for (int j = 0; j < segs_v; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = (uint32_t)((i + 1) * stride + j);
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, b, c);
            add_tri(m, c, b, d);
        }
    }
}

void mesh_gen_box(MeshData *m, float sx, float sy, float sz) {
    mesh_init(m);
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    const Vec3 faces[6][5] = {
        { v3( 0, 0, 1), v3(-hx,-hy, hz), v3( hx,-hy, hz), v3( hx, hy, hz), v3(-hx, hy, hz) },
        { v3( 0, 0,-1), v3( hx,-hy,-hz), v3(-hx,-hy,-hz), v3(-hx, hy,-hz), v3( hx, hy,-hz) },
        { v3( 1, 0, 0), v3( hx,-hy, hz), v3( hx,-hy,-hz), v3( hx, hy,-hz), v3( hx, hy, hz) },
        { v3(-1, 0, 0), v3(-hx,-hy,-hz), v3(-hx,-hy, hz), v3(-hx, hy, hz), v3(-hx, hy,-hz) },
        { v3( 0, 1, 0), v3(-hx, hy, hz), v3( hx, hy, hz), v3( hx, hy,-hz), v3(-hx, hy,-hz) },
        { v3( 0,-1, 0), v3(-hx,-hy,-hz), v3( hx,-hy,-hz), v3( hx,-hy, hz), v3(-hx,-hy, hz) },
    };
    for (int f = 0; f < 6; f++) {
        uint32_t b = add_vert(m, faces[f][1], faces[f][0]);
        add_vert(m, faces[f][2], faces[f][0]);
        add_vert(m, faces[f][3], faces[f][0]);
        add_vert(m, faces[f][4], faces[f][0]);
        add_tri(m, b, b + 1, b + 2);
        add_tri(m, b, b + 2, b + 3);
    }
}

void mesh_gen_cone(MeshData *m, float radius, float height, int segs) {
    mesh_gen_cylinder(m, 0.001f, radius, height, segs, 0, 0.0f, 2.0f * PI_F);
}

void mesh_gen_lathe(MeshData *m, const float *radii, const float *ys, int profile_count, int radial_segs) {
    mesh_init(m);
    for (int j = 0; j < profile_count; j++) {
        int jp = j > 0 ? j - 1 : 0;
        int jn = j + 1 < profile_count ? j + 1 : profile_count - 1;
        float dr = radii[jn] - radii[jp];
        float dy = ys[jn] - ys[jp];
        float nr = dy;
        float ny = -dr;
        float nl = sqrtf(nr * nr + ny * ny);
        if (nl > 1e-6f) { nr /= nl; ny /= nl; } else { nr = 1.0f; ny = 0.0f; }

        for (int i = 0; i <= radial_segs; i++) {
            float th = ((float)i / radial_segs) * 2.0f * PI_F;
            float s = sinf(th), c = cosf(th);
            add_vert(m, v3(radii[j] * s, ys[j], radii[j] * c), v3(nr * s, ny, nr * c));
        }
    }
    int stride = radial_segs + 1;
    for (int j = 0; j < profile_count - 1; j++) {
        for (int i = 0; i < radial_segs; i++) {
            uint32_t a = (uint32_t)(j * stride + i);
            uint32_t b = a + 1;
            uint32_t c = (uint32_t)((j + 1) * stride + i);
            uint32_t d = c + 1;
            add_tri(m, a, b, c);
            add_tri(m, b, d, c);
        }
    }
}

void mesh_gen_tube_spline(MeshData *m, const Vec3 *ctrl_pts, int ctrl_count, int tubular_segs, float radius, int radial_segs, int closed) {
    mesh_init(m);
    Vec3 prev_n = v3(0, 0, 1);

    for (int i = 0; i <= tubular_segs; i++) {
        float u = (float)i / tubular_segs;
        Vec3 p = catmull_rom_eval(ctrl_pts, ctrl_count, u, closed);
        float u_next = closed ? u + 0.002f : clampf(u + 0.002f, 0.0f, 1.0f);
        float u_prev = closed ? u - 0.002f : clampf(u - 0.002f, 0.0f, 1.0f);
        Vec3 tangent = v3_norm(v3_sub(catmull_rom_eval(ctrl_pts, ctrl_count, u_next, closed),
                                      catmull_rom_eval(ctrl_pts, ctrl_count, u_prev, closed)));

        // Parallel-transport frame so tubes never twist or pinch!
        Vec3 n = v3_sub(prev_n, v3_scale(tangent, v3_dot(prev_n, tangent)));
        if (v3_len(n) < 1e-4f) {
            Vec3 helper = fabsf(tangent.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0);
            n = v3_norm(v3_cross(tangent, helper));
        } else {
            n = v3_norm(n);
        }
        prev_n = n;
        Vec3 b = v3_norm(v3_cross(tangent, n));

        for (int j = 0; j <= radial_segs; j++) {
            float ang = ((float)j / radial_segs) * 2.0f * PI_F;
            Vec3 radial = v3_add(v3_scale(n, cosf(ang)), v3_scale(b, sinf(ang)));
            add_vert(m, v3_add(p, v3_scale(radial, radius)), radial);
        }
    }

    int stride = radial_segs + 1;
    for (int i = 0; i < tubular_segs; i++) {
        for (int j = 0; j < radial_segs; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = (uint32_t)((i + 1) * stride + j);
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, b, c);
            add_tri(m, c, b, d);
        }
    }
}

void mesh_gen_plane(MeshData *m, float width, float depth) {
    mesh_init(m);
    float hw = width * 0.5f, hd = depth * 0.5f;
    uint32_t b = add_vert(m, v3(-hw, 0, -hd), v3(0, 1, 0));
    add_vert(m, v3( hw, 0, -hd), v3(0, 1, 0));
    add_vert(m, v3( hw, 0,  hd), v3(0, 1, 0));
    add_vert(m, v3(-hw, 0,  hd), v3(0, 1, 0));
    add_tri(m, b, b + 2, b + 1);
    add_tri(m, b, b + 3, b + 2);
}
