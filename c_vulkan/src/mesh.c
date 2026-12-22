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
            if (j > 0) add_tri(m, a, b, c);
            if (j < segs_v - 1) add_tri(m, b, d, c);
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
            add_tri(m, a, c, b);
            add_tri(m, c, d, b);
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

// ---------------------------------------------------------------------------
// High-Craft Procedural 3D Models
// ---------------------------------------------------------------------------

void mesh_gen_beveled_box(MeshData *m, float sx, float sy, float sz, float bevel) {
    mesh_init(m);
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    float max_b = fminf(hx, fminf(hy, hz)) * 0.45f;
    float r = clampf(bevel, 0.002f, max_b);
    float ix = hx - r, iy = hy - r, iz = hz - r;

    // Sample points concentrated at bevel edges for silky fillets with low polycount
    const float samples[9] = { -1.0f, -0.96f, -0.88f, -0.76f, 0.0f, 0.76f, 0.88f, 0.96f, 1.0f };
    const int N = 9;

    const Vec3 axes[6][3] = {
        { v3( 0,  0,  1), v3( 1, 0, 0), v3(0, 1, 0) }, // +Z
        { v3( 0,  0, -1), v3(-1, 0, 0), v3(0, 1, 0) }, // -Z
        { v3( 1,  0,  0), v3( 0, 0,-1), v3(0, 1, 0) }, // +X
        { v3(-1,  0,  0), v3( 0, 0, 1), v3(0, 1, 0) }, // -X
        { v3( 0,  1,  0), v3( 1, 0, 0), v3(0, 0,-1) }, // +Y
        { v3( 0, -1,  0), v3( 1, 0, 0), v3(0, 0, 1) }, // -Y
    };

    for (int f = 0; f < 6; f++) {
        uint32_t base = m->vert_count;
        Vec3 fn = axes[f][0], fu = axes[f][1], fv = axes[f][2];
        for (int j = 0; j < N; j++) {
            for (int i = 0; i < N; i++) {
                Vec3 q = v3_add(fn, v3_add(v3_scale(fu, samples[i]), v3_scale(fv, samples[j])));
                q = v3(q.x * hx, q.y * hy, q.z * hz);
                Vec3 c = v3(clampf(q.x, -ix, ix), clampf(q.y, -iy, iy), clampf(q.z, -iz, iz));
                Vec3 d = v3_sub(q, c);
                float dl = v3_len(d);
                Vec3 n = dl > 1e-6f ? v3_scale(d, 1.0f / dl) : fn;
                Vec3 p = v3_add(c, v3_scale(n, r));
                add_vert(m, p, n);
            }
        }
        for (int j = 0; j < N - 1; j++) {
            for (int i = 0; i < N - 1; i++) {
                uint32_t a = base + (uint32_t)(j * N + i);
                uint32_t b = a + 1;
                uint32_t c = a + (uint32_t)N;
                uint32_t d = c + 1;
                add_tri(m, a, b, d);
                add_tri(m, a, d, c);
            }
        }
    }
}

// Smooth deterministic 3D value noise for Marching-Tetrahedra storm cloud
static float cloud_hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)(x * 374761393 + y * 668265263 + z * 2147483647);
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= (h >> 16);
    return (float)(h & 0xFFFFu) / 65535.0f;
}

static float cloud_noise3(Vec3 p) {
    int ix = (int)floorf(p.x), iy = (int)floorf(p.y), iz = (int)floorf(p.z);
    float fx = p.x - (float)ix, fy = p.y - (float)iy, fz = p.z - (float)iz;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    fz = fz * fz * (3.0f - 2.0f * fz);
    float c000 = cloud_hash3(ix,     iy,     iz    );
    float c100 = cloud_hash3(ix + 1, iy,     iz    );
    float c010 = cloud_hash3(ix,     iy + 1, iz    );
    float c110 = cloud_hash3(ix + 1, iy + 1, iz    );
    float c001 = cloud_hash3(ix,     iy,     iz + 1);
    float c101 = cloud_hash3(ix + 1, iy,     iz + 1);
    float c011 = cloud_hash3(ix,     iy + 1, iz + 1);
    float c111 = cloud_hash3(ix + 1, iy + 1, iz + 1);
    float x00 = lerpf(c000, c100, fx), x10 = lerpf(c010, c110, fx);
    float x01 = lerpf(c001, c101, fx), x11 = lerpf(c011, c111, fx);
    return lerpf(lerpf(x00, x10, fy), lerpf(x01, x11, fy), fz);
}

static float smin_f(float a, float b, float k) {
    float h = clampf(0.5f + 0.5f * (b - a) / k, 0.0f, 1.0f);
    return lerpf(b, a, h) - k * h * (1.0f - h);
}

static float smax_f(float a, float b, float k) {
    return -smin_f(-a, -b, k);
}

static float cloud_field(Vec3 p) {
    // 16 distinct smooth-unioned cumulonimbus puffs (flat brooding storm base + dramatic sculpted domes!)
    static const struct { float x, y, z, r; } lobes[16] = {
        // Broad dark anvil underside shelf
        {-2.15f, -0.04f,  0.00f, 0.56f}, {-1.38f, -0.08f,  0.18f, 0.68f},
        {-0.52f, -0.10f, -0.12f, 0.74f}, { 0.38f, -0.10f,  0.16f, 0.74f},
        { 1.28f, -0.07f, -0.10f, 0.68f}, { 2.08f, -0.02f,  0.04f, 0.54f},
        // Sculpted mid-tier cumulus billows
        {-1.58f,  0.34f, -0.16f, 0.60f}, {-0.88f,  0.48f,  0.22f, 0.72f},
        { 0.05f,  0.46f, -0.18f, 0.76f}, { 0.92f,  0.46f,  0.20f, 0.70f},
        { 1.62f,  0.32f, -0.14f, 0.58f},
        // Iconic towering cumulonimbus cauliflower crown
        {-1.08f,  0.86f,  0.02f, 0.52f}, {-0.32f,  1.08f,  0.10f, 0.68f},
        { 0.42f,  1.00f, -0.06f, 0.64f}, { 1.08f,  0.76f,  0.06f, 0.50f},
        { 0.02f,  1.42f,  0.02f, 0.46f},
    };
    float d = 1e6f;
    for (int i = 0; i < 16; i++) {
        float dx = p.x - lobes[i].x;
        float dy = (p.y - lobes[i].y) * 1.06f;
        float dz = (p.z - lobes[i].z) * 1.18f;
        float sd = sqrtf(dx * dx + dy * dy + dz * dz) - lobes[i].r;
        d = smin_f(d, sd, 0.24f);
    }
    // Crisp flat condensation-level storm base cut smoothly from below
    d = smax_f(d, -0.34f - p.y, 0.16f);
    // Subtle multi-octave 3D fBm cauliflower micro-puffs
    float n1 = cloud_noise3(v3_scale(p, 2.25f)) - 0.5f;
    float n2 = cloud_noise3(v3_scale(p, 4.60f)) - 0.5f;
    d -= (n1 * 0.14f + n2 * 0.065f);
    return -d; // positive inside, 0 on isosurface
}

static Vec3 cloud_grad_norm(Vec3 p) {
    const float e = 0.045f;
    float gx = cloud_field(v3(p.x + e, p.y, p.z)) - cloud_field(v3(p.x - e, p.y, p.z));
    float gy = cloud_field(v3(p.x, p.y + e, p.z)) - cloud_field(v3(p.x, p.y - e, p.z));
    float gz = cloud_field(v3(p.x, p.y, p.z + e)) - cloud_field(v3(p.x, p.y, p.z - e));
    return v3_norm(v3(-gx, -gy, -gz)); // outward normal points from + (inside) to - (outside)
}

static void emit_oriented_tri(MeshData *m, Vec3 p0, Vec3 p1, Vec3 p2) {
    Vec3 n0 = cloud_grad_norm(p0);
    Vec3 n1 = cloud_grad_norm(p1);
    Vec3 n2 = cloud_grad_norm(p2);
    Vec3 fn = v3_cross(v3_sub(p1, p0), v3_sub(p2, p0));
    Vec3 avg_n = v3_add(n0, v3_add(n1, n2));
    uint32_t i0 = add_vert(m, p0, n0);
    uint32_t i1 = add_vert(m, p1, n1);
    uint32_t i2 = add_vert(m, p2, n2);
    if (v3_dot(fn, avg_n) < 0.0f) add_tri(m, i0, i2, i1);
    else                          add_tri(m, i0, i1, i2);
}

static void march_tet(MeshData *m, Vec3 p[4], float v[4]) {
    int inside[4], outside[4];
    int nin = 0, nout = 0;
    for (int i = 0; i < 4; i++) {
        if (v[i] > 0.0f) inside[nin++] = i;
        else             outside[nout++] = i;
    }
    if (nin == 0 || nin == 4) return;

    #define INTERP_V(a, b) v3_lerp(p[(a)], p[(b)], clampf(v[(a)] / (v[(a)] - v[(b)]), 0.0f, 1.0f))
    if (nin == 1) {
        int a = inside[0];
        Vec3 q0 = INTERP_V(a, outside[0]);
        Vec3 q1 = INTERP_V(a, outside[1]);
        Vec3 q2 = INTERP_V(a, outside[2]);
        emit_oriented_tri(m, q0, q1, q2);
    } else if (nin == 3) {
        int a = outside[0];
        Vec3 q0 = INTERP_V(a, inside[0]);
        Vec3 q1 = INTERP_V(a, inside[1]);
        Vec3 q2 = INTERP_V(a, inside[2]);
        emit_oriented_tri(m, q0, q1, q2);
    } else { // nin == 2, nout == 2 -> quad split into 2 tris
        int i0 = inside[0], i1 = inside[1];
        int o0 = outside[0], o1 = outside[1];
        Vec3 q00 = INTERP_V(i0, o0);
        Vec3 q01 = INTERP_V(i0, o1);
        Vec3 q10 = INTERP_V(i1, o0);
        Vec3 q11 = INTERP_V(i1, o1);
        emit_oriented_tri(m, q00, q01, q11);
        emit_oriented_tri(m, q00, q11, q10);
    }
    #undef INTERP_V
}

void mesh_gen_storm_cloud(MeshData *m) {
    mesh_init(m);
    const int NX = 44, NY = 28, NZ = 22;
    const float x0 = -3.1f, x1 = 3.1f;
    const float y0 = -0.65f, y1 = 2.08f;
    const float z0 = -1.35f, z1 = 1.35f;

    float *grid = (float *)malloc((size_t)((NX + 1) * (NY + 1) * (NZ + 1)) * sizeof(float));
    int sy = (NX + 1);
    int sz = (NX + 1) * (NY + 1);

    for (int k = 0; k <= NZ; k++) {
        float pz = lerpf(z0, z1, (float)k / NZ);
        for (int j = 0; j <= NY; j++) {
            float py = lerpf(y0, y1, (float)j / NY);
            for (int i = 0; i <= NX; i++) {
                float px = lerpf(x0, x1, (float)i / NX);
                grid[k * sz + j * sy + i] = cloud_field(v3(px, py, pz));
            }
        }
    }

    // 6-tetrahedra cube decomposition (Kuhn triangulation along diagonal 0-6)
    static const int tets[6][4] = {
        {0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6},
        {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6},
    };
    static const int coff[8][3] = {
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1},
    };

    for (int k = 0; k < NZ; k++) {
        for (int j = 0; j < NY; j++) {
            for (int i = 0; i < NX; i++) {
                Vec3 cp[8];
                float cv[8];
                int has_pos = 0, has_neg = 0;
                for (int c = 0; c < 8; c++) {
                    int xi = i + coff[c][0], yi = j + coff[c][1], zi = k + coff[c][2];
                    float val = grid[zi * sz + yi * sy + xi];
                    cv[c] = val;
                    if (val > 0.0f) has_pos = 1; else has_neg = 1;
                    cp[c] = v3(lerpf(x0, x1, (float)xi / NX),
                               lerpf(y0, y1, (float)yi / NY),
                               lerpf(z0, z1, (float)zi / NZ));
                }
                if (!has_pos || !has_neg) continue;
                for (int t = 0; t < 6; t++) {
                    Vec3 tp[4] = { cp[tets[t][0]], cp[tets[t][1]], cp[tets[t][2]], cp[tets[t][3]] };
                    float tv[4] = { cv[tets[t][0]], cv[tets[t][1]], cv[tets[t][2]], cv[tets[t][3]] };
                    march_tet(m, tp, tv);
                }
            }
        }
    }
    free(grid);
}

static void append_tapered_polyline(MeshData *m, const Vec3 *pts, int count, float r_start, float r_end, int radial_segs) {
    if (count < 2) return;
    Vec3 prev_n = v3(0, 0, 1);
    uint32_t base = m->vert_count;

    for (int i = 0; i < count; i++) {
        float u = (float)i / (float)(count - 1);
        float r = lerpf(r_start, r_end, u);
        Vec3 tang;
        if (i == 0)              tang = v3_norm(v3_sub(pts[1], pts[0]));
        else if (i == count - 1) tang = v3_norm(v3_sub(pts[count - 1], pts[count - 2]));
        else                     tang = v3_norm(v3_add(v3_norm(v3_sub(pts[i], pts[i - 1])),
                                                       v3_norm(v3_sub(pts[i + 1], pts[i]))));
        Vec3 n = v3_sub(prev_n, v3_scale(tang, v3_dot(prev_n, tang)));
        if (v3_len(n) < 1e-4f) {
            Vec3 helper = fabsf(tang.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0);
            n = v3_norm(v3_cross(tang, helper));
        } else {
            n = v3_norm(n);
        }
        prev_n = n;
        Vec3 b = v3_norm(v3_cross(tang, n));

        for (int j = 0; j <= radial_segs; j++) {
            float ang = ((float)j / radial_segs) * 2.0f * PI_F;
            Vec3 rad = v3_add(v3_scale(n, cosf(ang)), v3_scale(b, sinf(ang)));
            add_vert(m, v3_add(pts[i], v3_scale(rad, r)), rad);
        }
    }
    int stride = radial_segs + 1;
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < radial_segs; j++) {
            uint32_t a = base + (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, c, b);
            add_tri(m, c, d, b);
        }
    }
}

void mesh_gen_lightning_tree(MeshData *m, int variant) {
    mesh_init(m);
    if (variant == 0) {
        // Sharp forked lightning strike A (main trunk + 5 jagged sub-branches)
        const Vec3 main_b[13] = {
            {-0.28f,  1.45f, 0.12f}, {-0.05f,  1.12f, 0.22f}, {-0.46f,  0.76f, 0.14f},
            { 0.18f,  0.38f, 0.24f}, {-0.12f,  0.02f, 0.16f}, { 0.34f, -0.34f, 0.20f},
            {-0.06f, -0.68f, 0.12f}, { 0.22f, -1.04f, 0.18f}, {-0.18f, -1.36f, 0.10f},
            { 0.12f, -1.66f, 0.14f}, {-0.04f, -1.92f, 0.08f}, { 0.06f, -2.14f, 0.05f},
            { 0.02f, -2.30f, 0.02f}
        };
        const Vec3 br1[6] = {
            {-0.46f,  0.76f, 0.14f}, {-1.05f,  0.42f, 0.22f}, {-0.92f,  0.04f, 0.16f},
            {-1.52f, -0.32f, 0.18f}, {-1.38f, -0.68f, 0.12f}, {-1.72f, -0.95f, 0.08f}
        };
        const Vec3 br1b[4] = {
            {-0.92f,  0.04f, 0.16f}, {-0.62f, -0.30f, 0.24f}, {-0.85f, -0.62f, 0.18f}, {-0.68f, -0.90f, 0.12f}
        };
        const Vec3 br2[6] = {
            { 0.18f,  0.38f, 0.24f}, { 0.78f,  0.06f, 0.18f}, { 0.62f, -0.32f, 0.24f},
            { 1.24f, -0.70f, 0.16f}, { 1.08f, -1.08f, 0.12f}, { 1.44f, -1.42f, 0.08f}
        };
        const Vec3 br3[5] = {
            { 0.34f, -0.34f, 0.20f}, { 0.82f, -0.68f, 0.26f}, { 0.66f, -1.02f, 0.20f},
            { 0.96f, -1.32f, 0.14f}, { 0.84f, -1.58f, 0.10f}
        };
        const Vec3 br4[4] = {
            {-0.06f, -0.68f, 0.12f}, {-0.58f, -1.02f, 0.18f}, {-0.46f, -1.36f, 0.14f}, {-0.78f, -1.68f, 0.08f}
        };
        append_tapered_polyline(m, main_b, 13, 0.072f, 0.032f, 7);
        append_tapered_polyline(m, br1,     6, 0.038f, 0.009f, 6);
        append_tapered_polyline(m, br1b,    4, 0.022f, 0.007f, 5);
        append_tapered_polyline(m, br2,     6, 0.040f, 0.009f, 6);
        append_tapered_polyline(m, br3,     5, 0.028f, 0.008f, 5);
        append_tapered_polyline(m, br4,     4, 0.026f, 0.008f, 5);
    } else {
        // Sharp forked lightning strike B (slightly shifted flicker variant!)
        const Vec3 main_b[13] = {
            { 0.22f,  1.45f, 0.10f}, { 0.44f,  1.08f, 0.18f}, {-0.12f,  0.70f, 0.22f},
            { 0.32f,  0.34f, 0.16f}, {-0.26f, -0.04f, 0.20f}, { 0.16f, -0.40f, 0.14f},
            {-0.22f, -0.78f, 0.18f}, { 0.28f, -1.12f, 0.12f}, {-0.08f, -1.44f, 0.16f},
            { 0.18f, -1.74f, 0.10f}, {-0.06f, -1.98f, 0.06f}, { 0.08f, -2.18f, 0.04f},
            { 0.02f, -2.30f, 0.02f}
        };
        const Vec3 br1[5] = {
            {-0.12f,  0.70f, 0.22f}, {-0.78f,  0.35f, 0.16f}, {-0.62f, -0.05f, 0.20f},
            {-1.22f, -0.48f, 0.14f}, {-1.10f, -0.86f, 0.10f}
        };
        const Vec3 br2[6] = {
            { 0.32f,  0.34f, 0.16f}, { 0.96f, -0.04f, 0.22f}, { 0.80f, -0.44f, 0.18f},
            { 1.38f, -0.82f, 0.14f}, { 1.20f, -1.16f, 0.10f}, { 1.56f, -1.50f, 0.06f}
        };
        const Vec3 br3[4] = {
            {-0.26f, -0.04f, 0.20f}, {-0.76f, -0.42f, 0.24f}, {-0.58f, -0.82f, 0.18f}, {-0.96f, -1.22f, 0.12f}
        };
        const Vec3 br4[4] = {
            { 0.28f, -1.12f, 0.12f}, { 0.72f, -1.42f, 0.16f}, { 0.58f, -1.72f, 0.12f}, { 0.85f, -1.98f, 0.08f}
        };
        append_tapered_polyline(m, main_b, 13, 0.070f, 0.030f, 7);
        append_tapered_polyline(m, br1,     5, 0.036f, 0.009f, 6);
        append_tapered_polyline(m, br2,     6, 0.038f, 0.009f, 6);
        append_tapered_polyline(m, br3,     4, 0.026f, 0.008f, 5);
        append_tapered_polyline(m, br4,     4, 0.024f, 0.007f, 5);
    }
}

void mesh_gen_spiral_shell(MeshData *m, float turns, int segs_u, int segs_v) {
    mesh_init(m);
    float max_th = turns * 2.0f * PI_F;
    Vec3 prev_n = v3(0, 0, 1);

    for (int i = 0; i <= segs_u; i++) {
        float u = (float)i / (float)segs_u;
        float th = u * max_th;
        float grow = powf(0.14f + 0.86f * u, 1.55f);
        float R = 0.03f + 0.30f * grow;
        float r_tube = 0.016f + 0.165f * grow;
        float z_off = (1.0f - u) * 0.16f; // subtle snail cone apex protruding sideways

        Vec3 p = v3(R * cosf(th), R * sinf(th), z_off);
        float du = 0.005f;
        float th2 = (u + du) * max_th;
        float g2 = powf(0.14f + 0.86f * (u + du), 1.55f);
        float R2 = 0.03f + 0.30f * g2;
        Vec3 p2 = v3(R2 * cosf(th2), R2 * sinf(th2), (1.0f - (u + du)) * 0.16f);
        Vec3 tang = v3_norm(v3_sub(p2, p));

        Vec3 n = v3_sub(prev_n, v3_scale(tang, v3_dot(prev_n, tang)));
        if (v3_len(n) < 1e-4f) n = v3_norm(v3_cross(tang, v3(0, 1, 0)));
        else                   n = v3_norm(n);
        prev_n = n;
        Vec3 b = v3_norm(v3_cross(tang, n));

        for (int j = 0; j <= segs_v; j++) {
            float phi = ((float)j / segs_v) * 2.0f * PI_F;
            // Slight rib ridges along the shell for organic texture!
            float rib = 1.0f + 0.045f * sinf(u * 42.0f);
            Vec3 rad = v3_add(v3_scale(n, cosf(phi)), v3_scale(b, sinf(phi)));
            add_vert(m, v3_add(p, v3_scale(rad, r_tube * rib)), rad);
        }
    }
    int stride = segs_v + 1;
    for (int i = 0; i < segs_u; i++) {
        for (int j = 0; j < segs_v; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, c, b);
            add_tri(m, c, d, b);
        }
    }
}

void mesh_gen_curved_arc_box(MeshData *m, float r_inner, float r_outer, float depth, float ang_start, float ang_end, int segs) {
    mesh_init(m);
    float hz = depth * 0.5f;

    // 1. Outer curved wall
    uint32_t bo = m->vert_count;
    for (int i = 0; i <= segs; i++) {
        float a = lerpf(ang_start, ang_end, (float)i / segs);
        float c = cosf(a), s = sinf(a);
        add_vert(m, v3(r_outer * c, r_outer * s,  hz), v3(c, s, 0));
        add_vert(m, v3(r_outer * c, r_outer * s, -hz), v3(c, s, 0));
    }
    for (int i = 0; i < segs; i++) {
        uint32_t k = bo + (uint32_t)(i * 2);
        add_tri(m, k, k + 1, k + 2);
        add_tri(m, k + 1, k + 3, k + 2);
    }

    // 2. Inner curved wall
    uint32_t bi = m->vert_count;
    for (int i = 0; i <= segs; i++) {
        float a = lerpf(ang_start, ang_end, (float)i / segs);
        float c = cosf(a), s = sinf(a);
        add_vert(m, v3(r_inner * c, r_inner * s,  hz), v3(-c, -s, 0));
        add_vert(m, v3(r_inner * c, r_inner * s, -hz), v3(-c, -s, 0));
    }
    for (int i = 0; i < segs; i++) {
        uint32_t k = bi + (uint32_t)(i * 2);
        add_tri(m, k, k + 2, k + 1);
        add_tri(m, k + 1, k + 2, k + 3);
    }

    // 3. Front (+Z) & Back (-Z) flat arc faces
    for (int side = 0; side < 2; side++) {
        float z = side == 0 ? hz : -hz;
        Vec3 n = v3(0, 0, side == 0 ? 1.0f : -1.0f);
        uint32_t bf = m->vert_count;
        for (int i = 0; i <= segs; i++) {
            float a = lerpf(ang_start, ang_end, (float)i / segs);
            float c = cosf(a), s = sinf(a);
            add_vert(m, v3(r_inner * c, r_inner * s, z), n);
            add_vert(m, v3(r_outer * c, r_outer * s, z), n);
        }
        for (int i = 0; i < segs; i++) {
            uint32_t k = bf + (uint32_t)(i * 2);
            if (side == 0) {
                add_tri(m, k, k + 1, k + 2);
                add_tri(m, k + 1, k + 3, k + 2);
            } else {
                add_tri(m, k, k + 2, k + 1);
                add_tri(m, k + 1, k + 2, k + 3);
            }
        }
    }

    // 4. End caps at ang_start and ang_end
    for (int end = 0; end < 2; end++) {
        float a = end == 0 ? ang_start : ang_end;
        float c = cosf(a), s = sinf(a);
        Vec3 n = end == 0 ? v3(s, -c, 0) : v3(-s, c, 0);
        uint32_t b = add_vert(m, v3(r_inner * c, r_inner * s,  hz), n);
        add_vert(m, v3(r_outer * c, r_outer * s,  hz), n);
        add_vert(m, v3(r_outer * c, r_outer * s, -hz), n);
        add_vert(m, v3(r_inner * c, r_inner * s, -hz), n);
        if (end == 0) {
            add_tri(m, b, b + 2, b + 1);
            add_tri(m, b, b + 3, b + 2);
        } else {
            add_tri(m, b, b + 1, b + 2);
            add_tri(m, b, b + 2, b + 3);
        }
    }
}

void mesh_gen_tapered_blade(MeshData *m, float length, float root_w, float tip_w, float thick) {
    mesh_init(m);
    const int SU = 14, SV = 12;
    for (int i = 0; i <= SU; i++) {
        float u = (float)i / (float)SU;
        float x = u * length;
        // Aerodynamic taper with gentle rounded tip
        float tip_round = (i == SU) ? 0.02f : sqrtf(1.0f - powf(fmaxf(0.0f, (u - 0.82f) / 0.18f), 2.0f));
        float chord = lerpf(root_w, tip_w, powf(u, 0.72f)) * tip_round;
        float th = thick * (1.0f - 0.62f * u) * tip_round;
        float twist = 0.28f * (1.0f - 0.55f * u);
        float ct = cosf(twist), st = sinf(twist);

        for (int j = 0; j <= SV; j++) {
            float phi = ((float)j / SV) * 2.0f * PI_F;
            float ly = cosf(phi) * chord * 0.5f;
            float lz = sinf(phi) * th * 0.5f;
            float ry = ly * ct - lz * st;
            float rz = ly * st + lz * ct;
            float ny = (cosf(phi) / fmaxf(chord, 0.01f));
            float nz = (sinf(phi) / fmaxf(th, 0.01f));
            Vec3 n = v3_norm(v3(0.0f, ny * ct - nz * st, ny * st + nz * ct));
            add_vert(m, v3(x, ry, rz), n);
        }
    }
    int stride = SV + 1;
    for (int i = 0; i < SU; i++) {
        for (int j = 0; j < SV; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, c, b);
            add_tri(m, c, d, b);
        }
    }
}

void mesh_gen_gable_roof(MeshData *m, float width, float depth, float height) {
    mesh_init(m);
    float hw = width * 0.5f, hd = depth * 0.5f, hh = height * 0.5f;
    // Left roof slope
    Vec3 nl = v3_norm(v3(-height, hw, 0));
    uint32_t b = add_vert(m, v3(-hw, -hh,  hd), nl);
    add_vert(m, v3(0,    hh,  hd), nl);
    add_vert(m, v3(0,    hh, -hd), nl);
    add_vert(m, v3(-hw, -hh, -hd), nl);
    add_tri(m, b, b + 1, b + 2); add_tri(m, b, b + 2, b + 3);

    // Right roof slope
    Vec3 nr = v3_norm(v3(height, hw, 0));
    b = add_vert(m, v3(0,   hh,  hd), nr);
    add_vert(m, v3(hw, -hh,  hd), nr);
    add_vert(m, v3(hw, -hh, -hd), nr);
    add_vert(m, v3(0,   hh, -hd), nr);
    add_tri(m, b, b + 1, b + 2); add_tri(m, b, b + 2, b + 3);

    // Front gable triangle (+Z)
    b = add_vert(m, v3(-hw, -hh, hd), v3(0, 0, 1));
    add_vert(m, v3( hw, -hh, hd), v3(0, 0, 1));
    add_vert(m, v3(  0,  hh, hd), v3(0, 0, 1));
    add_tri(m, b, b + 1, b + 2);

    // Back gable triangle (-Z)
    b = add_vert(m, v3( hw, -hh, -hd), v3(0, 0, -1));
    add_vert(m, v3(-hw, -hh, -hd), v3(0, 0, -1));
    add_vert(m, v3(  0,  hh, -hd), v3(0, 0, -1));
    add_tri(m, b, b + 1, b + 2);

    // Bottom soffit
    b = add_vert(m, v3(-hw, -hh, -hd), v3(0, -1, 0));
    add_vert(m, v3( hw, -hh, -hd), v3(0, -1, 0));
    add_vert(m, v3( hw, -hh,  hd), v3(0, -1, 0));
    add_vert(m, v3(-hw, -hh,  hd), v3(0, -1, 0));
    add_tri(m, b, b + 1, b + 2); add_tri(m, b, b + 2, b + 3);
}

static float sd_capsule(Vec3 p, Vec3 a, Vec3 b, float ra, float rb) {
    Vec3 pa = v3_sub(p, a), ba = v3_sub(b, a);
    float denom = v3_dot(ba, ba);
    float h = clampf(v3_dot(pa, ba) / (denom > 1e-6f ? denom : 1e-6f), 0.0f, 1.0f);
    Vec3 diff = v3_sub(pa, v3_scale(ba, h));
    return v3_len(diff) - lerpf(ra, rb, h);
}

static float bird_sdf(Vec3 p) {
    // Sleek perched songbird silhouette facing +X (seamless body + S-curve neck + head + tapered rump!)
    // Slightly slimmed along Z so the silhouette reads as graceful & avian, never balloon-like
    Vec3 q = v3(p.x, p.y, p.z * 1.14f);

    // 1. Proud tilted torso capsule (rump -> mid-belly -> puffed chest)
    float torso = sd_capsule(q, v3(-0.34f, -0.10f, 0.0f), v3(0.20f, 0.14f, 0.0f), 0.25f, 0.31f);
    // 2. Smooth tapered lower rump flowing cleanly toward the tail
    float rump  = sd_capsule(q, v3(-0.28f, -0.09f, 0.0f), v3(-0.66f, -0.24f, 0.0f), 0.22f, 0.065f);
    // 3. Soft rounded chest fullness
    float chest = v3_len(v3((q.x - 0.16f) * 0.95f, (q.y - 0.04f) * 1.05f, q.z * 1.05f)) - 0.30f;
    // 4. Graceful S-curved neck bridging shoulders to head
    float neck  = sd_capsule(q, v3(0.18f, 0.20f, 0.0f), v3(0.35f, 0.44f, 0.0f), 0.21f, 0.19f);
    // 5. Proportionate rounded songbird head with gentle crown
    float head  = v3_len(v3((q.x - 0.37f) * 0.96f, (q.y - 0.49f) * 1.04f, q.z * 1.04f)) - 0.255f;
    // 6. Subtle forehead taper toward beak root
    float brow  = v3_len(v3((q.x - 0.49f) * 1.05f, (q.y - 0.47f) * 1.18f, q.z * 1.25f)) - 0.145f;

    float d = smin_f(torso, chest, 0.16f);
    d = smin_f(d, rump, 0.14f);
    d = smin_f(d, neck, 0.16f);
    d = smin_f(d, head, 0.14f);
    d = smin_f(d, brow, 0.10f);
    return -d; // positive inside, 0 on isosurface
}

static Vec3 bird_grad_norm(Vec3 p) {
    const float e = 0.020f;
    float gx = bird_sdf(v3(p.x + e, p.y, p.z)) - bird_sdf(v3(p.x - e, p.y, p.z));
    float gy = bird_sdf(v3(p.x, p.y + e, p.z)) - bird_sdf(v3(p.x, p.y - e, p.z));
    float gz = bird_sdf(v3(p.x, p.y, p.z + e)) - bird_sdf(v3(p.x, p.y, p.z - e));
    return v3_norm(v3(-gx, -gy, -gz));
}

static void emit_bird_tri(MeshData *m, Vec3 p0, Vec3 p1, Vec3 p2) {
    Vec3 n0 = bird_grad_norm(p0);
    Vec3 n1 = bird_grad_norm(p1);
    Vec3 n2 = bird_grad_norm(p2);
    Vec3 fn = v3_cross(v3_sub(p1, p0), v3_sub(p2, p0));
    Vec3 avg_n = v3_add(n0, v3_add(n1, n2));
    uint32_t i0 = add_vert(m, p0, n0);
    uint32_t i1 = add_vert(m, p1, n1);
    uint32_t i2 = add_vert(m, p2, n2);
    if (v3_dot(fn, avg_n) < 0.0f) add_tri(m, i0, i2, i1);
    else                          add_tri(m, i0, i1, i2);
}

static void march_tet_bird(MeshData *m, Vec3 p[4], float v[4]) {
    int inside[4], outside[4];
    int nin = 0, nout = 0;
    for (int i = 0; i < 4; i++) {
        if (v[i] > 0.0f) inside[nin++] = i;
        else             outside[nout++] = i;
    }
    if (nin == 0 || nin == 4) return;

    #define INTERP_B(a, b) v3_lerp(p[(a)], p[(b)], clampf(v[(a)] / (v[(a)] - v[(b)]), 0.0f, 1.0f))
    if (nin == 1) {
        int a = inside[0];
        emit_bird_tri(m, INTERP_B(a, outside[0]), INTERP_B(a, outside[1]), INTERP_B(a, outside[2]));
    } else if (nin == 3) {
        int a = outside[0];
        emit_bird_tri(m, INTERP_B(a, inside[0]), INTERP_B(a, inside[1]), INTERP_B(a, inside[2]));
    } else {
        int i0 = inside[0], i1 = inside[1], o0 = outside[0], o1 = outside[1];
        Vec3 q00 = INTERP_B(i0, o0), q01 = INTERP_B(i0, o1);
        Vec3 q10 = INTERP_B(i1, o0), q11 = INTERP_B(i1, o1);
        emit_bird_tri(m, q00, q01, q11);
        emit_bird_tri(m, q00, q11, q10);
    }
    #undef INTERP_B
}

void mesh_gen_bird_body(MeshData *m) {
    // Seamless sculpted Pixar/Kurzgesagt songbird body + neck + head via Marching Tetrahedra!
    mesh_init(m);
    const int NX = 42, NY = 38, NZ = 24;
    const float x0 = -0.82f, x1 = 0.72f;
    const float y0 = -0.44f, y1 = 0.84f;
    const float z0 = -0.42f, z1 = 0.42f;

    float *grid = (float *)malloc((size_t)((NX + 1) * (NY + 1) * (NZ + 1)) * sizeof(float));
    int sy = (NX + 1);
    int sz = (NX + 1) * (NY + 1);

    for (int k = 0; k <= NZ; k++) {
        float pz = lerpf(z0, z1, (float)k / NZ);
        for (int j = 0; j <= NY; j++) {
            float py = lerpf(y0, y1, (float)j / NY);
            for (int i = 0; i <= NX; i++) {
                float px = lerpf(x0, x1, (float)i / NX);
                grid[k * sz + j * sy + i] = bird_sdf(v3(px, py, pz));
            }
        }
    }

    static const int tets[6][4] = {
        {0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6},
        {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6},
    };
    static const int coff[8][3] = {
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1},
    };

    for (int k = 0; k < NZ; k++) {
        for (int j = 0; j < NY; j++) {
            for (int i = 0; i < NX; i++) {
                Vec3 cp[8];
                float cv[8];
                int has_pos = 0, has_neg = 0;
                for (int c = 0; c < 8; c++) {
                    int xi = i + coff[c][0], yi = j + coff[c][1], zi = k + coff[c][2];
                    float val = grid[zi * sz + yi * sy + xi];
                    cv[c] = val;
                    if (val > 0.0f) has_pos = 1; else has_neg = 1;
                    cp[c] = v3(lerpf(x0, x1, (float)xi / NX),
                               lerpf(y0, y1, (float)yi / NY),
                               lerpf(z0, z1, (float)zi / NZ));
                }
                if (!has_pos || !has_neg) continue;
                for (int t = 0; t < 6; t++) {
                    Vec3 tp[4] = { cp[tets[t][0]], cp[tets[t][1]], cp[tets[t][2]], cp[tets[t][3]] };
                    float tv[4] = { cv[tets[t][0]], cv[tets[t][1]], cv[tets[t][2]], cv[tets[t][3]] };
                    march_tet_bird(m, tp, tv);
                }
            }
        }
    }
    free(grid);
}

void mesh_gen_bird_chest(MeshData *m) {
    // Sleek flush warm-cream/apricot breast plumage shell hugging the exact SDF chest contour!
    mesh_init(m);
    const int SU = 18, SV = 16;
    for (int i = 0; i <= SU; i++) {
        float u = (float)i / (float)SU; // 0 = underbelly, 1 = throat
        float theta = lerpf(-1.28f, 0.72f, u); // angle around front chest
        for (int j = 0; j <= SV; j++) {
            float v = (float)j / (float)SV;
            float phi = lerpf(-1.02f, 1.02f, v); // left-right wrap across breast
            // Raymarch outward from torso core (0.12, 0.06, 0) to exact bird_sdf=0 surface!
            Vec3 origin = v3(0.08f, 0.06f + 0.08f * u, 0.0f);
            Vec3 dir = v3_norm(v3(cosf(theta) * cosf(phi), sinf(theta), sinf(phi) * 0.88f));
            float lo = 0.05f, hi = 0.65f;
            for (int it = 0; it < 14; it++) {
                float mid = 0.5f * (lo + hi);
                if (bird_sdf(v3_add(origin, v3_scale(dir, mid))) > 0.0f) lo = mid;
                else hi = mid;
            }
            Vec3 surf = v3_add(origin, v3_scale(dir, hi));
            Vec3 n = bird_grad_norm(surf);
            // Taper smoothly flush into body around the outer perimeter edges!
            float edge = sinf(u * PI_F) * sinf(v * PI_F);
            Vec3 pos = v3_add(surf, v3_scale(n, lerpf(-0.008f, 0.014f, edge)));
            add_vert(m, pos, n);
        }
    }
    int stride = SV + 1;
    for (int i = 0; i < SU; i++) {
        for (int j = 0; j < SV; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, b, c);
            add_tri(m, b, d, c);
        }
    }
}

void mesh_gen_bird_wing(MeshData *m) {
    // Graceful airfoil-sculpted folded songbird wing hugging the tilted flank smoothly to pointed primary tips!
    mesh_init(m);
    const int SU = 20, SV = 14;
    for (int i = 0; i <= SU; i++) {
        float u = (float)i / (float)SU; // 0 = rounded shoulder (+X), 1 = sleek tapered wingtip (-X)
        float x = lerpf(0.22f, -0.66f, u);
        // Follows the graceful perched posture slope downward-back!
        float y = lerpf(0.16f, -0.24f, u) + 0.07f * sinf(u * PI_F);
        // Curves snugly around the bird's body width along +Z
        float z_hug = 0.24f * sinf(powf(1.0f - u * 0.72f, 0.85f) * PI_F * 0.65f) + 0.06f;
        float prof = sinf(powf(u, 0.52f) * PI_F);
        float h  = 0.006f + 0.21f * prof * (1.0f - 0.35f * u);
        float th = 0.005f + 0.055f * prof;
        for (int j = 0; j <= SV; j++) {
            float phi = ((float)j / SV) * 2.0f * PI_F;
            float sp = sinf(phi), cp = cosf(phi);
            // Flatter inner side hugging torso, gently domed outer feathered surface
            float z_off = (cp > 0.0f) ? (cp * th * 1.25f) : (cp * th * 0.55f);
            Vec3 pos = v3(x, y + sp * h, z_hug + z_off);
            Vec3 n = v3_norm(v3(0.08f, sp / fmaxf(h, 0.02f), (cp > 0.0f ? cp : cp * 0.6f) / fmaxf(th, 0.015f)));
            add_vert(m, pos, n);
        }
    }
    int stride = SV + 1;
    for (int i = 0; i < SU; i++) {
        for (int j = 0; j < SV; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, c, b);
            add_tri(m, c, d, b);
        }
    }
}

void mesh_gen_bird_beak(MeshData *m) {
    // Organic curved closed songbird beak extending along +X (0..0.28) with gentle natural culmen arch!
    mesh_init(m);
    const int SU = 14, SV = 14;
    for (int i = 0; i <= SU; i++) {
        float u = (float)i / (float)SU; // 0 = base embedded in face, 1 = sharp tip
        float x = lerpf(-0.04f, 0.27f, u);
        float y_curve = -0.036f * u * u; // gentle natural songbird arch
        float taper = powf(1.0f - u, 0.88f);
        float ry = 0.004f + 0.072f * taper;
        float rz = 0.004f + 0.068f * taper;
        for (int j = 0; j <= SV; j++) {
            float phi = ((float)j / SV) * 2.0f * PI_F;
            float sp = sinf(phi), cp = cosf(phi);
            // Slightly arched upper ridge, flatter tucked lower mandible
            float ym = (sp > 0.0f) ? (sp * ry * 1.12f) : (sp * ry * 0.72f);
            Vec3 pos = v3(x, y_curve + ym, cp * rz);
            Vec3 n = v3_norm(v3(0.32f, sp / fmaxf(ry, 0.01f), cp / fmaxf(rz, 0.01f)));
            add_vert(m, pos, n);
        }
    }
    int stride = SV + 1;
    for (int i = 0; i < SU; i++) {
        for (int j = 0; j < SV; j++) {
            uint32_t a = (uint32_t)(i * stride + j);
            uint32_t b = a + (uint32_t)stride;
            uint32_t c = a + 1;
            uint32_t d = b + 1;
            add_tri(m, a, b, c);
            add_tri(m, c, b, d);
        }
    }
}
