#pragma once

#include "core/types.hpp"

constexpr f32 PI      = 3.14159265358979323846f;
constexpr f32 TWO_PI  = 6.28318530717958647692f;
constexpr f32 HALF_PI = 1.57079632679489661923f;
constexpr f32 DEG2RAD = PI / 180.0f;
constexpr f32 RAD2DEG = 180.0f / PI;

inline f32 m_fabsf(f32 x)  { return __builtin_fabsf(x); }
inline f32 m_sqrtf(f32 x)  { return x > 0.0f ? __builtin_sqrtf(x) : 0.0f; }
inline f32 m_floorf(f32 x) { return __builtin_floorf(x); }
inline f32 m_ceilf(f32 x)  { return __builtin_ceilf(x); }

template<typename T>
inline T m_min(T a, T b) { return a < b ? a : b; }
template<typename T>
inline T m_max(T a, T b) { return a > b ? a : b; }
template<typename T>
inline T m_clamp(T x, T lo, T hi) { return x < lo ? lo : (x > hi ? hi : x); }

inline f32 m_lerp(f32 a, f32 b, f32 t) { return a + (b - a) * t; }

inline f32 m_smoothstep(f32 t) {
    t = m_clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline f32 m_smootherstep(f32 t) {
    t = m_clamp(t, 0.0f, 1.0f);
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

inline f32 m_fmodf(f32 x, f32 y) {
    if (y == 0.0f) return 0.0f;
    f32 q = x / y;
    f32 iq = (q >= 0.0f) ? m_floorf(q) : m_ceilf(q);
    return x - iq * y;
}

inline f32 m_wrapAngle(f32 a) {
    a = m_fmodf(a + PI, TWO_PI);
    if (a < 0.0f) a += TWO_PI;
    return a - PI;
}

inline f32 m_lerpAngle(f32 a, f32 b, f32 t) {
    return a + m_wrapAngle(b - a) * t;
}

// Accurate minimax polynomial sin/cos on [-PI, PI] (error < 2e-6)
inline f32 m_sinf(f32 x) {
    x = m_wrapAngle(x);
    if (x > HALF_PI) x = PI - x;
    else if (x < -HALF_PI) x = -PI - x;
    f32 x2 = x * x;
    return x * (1.0f + x2 * (-0.16666667f + x2 * (0.008333331f + x2 * (-0.00019840874f + x2 * 2.7525562e-6f))));
}

inline f32 m_cosf(f32 x) {
    return m_sinf(x + HALF_PI);
}

inline f32 m_tanf(f32 x) {
    f32 c = m_cosf(x);
    if (m_fabsf(c) < 1e-6f) return (x >= 0.0f ? 1e6f : -1e6f);
    return m_sinf(x) / c;
}

inline f32 m_atanf(f32 z) {
    bool neg = z < 0.0f;
    if (neg) z = -z;
    bool inv = z > 1.0f;
    if (inv) z = 1.0f / z;
    bool red = z > 0.41421356f; // tan(pi/8)
    if (red) z = (z - 1.0f) / (z + 1.0f);
    f32 z2 = z * z;
    f32 r = z * (0.99999985f + z2 * (-0.33332944f + z2 * (0.19992616f + z2 * (-0.14202736f + z2 * (0.10656263f + z2 * (-0.07528964f + z2 * 0.04290961f))))));
    if (red) r += 0.78539816339f; // pi/4
    if (inv) r = HALF_PI - r;
    return neg ? -r : r;
}

inline f32 m_atan2f(f32 y, f32 x) {
    if (x > 0.0f) return m_atanf(y / x);
    if (x < 0.0f) return y >= 0.0f ? m_atanf(y / x) + PI : m_atanf(y / x) - PI;
    if (y > 0.0f) return HALF_PI;
    if (y < 0.0f) return -HALF_PI;
    return 0.0f;
}

inline f32 m_expf(f32 x) {
    x = m_clamp(x, -80.0f, 80.0f);
    // e^x = 2^(x / ln2)
    f32 k = m_floorf(x * 1.44269504089f + 0.5f);
    f32 r = x - k * 0.69314718056f;
    f32 er = 1.0f + r * (1.0f + r * (0.5f + r * (0.16666667f + r * (0.041666668f + r * 0.0083333338f))));
    i32 ki = (i32)k;
    if (ki > 0) {
        f32 p = 1.0f;
        for (i32 i = 0; i < ki; ++i) p *= 2.0f;
        return er * p;
    } else if (ki < 0) {
        f32 p = 1.0f;
        for (i32 i = 0; i < -ki; ++i) p *= 0.5f;
        return er * p;
    }
    return er;
}

inline f32 m_logf(f32 x) {
    if (x <= 0.0f) return -80.0f;
    i32 exp2 = 0;
    while (x > 1.41421356f) { x *= 0.5f; ++exp2; }
    while (x < 0.70710678f) { x *= 2.0f; --exp2; }
    f32 u = (x - 1.0f) / (x + 1.0f);
    f32 u2 = u * u;
    f32 ln = 2.0f * u * (1.0f + u2 * (0.33333333f + u2 * (0.2f + u2 * (0.14285714f + u2 * 0.11111111f))));
    return ln + (f32)exp2 * 0.69314718056f;
}

inline f32 m_powf(f32 base, f32 exp) {
    if (base <= 0.0f) return 0.0f;
    return m_expf(exp * m_logf(base));
}

// Fast deterministic PRNG (xorshift32)
struct Rng {
    u32 state;
    explicit Rng(u32 seed = 0x19940716u) : state(seed ? seed : 1u) {}
    u32 nextU32() {
        u32 x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
    f32 nextF32() { return (f32)(nextU32() & 0x00FFFFFFu) / (f32)0x01000000u; }
    f32 range(f32 a, f32 b) { return a + (b - a) * nextF32(); }
};

struct Vec2 {
    f32 x, y;
    Vec2() = default;
    Vec2(f32 _x, f32 _y) : x(_x), y(_y) {}
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(f32 s) const { return {x * s, y * s}; }
    f32 dot(const Vec2& o) const { return x * o.x + y * o.y; }
    f32 lengthSq() const { return x * x + y * y; }
    f32 length() const { return m_sqrtf(lengthSq()); }
    Vec2 normalized() const {
        f32 l = length();
        return l > 1e-6f ? Vec2(x / l, y / l) : Vec2(0, 0);
    }
};

struct Vec3 {
    f32 x, y, z;
    Vec3() = default;
    Vec3(f32 _x, f32 _y, f32 _z) : x(_x), y(_y), z(_z) {}
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(f32 s) const { return {x * s, y * s, z * s}; }
    Vec3 operator*(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    f32 dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    f32 lengthSq() const { return x * x + y * y + z * z; }
    f32 length() const { return m_sqrtf(lengthSq()); }
    Vec3 normalized() const {
        f32 l = length();
        return l > 1e-6f ? Vec3(x / l, y / l, z / l) : Vec3(0, 1, 0);
    }
};

inline Vec3 v3_lerp(const Vec3& a, const Vec3& b, f32 t) {
    return {m_lerp(a.x, b.x, t), m_lerp(a.y, b.y, t), m_lerp(a.z, b.z, t)};
}

inline f32 v3_distXZ(const Vec3& a, const Vec3& b) {
    f32 dx = a.x - b.x;
    f32 dz = a.z - b.z;
    return m_sqrtf(dx * dx + dz * dz);
}

struct Vec4 {
    f32 x, y, z, w;
    Vec4() = default;
    Vec4(f32 _x, f32 _y, f32 _z, f32 _w) : x(_x), y(_y), z(_z), w(_w) {}
    Vec4(const Vec3& v, f32 _w) : x(v.x), y(v.y), z(v.z), w(_w) {}
};

inline Vec4 rgba_hex(u32 hex, f32 a = 1.0f) {
    return {
        ((hex >> 16) & 0xFF) / 255.0f,
        ((hex >> 8) & 0xFF) / 255.0f,
        (hex & 0xFF) / 255.0f,
        a
    };
}

// Column-major 4x4 matrix (OpenGL / WebGL2 convention)
struct Mat4 {
    f32 m[16];

    static Mat4 identity() {
        Mat4 r;
        for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    static Mat4 translate(f32 x, f32 y, f32 z) {
        Mat4 r = identity();
        r.m[12] = x; r.m[13] = y; r.m[14] = z;
        return r;
    }

    static Mat4 translate(const Vec3& v) { return translate(v.x, v.y, v.z); }

    static Mat4 scale(f32 x, f32 y, f32 z) {
        Mat4 r;
        for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
        r.m[0] = x; r.m[5] = y; r.m[10] = z; r.m[15] = 1.0f;
        return r;
    }

    static Mat4 scale(f32 s) { return scale(s, s, s); }

    static Mat4 rotateY(f32 rad) {
        f32 c = m_cosf(rad), s = m_sinf(rad);
        Mat4 r = identity();
        r.m[0] = c;  r.m[8]  = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateX(f32 rad) {
        f32 c = m_cosf(rad), s = m_sinf(rad);
        Mat4 r = identity();
        r.m[5] = c; r.m[9]  = -s;
        r.m[6] = s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateZ(f32 rad) {
        f32 c = m_cosf(rad), s = m_sinf(rad);
        Mat4 r = identity();
        r.m[0] = c; r.m[4] = -s;
        r.m[1] = s; r.m[5] = c;
        return r;
    }

    static Mat4 perspective(f32 fovRad, f32 aspect, f32 zNear, f32 zFar) {
        f32 f = 1.0f / m_tanf(fovRad * 0.5f);
        Mat4 r;
        for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
        r.m[0]  = f / (aspect > 0.01f ? aspect : 1.0f);
        r.m[5]  = f;
        r.m[10] = (zFar + zNear) / (zNear - zFar);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
        return r;
    }

    static Mat4 ortho(f32 l, f32 r_, f32 b, f32 t, f32 n, f32 f) {
        Mat4 r;
        for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
        r.m[0]  = 2.0f / (r_ - l);
        r.m[5]  = 2.0f / (t - b);
        r.m[10] = -2.0f / (f - n);
        r.m[12] = -(r_ + l) / (r_ - l);
        r.m[13] = -(t + b) / (t - b);
        r.m[14] = -(f + n) / (f - n);
        r.m[15] = 1.0f;
        return r;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = (target - eye).normalized();
        Vec3 s = f.cross(up).normalized();
        Vec3 u = s.cross(f);
        Mat4 r = identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -s.dot(eye);
        r.m[13] = -u.dot(eye);
        r.m[14] = f.dot(eye);
        return r;
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                r.m[col * 4 + row] =
                    m[0 * 4 + row] * b.m[col * 4 + 0] +
                    m[1 * 4 + row] * b.m[col * 4 + 1] +
                    m[2 * 4 + row] * b.m[col * 4 + 2] +
                    m[3 * 4 + row] * b.m[col * 4 + 3];
            }
        }
        return r;
    }

    Vec3 transformPoint(const Vec3& p) const {
        f32 x = m[0] * p.x + m[4] * p.y + m[8]  * p.z + m[12];
        f32 y = m[1] * p.x + m[5] * p.y + m[9]  * p.z + m[13];
        f32 z = m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14];
        f32 w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
        if (m_fabsf(w) > 1e-6f && w != 1.0f) {
            f32 iw = 1.0f / w;
            return {x * iw, y * iw, z * iw};
        }
        return {x, y, z};
    }

    Vec3 transformDir(const Vec3& d) const {
        return {
            m[0] * d.x + m[4] * d.y + m[8]  * d.z,
            m[1] * d.x + m[5] * d.y + m[9]  * d.z,
            m[2] * d.x + m[6] * d.y + m[10] * d.z
        };
    }

    bool inverse(Mat4& out) const {
        f32 inv[16];
        inv[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
        inv[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
        inv[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
        inv[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
        inv[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
        inv[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
        inv[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
        inv[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
        inv[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
        inv[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
        inv[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
        inv[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
        inv[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
        inv[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
        inv[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
        inv[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];

        f32 det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
        if (m_fabsf(det) < 1e-10f) return false;
        det = 1.0f / det;
        for (int i = 0; i < 16; ++i) out.m[i] = inv[i] * det;
        return true;
    }
};

struct Ray {
    Vec3 origin;
    Vec3 dir;
};

struct AABB {
    Vec3 min;
    Vec3 max;
};

inline bool rayIntersectsPlaneY(const Ray& r, f32 planeY, Vec3& hitOut) {
    if (m_fabsf(r.dir.y) < 1e-5f) return false;
    f32 t = (planeY - r.origin.y) / r.dir.y;
    if (t < 0.0f) return false;
    hitOut = r.origin + r.dir * t;
    return true;
}

inline bool rayIntersectsAABB(const Ray& r, const AABB& box, f32& tOut) {
    f32 tmin = -1e20f, tmax = 1e20f;
    const f32* o = &r.origin.x;
    const f32* d = &r.dir.x;
    const f32* bmin = &box.min.x;
    const f32* bmax = &box.max.x;
    for (int i = 0; i < 3; ++i) {
        if (m_fabsf(d[i]) < 1e-6f) {
            if (o[i] < bmin[i] || o[i] > bmax[i]) return false;
        } else {
            f32 invD = 1.0f / d[i];
            f32 t1 = (bmin[i] - o[i]) * invD;
            f32 t2 = (bmax[i] - o[i]) * invD;
            if (t1 > t2) { f32 tmp = t1; t1 = t2; t2 = tmp; }
            tmin = m_max(tmin, t1);
            tmax = m_min(tmax, t2);
            if (tmin > tmax) return false;
        }
    }
    if (tmax < 0.0f) return false;
    tOut = tmin >= 0.0f ? tmin : tmax;
    return true;
}

inline bool rayIntersectsSphere(const Ray& r, const Vec3& center, f32 radius, f32& tOut) {
    Vec3 oc = r.origin - center;
    f32 b = oc.dot(r.dir);
    f32 c = oc.dot(oc) - radius * radius;
    f32 disc = b * b - c;
    if (disc < 0.0f) return false;
    f32 sq = m_sqrtf(disc);
    f32 t = -b - sq;
    if (t < 0.0f) t = -b + sq;
    if (t < 0.0f) return false;
    tOut = t;
    return true;
}

inline bool segmentIntersectsAABB(const Vec3& p0, const Vec3& p1, const Vec3& bMin, const Vec3& bMax, f32 maxT = 0.98f) {
    f32 tMin = 0.0f;
    f32 tMax = maxT;
    const f32* o = &p0.x;
    Vec3 dir = p1 - p0;
    const f32* d = &dir.x;
    const f32* mn = &bMin.x;
    const f32* mx = &bMax.x;
    for (int i = 0; i < 3; ++i) {
        if (m_fabsf(d[i]) < 1e-6f) {
            if (o[i] < mn[i] || o[i] > mx[i]) return false;
        } else {
            f32 invD = 1.0f / d[i];
            f32 t0 = (mn[i] - o[i]) * invD;
            f32 t1 = (mx[i] - o[i]) * invD;
            if (t0 > t1) { f32 tmp = t0; t0 = t1; t1 = tmp; }
            tMin = m_max(tMin, t0);
            tMax = m_min(tMax, t1);
            if (tMin > tMax) return false;
        }
    }
    return tMax >= 0.0f && tMin <= maxT;
}
