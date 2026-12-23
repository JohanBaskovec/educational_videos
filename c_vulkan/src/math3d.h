#ifndef MATH3D_H
#define MATH3D_H

#include <math.h>
#include <stdint.h>

#define PI_F 3.14159265358979323846f

typedef struct { float x, y, z; } Vec3;
typedef struct { float x, y, z, w; } Vec4;
typedef struct { float m[16]; } Mat4; // Column-major (GLSL / Vulkan native)

static inline float clampf(float x, float a, float b) {
    return x < a ? a : (x > b ? b : x);
}

static inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float smoothstepf(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline float ease_out_cubic(float x) {
    float t = 1.0f - clampf(x, 0.0f, 1.0f);
    return 1.0f - t * t * t;
}

static inline float ease_in_out_cubic(float x) {
    float t = clampf(x, 0.0f, 1.0f);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

static inline Vec3 v3(float x, float y, float z) { return (Vec3){x, y, z}; }
static inline Vec4 v4(float x, float y, float z, float w) { return (Vec4){x, y, z, w}; }

static inline Vec3 v3_add(Vec3 a, Vec3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline Vec3 v3_sub(Vec3 a, Vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline Vec3 v3_scale(Vec3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline Vec3 v3_lerp(Vec3 a, Vec3 b, float t) { return v3(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t)); }
static inline float v3_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 v3_cross(Vec3 a, Vec3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float v3_len(Vec3 a) { return sqrtf(v3_dot(a, a)); }
static inline Vec3 v3_norm(Vec3 a) {
    float l = v3_len(a);
    return l > 1e-6f ? v3_scale(a, 1.0f / l) : v3(0.0f, 1.0f, 0.0f);
}

static inline Mat4 m4_identity(void) {
    Mat4 r = {{
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    }};
    return r;
}

static inline Mat4 m4_mul(Mat4 a, Mat4 b) {
    Mat4 r;
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            r.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return r;
}

static inline Vec4 m4_mul_v4(Mat4 a, Vec4 v) {
    return v4(
        a.m[0] * v.x + a.m[4] * v.y + a.m[8] * v.z + a.m[12] * v.w,
        a.m[1] * v.x + a.m[5] * v.y + a.m[9] * v.z + a.m[13] * v.w,
        a.m[2] * v.x + a.m[6] * v.y + a.m[10] * v.z + a.m[14] * v.w,
        a.m[3] * v.x + a.m[7] * v.y + a.m[11] * v.z + a.m[15] * v.w
    );
}

static inline Vec3 m4_mul_point(Mat4 a, Vec3 p) {
    Vec4 r = m4_mul_v4(a, v4(p.x, p.y, p.z, 1.0f));
    return v3(r.x, r.y, r.z);
}

static inline Mat4 m4_translate(Vec3 t) {
    Mat4 r = m4_identity();
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

static inline Mat4 m4_scale(Vec3 s) {
    Mat4 r = m4_identity();
    r.m[0] = s.x;
    r.m[5] = s.y;
    r.m[10] = s.z;
    return r;
}

static inline Mat4 m4_rot_x(float a) {
    Mat4 r = m4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[5] = c;  r.m[6] = s;
    r.m[9] = -s; r.m[10] = c;
    return r;
}

static inline Mat4 m4_rot_y(float a) {
    Mat4 r = m4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c;  r.m[2] = -s;
    r.m[8] = s;  r.m[10] = c;
    return r;
}

static inline Mat4 m4_rot_z(float a) {
    Mat4 r = m4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c;  r.m[1] = s;
    r.m[4] = -s; r.m[5] = c;
    return r;
}

static inline Mat4 m4_euler_xyz(float rx, float ry, float rz) {
    return m4_mul(m4_rot_z(rz), m4_mul(m4_rot_y(ry), m4_rot_x(rx)));
}

static inline Mat4 m4_trs(Vec3 pos, Vec3 rot_xyz, Vec3 scale) {
    return m4_mul(m4_translate(pos), m4_mul(m4_euler_xyz(rot_xyz.x, rot_xyz.y, rot_xyz.z), m4_scale(scale)));
}

// Vulkan clip-space perspective (Y flipped down, Z in [0, 1])
static inline Mat4 m4_perspective_vk(float fov_y_rad, float aspect, float near_z, float far_z) {
    float f = 1.0f / tanf(fov_y_rad * 0.5f);
    Mat4 r = {{0}};
    r.m[0] = f / aspect;
    r.m[5] = -f; // Vulkan NDC Y points down
    r.m[10] = far_z / (near_z - far_z);
    r.m[11] = -1.0f;
    r.m[14] = (near_z * far_z) / (near_z - far_z);
    return r;
}

static inline Mat4 m4_look_at(Vec3 eye, Vec3 target, Vec3 up, Vec3 *out_right, Vec3 *out_up) {
    Vec3 f = v3_norm(v3_sub(target, eye));
    Vec3 s = v3_norm(v3_cross(f, up));
    Vec3 u = v3_cross(s, f);
    if (out_right) *out_right = s;
    if (out_up) *out_up = u;

    Mat4 r = m4_identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -v3_dot(s, eye);
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -v3_dot(u, eye);
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] =  v3_dot(f, eye);
    return r;
}

static inline void project_world_to_screen(Mat4 vp, Vec3 world_pos, float width, float height, float *out_x, float *out_y) {
    Vec4 clip = m4_mul_v4(vp, v4(world_pos.x, world_pos.y, world_pos.z, 1.0f));
    float inv_w = (fabsf(clip.w) > 1e-5f) ? (1.0f / clip.w) : 1.0f;
    float ndc_x = clip.x * inv_w;
    float ndc_y = clip.y * inv_w; // Already top-down in Vulkan!
    *out_x = (ndc_x * 0.5f + 0.5f) * width;
    *out_y = (ndc_y * 0.5f + 0.5f) * height;
}

// Catmull-Rom spline evaluator (open or closed)
static inline Vec3 catmull_rom_eval(const Vec3 *pts, int count, float u, int closed) {
    if (count < 2) return pts[0];
    float scaled = closed ? (fmodf(fmodf(u, 1.0f) + 1.0f, 1.0f) * count) : (clampf(u, 0.0f, 0.9999f) * (count - 1));
    int i1 = (int)floorf(scaled);
    float t = scaled - (float)i1;

    int i0, i2, i3;
    if (closed) {
        i0 = (i1 - 1 + count) % count;
        i2 = (i1 + 1) % count;
        i3 = (i1 + 2) % count;
    } else {
        i0 = i1 > 0 ? i1 - 1 : 0;
        i2 = i1 + 1 < count ? i1 + 1 : count - 1;
        i3 = i1 + 2 < count ? i1 + 2 : count - 1;
    }

    Vec3 p0 = pts[i0], p1 = pts[i1], p2 = pts[i2], p3 = pts[i3];
    float t2 = t * t, t3 = t2 * t;
    return v3(
        0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * t + (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 + (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3),
        0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * t + (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 + (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3),
        0.5f * ((2.0f * p1.z) + (-p0.z + p2.z) * t + (2.0f * p0.z - 5.0f * p1.z + 4.0f * p2.z - p3.z) * t2 + (-p0.z + 3.0f * p1.z - 3.0f * p2.z + p3.z) * t3)
    );
}

// Constant-speed Euclidean arc-length polyline evaluator (open or closed)
static inline Vec3 poly_eval_arclen(const Vec3 *pts, int count, float u, int closed) {
    if (count < 2) return pts[0];
    int nseg = closed ? count : (count - 1);
    float total = 0.0f;
    for (int i = 0; i < nseg; i++) {
        int j = (i + 1) % count;
        total += v3_len(v3_sub(pts[j], pts[i]));
    }
    if (total < 1e-6f) return pts[0];
    float uu = closed ? fmodf(fmodf(u, 1.0f) + 1.0f, 1.0f) : clampf(u, 0.0f, 1.0f);
    float target = uu * total;
    float acc = 0.0f;
    for (int i = 0; i < nseg; i++) {
        int j = (i + 1) % count;
        float slen = v3_len(v3_sub(pts[j], pts[i]));
        if (acc + slen >= target || i == nseg - 1) {
            float frac = (slen > 1e-6f) ? clampf((target - acc) / slen, 0.0f, 1.0f) : 0.0f;
            return v3_lerp(pts[i], pts[j], frac);
        }
        acc += slen;
    }
    return pts[closed ? 0 : count - 1];
}

// Constant-speed Euclidean arc-length Catmull-Rom spline evaluator (open or closed)
static inline Vec3 catmull_rom_eval_arclen(const Vec3 *pts, int count, float u, int closed) {
    if (count < 2) return pts[0];
    enum { N = 96 };
    Vec3 samples[N + 1];
    float cum[N + 1];
    cum[0] = 0.0f;
    samples[0] = catmull_rom_eval(pts, count, 0.0f, closed);
    for (int i = 1; i <= N; i++) {
        float su = (float)i / (float)N;
        samples[i] = (closed && i == N) ? samples[0] : catmull_rom_eval(pts, count, su, closed);
        cum[i] = cum[i - 1] + v3_len(v3_sub(samples[i], samples[i - 1]));
    }
    float total = cum[N];
    if (total < 1e-6f) return samples[0];
    float uu = closed ? fmodf(fmodf(u, 1.0f) + 1.0f, 1.0f) : clampf(u, 0.0f, 1.0f);
    float target = uu * total;
    int lo = 0, hi = N;
    while (lo + 1 < hi) {
        int mid = (lo + hi) >> 1;
        if (cum[mid] <= target) lo = mid;
        else hi = mid;
    }
    float slen = cum[lo + 1] - cum[lo];
    float frac = (slen > 1e-6f) ? clampf((target - cum[lo]) / slen, 0.0f, 1.0f) : 0.0f;
    return v3_lerp(samples[lo], samples[lo + 1], frac);
}

static inline float lcg_next(uint32_t *state) {
    *state = (*state) * 1664525u + 1013904223u;
    return (float)(*state) / 4294967296.0f;
}

#endif // MATH3D_H
