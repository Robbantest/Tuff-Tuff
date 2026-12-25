#pragma once

#include "core/math.hpp"
#include "core/containers.hpp"

// Interleaved vertex format: 14 floats = 56 bytes
struct Vertex {
    Vec3 pos;
    Vec3 norm;
    Vec2 uv;
    Vec4 color;
    f32 roughness;
    f32 metallic;
};

struct GpuMesh {
    i32 handle;
    i32 indexCount;
    AABB localBounds;
};

struct MatStyle {
    Vec4 color;
    f32 roughness;
    f32 metallic;
    f32 uvScale;

    static MatStyle paint(u32 hex, f32 rough = 0.32f, f32 metal = 0.08f) {
        return {rgba_hex(hex, 1.0f), rough, metal, 1.0f};
    }
    static MatStyle matte(u32 hex, f32 rough = 0.85f) {
        return {rgba_hex(hex, 1.0f), rough, 0.0f, 1.0f};
    }
    static MatStyle metal(u32 hex, f32 rough = 0.22f, f32 m = 0.90f) {
        return {rgba_hex(hex, 1.0f), rough, m, 1.0f};
    }
    static MatStyle wood(u32 tintHex = 0xFFFFFFu, f32 rough = 0.56f, f32 uv = 1.0f) {
        return {rgba_hex(tintHex, 1.0f), rough, 0.0f, uv};
    }
    static MatStyle glass(u32 hex = 0x22384Fu, f32 rough = 0.09f) {
        return {rgba_hex(hex, 1.0f), rough, 0.25f, 1.0f};
    }
};

struct MeshBuilder {
    Vec<Vertex> verts;
    Vec<u32> indices;
    Mat4 transform;
    bool hasBounds;
    AABB bounds;

    void init();
    void freeAll();
    void clear();
    void setTransform(const Mat4& m) { transform = m; }
    void resetTransform() { transform = Mat4::identity(); }

    void addVert(const Vec3& p, const Vec3& n, const Vec2& uv, const MatStyle& st);
    void addTri(u32 a, u32 b, u32 c);
    void addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                 const Vec3& n, const Vec2& uv0, const Vec2& uv1, const MatStyle& st);
    void addQuadUV(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                   const Vec2& uva, const Vec2& uvb, const Vec2& uvc, const Vec2& uvd, const MatStyle& st);

    void addBox(const Vec3& center, const Vec3& size, const MatStyle& st);
    void addBoxRotated(const Vec3& center, const Vec3& size, f32 rotY, const MatStyle& st);
    void addBeveledBox(const Vec3& center, const Vec3& size, f32 bevel, const MatStyle& st);
    // Cylinder along Y axis (axis=1), X axis (axis=0), or Z axis (axis=2)
    void addCylinder(const Vec3& center, f32 radiusBottom, f32 radiusTop, f32 height,
                     int segs, int axis, const MatStyle& st, bool caps = true);
    void addCone(const Vec3& baseCenter, f32 radius, f32 height, int segs, const MatStyle& st);
    void addSphere(const Vec3& center, f32 radius, int stacks, int slices, const MatStyle& st);
    void addGableRoof(const Vec3& baseCenter, f32 width, f32 length, f32 height, f32 overhang, const MatStyle& st);
    // Extrude a 2D cross-section profile (x = lateral right, y = up) along a straight segment
    void addExtrudedSegment(const Vec2* profile, int profCount, bool closed,
                            const Vec3& p0, const Vec3& p1, const MatStyle& st, f32 uvLenScale = 0.5f);
    // Extrude a 2D cross-section profile along a circular arc in XZ plane
    void addExtrudedArc(const Vec2* profile, int profCount, bool closed,
                        const Vec3& arcCenter, f32 radius, f32 startAngle, f32 sweepAngle,
                        int segs, const MatStyle& st, f32 uvLenScale = 0.5f);
    // Extrude a 2D cross-section profile along a 3D polyline with level horizontal right vector
    void addExtrudedSpline(const Vec2* profile, int profCount, bool closed,
                           const Vec3* pts, const Vec3* tans, int ptCount,
                           const MatStyle& st, f32 uvLenScale = 0.5f);

    // Flat arch bridge/tunnel wall along Z axis
    void addArchBlock(const Vec3& center, f32 width, f32 height, f32 depth,
                      f32 archRadius, f32 archHeight, int segs, const MatStyle& st);

    GpuMesh upload() const;
    GpuMesh uploadScaled(f32 s) const;
    void updateGpu(GpuMesh& m) const;
};
