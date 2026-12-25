#include "gfx/mesh.hpp"
#include "gfx/gl_imports.hpp"

void MeshBuilder::init() {
    verts.init();
    indices.init();
    transform = Mat4::identity();
    hasBounds = false;
    bounds = {{0,0,0}, {0,0,0}};
}

void MeshBuilder::freeAll() {
    verts.freeAll();
    indices.freeAll();
}

void MeshBuilder::clear() {
    verts.clear();
    indices.clear();
    hasBounds = false;
    transform = Mat4::identity();
}

void MeshBuilder::addVert(const Vec3& p, const Vec3& n, const Vec2& uv, const MatStyle& st) {
    Vec3 wp = transform.transformPoint(p);
    Vec3 wn = transform.transformDir(n).normalized();
    if (!hasBounds) {
        bounds.min = wp;
        bounds.max = wp;
        hasBounds = true;
    } else {
        bounds.min.x = m_min(bounds.min.x, wp.x);
        bounds.min.y = m_min(bounds.min.y, wp.y);
        bounds.min.z = m_min(bounds.min.z, wp.z);
        bounds.max.x = m_max(bounds.max.x, wp.x);
        bounds.max.y = m_max(bounds.max.y, wp.y);
        bounds.max.z = m_max(bounds.max.z, wp.z);
    }
    Vertex v;
    v.pos = wp;
    v.norm = wn;
    v.uv = {uv.x * st.uvScale, uv.y * st.uvScale};
    v.color = st.color;
    v.roughness = st.roughness;
    v.metallic = st.metallic;
    verts.push(v);
}

void MeshBuilder::addTri(u32 a, u32 b, u32 c) {
    indices.push(a);
    indices.push(b);
    indices.push(c);
}

void MeshBuilder::addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                          const Vec3& n, const Vec2& uv0, const Vec2& uv1, const MatStyle& st) {
    u32 base = (u32)verts.size();
    addVert(a, n, {uv0.x, uv0.y}, st);
    addVert(b, n, {uv1.x, uv0.y}, st);
    addVert(c, n, {uv1.x, uv1.y}, st);
    addVert(d, n, {uv0.x, uv1.y}, st);
    addTri(base, base + 1, base + 2);
    addTri(base, base + 2, base + 3);
}

void MeshBuilder::addQuadUV(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                            const Vec2& uva, const Vec2& uvb, const Vec2& uvc, const Vec2& uvd, const MatStyle& st) {
    Vec3 n = (b - a).cross(c - a).normalized();
    u32 base = (u32)verts.size();
    addVert(a, n, uva, st);
    addVert(b, n, uvb, st);
    addVert(c, n, uvc, st);
    addVert(d, n, uvd, st);
    addTri(base, base + 1, base + 2);
    addTri(base, base + 2, base + 3);
}

void MeshBuilder::addBox(const Vec3& center, const Vec3& size, const MatStyle& st) {
    f32 hx = size.x * 0.5f, hy = size.y * 0.5f, hz = size.z * 0.5f;
    f32 x0 = center.x - hx, x1 = center.x + hx;
    f32 y0 = center.y - hy, y1 = center.y + hy;
    f32 z0 = center.z - hz, z1 = center.z + hz;

    // Front (+Z)
    addQuad({x0,y0,z1}, {x1,y0,z1}, {x1,y1,z1}, {x0,y1,z1}, {0,0,1}, {0,0}, {size.x, size.y}, st);
    // Back (-Z)
    addQuad({x1,y0,z0}, {x0,y0,z0}, {x0,y1,z0}, {x1,y1,z0}, {0,0,-1}, {0,0}, {size.x, size.y}, st);
    // Right (+X)
    addQuad({x1,y0,z1}, {x1,y0,z0}, {x1,y1,z0}, {x1,y1,z1}, {1,0,0}, {0,0}, {size.z, size.y}, st);
    // Left (-X)
    addQuad({x0,y0,z0}, {x0,y0,z1}, {x0,y1,z1}, {x0,y1,z0}, {-1,0,0}, {0,0}, {size.z, size.y}, st);
    // Top (+Y)
    addQuad({x0,y1,z1}, {x1,y1,z1}, {x1,y1,z0}, {x0,y1,z0}, {0,1,0}, {0,0}, {size.x, size.z}, st);
    // Bottom (-Y)
    addQuad({x0,y0,z0}, {x1,y0,z0}, {x1,y0,z1}, {x0,y0,z1}, {0,-1,0}, {0,0}, {size.x, size.z}, st);
}

void MeshBuilder::addBoxRotated(const Vec3& center, const Vec3& size, f32 rotY, const MatStyle& st) {
    Mat4 saved = transform;
    transform = saved * Mat4::translate(center) * Mat4::rotateY(rotY);
    addBox({0,0,0}, size, st);
    transform = saved;
}

void MeshBuilder::addBeveledBox(const Vec3& center, const Vec3& size, f32 bevel, const MatStyle& st) {
    f32 b = m_min(bevel, m_min(size.x, m_min(size.y, size.z)) * 0.25f);
    f32 eps = m_max(b * 0.04f, 0.004f);
    addBox(center, {size.x - b * 2.0f, size.y, size.z - b * 2.0f}, st);
    addBox(center, {size.x, size.y - b * 2.0f - eps, size.z - b * 2.0f - eps}, st);
    addBox(center, {size.x - b * 2.0f - eps * 2.0f, size.y - b * 2.0f - eps * 2.0f, size.z}, st);
}

void MeshBuilder::addCylinder(const Vec3& center, f32 radiusBottom, f32 radiusTop, f32 height,
                              int segs, int axis, const MatStyle& st, bool caps) {
    Mat4 saved = transform;
    Mat4 orient = Mat4::translate(center);
    if (axis == 0) orient = orient * Mat4::rotateZ(-HALF_PI);
    else if (axis == 2) orient = orient * Mat4::rotateX(HALF_PI);
    transform = saved * orient;

    f32 y0 = -height * 0.5f, y1 = height * 0.5f;
    u32 sideBase = (u32)verts.size();
    f32 slope = (radiusBottom - radiusTop) / m_max(height, 1e-4f);
    for (int i = 0; i <= segs; ++i) {
        f32 t = (f32)i / (f32)segs;
        f32 a = t * TWO_PI;
        f32 ca = m_cosf(a), sa = m_sinf(a);
        Vec3 n = Vec3(ca, slope, sa).normalized();
        addVert({ca * radiusBottom, y0, sa * radiusBottom}, n, {t * 2.0f, 0.0f}, st);
        addVert({ca * radiusTop, y1, sa * radiusTop}, n, {t * 2.0f, 1.0f}, st);
    }
    for (int i = 0; i < segs; ++i) {
        u32 i0 = sideBase + (u32)(i * 2);
        addTri(i0, i0 + 3, i0 + 2);
        addTri(i0, i0 + 1, i0 + 3);
    }

    if (caps) {
        if (radiusTop > 1e-4f) {
            u32 cIdx = (u32)verts.size();
            addVert({0, y1, 0}, {0, 1, 0}, {0.5f, 0.5f}, st);
            for (int i = 0; i <= segs; ++i) {
                f32 a = ((f32)i / (f32)segs) * TWO_PI;
                f32 ca = m_cosf(a), sa = m_sinf(a);
                addVert({ca * radiusTop, y1, sa * radiusTop}, {0, 1, 0}, {ca * 0.5f + 0.5f, sa * 0.5f + 0.5f}, st);
            }
            for (int i = 0; i < segs; ++i) {
                addTri(cIdx, cIdx + 1 + (u32)i + 1, cIdx + 1 + (u32)i);
            }
        }
        if (radiusBottom > 1e-4f) {
            u32 cIdx = (u32)verts.size();
            addVert({0, y0, 0}, {0, -1, 0}, {0.5f, 0.5f}, st);
            for (int i = 0; i <= segs; ++i) {
                f32 a = ((f32)i / (f32)segs) * TWO_PI;
                f32 ca = m_cosf(a), sa = m_sinf(a);
                addVert({ca * radiusBottom, y0, sa * radiusBottom}, {0, -1, 0}, {ca * 0.5f + 0.5f, sa * 0.5f + 0.5f}, st);
            }
            for (int i = 0; i < segs; ++i) {
                addTri(cIdx, cIdx + 1 + (u32)i, cIdx + 1 + (u32)i + 1);
            }
        }
    }

    transform = saved;
}

void MeshBuilder::addCone(const Vec3& baseCenter, f32 radius, f32 height, int segs, const MatStyle& st) {
    addCylinder({baseCenter.x, baseCenter.y + height * 0.5f, baseCenter.z}, radius, 0.0f, height, segs, 1, st, true);
}

void MeshBuilder::addSphere(const Vec3& center, f32 radius, int stacks, int slices, const MatStyle& st) {
    u32 base = (u32)verts.size();
    for (int stIdx = 0; stIdx <= stacks; ++stIdx) {
        f32 v = (f32)stIdx / (f32)stacks;
        f32 phi = v * PI;
        f32 sp = m_sinf(phi), cp = m_cosf(phi);
        for (int slIdx = 0; slIdx <= slices; ++slIdx) {
            f32 u = (f32)slIdx / (f32)slices;
            f32 th = u * TWO_PI;
            Vec3 n(sp * m_cosf(th), cp, sp * m_sinf(th));
            addVert(center + n * radius, n, {u, v}, st);
        }
    }
    u32 stride = (u32)(slices + 1);
    for (int stIdx = 0; stIdx < stacks; ++stIdx) {
        for (int slIdx = 0; slIdx < slices; ++slIdx) {
            u32 a = base + (u32)stIdx * stride + (u32)slIdx;
            u32 b = a + stride;
            addTri(a, a + 1, b + 1);
            addTri(a, b + 1, b);
        }
    }
}

void MeshBuilder::addGableRoof(const Vec3& baseCenter, f32 width, f32 length, f32 height, f32 overhang, const MatStyle& st) {
    f32 hw = width * 0.5f + overhang;
    f32 hl = length * 0.5f + overhang;
    f32 y0 = baseCenter.y;
    f32 y1 = baseCenter.y + height;
    f32 x = baseCenter.x, z = baseCenter.z;

    // Two sloped roof planes
    Vec3 nR = Vec3(height, hw, 0).normalized();
    Vec3 nL = Vec3(-height, hw, 0).normalized();
    addQuad({x, y1, z - hl}, {x, y1, z + hl}, {x + hw, y0, z + hl}, {x + hw, y0, z - hl}, nR, {0,0}, {length, hw}, st);
    addQuad({x - hw, y0, z - hl}, {x - hw, y0, z + hl}, {x, y1, z + hl}, {x, y1, z - hl}, nL, {0,0}, {length, hw}, st);

    // Underside soffit
    addQuad({x - hw, y0, z + hl}, {x - hw, y0, z - hl}, {x + hw, y0, z - hl}, {x + hw, y0, z + hl}, {0,-1,0}, {0,0}, {1,1}, st);

    // Front and back gable triangles
    u32 b = (u32)verts.size();
    addVert({x - width * 0.5f, y0, z + length * 0.5f}, {0,0,1}, {0,0}, st);
    addVert({x + width * 0.5f, y0, z + length * 0.5f}, {0,0,1}, {1,0}, st);
    addVert({x, y1, z + length * 0.5f}, {0,0,1}, {0.5f,1}, st);
    addTri(b, b + 1, b + 2);

    b = (u32)verts.size();
    addVert({x + width * 0.5f, y0, z - length * 0.5f}, {0,0,-1}, {0,0}, st);
    addVert({x - width * 0.5f, y0, z - length * 0.5f}, {0,0,-1}, {1,0}, st);
    addVert({x, y1, z - length * 0.5f}, {0,0,-1}, {0.5f,1}, st);
    addTri(b, b + 1, b + 2);
}

void MeshBuilder::addExtrudedSegment(const Vec2* profile, int profCount, bool closed,
                                     const Vec3& p0, const Vec3& p1, const MatStyle& st, f32 uvLenScale) {
    Vec3 fwd = p1 - p0;
    f32 len = fwd.length();
    if (len < 1e-5f) return;
    fwd = fwd * (1.0f / len);
    Vec3 up(0, 1, 0);
    Vec3 right = fwd.cross(up).normalized();
    Vec3 nUp = right.cross(fwd).normalized();

    int segCount = closed ? profCount : (profCount - 1);
    for (int i = 0; i < segCount; ++i) {
        Vec2 a = profile[i];
        Vec2 b = profile[(i + 1) % profCount];
        Vec2 edge = b - a;
        // Outward normal in profile plane: (edge.y, -edge.x)
        Vec2 n2 = Vec2(edge.y, -edge.x).normalized();
        Vec3 n = (right * n2.x + nUp * n2.y).normalized();
        f32 uLen = edge.length();

        Vec3 v0 = p0 + right * a.x + up * a.y;
        Vec3 v1 = p0 + right * b.x + up * b.y;
        Vec3 v2 = p1 + right * b.x + up * b.y;
        Vec3 v3 = p1 + right * a.x + up * a.y;

        u32 base = (u32)verts.size();
        addVert(v0, n, {0.0f, 0.0f}, st);
        addVert(v1, n, {uLen * 2.0f, 0.0f}, st);
        addVert(v2, n, {uLen * 2.0f, len * uvLenScale}, st);
        addVert(v3, n, {0.0f, len * uvLenScale}, st);
        addTri(base, base + 2, base + 1);
        addTri(base, base + 3, base + 2);
    }

    // End caps if closed convex-ish strip (use fan from centroid)
    if (closed && profCount >= 3) {
        Vec2 c2(0, 0);
        for (int i = 0; i < profCount; ++i) { c2.x += profile[i].x; c2.y += profile[i].y; }
        c2 = c2 * (1.0f / (f32)profCount);

        u32 c0 = (u32)verts.size();
        addVert(p0 + right * c2.x + up * c2.y, -fwd, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i) {
            addVert(p0 + right * profile[i].x + up * profile[i].y, -fwd, {profile[i].x, profile[i].y}, st);
        }
        for (int i = 0; i < profCount; ++i) {
            addTri(c0, c0 + 1 + (u32)i, c0 + 1 + (u32)((i + 1) % profCount));
        }

        u32 c1 = (u32)verts.size();
        addVert(p1 + right * c2.x + up * c2.y, fwd, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i) {
            addVert(p1 + right * profile[i].x + up * profile[i].y, fwd, {profile[i].x, profile[i].y}, st);
        }
        for (int i = 0; i < profCount; ++i) {
            addTri(c1, c1 + 1 + (u32)((i + 1) % profCount), c1 + 1 + (u32)i);
        }
    }
}

void MeshBuilder::addExtrudedArc(const Vec2* profile, int profCount, bool closed,
                                 const Vec3& arcCenter, f32 radius, f32 startAngle, f32 sweepAngle,
                                 int segs, const MatStyle& st, f32 uvLenScale) {
    Vec3 up(0, 1, 0);
    f32 sign = sweepAngle >= 0.0f ? 1.0f : -1.0f;
    f32 arcLen = m_fabsf(sweepAngle) * radius;

    auto getFrame = [&](f32 t, Vec3& pos, Vec3& fwd, Vec3& right) {
        f32 ang = startAngle + sweepAngle * t;
        f32 ca = m_cosf(ang), sa = m_sinf(ang);
        pos = {arcCenter.x + ca * radius, arcCenter.y, arcCenter.z + sa * radius};
        // Tangent in XZ: d/dang (cos, sin) = (-sin, cos), multiplied by sign of sweep
        fwd = Vec3(-sa * sign, 0.0f, ca * sign).normalized();
        right = fwd.cross(up).normalized();
    };

    int edgeCount = closed ? profCount : (profCount - 1);
    for (int e = 0; e < edgeCount; ++e) {
        Vec2 a = profile[e];
        Vec2 b = profile[(e + 1) % profCount];
        Vec2 edge = b - a;
        Vec2 n2 = Vec2(edge.y, -edge.x).normalized();
        f32 uLen = edge.length() * 2.0f;

        u32 base = (u32)verts.size();
        for (int s = 0; s <= segs; ++s) {
            f32 t = (f32)s / (f32)segs;
            Vec3 pos, fwd, right;
            getFrame(t, pos, fwd, right);
            Vec3 n = right * n2.x + up * n2.y;
            f32 v = t * arcLen * uvLenScale;
            addVert(pos + right * a.x + up * a.y, n, {0.0f, v}, st);
            addVert(pos + right * b.x + up * b.y, n, {uLen, v}, st);
        }
        for (int s = 0; s < segs; ++s) {
            u32 i0 = base + (u32)(s * 2);
            addTri(i0, i0 + 3, i0 + 1);
            addTri(i0, i0 + 2, i0 + 3);
        }
    }

    if (closed && profCount >= 3) {
        Vec2 c2(0, 0);
        for (int i = 0; i < profCount; ++i) { c2.x += profile[i].x; c2.y += profile[i].y; }
        c2 = c2 * (1.0f / (f32)profCount);

        Vec3 p0, f0, r0; getFrame(0.0f, p0, f0, r0);
        u32 c0 = (u32)verts.size();
        addVert(p0 + r0 * c2.x + up * c2.y, -f0, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i)
            addVert(p0 + r0 * profile[i].x + up * profile[i].y, -f0, {profile[i].x, profile[i].y}, st);
        for (int i = 0; i < profCount; ++i)
            addTri(c0, c0 + 1 + (u32)i, c0 + 1 + (u32)((i + 1) % profCount));

        Vec3 p1, f1, r1; getFrame(1.0f, p1, f1, r1);
        u32 c1 = (u32)verts.size();
        addVert(p1 + r1 * c2.x + up * c2.y, f1, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i)
            addVert(p1 + r1 * profile[i].x + up * profile[i].y, f1, {profile[i].x, profile[i].y}, st);
        for (int i = 0; i < profCount; ++i)
            addTri(c1, c1 + 1 + (u32)((i + 1) % profCount), c1 + 1 + (u32)i);
    }
}

void MeshBuilder::addExtrudedSpline(const Vec2* profile, int profCount, bool closed,
                                    const Vec3* pts, const Vec3* tans, int ptCount,
                                    const MatStyle& st, f32 uvLenScale) {
    if (ptCount < 2 || profCount < 2) return;
    Vec3 up(0, 1, 0);
    int segCount = closed ? profCount : (profCount - 1);

    f32 vPrev = 0.0f;
    for (int k = 0; k < ptCount - 1; ++k) {
        Vec3 p0 = pts[k];
        Vec3 p1 = pts[k + 1];
        f32 segLen = (p1 - p0).length();
        f32 vNext = vPrev + segLen * uvLenScale;

        Vec3 f0 = tans[k].normalized();
        Vec3 f1 = tans[k + 1].normalized();
        Vec3 r0 = f0.cross(up);
        if (r0.lengthSq() < 1e-6f) r0 = {1, 0, 0};
        else r0 = r0.normalized();
        Vec3 r1 = f1.cross(up);
        if (r1.lengthSq() < 1e-6f) r1 = {1, 0, 0};
        else r1 = r1.normalized();

        Vec3 nUp0 = r0.cross(f0).normalized();
        Vec3 nUp1 = r1.cross(f1).normalized();

        for (int i = 0; i < segCount; ++i) {
            Vec2 a = profile[i];
            Vec2 b = profile[(i + 1) % profCount];
            Vec2 edge = b - a;
            Vec2 n2 = Vec2(edge.y, -edge.x).normalized();
            Vec3 n0 = (r0 * n2.x + nUp0 * n2.y).normalized();
            Vec3 n1 = (r1 * n2.x + nUp1 * n2.y).normalized();
            f32 uLen = edge.length();

            Vec3 v0 = p0 + r0 * a.x + up * a.y;
            Vec3 v1 = p0 + r0 * b.x + up * b.y;
            Vec3 v2 = p1 + r1 * b.x + up * b.y;
            Vec3 v3 = p1 + r1 * a.x + up * a.y;

            u32 base = (u32)verts.size();
            addVert(v0, n0, {0.0f, vPrev}, st);
            addVert(v1, n0, {uLen * 2.0f, vPrev}, st);
            addVert(v2, n1, {uLen * 2.0f, vNext}, st);
            addVert(v3, n1, {0.0f, vNext}, st);
            addTri(base, base + 2, base + 1);
            addTri(base, base + 3, base + 2);
        }
        vPrev = vNext;
    }

    if (closed && profCount >= 3) {
        Vec2 c2(0, 0);
        for (int i = 0; i < profCount; ++i) { c2.x += profile[i].x; c2.y += profile[i].y; }
        c2 = c2 * (1.0f / (f32)profCount);

        Vec3 fStart = tans[0].normalized();
        Vec3 rStart = fStart.cross(up);
        if (rStart.lengthSq() < 1e-6f) rStart = {1, 0, 0};
        else rStart = rStart.normalized();
        u32 c0 = (u32)verts.size();
        addVert(pts[0] + rStart * c2.x + up * c2.y, -fStart, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i) {
            addVert(pts[0] + rStart * profile[i].x + up * profile[i].y, -fStart, {profile[i].x, profile[i].y}, st);
        }
        for (int i = 0; i < profCount; ++i) {
            addTri(c0, c0 + 1 + (u32)i, c0 + 1 + (u32)((i + 1) % profCount));
        }

        Vec3 fEnd = tans[ptCount - 1].normalized();
        Vec3 rEnd = fEnd.cross(up);
        if (rEnd.lengthSq() < 1e-6f) rEnd = {1, 0, 0};
        else rEnd = rEnd.normalized();
        u32 c1 = (u32)verts.size();
        addVert(pts[ptCount - 1] + rEnd * c2.x + up * c2.y, fEnd, {0.5f, 0.5f}, st);
        for (int i = 0; i < profCount; ++i) {
            addVert(pts[ptCount - 1] + rEnd * profile[i].x + up * profile[i].y, fEnd, {profile[i].x, profile[i].y}, st);
        }
        for (int i = 0; i < profCount; ++i) {
            addTri(c1, c1 + 1 + (u32)((i + 1) % profCount), c1 + 1 + (u32)i);
        }
    }
}

void MeshBuilder::addArchBlock(const Vec3& center, f32 width, f32 height, f32 depth,
                               f32 archRadius, f32 archHeight, int segs, const MatStyle& st) {
    f32 hw = width * 0.5f;
    f32 hd = depth * 0.5f;
    f32 y0 = center.y;
    f32 yTop = center.y + height;
    f32 ySpring = center.y + archHeight;
    f32 ar = m_min(archRadius, hw - 0.12f);

    // Side pillars
    f32 pillarW = hw - ar;
    addBox({center.x - ar - pillarW * 0.5f, y0 + height * 0.5f, center.z}, {pillarW, height, depth}, st);
    addBox({center.x + ar + pillarW * 0.5f, y0 + height * 0.5f, center.z}, {pillarW, height, depth}, st);

    // Arch spandrel segments over the opening
    for (int i = 0; i < segs; ++i) {
        f32 t0 = (f32)i / (f32)segs;
        f32 t1 = (f32)(i + 1) / (f32)segs;
        f32 a0 = PI * (1.0f - t0);
        f32 a1 = PI * (1.0f - t1);
        f32 x0 = center.x + m_cosf(a0) * ar;
        f32 ya0 = ySpring + m_sinf(a0) * ar * 0.72f;
        f32 x1 = center.x + m_cosf(a1) * ar;
        f32 ya1 = ySpring + m_sinf(a1) * ar * 0.72f;

        // Front face (+Z)
        addQuadUV({x0, ya0, center.z + hd}, {x1, ya1, center.z + hd},
                  {x1, yTop, center.z + hd}, {x0, yTop, center.z + hd},
                  {t0, 0}, {t1, 0}, {t1, 1}, {t0, 1}, st);
        // Back face (-Z)
        addQuadUV({x1, ya1, center.z - hd}, {x0, ya0, center.z - hd},
                  {x0, yTop, center.z - hd}, {x1, yTop, center.z - hd},
                  {t1, 0}, {t0, 0}, {t0, 1}, {t1, 1}, st);
        // Top cap (+Y)
        addQuad({x0, yTop, center.z + hd}, {x1, yTop, center.z + hd},
                {x1, yTop, center.z - hd}, {x0, yTop, center.z - hd},
                {0,1,0}, {t0, 0}, {t1, 1}, st);
        // Inner arch vault
        Vec3 ni = Vec3(-(m_cosf((a0 + a1) * 0.5f)), -m_sinf((a0 + a1) * 0.5f), 0).normalized();
        addQuad({x1, ya1, center.z + hd}, {x0, ya0, center.z + hd},
                {x0, ya0, center.z - hd}, {x1, ya1, center.z - hd},
                ni, {t0, 0}, {t1, 1}, st);
    }
}

GpuMesh MeshBuilder::upload() const {
    GpuMesh m;
    m.indexCount = (i32)indices.size();
    m.localBounds = bounds;
    if (verts.empty() || indices.empty()) {
        m.handle = 0;
        return m;
    }
    m.handle = gl_create_mesh(
        (const f32*)verts.data(),
        (i32)(verts.size() * (sizeof(Vertex) / sizeof(f32))),
        indices.data(),
        (i32)indices.size()
    );
    return m;
}

GpuMesh MeshBuilder::uploadScaled(f32 s) const {
    GpuMesh m;
    m.indexCount = (i32)indices.size();
    m.localBounds = {bounds.min * s, bounds.max * s};
    if (verts.empty() || indices.empty()) {
        m.handle = 0;
        return m;
    }
    Vec<Vertex> scaled;
    scaled.init();
    scaled.reserve(verts.size());
    for (usize i = 0; i < verts.size(); ++i) {
        Vertex v = verts[i];
        v.pos = v.pos * s;
        scaled.push(v);
    }
    m.handle = gl_create_mesh(
        (const f32*)scaled.data(),
        (i32)(scaled.size() * (sizeof(Vertex) / sizeof(f32))),
        indices.data(),
        (i32)indices.size()
    );
    scaled.freeAll();
    return m;
}

void MeshBuilder::updateGpu(GpuMesh& m) const {
    m.indexCount = (i32)indices.size();
    m.localBounds = bounds;
    if (verts.empty() || indices.empty()) return;
    if (m.handle == 0) {
        m.handle = gl_create_mesh(
            (const f32*)verts.data(),
            (i32)(verts.size() * (sizeof(Vertex) / sizeof(f32))),
            indices.data(),
            (i32)indices.size()
        );
    } else {
        gl_update_mesh(
            m.handle,
            (const f32*)verts.data(),
            (i32)(verts.size() * (sizeof(Vertex) / sizeof(f32))),
            indices.data(),
            (i32)indices.size()
        );
    }
}
