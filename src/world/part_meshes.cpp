#include "world/part_meshes.hpp"
#include "world/track_graph.hpp"

// Exact track cross-section profiles:
// Local track convention: tracks run along +Z from z=0 (port 0) forward.
// Right = -X when facing +Z? Remember: fwd=(0,0,1), up=(0,1,0), fwd.cross(up) = (-1, 0, 0).
// So profile x>0 is LEFT side (-X) and x<0 is RIGHT side (+X), symmetric tracks don't care!

static const Vec2 MARKLIN_BALLAST_PROF[] = {
    {-0.52f, 0.0f}, {0.52f, 0.0f}, {0.38f, 0.105f}, {-0.38f, 0.105f}
};
static const Vec2 BRIO_WOOD_PROF[] = {
    // Classic rounded-bevel Scandinavian beechwood bed with recessed wheel grooves
    {-0.46f, 0.0f},
    { 0.46f, 0.0f},
    { 0.46f, 0.115f},
    { 0.44f, 0.138f},
    { 0.405f, 0.145f},
    { 0.305f, 0.145f},
    { 0.285f, 0.095f}, // left groove
    { 0.145f, 0.095f},
    { 0.125f, 0.145f},
    {-0.125f, 0.145f},
    {-0.145f, 0.095f}, // right groove
    {-0.285f, 0.095f},
    {-0.305f, 0.145f},
    {-0.405f, 0.145f},
    {-0.44f, 0.138f},
    {-0.46f, 0.115f}
};
static const Vec2 RAIL_PROF_L[] = {
    {0.18f, 0.105f}, {0.23f, 0.105f}, {0.225f, 0.155f}, {0.185f, 0.155f}
};
static const Vec2 RAIL_PROF_R[] = {
    {-0.23f, 0.105f}, {-0.18f, 0.105f}, {-0.185f, 0.155f}, {-0.225f, 0.155f}
};
static const Vec2 BLADE_PROF[] = {
    {-0.055f, 0.112f}, {0.055f, 0.112f}, {0.045f, 0.165f}, {-0.045f, 0.165f}
};

// Authentic Brio puzzle connector cue (female keyhole socket at port 0, male round peg + seam at port 1)
static void addBrioJoint(MeshBuilder& bed, MeshBuilder& extra, const Vec3& pos, const Vec3& dir, bool isMale) {
    Vec3 fwd = dir.normalized();
    f32 yaw = m_atan2f(fwd.x, fwd.z);
    MatStyle woodPeg = MatStyle::wood(0xFBF4E8u, 0.50f, 0.65f);
    MatStyle socketCol = MatStyle::matte(0x826342u, 0.88f);
    MatStyle seamCol = MatStyle::matte(0x6D5236u, 0.90f);
    if (isMale) {
        // Round wooden peg protruding from end + subtle hairline seam
        bed.addCylinder({pos.x + fwd.x * 0.10f, pos.y + 0.068f, pos.z + fwd.z * 0.10f}, 0.088f, 0.088f, 0.125f, 12, 1, woodPeg);
        extra.addBoxRotated({pos.x + fwd.x * 0.03f, pos.y + 0.072f, pos.z + fwd.z * 0.03f}, {0.092f, 0.122f, 0.075f}, yaw, woodPeg);
        extra.addBoxRotated({pos.x + fwd.x * 0.004f, pos.y + 0.146f, pos.z + fwd.z * 0.004f}, {0.84f, 0.006f, 0.014f}, yaw, seamCol);
    } else {
        // Recessed keyhole socket cutout cue on top face (distinct heights to avoid Z-fighting)
        extra.addBoxRotated({pos.x + fwd.x * 0.055f, pos.y + 0.1435f, pos.z + fwd.z * 0.055f}, {0.095f, 0.008f, 0.11f}, yaw, socketCol);
        extra.addCylinder({pos.x + fwd.x * 0.135f, pos.y + 0.1445f, pos.z + fwd.z * 0.135f}, 0.085f, 0.085f, 0.010f, 10, 1, socketCol);
    }
}

// Smooth parabolic glossy red Brio bridge arch with vertical struts and base side beam
static void addBrioRedArch(MeshBuilder& extra, f32 xSide, f32 z0, f32 z1, f32 yDeck, f32 archH) {
    MatStyle red = MatStyle::paint(0xD92020u, 0.24f, 0.06f);
    MatStyle redDark = MatStyle::paint(0xB81818u, 0.28f, 0.04f);
    f32 span = z1 - z0;
    f32 zMid = (z0 + z1) * 0.5f;
    // Solid side beam along deck
    extra.addBox({xSide, yDeck + 0.12f, zMid}, {0.11f, 0.22f, span}, redDark);
    const int segs = 10;
    for (int i = 0; i < segs; ++i) {
        f32 t0 = (f32)i / (f32)segs;
        f32 t1 = (f32)(i + 1) / (f32)segs;
        f32 u0 = t0 * 2.0f - 1.0f;
        f32 u1 = t1 * 2.0f - 1.0f;
        f32 za = z0 + span * t0;
        f32 zb = z0 + span * t1;
        f32 ya = yDeck + 0.18f + archH * (1.0f - u0 * u0);
        f32 yb = yDeck + 0.18f + archH * (1.0f - u1 * u1);
        f32 dz = zb - za;
        f32 dy = yb - ya;
        f32 segLen = m_sqrtf(dz * dz + dy * dy);
        f32 pitch = -m_atan2f(dy, dz);
        extra.setTransform(Mat4::translate({xSide, (ya + yb) * 0.5f, (za + zb) * 0.5f}) * Mat4::rotateX(pitch));
        extra.addBox({0, 0, 0}, {0.12f, 0.13f, segLen + 0.045f}, red);
        extra.resetTransform();
    }
    // 5 vertical struts connecting side beam up to the red arch
    for (int i = 1; i <= 5; ++i) {
        f32 t = (f32)i / 6.0f;
        f32 u = t * 2.0f - 1.0f;
        f32 zs = z0 + span * t;
        f32 yTop = yDeck + 0.18f + archH * (1.0f - u * u);
        f32 h = yTop - (yDeck + 0.14f);
        if (h > 0.08f) {
            extra.addBox({xSide, yDeck + 0.14f + h * 0.5f, zs}, {0.085f, h, 0.095f}, red);
        }
    }
}

// Smooth hollow semicircular vaulted tube with vertical lower side walls & annular end caps
static void addVaultTube(MeshBuilder& mb, const Vec3& center, f32 depth, f32 yWallH,
                         f32 rIn, f32 rOut, int segs, const MatStyle& st) {
    f32 z0 = center.z - depth * 0.5f;
    f32 z1 = center.z + depth * 0.5f;
    f32 cx = center.x;
    f32 cy = center.y + yWallH;

    if (yWallH > 0.001f) {
        f32 wallW = rOut - rIn;
        f32 wallX = 0.5f * (rIn + rOut);
        mb.addBox({cx - wallX, center.y + yWallH * 0.5f, center.z}, {wallW, yWallH, depth}, st);
        mb.addBox({cx + wallX, center.y + yWallH * 0.5f, center.z}, {wallW, yWallH, depth}, st);
    }

    for (int i = 0; i < segs; ++i) {
        f32 a0 = PI * (f32)i / (f32)segs;
        f32 a1 = PI * (f32)(i + 1) / (f32)segs;
        f32 am = 0.5f * (a0 + a1);
        f32 c0 = m_cosf(a0), s0 = m_sinf(a0);
        f32 c1 = m_cosf(a1), s1 = m_sinf(a1);
        Vec3 nOut(m_cosf(am), m_sinf(am), 0.0f);
        Vec3 nIn(-nOut.x, -nOut.y, 0.0f);

        Vec3 o0_z0(cx + c0 * rOut, cy + s0 * rOut, z0);
        Vec3 o0_z1(cx + c0 * rOut, cy + s0 * rOut, z1);
        Vec3 o1_z0(cx + c1 * rOut, cy + s1 * rOut, z0);
        Vec3 o1_z1(cx + c1 * rOut, cy + s1 * rOut, z1);

        Vec3 i0_z0(cx + c0 * rIn, cy + s0 * rIn, z0);
        Vec3 i0_z1(cx + c0 * rIn, cy + s0 * rIn, z1);
        Vec3 i1_z0(cx + c1 * rIn, cy + s1 * rIn, z0);
        Vec3 i1_z1(cx + c1 * rIn, cy + s1 * rIn, z1);

        mb.addQuad(o0_z1, o0_z0, o1_z0, o1_z1, nOut, {0, 0}, {depth, 0.25f}, st);
        mb.addQuad(i0_z0, i0_z1, i1_z1, i1_z0, nIn,  {0, 0}, {depth, 0.25f}, st);
        mb.addQuad(i0_z1, o0_z1, o1_z1, i1_z1, {0, 0,  1}, {0, 0}, {0.25f, 0.25f}, st);
        mb.addQuad(o0_z0, i0_z0, i1_z0, o1_z0, {0, 0, -1}, {0, 0}, {0.25f, 0.25f}, st);
    }
}

static void addStraightTrackGeo(MeshBuilder& bed, MeshBuilder& rails, bool marklin, const Vec3& p0, const Vec3& p1) {
    f32 len = (p1 - p0).length();
    if (marklin) {
        MatStyle ballSt = {rgba_hex(0xD4D2CCu), 0.94f, 0.0f, 1.0f};
        bed.addExtrudedSegment(MARKLIN_BALLAST_PROF, 4, true, p0, p1, ballSt, 1.2f);
        // Steel rails + cross-ties + center studs
        MatStyle steel = MatStyle::metal(0xD4DAE2u, 0.18f, 0.92f);
        MatStyle tie = MatStyle::matte(0x3B3028u, 0.85f);
        rails.addExtrudedSegment(RAIL_PROF_L, 4, true, p0, p1, steel, 0.5f);
        rails.addExtrudedSegment(RAIL_PROF_R, 4, true, p0, p1, steel, 0.5f);
        Vec3 fwd = (p1 - p0).normalized();
        f32 yaw = m_atan2f(fwd.x, fwd.z);
        int ties = m_max(2, (int)(len / 0.24f));
        for (int i = 0; i <= ties; ++i) {
            f32 t = (f32)i / (f32)ties;
            Vec3 c = v3_lerp(p0, p1, t);
            rails.addBoxRotated({c.x, c.y + 0.106f, c.z}, {0.56f, 0.025f, 0.065f}, yaw, tie);
            // Center contact stud (Märklin mittledare)
            rails.addBoxRotated({c.x, c.y + 0.122f, c.z}, {0.032f, 0.020f, 0.032f}, yaw, MatStyle::metal(0xC5A869u, 0.28f, 0.85f));
        }
    } else {
        MatStyle woodSt = MatStyle::wood(0xFBF4E8u, 0.52f, 0.65f);
        bed.addExtrudedSegment(BRIO_WOOD_PROF, 16, true, p0, p1, woodSt, 0.6f);
        // Subtle darker beechwood groove-bottom shading strips
        Vec3 fwd = (p1 - p0).normalized();
        Vec3 right = {fwd.z, 0.0f, -fwd.x};
        f32 yaw = m_atan2f(fwd.x, fwd.z);
        Vec3 mid = v3_lerp(p0, p1, 0.5f);
        MatStyle groove = MatStyle::matte(0xB89362u, 0.82f);
        const f32 gxs[] = {-0.215f, 0.215f};
        for (f32 gx : gxs) {
            rails.addBoxRotated({mid.x + right.x * gx, mid.y + 0.097f, mid.z + right.z * gx}, {0.115f, 0.006f, len}, yaw, groove);
        }
        // Keyhole socket at p0 & round wooden peg at p1
        addBrioJoint(bed, rails, p0, fwd, false);
        addBrioJoint(bed, rails, p1, fwd, true);
    }
}

static void addArcTrackGeo(MeshBuilder& bed, MeshBuilder& rails, bool marklin,
                           const Vec3& center, f32 radius, f32 startAngle, f32 sweepAngle, int segs = 16) {
    if (marklin) {
        MatStyle ballSt = {rgba_hex(0xD4D2CCu), 0.94f, 0.0f, 1.0f};
        bed.addExtrudedArc(MARKLIN_BALLAST_PROF, 4, true, center, radius, startAngle, sweepAngle, segs, ballSt, 1.2f);
        MatStyle steel = MatStyle::metal(0xD4DAE2u, 0.18f, 0.92f);
        MatStyle tie = MatStyle::matte(0x3B3028u, 0.85f);
        rails.addExtrudedArc(RAIL_PROF_L, 4, true, center, radius, startAngle, sweepAngle, segs, steel, 0.5f);
        rails.addExtrudedArc(RAIL_PROF_R, 4, true, center, radius, startAngle, sweepAngle, segs, steel, 0.5f);
        f32 arcLen = m_fabsf(sweepAngle) * radius;
        int ties = m_max(3, (int)(arcLen / 0.25f));
        for (int i = 0; i <= ties; ++i) {
            f32 t = (f32)i / (f32)ties;
            f32 a = startAngle + sweepAngle * t;
            Vec3 c(center.x + m_cosf(a) * radius, center.y + 0.106f, center.z + m_sinf(a) * radius);
            f32 sign = sweepAngle >= 0 ? 1.0f : -1.0f;
            Vec3 fwd(-m_sinf(a) * sign, 0, m_cosf(a) * sign);
            f32 yaw = m_atan2f(fwd.x, fwd.z);
            rails.addBoxRotated(c, {0.56f, 0.025f, 0.065f}, yaw, tie);
            rails.addBoxRotated({c.x, center.y + 0.122f, c.z}, {0.032f, 0.020f, 0.032f}, yaw, MatStyle::metal(0xC5A869u, 0.28f, 0.85f));
        }
    } else {
        MatStyle woodSt = MatStyle::wood(0xFBF4E8u, 0.52f, 0.65f);
        bed.addExtrudedArc(BRIO_WOOD_PROF, 16, true, center, radius, startAngle, sweepAngle, segs, woodSt, 0.6f);
        // Subtle darker beechwood groove-bottom strips along the arc
        MatStyle groove = MatStyle::matte(0xB89362u, 0.82f);
        f32 sign = sweepAngle >= 0 ? 1.0f : -1.0f;
        f32 stepLen = (m_fabsf(sweepAngle) * radius) / (f32)segs;
        for (int i = 0; i < segs; ++i) {
            f32 t = ((f32)i + 0.5f) / (f32)segs;
            f32 a = startAngle + sweepAngle * t;
            Vec3 fwd(-m_sinf(a) * sign, 0, m_cosf(a) * sign);
            f32 yaw = m_atan2f(fwd.x, fwd.z);
            const f32 radOffs[] = {-0.215f, 0.215f};
            for (f32 ro : radOffs) {
                f32 rr = radius + ro;
                f32 gy = center.y + 0.0975f + (f32)(i & 1) * 0.0014f;
                rails.addBoxRotated({center.x + m_cosf(a) * rr, gy, center.z + m_sinf(a) * rr},
                                    {0.115f, 0.006f, stepLen + 0.012f}, yaw, groove);
            }
        }
        // Keyhole socket at start & wooden peg at end
        Vec3 p0(center.x + m_cosf(startAngle) * radius, center.y, center.z + m_sinf(startAngle) * radius);
        Vec3 d0(-m_sinf(startAngle) * sign, 0, m_cosf(startAngle) * sign);
        f32 endA = startAngle + sweepAngle;
        Vec3 p1(center.x + m_cosf(endA) * radius, center.y, center.z + m_sinf(endA) * radius);
        Vec3 d1(-m_sinf(endA) * sign, 0, m_cosf(endA) * sign);
        addBrioJoint(bed, rails, p0, d0, false);
        addBrioJoint(bed, rails, p1, d1, true);
    }
}

static void addSupportPier(MeshBuilder& extra, bool marklin, const Vec3& xzPos, f32 topY, f32 yaw = 0.0f) {
    extra.setTransform(Mat4::translate({xzPos.x, 0.0f, xzPos.z}) * Mat4::rotateY(yaw));
    if (marklin) {
        MatStyle foot = MatStyle::matte(0x5B6068u, 0.90f);
        MatStyle shaft = MatStyle::matte(0x888B91u, 0.82f);
        MatStyle cap = MatStyle::matte(0x475569u, 0.72f);
        f32 bodyH = m_max(0.12f, topY - 0.18f);
        extra.addBox({0, 0.06f, 0}, {1.26f, 0.12f, 0.62f}, foot);
        extra.addBox({0, 0.12f + bodyH * 0.5f, 0}, {0.98f, bodyH, 0.44f}, shaft);
        extra.addBox({0, topY - 0.05f, 0}, {1.16f, 0.10f, 0.54f}, cap);
    } else {
        // Faceted dark-grey molded plastic Brio rock pier tapering up to a beechwood track cradle
        MatStyle rockDark = MatStyle::paint(0x5D646Cu, 0.36f, 0.03f);
        MatStyle rockMid  = MatStyle::paint(0x6E767Fu, 0.36f, 0.03f);
        MatStyle cradleWood = MatStyle::wood(0xF5E7CEu, 0.54f);
        f32 bodyH = m_max(0.18f, topY - 0.12f);
        // Wide faceted base rock skirt
        extra.addBeveledBox({0, bodyH * 0.24f, 0}, {1.36f, bodyH * 0.52f, 0.84f}, 0.14f, rockDark);
        // Stepped angular rock faces
        extra.addBeveledBox({-0.18f, bodyH * 0.54f, 0.04f}, {1.06f, bodyH * 0.56f, 0.64f}, 0.13f, rockMid);
        extra.addBeveledBox({ 0.22f, bodyH * 0.48f, -0.05f}, {0.96f, bodyH * 0.50f, 0.62f}, 0.12f, rockDark);
        extra.addBeveledBox({0, bodyH * 0.82f, 0}, {1.04f, bodyH * 0.36f, 0.56f}, 0.09f, rockMid);
        // Molded side rock ledges
        extra.addBeveledBox({-0.58f, 0.16f, 0.16f}, {0.36f, 0.32f, 0.38f}, 0.09f, rockMid);
        extra.addBeveledBox({ 0.56f, 0.14f, -0.14f}, {0.34f, 0.28f, 0.36f}, 0.08f, rockDark);
        // Beechwood cradle saddle at top
        extra.addBox({0, topY - 0.06f, 0}, {1.06f, 0.12f, 0.52f}, cradleWood);
        extra.addBox({-0.48f, topY + 0.02f, 0}, {0.10f, 0.08f, 0.52f}, cradleWood);
        extra.addBox({ 0.48f, topY + 0.02f, 0}, {0.10f, 0.08f, 0.52f}, cradleWood);
    }
    extra.resetTransform();
}

static void addRampTrackGeo(MeshBuilder& bed, MeshBuilder& extra, bool marklin, f32 len, f32 elev, bool withPier) {
    const int segs = 12;
    MatStyle ballSt = {rgba_hex(0xD4D2CCu), 0.94f, 0.0f, 1.0f};
    MatStyle woodSt = MatStyle::wood(0xFBF4E8u, 0.52f, 0.65f);
    MatStyle steel = MatStyle::metal(0xD4DAE2u, 0.18f, 0.92f);
    MatStyle tie = MatStyle::matte(0x3B3028u, 0.85f);
    MatStyle girder = marklin ? MatStyle::metal(0x475569u, 0.45f, 0.65f) : MatStyle::wood(0xE8D4B4u, 0.58f);

    for (int i = 0; i < segs; ++i) {
        f32 t0 = (f32)i / (f32)segs;
        f32 t1 = (f32)(i + 1) / (f32)segs;
        Vec3 p0(0, elev * m_smoothstep(t0), len * t0);
        Vec3 p1(0, elev * m_smoothstep(t1), len * t1);
        Vec3 mid = v3_lerp(p0, p1, 0.5f);
        Vec3 d = p1 - p0;
        f32 segLen = d.length();
        f32 pitch = -m_atan2f(d.y, m_max(d.z, 1e-4f));

        if (marklin) {
            bed.addExtrudedSegment(MARKLIN_BALLAST_PROF, 4, true, p0, p1, ballSt, 1.2f);
            extra.addExtrudedSegment(RAIL_PROF_L, 4, true, p0, p1, steel, 0.5f);
            extra.addExtrudedSegment(RAIL_PROF_R, 4, true, p0, p1, steel, 0.5f);
            // Underside structural girder so suspended ramp looks solid
            extra.setTransform(Mat4::translate({mid.x, mid.y - 0.03f, mid.z}) * Mat4::rotateX(pitch));
            extra.addBox({0, 0, 0}, {0.92f, 0.07f, segLen + 0.02f}, girder);
            // Two pitched cross-ties per segment
            const f32 toffs[] = {-0.25f, 0.25f};
            for (f32 tf : toffs) {
                extra.addBox({0, 0.14f, tf * segLen}, {0.56f, 0.025f, 0.065f}, tie);
                extra.addBox({0, 0.156f, tf * segLen}, {0.032f, 0.020f, 0.032f}, MatStyle::metal(0xC5A869u, 0.28f, 0.85f));
            }
            extra.resetTransform();
        } else {
            bed.addExtrudedSegment(BRIO_WOOD_PROF, 16, true, p0, p1, woodSt, 0.6f);
            extra.setTransform(Mat4::translate({mid.x, mid.y - 0.03f, mid.z}) * Mat4::rotateX(pitch));
            extra.addBox({0, 0, 0}, {0.88f, 0.07f, segLen + 0.02f}, girder);
            extra.resetTransform();
        }
    }
    if (!marklin) {
        addBrioJoint(bed, extra, {0, 0, 0}, {0, 0, 1}, false);
        addBrioJoint(bed, extra, {0, elev, len}, {0, 0, 1}, true);
    }

    if (withPier) {
        addSupportPier(extra, marklin, {0, 0, len - 0.34f}, elev - 0.02f, 0.0f);
    }
}

// Left curve of 45 deg starting at (0,0,0) facing +Z:
// Arc center is at (+RAW_CURVE_R, 0, 0), startAngle = PI, sweepAngle = -PI/4
// (wait: angle PI -> (R,0,0)+(-R,0,0)=(0,0,0); angle PI - PI/4 -> (R-R/sqrt2, 0, +R/sqrt2) = (+D_OFFSET, 0, +RAW_L_BASE)!)
// That curves toward +X (which is LEFT when facing +Z in right-handed OpenGL coords: +Z x +Y = -X right, +X left!)
// Signature iconic shiny chrome magnetic coupling dome on Brio trains & wagons
static void addBrioMagnet(MeshBuilder& b, const Vec3& pos, f32 zDir) {
    MatStyle collar = MatStyle::paint(0x181A1Eu, 0.28f, 0.12f);
    MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
    b.addCylinder({pos.x, pos.y, pos.z + zDir * 0.03f}, 0.068f, 0.068f, 0.065f, 12, 2, collar);
    b.addSphere({pos.x, pos.y, pos.z + zDir * 0.068f}, 0.075f, 8, 12, chrome);
}

static void buildLocoMesh(PartMeshEntry& e, bool marklin, i32 idx) {
    MeshBuilder b, g; b.init(); g.init();
    MatStyle dark = MatStyle::matte(0x1C1E22u, 0.72f);
    MatStyle steel = MatStyle::metal(0xCDD3DCu, 0.24f, 0.88f);
    MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
    MatStyle brass = MatStyle::metal(0xE0B84Cu, 0.22f, 0.90f);
    MatStyle win = MatStyle::glass(0x1E3A54u, 0.08f);
    MatStyle headlight = MatStyle::matte(0xFFF6C2u, 0.15f);

    u32 bodyColsM[] = {0x1E2228u, 0xE25B17u, 0x1E4E96u, 0xC6CDD6u};
    u32 roofColsM[] = {0x2B2F36u, 0x3D434Cu, 0xE86C1Fu, 0x205295u};
    u32 bodyColsB[] = {0xD92020u, 0x1F8F3Eu, 0xF5C218u, 0x1E5AB8u};

    f32 yBase = RAW_TRACK_TOP_Y + 0.02f;

    // Chassis + buffers (Märklin) OR silver magnets (Brio)
    b.addBox({0, yBase + 0.15f, 0}, {0.52f, 0.14f, 1.30f}, marklin ? dark : MatStyle::paint(0x15171Au, 0.26f, 0.08f));
    if (marklin) {
        const int sides[2] = {-1, 1};
        for (int side : sides) {
            b.addCylinder({side * 0.17f, yBase + 0.16f, 0.69f}, 0.045f, 0.045f, 0.09f, 8, 2, steel);
            b.addCylinder({side * 0.17f, yBase + 0.16f, -0.69f}, 0.045f, 0.045f, 0.09f, 8, 2, steel);
        }
        // Red bufferbeam for German/Swedish character
        b.addBox({0, yBase + 0.15f, 0.65f}, {0.52f, 0.13f, 0.05f}, MatStyle::paint(0xC92A2Au, 0.35f));
        b.addBox({0, yBase + 0.15f, -0.65f}, {0.52f, 0.13f, 0.05f}, MatStyle::paint(0xC92A2Au, 0.35f));
    } else {
        addBrioMagnet(b, {0, yBase + 0.15f,  0.65f},  1.0f);
        addBrioMagnet(b, {0, yBase + 0.15f, -0.65f}, -1.0f);
    }

    // Wheels
    f32 zAxles[] = {-0.40f, 0.0f, 0.40f};
    for (f32 za : zAxles) {
        if (marklin) {
            MatStyle whCol = (idx == 0 ? MatStyle::paint(0xC92A2Au, 0.38f) : dark);
            b.addCylinder({ 0.25f, yBase + 0.11f, za}, 0.125f, 0.125f, 0.06f, 14, 0, whCol);
            b.addCylinder({-0.25f, yBase + 0.11f, za}, 0.125f, 0.125f, 0.06f, 14, 0, whCol);
            b.addCylinder({ 0.275f, yBase + 0.11f, za}, 0.06f, 0.06f, 0.03f, 10, 0, steel);
            b.addCylinder({-0.275f, yBase + 0.11f, za}, 0.06f, 0.06f, 0.03f, 10, 0, steel);
        } else {
            // Chunky glossy Brio toy wheels with chrome hubs (red on steam locos, black on modern trains)
            MatStyle whCol = (idx <= 1) ? MatStyle::paint(0xD92020u, 0.24f, 0.05f) : MatStyle::paint(0x1A1D22u, 0.28f, 0.06f);
            b.addCylinder({ 0.26f, yBase + 0.115f, za}, 0.13f, 0.13f, 0.075f, 14, 0, whCol);
            b.addCylinder({-0.26f, yBase + 0.115f, za}, 0.13f, 0.13f, 0.075f, 14, 0, whCol);
            b.addCylinder({ 0.295f, yBase + 0.115f, za}, 0.048f, 0.048f, 0.025f, 10, 0, chrome);
            b.addCylinder({-0.295f, yBase + 0.115f, za}, 0.048f, 0.048f, 0.025f, 10, 0, chrome);
        }
    }

    if (idx == 0 || (!marklin && idx == 1)) {
        // Steam Locomotive (BR 89 / Classic Brio Red or Green Steam Loco)
        u32 colHex = marklin ? bodyColsM[0] : bodyColsB[idx];
        MatStyle bodySt = marklin ? MatStyle::metal(colHex, 0.30f, 0.65f) : MatStyle::paint(colHex, 0.20f, 0.05f);
        MatStyle blackGloss = MatStyle::paint(0x181A1Eu, 0.24f, 0.08f);
        MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.05f);
        // Boiler cylinder
        b.addCylinder({0, yBase + 0.42f, 0.22f}, 0.23f, 0.23f, 0.72f, 16, 2, (!marklin && idx == 1) ? blackGloss : bodySt);
        // Front smokebox ring on Brio steam engines
        if (!marklin) {
            b.addCylinder({0, yBase + 0.42f, 0.57f}, 0.21f, 0.21f, 0.06f, 16, 2, (idx == 0) ? blackGloss : redGloss);
        }
        // Smokestack
        b.addCylinder({0, yBase + 0.70f, 0.46f}, 0.065f, 0.095f, 0.26f, 12, 1, marklin ? dark : (idx == 0 ? blackGloss : redGloss));
        if (!marklin && idx == 1) {
            b.addCylinder({0, yBase + 0.84f, 0.46f}, 0.11f, 0.11f, 0.05f, 12, 1, redGloss);
        }
        // Steam dome
        b.addSphere({0, yBase + 0.64f, 0.16f}, 0.095f, 8, 12, marklin ? bodySt : (idx == 0 ? MatStyle::paint(0x181A1Eu, 0.24f) : brass));
        // Brass boiler bands & side handrails for Märklin BR 89 steam locomotive
        if (marklin && idx == 0) {
            const f32 bzs[] = {0.04f, 0.34f};
            for (f32 bz : bzs) {
                b.addCylinder({0, yBase + 0.42f, bz}, 0.238f, 0.238f, 0.03f, 16, 2, brass);
            }
            const f32 hxs[] = {-0.245f, 0.245f};
            for (f32 hx : hxs) {
                b.addCylinder({hx, yBase + 0.49f, 0.22f}, 0.012f, 0.012f, 0.64f, 6, 2, brass);
            }
        }
        // Cab at rear
        if (!marklin && idx == 1) {
            // Classic open-cab green Brio steam loco with cute tiny wooden driver figure peeking out
            b.addBox({0, yBase + 0.38f, -0.34f}, {0.54f, 0.32f, 0.52f}, bodySt);
            b.addBox({0, yBase + 0.58f, -0.09f}, {0.54f, 0.28f, 0.08f}, bodySt);
            const f32 pxs[] = {-0.23f, 0.23f};
            for (f32 px : pxs) {
                b.addBox({px, yBase + 0.66f, -0.55f}, {0.07f, 0.28f, 0.07f}, bodySt);
            }
            // Wooden driver peg figure
            b.addCylinder({0, yBase + 0.52f, -0.36f}, 0.075f, 0.065f, 0.16f, 8, 1, MatStyle::paint(0x2563EBu, 0.32f));
            b.addSphere({0, yBase + 0.65f, -0.36f}, 0.075f, 8, 8, MatStyle::wood(0xF5D2B2u, 0.42f));
            b.addCylinder({0, yBase + 0.72f, -0.36f}, 0.078f, 0.070f, 0.04f, 8, 1, redGloss);
            b.addBeveledBox({0, yBase + 0.80f, -0.34f}, {0.62f, 0.08f, 0.62f}, 0.025f, redGloss);
        } else {
            b.addBox({0, yBase + 0.50f, -0.34f}, {0.54f, 0.56f, 0.52f}, bodySt);
            if (!marklin) {
                b.addBeveledBox({0, yBase + 0.80f, -0.34f}, {0.62f, 0.085f, 0.62f}, 0.025f, blackGloss);
            } else {
                b.addBox({0, yBase + 0.80f, -0.34f}, {0.60f, 0.07f, 0.60f}, MatStyle::matte(0x2B2F36u, 0.55f));
            }
            // Cab windows
            b.addBox({0, yBase + 0.58f, -0.075f}, {0.38f, 0.22f, 0.03f}, win);
            b.addBox({ 0.275f, yBase + 0.58f, -0.34f}, {0.03f, 0.22f, 0.28f}, win);
            b.addBox({-0.275f, yBase + 0.58f, -0.34f}, {0.03f, 0.22f, 0.28f}, win);
        }
        // Headlight lens
        g.addCylinder({0, yBase + 0.34f, 0.60f}, 0.065f, 0.065f, 0.05f, 10, 2, headlight);
        g.addCylinder({ 0.16f, yBase + 0.26f, 0.66f}, 0.042f, 0.042f, 0.04f, 10, 2, headlight);
        g.addCylinder({-0.16f, yBase + 0.26f, 0.66f}, 0.042f, 0.042f, 0.04f, 10, 2, headlight);
    } else if (idx == 3 && marklin) {
        // Sleek Swedish X2000 High-Speed Train Nose!
        MatStyle silver = MatStyle::metal(0xD2D8E0u, 0.22f, 0.72f);
        MatStyle blueBand = MatStyle::paint(0x174EA6u, 0.28f, 0.1f);
        b.addBox({0, yBase + 0.42f, -0.08f}, {0.54f, 0.48f, 1.08f}, silver);
        b.addBox({0, yBase + 0.32f, 0.56f}, {0.52f, 0.26f, 0.30f}, silver);
        b.addBoxRotated({0, yBase + 0.52f, 0.48f}, {0.48f, 0.20f, 0.32f}, 0.0f, win);
        b.addBox({0, yBase + 0.38f, -0.04f}, {0.555f, 0.10f, 1.12f}, blueBand);
        b.addBox({0, yBase + 0.68f, -0.10f}, {0.44f, 0.07f, 0.96f}, MatStyle::matte(0x334155u, 0.5f));
        // Pantograph
        b.addBox({0, yBase + 0.77f, -0.35f}, {0.32f, 0.03f, 0.18f}, steel);
        g.addBox({ 0.15f, yBase + 0.28f, 0.72f}, {0.09f, 0.05f, 0.04f}, headlight);
        g.addBox({-0.15f, yBase + 0.28f, 0.72f}, {0.09f, 0.05f, 0.04f}, headlight);
    } else if (!marklin && idx == 2) {
        // Modern Yellow BRIO World Metro Train with sloped nose & big open windows
        MatStyle yel = MatStyle::paint(0xF5C218u, 0.20f, 0.06f);
        MatStyle roofGrey = MatStyle::paint(0xCBD5E1u, 0.28f, 0.12f);
        MatStyle blackTrim = MatStyle::paint(0x1E2228u, 0.30f, 0.08f);
        b.addBeveledBox({0, yBase + 0.44f, -0.06f}, {0.54f, 0.50f, 1.08f}, 0.04f, yel);
        // Sloped front & rear nose block
        b.setTransform(Mat4::translate({0, yBase + 0.38f, 0.49f}) * Mat4::rotateX(-0.34f));
        b.addBeveledBox({0, 0, 0}, {0.52f, 0.40f, 0.24f}, 0.035f, yel);
        b.resetTransform();
        b.addBox({0, yBase + 0.24f, 0.60f}, {0.52f, 0.10f, 0.06f}, blackTrim);
        // Rounded silver-grey roof
        b.addBeveledBox({0, yBase + 0.71f, -0.05f}, {0.50f, 0.08f, 1.02f}, 0.03f, roofGrey);
        // Wide dark metro side windows & crisp windshield
        b.addBox({0, yBase + 0.52f, 0.57f}, {0.42f, 0.18f, 0.04f}, win);
        b.addBox({0, yBase + 0.52f, -0.605f}, {0.42f, 0.20f, 0.03f}, win);
        const f32 mzs[] = {-0.34f, 0.0f, 0.32f};
        for (f32 mz : mzs) {
            b.addBox({ 0.275f, yBase + 0.50f, mz}, {0.03f, 0.22f, 0.22f}, win);
            b.addBox({-0.275f, yBase + 0.50f, mz}, {0.03f, 0.22f, 0.22f}, win);
        }
        g.addCylinder({ 0.16f, yBase + 0.28f, 0.635f}, 0.045f, 0.045f, 0.04f, 10, 2, headlight);
        g.addCylinder({-0.16f, yBase + 0.28f, 0.635f}, 0.045f, 0.045f, 0.04f, 10, 2, headlight);
    } else if (!marklin && idx == 3) {
        // Modern Blue BRIO Diesel/Cargo Engine with sloped nose & crisp white stripe
        MatStyle blue = MatStyle::paint(0x1E5AB8u, 0.20f, 0.06f);
        MatStyle white = MatStyle::paint(0xF8FAFCu, 0.24f, 0.04f);
        MatStyle roofDark = MatStyle::paint(0x28303Cu, 0.30f, 0.08f);
        b.addBeveledBox({0, yBase + 0.44f, -0.06f}, {0.54f, 0.50f, 1.08f}, 0.04f, blue);
        b.setTransform(Mat4::translate({0, yBase + 0.37f, 0.49f}) * Mat4::rotateX(-0.36f));
        b.addBeveledBox({0, 0, 0}, {0.52f, 0.38f, 0.24f}, 0.035f, blue);
        b.resetTransform();
        b.addBox({0, yBase + 0.30f, 0.0f}, {0.555f, 0.085f, 1.18f}, white);
        b.addBeveledBox({0, yBase + 0.71f, -0.05f}, {0.48f, 0.08f, 1.02f}, 0.03f, roofDark);
        b.addBox({0, yBase + 0.52f, 0.57f}, {0.42f, 0.18f, 0.04f}, win);
        b.addBox({0, yBase + 0.52f, -0.605f}, {0.42f, 0.20f, 0.03f}, win);
        const f32 bzs[] = {-0.34f, 0.24f};
        for (f32 bz : bzs) {
            b.addBox({ 0.275f, yBase + 0.52f, bz}, {0.03f, 0.20f, 0.26f}, win);
            b.addBox({-0.275f, yBase + 0.52f, bz}, {0.03f, 0.20f, 0.26f}, win);
        }
        g.addCylinder({ 0.16f, yBase + 0.28f, 0.635f}, 0.045f, 0.045f, 0.04f, 10, 2, headlight);
        g.addCylinder({-0.16f, yBase + 0.28f, 0.635f}, 0.045f, 0.045f, 0.04f, 10, 2, headlight);
    } else {
        // SJ Rc4 Orange Electric / T44 Diesel (Märklin)
        u32 colHex = marklin ? bodyColsM[idx] : bodyColsB[idx];
        u32 rfHex  = marklin ? roofColsM[idx] : 0x262930u;
        MatStyle bodySt = MatStyle::paint(colHex, marklin ? 0.28f : 0.24f, marklin ? 0.20f : 0.05f);
        MatStyle rfSt = MatStyle::matte(rfHex, 0.48f);

        b.addBox({0, yBase + 0.46f, 0}, {0.54f, 0.50f, 1.24f}, bodySt);
        b.addBox({0, yBase + 0.73f, 0}, {0.48f, 0.06f, 1.16f}, rfSt);
        // Stripe detail
        b.addBox({0, yBase + 0.30f, 0}, {0.555f, 0.08f, 1.26f}, MatStyle::paint(0xF8FAFCu, 0.35f));
        // Front & rear cab windows
        b.addBox({0, yBase + 0.54f, 0.625f}, {0.42f, 0.20f, 0.03f}, win);
        b.addBox({0, yBase + 0.54f, -0.625f}, {0.42f, 0.20f, 0.03f}, win);
        // Side windows
        const f32 zsa[] = {-0.40f, 0.40f}; for (f32 zs : zsa) {
            b.addBox({ 0.275f, yBase + 0.54f, zs}, {0.03f, 0.20f, 0.24f}, win);
            b.addBox({-0.275f, yBase + 0.54f, zs}, {0.03f, 0.20f, 0.24f}, win);
        }
        // Dual diamond metallic pantographs + ceramic insulators on SJ Rc4 Ellok
        if (marklin && idx == 1) {
            MatStyle ins = MatStyle::paint(0xD8D4CBu, 0.30f);
            MatStyle pMetal = MatStyle::metal(0x8D95A0u, 0.28f, 0.88f);
            const f32 pzs[] = {-0.30f, 0.30f};
            for (f32 pz : pzs) {
                // Base frame & 4 ceramic insulators
                b.addBox({0, yBase + 0.78f, pz}, {0.26f, 0.025f, 0.20f}, dark);
                const f32 ixs[] = {-0.11f, 0.11f};
                const f32 izs[] = {-0.08f, 0.08f};
                for (f32 ix : ixs) {
                    for (f32 iz : izs) {
                        b.addCylinder({ix, yBase + 0.77f, pz + iz}, 0.022f, 0.022f, 0.04f, 6, 1, ins);
                    }
                }
                // Lower & upper diamond scissor arms
                b.setTransform(Mat4::translate({0, yBase + 0.84f, pz - 0.06f}) * Mat4::rotateX(-0.72f));
                b.addBox({-0.08f, 0, 0}, {0.016f, 0.16f, 0.016f}, pMetal);
                b.addBox({ 0.08f, 0, 0}, {0.016f, 0.16f, 0.016f}, pMetal);
                b.setTransform(Mat4::translate({0, yBase + 0.84f, pz + 0.06f}) * Mat4::rotateX(0.72f));
                b.addBox({-0.08f, 0, 0}, {0.016f, 0.16f, 0.016f}, pMetal);
                b.addBox({ 0.08f, 0, 0}, {0.016f, 0.16f, 0.016f}, pMetal);
                b.setTransform(Mat4::translate({0, yBase + 0.94f, pz - 0.055f}) * Mat4::rotateX(0.68f));
                b.addBox({-0.075f, 0, 0}, {0.015f, 0.15f, 0.015f}, pMetal);
                b.addBox({ 0.075f, 0, 0}, {0.015f, 0.15f, 0.015f}, pMetal);
                b.setTransform(Mat4::translate({0, yBase + 0.94f, pz + 0.055f}) * Mat4::rotateX(-0.68f));
                b.addBox({-0.075f, 0, 0}, {0.015f, 0.15f, 0.015f}, pMetal);
                b.addBox({ 0.075f, 0, 0}, {0.015f, 0.15f, 0.015f}, pMetal);
                b.resetTransform();
                // Collector shoe bow (skena)
                b.addBox({0, yBase + 1.00f, pz}, {0.34f, 0.020f, 0.045f}, steel);
                b.addBox({0, yBase + 1.00f, pz + 0.03f}, {0.28f, 0.014f, 0.018f}, dark);
            }
            // Roof high-voltage busbar wire linking both pantographs
            b.addBox({0, yBase + 0.785f, 0}, {0.020f, 0.020f, 0.56f}, brass);
        }
        // Glowing headlights
        g.addCylinder({ 0.16f, yBase + 0.28f, 0.635f}, 0.05f, 0.05f, 0.04f, 10, 2, headlight);
        g.addCylinder({-0.16f, yBase + 0.28f, 0.635f}, 0.05f, 0.05f, 0.04f, 10, 2, headlight);
        g.addCylinder({ 0.0f,  yBase + 0.66f, 0.635f}, 0.04f, 0.04f, 0.04f, 10, 2, headlight);
    }

    e.base = b.uploadScaled(PART_SCALE); e.baseTex = TEX_WHITE;
    e.glowMesh = g.uploadScaled(PART_SCALE);
    b.freeAll(); g.freeAll();
}

static void buildWagonMesh(PartMeshEntry& e, bool marklin, i32 partId) {
    MeshBuilder b; b.init();
    f32 yBase = RAW_TRACK_TOP_Y + 0.02f;
    MatStyle dark = MatStyle::matte(0x1E2024u, 0.72f);
    MatStyle blackGloss = MatStyle::paint(0x181A1Eu, 0.26f, 0.08f);
    MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
    MatStyle win = MatStyle::glass(0x264663u, 0.08f);

    // Base frame + 2 axles + couplers/magnets
    b.addBox({0, yBase + 0.14f, 0}, {0.50f, 0.11f, 1.06f}, marklin ? dark : blackGloss);
    const f32 zaa[] = {-0.32f, 0.32f};
    for (f32 za : zaa) {
        if (marklin) {
            b.addCylinder({ 0.24f, yBase + 0.10f, za}, 0.105f, 0.105f, 0.05f, 12, 0, dark);
            b.addCylinder({-0.24f, yBase + 0.10f, za}, 0.105f, 0.105f, 0.05f, 12, 0, dark);
        } else {
            bool redWh = (partId == PART_WAGON_TIMBER || partId == PART_WAGON_TANK || partId == PART_WAGON_MAIL);
            MatStyle wh = redWh ? MatStyle::paint(0xD92020u, 0.24f, 0.05f) : MatStyle::paint(0x1A1D22u, 0.28f, 0.06f);
            b.addCylinder({ 0.25f, yBase + 0.11f, za}, 0.125f, 0.125f, 0.072f, 14, 0, wh);
            b.addCylinder({-0.25f, yBase + 0.11f, za}, 0.125f, 0.125f, 0.072f, 14, 0, wh);
            b.addCylinder({ 0.285f, yBase + 0.11f, za}, 0.045f, 0.045f, 0.025f, 10, 0, chrome);
            b.addCylinder({-0.285f, yBase + 0.11f, za}, 0.045f, 0.045f, 0.025f, 10, 0, chrome);
        }
    }
    if (marklin) {
        b.addCylinder({0, yBase + 0.14f, 0.56f}, 0.035f, 0.035f, 0.08f, 8, 2, MatStyle::metal(0x8E95A0u));
        b.addCylinder({0, yBase + 0.14f, -0.56f}, 0.035f, 0.035f, 0.08f, 8, 2, MatStyle::metal(0x8E95A0u));
    } else {
        addBrioMagnet(b, {0, yBase + 0.14f,  0.53f},  1.0f);
        addBrioMagnet(b, {0, yBase + 0.14f, -0.53f}, -1.0f);
    }

    switch (partId) {
        case PART_WAGON_PASSENGER: {
            if (marklin) {
                MatStyle st = MatStyle::paint(0x1E5A4Cu, 0.30f);
                b.addBox({0, yBase + 0.42f, 0}, {0.52f, 0.46f, 1.08f}, st);
                b.addBox({0, yBase + 0.67f, 0}, {0.56f, 0.06f, 1.12f}, MatStyle::matte(0x64748Bu, 0.5f));
                const f32 zwa[] = {-0.34f, -0.11f, 0.11f, 0.34f};
                for (f32 zw : zwa) {
                    b.addBox({ 0.265f, yBase + 0.46f, zw}, {0.03f, 0.18f, 0.16f}, win);
                    b.addBox({-0.265f, yBase + 0.46f, zw}, {0.03f, 0.18f, 0.16f}, win);
                }
            } else {
                // Silver/red open-window BRIO passenger coach
                MatStyle silver = MatStyle::paint(0xDCE3EBu, 0.22f, 0.15f);
                MatStyle red = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                b.addBox({0, yBase + 0.31f, 0}, {0.52f, 0.24f, 1.06f}, red);
                b.addBox({0, yBase + 0.49f, 0}, {0.52f, 0.16f, 1.06f}, silver);
                b.addBeveledBox({0, yBase + 0.66f, 0}, {0.56f, 0.09f, 1.10f}, 0.03f, silver);
                const f32 zwa[] = {-0.34f, -0.11f, 0.11f, 0.34f};
                for (f32 zw : zwa) {
                    b.addBox({ 0.265f, yBase + 0.50f, zw}, {0.03f, 0.18f, 0.16f}, win);
                    b.addBox({-0.265f, yBase + 0.50f, zw}, {0.03f, 0.18f, 0.16f}, win);
                }
            }
            break;
        }
        case PART_WAGON_CARGO: {
            if (marklin) {
                MatStyle st = MatStyle::paint(0x8F3A26u, 0.42f);
                b.addBox({0, yBase + 0.42f, 0}, {0.52f, 0.46f, 1.02f}, st);
                b.addBox({0, yBase + 0.66f, 0}, {0.55f, 0.05f, 1.06f}, MatStyle::matte(0x3B4048u, 0.65f));
                const f32 zra[] = {-0.35f, 0.0f, 0.35f};
                for (f32 zr : zra) {
                    b.addBox({ 0.27f, yBase + 0.42f, zr}, {0.025f, 0.44f, 0.04f}, dark);
                    b.addBox({-0.27f, yBase + 0.42f, zr}, {0.025f, 0.44f, 0.04f}, dark);
                }
            } else {
                // Yellow open BRIO cargo wagon holding a painted wooden container block with chrome lift button
                MatStyle yel = MatStyle::paint(0xF5C218u, 0.22f, 0.05f);
                MatStyle crate = MatStyle::paint(0x2563EBu, 0.24f, 0.05f);
                b.addBox({0, yBase + 0.22f, 0}, {0.52f, 0.07f, 1.02f}, yel);
                b.addBox({-0.23f, yBase + 0.32f, 0}, {0.06f, 0.18f, 1.02f}, yel);
                b.addBox({ 0.23f, yBase + 0.32f, 0}, {0.06f, 0.18f, 1.02f}, yel);
                b.addBox({0, yBase + 0.32f,  0.48f}, {0.52f, 0.18f, 0.06f}, yel);
                b.addBox({0, yBase + 0.32f, -0.48f}, {0.52f, 0.18f, 0.06f}, yel);
                b.addBeveledBox({0, yBase + 0.40f, 0}, {0.40f, 0.30f, 0.72f}, 0.025f, crate);
                b.addCylinder({0, yBase + 0.56f, 0}, 0.065f, 0.065f, 0.03f, 10, 1, chrome);
            }
            break;
        }
        case PART_WAGON_TIMBER: {
            if (marklin) {
                MatStyle wood = MatStyle::wood(0x9E6734u, 0.72f);
                b.addBox({0, yBase + 0.20f, 0}, {0.52f, 0.06f, 1.04f}, MatStyle::paint(0x6B4423u, 0.65f));
                const f32 zst[] = {-0.38f, 0.0f, 0.38f};
                for (f32 zs : zst) {
                    b.addBox({ 0.25f, yBase + 0.38f, zs}, {0.04f, 0.34f, 0.04f}, dark);
                    b.addBox({-0.25f, yBase + 0.38f, zs}, {0.04f, 0.34f, 0.04f}, dark);
                }
                b.addCylinder({-0.11f, yBase + 0.31f, 0}, 0.09f, 0.09f, 0.98f, 10, 2, wood);
                b.addCylinder({ 0.11f, yBase + 0.31f, 0}, 0.09f, 0.09f, 0.98f, 10, 2, wood);
                b.addCylinder({ 0.0f,  yBase + 0.46f, 0}, 0.09f, 0.09f, 0.96f, 10, 2, wood);
            } else {
                // Beechwood flatbed carrying 3 smooth logs with shiny chrome magnetic crane-lift pins
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle bark = MatStyle::paint(0xA46936u, 0.42f);
                b.addBox({0, yBase + 0.21f, 0}, {0.52f, 0.07f, 1.04f}, beech);
                const f32 zst[] = {-0.38f, 0.38f};
                for (f32 zs : zst) {
                    b.addBox({ 0.24f, yBase + 0.36f, zs}, {0.05f, 0.28f, 0.05f}, beech);
                    b.addBox({-0.24f, yBase + 0.36f, zs}, {0.05f, 0.28f, 0.05f}, beech);
                }
                b.addCylinder({-0.11f, yBase + 0.33f, 0}, 0.092f, 0.092f, 0.92f, 12, 2, bark);
                b.addCylinder({ 0.11f, yBase + 0.33f, 0}, 0.092f, 0.092f, 0.92f, 12, 2, bark);
                b.addCylinder({ 0.0f,  yBase + 0.48f, 0}, 0.092f, 0.092f, 0.92f, 12, 2, bark);
                // Chrome crane-lift magnetic buttons
                b.addCylinder({0, yBase + 0.575f, 0}, 0.058f, 0.058f, 0.025f, 10, 1, chrome);
                b.addCylinder({-0.11f, yBase + 0.425f, 0.28f}, 0.048f, 0.048f, 0.025f, 8, 1, chrome);
                b.addCylinder({ 0.11f, yBase + 0.425f, -0.28f}, 0.048f, 0.048f, 0.025f, 8, 1, chrome);
            }
            break;
        }
        case PART_WAGON_TANK: {
            if (marklin) {
                b.addCylinder({0, yBase + 0.42f, 0}, 0.22f, 0.22f, 0.94f, 16, 2, MatStyle::metal(0xCFD6DEu, 0.24f, 0.85f));
                b.addCylinder({0, yBase + 0.65f, 0}, 0.08f, 0.08f, 0.12f, 10, 1, dark);
                b.addBox({0, yBase + 0.42f, 0}, {0.46f, 0.12f, 0.96f}, MatStyle::paint(0xD93829u, 0.35f));
            } else {
                // Glossy red BRIO coal hopper with black coal mound & chrome lift magnet
                b.addBeveledBox({0, yBase + 0.34f, 0}, {0.52f, 0.28f, 0.98f}, 0.025f, MatStyle::paint(0xD92020u, 0.22f, 0.05f));
                b.addSphere({0, yBase + 0.47f, -0.18f}, 0.18f, 8, 10, blackGloss);
                b.addSphere({0, yBase + 0.49f,  0.14f}, 0.20f, 8, 10, blackGloss);
                b.addCylinder({0, yBase + 0.66f, 0.02f}, 0.055f, 0.055f, 0.028f, 10, 1, chrome);
            }
            break;
        }
        case PART_WAGON_MAIL: {
            if (marklin) {
                MatStyle st = MatStyle::paint(0xF0BD1Au, 0.32f);
                b.addBox({0, yBase + 0.42f, 0}, {0.52f, 0.46f, 1.02f}, st);
                b.addBox({0, yBase + 0.38f, 0}, {0.535f, 0.08f, 1.04f}, MatStyle::paint(0x1D4ED8u, 0.32f));
                b.addBox({0, yBase + 0.67f, 0}, {0.55f, 0.05f, 1.06f}, MatStyle::matte(0x334155u, 0.55f));
            } else {
                // Green open slatted BRIO animal / safari wagon with light-beech floor
                MatStyle grn = MatStyle::paint(0x16A34Au, 0.24f, 0.05f);
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.52f);
                b.addBox({0, yBase + 0.21f, 0}, {0.52f, 0.07f, 1.02f}, beech);
                b.addBox({0, yBase + 0.36f,  0.48f}, {0.52f, 0.26f, 0.06f}, grn);
                b.addBox({0, yBase + 0.36f, -0.48f}, {0.52f, 0.26f, 0.06f}, grn);
                // Side horizontal slatted rails & corner posts
                const f32 rxs[] = {-0.24f, 0.24f};
                for (f32 rx : rxs) {
                    b.addBox({rx, yBase + 0.29f, 0}, {0.045f, 0.06f, 0.96f}, grn);
                    b.addBox({rx, yBase + 0.43f, 0}, {0.045f, 0.06f, 0.96f}, grn);
                    b.addBox({rx, yBase + 0.36f,  0.16f}, {0.045f, 0.24f, 0.06f}, grn);
                    b.addBox({rx, yBase + 0.36f, -0.16f}, {0.045f, 0.24f, 0.06f}, grn);
                }
            }
            break;
        }
    }

    e.base = b.uploadScaled(PART_SCALE); e.baseTex = TEX_WHITE;
    b.freeAll();
}

static void addCrossingRamp(MeshBuilder& roadMb, MeshBuilder& markMb, f32 xInner, f32 xOuter,
                            f32 mz, f32 roadHalfW, f32 yTop, const MatStyle& roadSt, const MatStyle& whiteSt) {
    const int segs = 6;
    const f32 yFlush = 0.002f;
    const f32 z0 = mz - roadHalfW;
    const f32 z1 = mz + roadHalfW;
    const f32 edgeHalf = 0.02f;
    const f32 edgeOff = roadHalfW - 0.06f;

    for (int i = 0; i < segs; ++i) {
        f32 t0 = (f32)i / (f32)segs;
        f32 t1 = (f32)(i + 1) / (f32)segs;
        f32 x0 = m_lerp(xInner, xOuter, t0);
        f32 x1 = m_lerp(xInner, xOuter, t1);
        f32 y0 = yFlush + (yTop - yFlush) * (1.0f - m_smoothstep(t0));
        f32 y1 = yFlush + (yTop - yFlush) * (1.0f - m_smoothstep(t1));

        // Always emit xa < xb so CCW winding guarantees outward +Y / +Z / -Z normals on both sides!
        f32 xa = x0, xb = x1, ya = y0, yb = y1;
        f32 ua = x0 * 0.6f, ub = x1 * 0.6f;
        if (xa > xb) {
            f32 tx = xa; xa = xb; xb = tx;
            f32 ty = ya; ya = yb; yb = ty;
            f32 tu = ua; ua = ub; ub = tu;
        }
        Vec3 nTop = Vec3(ya - yb, xb - xa, 0.0f).normalized();
        // Top asphalt ramp quad (continuous UV)
        roadMb.addQuadUV({xa, ya, z1}, {xb, yb, z1}, {xb, yb, z0}, {xa, ya, z0},
                         {ua, 0.0f}, {ub, 0.0f}, {ub, roadHalfW * 1.2f}, {ua, roadHalfW * 1.2f}, roadSt);
        // Solid vertical side skirts down to Y = 0
        roadMb.addQuad({xa, 0.0f, z1}, {xb, 0.0f, z1}, {xb, yb, z1}, {xa, ya, z1}, {0, 0, 1}, {ua, 0}, {ub, yb}, roadSt);
        roadMb.addQuad({xb, 0.0f, z0}, {xa, 0.0f, z0}, {xa, ya, z0}, {xb, yb, z0}, {0, 0, -1}, {ub, 0}, {ua, ya}, roadSt);

        // Matching sloped white roadside edge stripes
        const f32 ey = 0.005f;
        const f32 eSides[] = {-edgeOff, edgeOff};
        for (f32 ez : eSides) {
            markMb.addQuad({xa, ya + ey, mz + ez + edgeHalf}, {xb, yb + ey, mz + ez + edgeHalf},
                           {xb, yb + ey, mz + ez - edgeHalf}, {xa, ya + ey, mz + ez - edgeHalf},
                           nTop, {0, 0}, {1, 1}, whiteSt);
        }
        // Matching sloped center dash on t in [0.15, 0.70]
        f32 tm = 0.5f * (t0 + t1);
        if (tm >= 0.14f && tm <= 0.70f) {
            const f32 cw = 0.018f;
            markMb.addQuad({xa, ya + ey, mz + cw}, {xb, yb + ey, mz + cw},
                           {xb, yb + ey, mz - cw}, {xa, ya + ey, mz - cw},
                           nTop, {0, 0}, {1, 1}, whiteSt);
        }
    }
}

static void buildTrackPart(PartMeshEntry& e, bool marklin, i32 partId) {
    MeshBuilder bed, extra, detail, roofM, glow;
    bed.init(); extra.init(); detail.init(); roofM.init(); glow.init();
    TextureId detailTex = TEX_BRICK;
    TextureId roofTex = TEX_ROOF_TILES;

    switch (partId) {
        case PART_STRAIGHT:
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            break;
        case PART_STRAIGHT_SHORT:
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_SHORT});
            break;
        case PART_STRAIGHT_LONG:
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE * 2.0f});
            break;
        case PART_CURVE_45:
            // Curves LEFT (+X) from (0,0,0) facing +Z
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0, 0}, RAW_CURVE_R, PI, -PI * 0.25f, 16);
            break;
        case PART_CURVE_22:
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0, 0}, RAW_CURVE_R, PI, -PI * 0.125f, 10);
            break;
        case PART_CURVE_90:
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0, 0}, RAW_CURVE_R, PI, -HALF_PI, 24);
            break;
        case PART_CURVE_OUTER_45:
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R_OUTER, 0, 0}, RAW_CURVE_R_OUTER, PI, -PI * 0.25f, 20);
            break;
        case PART_RAMP_PIER:
            addRampTrackGeo(bed, extra, marklin, RAW_L_RAMP, RAW_H_ELEV, true);
            break;
        case PART_RAMP_NO_PIER:
            addRampTrackGeo(bed, extra, marklin, RAW_L_RAMP, RAW_H_ELEV, false);
            break;
        case PART_ELEVATED_CURVE_45: {
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, RAW_H_ELEV, 0}, RAW_CURVE_R, PI, -PI * 0.25f, 16);
            f32 ang = PI - PI * 0.125f;
            f32 px = RAW_CURVE_R + m_cosf(ang) * RAW_CURVE_R;
            f32 pz = m_sinf(ang) * RAW_CURVE_R;
            f32 pyaw = m_atan2f(m_sinf(ang), -m_cosf(ang));
            addSupportPier(extra, marklin, {px, 0.0f, pz}, RAW_H_ELEV - 0.02f, pyaw);
            break;
        }
        case PART_SWITCH_LEFT: {
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, PI, -PI * 0.25f, 16);
            // Switch lever box on right side
            extra.addBox({-0.64f, 0.14f, 0.42f}, {0.26f, 0.14f, 0.26f}, MatStyle::matte(0x1E2024u, 0.65f));
            extra.addCylinder({-0.64f, 0.28f, 0.42f}, 0.04f, 0.04f, 0.22f, 8, 1, MatStyle::paint(0xF59E0Bu, 0.35f));
            // Branch blades: 0 = left curve, 1 = straight
            MeshBuilder b0, b1; b0.init(); b1.init();
            b0.addExtrudedArc(BLADE_PROF, 4, true, {RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, PI - 0.04f, -0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            b1.addExtrudedSegment(BLADE_PROF, 4, true, {0, 0, 0.12f}, {0, 0, 0.95f}, MatStyle::paint(0xFBBF24u, 0.28f));
            e.switchBlade[0] = b0.uploadScaled(PART_SCALE);
            e.switchBlade[1] = b1.uploadScaled(PART_SCALE);
            b0.freeAll(); b1.freeAll();
            break;
        }
        case PART_SWITCH_RIGHT: {
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            addArcTrackGeo(bed, extra, marklin, {-RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, 0.0f, PI * 0.25f, 16);
            extra.addBox({0.64f, 0.14f, 0.42f}, {0.26f, 0.14f, 0.26f}, MatStyle::matte(0x1E2024u, 0.65f));
            extra.addCylinder({0.64f, 0.28f, 0.42f}, 0.04f, 0.04f, 0.22f, 8, 1, MatStyle::paint(0xF59E0Bu, 0.35f));
            // Branch blades: 0 = straight, 1 = right curve
            MeshBuilder b0, b1; b0.init(); b1.init();
            b0.addExtrudedSegment(BLADE_PROF, 4, true, {0, 0, 0.12f}, {0, 0, 0.95f}, MatStyle::paint(0xFBBF24u, 0.28f));
            b1.addExtrudedArc(BLADE_PROF, 4, true, {-RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, 0.04f, 0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            e.switchBlade[0] = b0.uploadScaled(PART_SCALE);
            e.switchBlade[1] = b1.uploadScaled(PART_SCALE);
            b0.freeAll(); b1.freeAll();
            break;
        }
        case PART_SWITCH_Y: {
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0, 0}, RAW_CURVE_R, PI, -PI * 0.25f, 16);
            addArcTrackGeo(bed, extra, marklin, {-RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, 0.0f, PI * 0.25f, 16);
            MeshBuilder b0, b1; b0.init(); b1.init();
            b0.addExtrudedArc(BLADE_PROF, 4, true, {RAW_CURVE_R, 0, 0}, RAW_CURVE_R, PI - 0.04f, -0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            b1.addExtrudedArc(BLADE_PROF, 4, true, {-RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, 0.04f, 0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            e.switchBlade[0] = b0.uploadScaled(PART_SCALE);
            e.switchBlade[1] = b1.uploadScaled(PART_SCALE);
            b0.freeAll(); b1.freeAll();
            break;
        }
        case PART_SWITCH_3WAY: {
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            addArcTrackGeo(bed, extra, marklin, {RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, PI, -PI * 0.25f, 16);
            addArcTrackGeo(bed, extra, marklin, {-RAW_CURVE_R, 0.0036f, 0}, RAW_CURVE_R, 0.0f, PI * 0.25f, 16);
            MeshBuilder b0, b1, b2; b0.init(); b1.init(); b2.init();
            b0.addExtrudedArc(BLADE_PROF, 4, true, {RAW_CURVE_R, 0.0018f, 0}, RAW_CURVE_R, PI - 0.04f, -0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            b1.addExtrudedSegment(BLADE_PROF, 4, true, {0, 0, 0.12f}, {0, 0, 0.95f}, MatStyle::paint(0xFBBF24u, 0.28f));
            b2.addExtrudedArc(BLADE_PROF, 4, true, {-RAW_CURVE_R, 0.0036f, 0}, RAW_CURVE_R, 0.04f, 0.32f, 8, MatStyle::paint(0xFBBF24u, 0.28f));
            e.switchBlade[0] = b0.uploadScaled(PART_SCALE);
            e.switchBlade[1] = b1.uploadScaled(PART_SCALE);
            e.switchBlade[2] = b2.uploadScaled(PART_SCALE);
            b0.freeAll(); b1.freeAll(); b2.freeAll();
            break;
        }
        case PART_CROSSING_90: {
            f32 h = RAW_L_BASE * 0.5f;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            addStraightTrackGeo(bed, extra, marklin, {-h, 0.0018f, h}, {h, 0.0018f, h});
            break;
        }
        case PART_BUMPER: {
            // Train approaches from port 0 (z=0) toward +Z: red buffer beam & pads face -Z, struts sit BEHIND (+Z)!
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_SHORT});
            MatStyle red = MatStyle::paint(0xD92020u, marklin ? 0.32f : 0.22f);
            if (marklin) {
                MatStyle stl = MatStyle::metal(0x475569u, 0.34f, 0.80f);
                MatStyle padDark = MatStyle::metal(0x272A30u, 0.42f, 0.72f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.32f);
                // Red buffer beam facing incoming train (-Z)
                extra.addBox({0, 0.34f, RAW_L_SHORT - 0.42f}, {0.72f, 0.20f, 0.12f}, red);
                extra.addBox({0, 0.34f, RAW_L_SHORT - 0.488f}, {0.58f, 0.07f, 0.014f}, white);
                // Two dark steel buffer pads protruding forward (-Z) toward approaching train
                const f32 bxs[] = {-0.20f, 0.20f};
                for (f32 bx : bxs) {
                    extra.addCylinder({bx, 0.34f, RAW_L_SHORT - 0.52f}, 0.06f, 0.06f, 0.06f, 10, 2, padDark);
                }
                // Vertical support legs & rear angled back-braces behind the buffer beam
                const f32 lxs[] = {-0.24f, 0.24f};
                for (f32 lx : lxs) {
                    extra.addBox({lx, 0.24f, RAW_L_SHORT - 0.34f}, {0.07f, 0.24f, 0.07f}, stl);
                    extra.setTransform(Mat4::translate({lx, 0.24f, RAW_L_SHORT - 0.21f}) * Mat4::rotateX(0.68f));
                    extra.addBox({0, 0, 0}, {0.065f, 0.07f, 0.36f}, stl);
                    extra.resetTransform();
                }
            } else {
                // Chunky glossy red Brio stop block facing incoming train (-Z) with beechwood braces behind it
                MatStyle beech = MatStyle::wood(0xE8D4B4u, 0.52f);
                extra.addBox({0, 0.31f, RAW_L_SHORT - 0.42f}, {0.76f, 0.32f, 0.16f}, red);
                const f32 lxs[] = {-0.24f, 0.24f};
                for (f32 lx : lxs) {
                    extra.setTransform(Mat4::translate({lx, 0.24f, RAW_L_SHORT - 0.22f}) * Mat4::rotateX(0.55f));
                    extra.addBox({0, 0, 0}, {0.10f, 0.22f, 0.32f}, beech);
                    extra.resetTransform();
                }
            }
            break;
        }
        case PART_TUNNEL: {
            f32 len = RAW_L_BASE * 2.0f;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});
            if (marklin) {
                MatStyle rockSt = MatStyle::matte(0x6B6A64u, 0.92f);
                MatStyle rockDark = MatStyle::matte(0x52514Cu, 0.94f);
                MatStyle rockLight = MatStyle::matte(0x807D73u, 0.90f);
                MatStyle portalSt = MatStyle::matte(0x88847Au, 0.85f);
                extra.addArchBlock({0, 0, len * 0.5f}, 2.4f, 1.85f, len - 0.55f, 0.72f, 0.80f, 12, rockSt);
                extra.addArchBlock({0, 0, 0.24f}, 2.1f, 1.65f, 0.22f, 0.68f, 0.78f, 12, portalSt);
                extra.addArchBlock({0, 0, len - 0.24f}, 2.1f, 1.65f, 0.22f, 0.68f, 0.78f, 12, portalSt);
                // Keystone arch caps & angled stone retaining wing-walls flanking both portals
                const f32 pEnds[] = {0.14f, len - 0.14f};
                for (int pi = 0; pi < 2; ++pi) {
                    f32 pz = pEnds[pi];
                    f32 outDir = (pi == 0) ? -1.0f : 1.0f;
                    extra.addBox({0, 1.56f, pz}, {0.30f, 0.22f, 0.14f}, rockLight);
                    extra.addBox({0, 1.68f, pz + outDir * 0.02f}, {2.24f, 0.08f, 0.26f}, rockDark);
                    const f32 ws[] = {-1.0f, 1.0f};
                    for (f32 wsgn : ws) {
                        extra.setTransform(Mat4::translate({wsgn * 1.18f, 0.48f, pz + outDir * 0.18f})
                                           * Mat4::rotateY(wsgn * outDir * -0.45f));
                        extra.addBox({0, 0, 0}, {0.22f, 0.96f, 0.62f}, portalSt);
                        extra.resetTransform();
                    }
                }
                // Stepped granite crags & beveled boulders tapering smoothly along both sides
                const f32 sideS[] = {-1.0f, 1.0f};
                for (f32 sgn : sideS) {
                    extra.addBeveledBox({sgn * 1.18f, 0.68f, 0.96f}, {0.62f, 1.32f, 1.18f}, 0.18f, rockDark);
                    extra.addBeveledBox({sgn * 1.24f, 0.56f, 2.12f}, {0.72f, 1.10f, 1.36f}, 0.20f, rockSt);
                    extra.addBeveledBox({sgn * 1.16f, 0.64f, 3.26f}, {0.60f, 1.26f, 1.22f}, 0.18f, rockLight);
                    extra.addBeveledBox({sgn * 1.46f, 0.24f, 1.42f}, {0.48f, 0.48f, 0.72f}, 0.14f, rockSt);
                    extra.addBeveledBox({sgn * 1.44f, 0.26f, 2.84f}, {0.52f, 0.52f, 0.80f}, 0.14f, rockDark);
                    extra.addBeveledBox({sgn * 0.98f, 1.54f, 1.46f}, {0.56f, 0.52f, 1.20f}, 0.18f, rockLight);
                    extra.addBeveledBox({sgn * 0.94f, 1.52f, 2.78f}, {0.58f, 0.56f, 1.28f}, 0.18f, rockSt);
                }
                // Organic mossy flocked grass hill mounds on top (uses TEX_GRASS_MAT seamlessly!)
                roofTex = TEX_GRASS_MAT;
                MatStyle hillSt = MatStyle::matte(0xFFFFFFu, 0.94f);
                roofM.addBeveledBox({0, 1.84f, len * 0.5f}, {2.16f, 0.42f, len - 0.86f}, 0.20f, hillSt);
                roofM.addBeveledBox({-0.22f, 1.98f, 1.48f}, {1.62f, 0.36f, 1.52f}, 0.17f, hillSt);
                roofM.addBeveledBox({ 0.18f, 2.04f, 2.72f}, {1.54f, 0.40f, 1.44f}, 0.18f, hillSt);
                // 3 miniature Nordic spruce cone tufts perched organically on the mossy hillside
                MatStyle pDark = MatStyle::matte(0x1E3F24u, 0.92f);
                MatStyle pMid = MatStyle::matte(0x2D5830u, 0.92f);
                MatStyle trunk = MatStyle::wood(0x523722u, 0.88f);
                const f32 tx[] = {-0.62f, 0.54f, -0.14f};
                const f32 ty[] = { 2.02f, 2.06f,  2.14f};
                const f32 tz[] = { 1.16f, 2.98f,  2.08f};
                for (int i = 0; i < 3; ++i) {
                    extra.addCylinder({tx[i], ty[i] + 0.08f, tz[i]}, 0.04f, 0.03f, 0.18f, 6, 1, trunk);
                    extra.addCone({tx[i], ty[i] + 0.14f, tz[i]}, 0.24f, 0.30f, 8, pDark);
                    extra.addCone({tx[i], ty[i] + 0.32f, tz[i]}, 0.17f, 0.26f, 8, pMid);
                }
            } else {
                // Glossy two-tone bright-green molded plastic Brio mountain tunnel
                MatStyle hillLow  = MatStyle::paint(0x269436u, 0.28f, 0.04f);
                MatStyle hillHigh = MatStyle::paint(0x46B848u, 0.26f, 0.04f);
                MatStyle portalGrey = MatStyle::paint(0x5D646Cu, 0.34f, 0.04f);
                // Core tunnel body around exact 0.72f x 0.80f clear arch opening
                extra.addArchBlock({0, 0, len * 0.5f}, 2.18f, 1.72f, len - 0.56f, 0.72f, 0.80f, 14, hillLow);
                // Rounded molded green side shoulders
                const f32 sideS[] = {-1.0f, 1.0f};
                for (f32 sgn : sideS) {
                    extra.addBeveledBox({sgn * 1.14f, 0.56f, len * 0.5f}, {0.42f, 1.10f, len - 1.04f}, 0.20f, hillLow);
                    extra.addBeveledBox({sgn * 0.96f, 1.18f, len * 0.5f}, {0.48f, 0.68f, len - 1.38f}, 0.22f, hillHigh);
                }
                // Rounded twin upper green plastic hill peaks (flat plateau supports surface placement!)
                extra.addBeveledBox({0, 1.78f, len * 0.5f}, {1.92f, 0.28f, len - 0.96f}, 0.14f, hillHigh);
                extra.addBeveledBox({-0.18f, 1.94f, 1.48f}, {1.46f, 0.22f, 1.36f}, 0.11f, hillHigh);
                extra.addBeveledBox({ 0.18f, 1.94f, 2.74f}, {1.46f, 0.22f, 1.36f}, 0.11f, hillHigh);
                // Dark-grey rounded molded portal trim rings at both ends
                extra.addArchBlock({0, 0, 0.22f}, 2.02f, 1.62f, 0.22f, 0.70f, 0.80f, 14, portalGrey);
                extra.addArchBlock({0, 0, len - 0.22f}, 2.02f, 1.62f, 0.22f, 0.70f, 0.80f, 14, portalGrey);
            }
            break;
        }
        case PART_RED_TUNNEL: {
            f32 len = RAW_L_BASE * 2.0f;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});
            if (marklin) {
                // Classic arched red-brick masonry tunnel with stone coping
                detailTex = TEX_BRICK;
                MatStyle brickSt = MatStyle::matte(0xFFFFFFu, 0.88f);
                MatStyle stoneCoping = MatStyle::matte(0x88847Au, 0.86f);
                detail.addArchBlock({0, 0, len * 0.5f}, 2.18f, 1.74f, len - 0.42f, 0.70f, 0.80f, 14, brickSt);
                extra.addArchBlock({0, 0, 0.20f}, 2.26f, 1.80f, 0.18f, 0.70f, 0.80f, 14, stoneCoping);
                extra.addArchBlock({0, 0, len - 0.20f}, 2.26f, 1.80f, 0.18f, 0.70f, 0.80f, 14, stoneCoping);
                extra.addBox({0, 1.78f, len * 0.5f}, {2.24f, 0.08f, len - 0.36f}, stoneCoping);
            } else {
                // Iconic glossy red cylindrical BRIO tube tunnel with dark-grey end rings & circular top peek-hole
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle greyRing = MatStyle::paint(0x525860u, 0.32f, 0.06f);
                MatStyle holeDark = MatStyle::matte(0x181B20u, 0.90f);
                // Smooth rounded glossy red cylindrical vaulted tube shell
                addVaultTube(extra, {0, 0, len * 0.5f}, len - 0.56f, 0.78f, 0.72f, 0.94f, 16, redGloss);
                // 3 subtle glossy red molded ribs around the outer shell
                const int ringN = 3;
                for (int i = 0; i < ringN; ++i) {
                    f32 rz = 0.72f + (f32)i * ((len - 1.44f) / (f32)(ringN - 1));
                    addVaultTube(extra, {0, 0, rz}, 0.09f, 0.78f, 0.72f, 0.97f, 16, redGloss);
                }
                // Rounded dark-grey molded plastic end rings at both portals
                addVaultTube(extra, {0, 0, 0.22f}, 0.20f, 0.78f, 0.70f, 1.00f, 16, greyRing);
                addVaultTube(extra, {0, 0, len - 0.22f}, 0.20f, 0.78f, 0.70f, 1.00f, 16, greyRing);
                // Circular top peek-hole seated cleanly on the curved crown (y = 0.78 + 0.94 = 1.72)
                extra.addCylinder({0, 1.71f, len * 0.5f}, 0.34f, 0.34f, 0.08f, 14, 1, greyRing);
                extra.addCylinder({0, 1.755f, len * 0.5f}, 0.26f, 0.26f, 0.025f, 14, 1, holeDark);
            }
            break;
        }
        case PART_METRO_STATION: {
            f32 len = RAW_L_BASE * 2.0f;
            f32 mz = RAW_L_BASE;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});
            if (marklin) {
                // European steel-and-glass arched train shed canopy (banhall) over 2 tracks
                MatStyle steel = MatStyle::metal(0x475569u, 0.34f, 0.78f);
                MatStyle glassTint = MatStyle::glass(0x88B4CCu, 0.12f);
                MatStyle stone = MatStyle::matte(0x888C91u, 0.88f);
                extra.addBox({-0.98f, 0.10f, mz}, {0.72f, 0.20f, len - 0.32f}, stone);
                extra.addBox({ 0.98f, 0.10f, mz}, {0.72f, 0.20f, len - 0.32f}, stone);
                const f32 rzs[] = {0.35f, 1.25f, mz, len - 1.25f, len - 0.35f};
                for (f32 rz : rzs) {
                    extra.addArchBlock({0, 0, rz}, 2.48f, 1.98f, 0.10f, 0.96f, 1.02f, 14, steel);
                }
                // Overhead glass roof panels & warm platform lights
                extra.addBox({0, 1.98f, mz}, {2.24f, 0.06f, len - 0.68f}, glassTint);
                glow.addBox({-0.78f, 1.56f, mz}, {0.10f, 0.06f, len - 1.0f}, MatStyle::matte(0xFFEBA8u, 0.15f));
                glow.addBox({ 0.78f, 1.56f, mz}, {0.10f, 0.06f, len - 1.0f}, MatStyle::matte(0xFFEBA8u, 0.15f));
            } else {
                // Iconic rounded dark-grey BRIO metro station dome with glossy red sliding doors, red top button & (M) badge
                detailTex = TEX_BEECHWOOD;
                MatStyle domeGrey = MatStyle::paint(0x5B626Au, 0.30f, 0.06f);
                MatStyle lightGrey = MatStyle::paint(0x7B838Cu, 0.32f, 0.04f);
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.26f);
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                // Side beechwood apron decks
                detail.addBox({-0.88f, 0.09f, mz}, {0.72f, 0.18f, len - 0.24f}, beech);
                detail.addBox({ 0.88f, 0.09f, mz}, {0.72f, 0.18f, len - 0.24f}, beech);
                // Rounded dark-grey vaulted metro dome (topY = 0.82 + 1.14 = 1.96)
                addVaultTube(extra, {0, 0, mz}, len - 0.72f, 0.82f, 0.74f, 1.14f, 16, domeGrey);
                // Rounded curved beechwood end portals
                addVaultTube(detail, {0, 0, 0.28f}, 0.20f, 0.82f, 0.72f, 1.10f, 16, beech);
                addVaultTube(detail, {0, 0, len - 0.28f}, 0.20f, 0.82f, 0.72f, 1.10f, 16, beech);
                // Glossy red double sliding doors inset cleanly on lower vertical sides
                const f32 dxs[] = {-1.15f, 1.15f};
                for (f32 dx : dxs) {
                    f32 sgn = (dx > 0.0f) ? 1.0f : -1.0f;
                    extra.addBox({dx, 0.44f, mz}, {0.06f, 0.76f, 1.24f}, lightGrey);
                    extra.addBox({dx + sgn * 0.015f, 0.44f, mz - 0.28f}, {0.05f, 0.72f, 0.50f}, redGloss);
                    extra.addBox({dx + sgn * 0.015f, 0.44f, mz + 0.28f}, {0.05f, 0.72f, 0.50f}, redGloss);
                    extra.addBox({dx + sgn * 0.028f, 0.50f, mz - 0.28f}, {0.03f, 0.30f, 0.28f}, MatStyle::glass(0x1E3A54u, 0.10f));
                    extra.addBox({dx + sgn * 0.028f, 0.50f, mz + 0.28f}, {0.03f, 0.30f, 0.28f}, MatStyle::glass(0x1E3A54u, 0.10f));
                    // Small vertical grey plaque & white circle (M) metro badge
                    extra.addBox({sgn * 1.14f, 1.18f, mz}, {0.08f, 0.44f, 0.44f}, domeGrey);
                    extra.addCylinder({sgn * 1.185f, 1.18f, mz}, 0.17f, 0.17f, 0.045f, 14, 0, white);
                    extra.addBox({sgn * 1.205f, 1.18f, mz - 0.065f}, {0.025f, 0.15f, 0.038f}, domeGrey);
                    extra.addBox({sgn * 1.205f, 1.18f, mz + 0.065f}, {0.025f, 0.15f, 0.038f}, domeGrey);
                    extra.addBox({sgn * 1.205f, 1.14f, mz}, {0.025f, 0.075f, 0.055f}, domeGrey);
                }
                // Iconic glossy red top sliding-door crank button seated on dome crown (y = 1.96)
                extra.addCylinder({0, 1.96f, mz}, 0.30f, 0.26f, 0.16f, 14, 1, redGloss);
                glow.addBox({0, 1.22f, mz}, {0.26f, 0.06f, len - 1.1f}, MatStyle::matte(0xFFEBA8u, 0.15f));
            }
            break;
        }
        case PART_BRIDGE: {
            f32 len = RAW_L_BASE * 2.0f;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});
            if (marklin) {
                MatStyle truss = MatStyle::metal(0x475569u, 0.35f, 0.78f);
                const f32 sxa[] = {-0.62f, 0.62f};
                for (f32 sx : sxa) {
                    extra.addBox({sx, 0.14f, len * 0.5f}, {0.10f, 0.22f, len}, truss);
                    extra.addBox({sx, 1.18f, len * 0.5f}, {0.10f, 0.10f, len - 0.3f}, truss);
                    for (int i = 0; i <= 4; ++i) {
                        f32 z = 0.25f + i * ((len - 0.5f) / 4.0f);
                        extra.addBox({sx, 0.66f, z}, {0.09f, 1.04f, 0.09f}, truss);
                    }
                }
                const f32 zba[] = {0.8f, len * 0.5f, len - 0.8f};
                for (f32 z : zba) {
                    extra.addBox({0, 1.22f, z}, {1.30f, 0.08f, 0.10f}, truss);
                }
            } else {
                // Classic Brio glossy red parabolic arch bridge
                addBrioRedArch(extra, -0.58f, 0.18f, len - 0.18f, 0.0f, 1.18f);
                addBrioRedArch(extra,  0.58f, 0.18f, len - 0.18f, 0.0f, 1.18f);
                // Clean overhead red tie bar at crown
                extra.addBox({0, 1.38f, len * 0.5f}, {1.24f, 0.09f, 0.12f}, MatStyle::paint(0xD92020u, 0.24f));
            }
            break;
        }
        case PART_LEVEL_CROSSING: {
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, RAW_L_BASE});
            f32 mz = RAW_L_BASE * 0.5f;
            const f32 roadW = 1.52f;
            const f32 roadHalfW = roadW * 0.5f;
            MatStyle road = marklin ? MatStyle::matte(0x3B3E44u, 0.88f) : MatStyle::paint(0x8A9199u, 0.34f, 0.04f);
            MatStyle white = MatStyle::paint(0xF8FAFCu, 0.32f);
            MatStyle red = MatStyle::paint(0xD92020u, 0.26f);
            MatStyle yellow = MatStyle::paint(0xF5C418u, 0.26f);
            MatStyle postDark = marklin ? MatStyle::matte(0x1E2024u, 0.5f) : MatStyle::paint(0x4B525Au, 0.36f);

            const f32 yDeckTop = 0.115f;
            if (marklin) {
                detailTex = TEX_ASPHALT;
                MatStyle aspSt = MatStyle::matte(0xFFFFFFu, 0.90f);
                detail.addBox({0, 0.06f, mz}, {2.12f, 0.11f, roadW}, aspSt);
                addCrossingRamp(detail, extra,  1.06f,  1.74f, mz, roadHalfW, yDeckTop, aspSt, white);
                addCrossingRamp(detail, extra, -1.06f, -1.74f, mz, roadHalfW, yDeckTop, aspSt, white);
            } else {
                // Light-grey molded plastic Brio crossing deck + smooth sloped ramps
                extra.addBox({0, 0.06f, mz}, {2.12f, 0.11f, roadW}, road);
                addCrossingRamp(extra, extra,  1.06f,  1.74f, mz, roadHalfW, yDeckTop, road, white);
                addCrossingRamp(extra, extra, -1.06f, -1.74f, mz, roadHalfW, yDeckTop, road, white);
            }

            // Crisp white roadside edge stripes on the flat central approaches
            const f32 edgeX[] = {-0.83f, 0.83f};
            const f32 edgeSide[] = {-0.70f, 0.70f};
            for (f32 ex : edgeX) {
                for (f32 ez : edgeSide) {
                    extra.addBox({ex, 0.117f, mz + ez}, {0.46f, 0.008f, 0.04f}, white);
                }
            }
            const f32 dashX[] = {-0.86f, 0.86f};
            for (f32 dx : dashX) {
                extra.addBox({dx, 0.117f, mz}, {0.26f, 0.008f, 0.035f}, white);
            }

            // Cross gates mounted on the right-hand outer edge of the road
            const f32 sxb[] = {-0.92f, 0.92f};
            for (f32 sx : sxb) {
                f32 sideZ = (sx < 0.0f) ? 1.0f : -1.0f;
                f32 zPost = mz + sideZ * (roadHalfW + 0.06f);

                if (marklin) {
                    extra.addBox({sx, 0.36f, zPost}, {0.14f, 0.64f, 0.14f}, postDark);
                    extra.addCylinder({sx, 0.58f, zPost}, 0.06f, 0.06f, 0.18f, 8, 0, red);
                    extra.addBox({sx, 0.58f, zPost + sideZ * 0.08f}, {0.08f, 0.09f, 0.16f}, red);
                    for (int k = 0; k < 5; ++k) {
                        f32 segCenterZ = zPost - sideZ * (0.15f + k * 0.30f);
                        extra.addBox({sx, 0.58f, segCenterZ}, {0.06f, 0.065f, 0.30f}, (k % 2 == 0) ? red : white);
                    }
                    f32 signX = sx * 1.24f;
                    extra.addCylinder({signX, 0.72f, zPost}, 0.038f, 0.038f, 1.38f, 8, 1, white);
                    extra.setTransform(Mat4::translate({signX, 1.26f, zPost}) * Mat4::rotateX(0.68f));
                    extra.addBox({0, 0, 0}, {0.04f, 0.075f, 0.42f}, yellow);
                    extra.setTransform(Mat4::translate({signX, 1.26f, zPost}) * Mat4::rotateX(-0.68f));
                    extra.addBox({0, 0, 0}, {0.04f, 0.075f, 0.42f}, yellow);
                    extra.resetTransform();
                } else {
                    // Chunky bright-yellow molded plastic Brio barrier arms + dark-grey hinge posts + triangular warning sign
                    extra.addBeveledBox({sx, 0.34f, zPost}, {0.20f, 0.60f, 0.20f}, 0.03f, postDark);
                    extra.addCylinder({sx, 0.56f, zPost}, 0.085f, 0.085f, 0.22f, 10, 0, red);
                    extra.addBox({sx, 0.56f, zPost - sideZ * 0.76f}, {0.085f, 0.095f, 1.52f}, yellow);
                    extra.addBox({sx, 0.56f, zPost - sideZ * 1.46f}, {0.095f, 0.11f, 0.14f}, red);
                    f32 signX = sx * 1.24f;
                    extra.addCylinder({signX, 0.68f, zPost}, 0.048f, 0.048f, 1.32f, 8, 1, postDark);
                    // Triangular red-bordered white warning sign
                    extra.setTransform(Mat4::translate({signX, 1.24f, zPost}) * Mat4::rotateY(HALF_PI));
                    extra.addCone({0, -0.14f, 0}, 0.22f, 0.36f, 3, red);
                    extra.addCone({0, -0.10f, 0.025f}, 0.15f, 0.24f, 3, white);
                    extra.addCone({0, -0.10f, -0.025f}, 0.15f, 0.24f, 3, white);
                    extra.resetTransform();
                }

                f32 lampX = sx * 1.24f + (sx < 0.0f ? -0.055f : 0.055f);
                glow.addSphere({lampX, 0.96f, zPost}, 0.07f, 8, 10, MatStyle::matte(0xFF3322u, 0.15f));
            }
            break;
        }
        case PART_HIGH_BRIDGE: {
            f32 len = RAW_L_BASE * 2.0f;
            addStraightTrackGeo(bed, extra, marklin, {0, RAW_H_ELEV, 0}, {0, RAW_H_ELEV, len});
            if (marklin) {
                MatStyle deck = MatStyle::metal(0x475569u, 0.40f, 0.72f);
                MatStyle railCol = MatStyle::metal(0x64748Bu, 0.32f, 0.80f);
                extra.addBox({0, RAW_H_ELEV - 0.07f, len * 0.5f}, {1.16f, 0.14f, len}, deck);
                const f32 rxs[] = {-0.54f, 0.54f};
                for (f32 rx : rxs) {
                    extra.addBox({rx, RAW_H_ELEV + 0.38f, len * 0.5f}, {0.06f, 0.06f, len}, railCol);
                    for (int i = 0; i <= 4; ++i) {
                        f32 z = 0.18f + i * ((len - 0.36f) / 4.0f);
                        extra.addBox({rx, RAW_H_ELEV + 0.18f, z}, {0.06f, 0.38f, 0.06f}, railCol);
                    }
                }
            } else {
                // Glossy red Brio elevated deck + parabolic twin arches on rock piers
                MatStyle deck = MatStyle::paint(0xD92020u, 0.24f, 0.05f);
                extra.addBox({0, RAW_H_ELEV - 0.07f, len * 0.5f}, {1.14f, 0.14f, len}, deck);
                addBrioRedArch(extra, -0.56f, 0.18f, len - 0.18f, RAW_H_ELEV, 1.05f);
                addBrioRedArch(extra,  0.56f, 0.18f, len - 0.18f, RAW_H_ELEV, 1.05f);
            }
            addSupportPier(extra, marklin, {0, 0, 0.34f}, RAW_H_ELEV - 0.14f, 0.0f);
            addSupportPier(extra, marklin, {0, 0, len - 0.34f}, RAW_H_ELEV - 0.14f, 0.0f);
            break;
        }
        case PART_STATION: {
            f32 len = RAW_L_BASE * 2.0f;
            f32 mz = RAW_L_BASE;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});

            if (marklin) {
                MatStyle stone = MatStyle::matte(0x888C91u, 0.88f);
                MatStyle coping = MatStyle::matte(0x4B5563u, 0.88f);
                MatStyle white = MatStyle::matte(0xF1EFEAu, 0.48f);
                MatStyle roofDark = MatStyle::matte(0x6C2A1Bu, 0.78f);
                MatStyle tinRoof = MatStyle::metal(0x5B636Bu, 0.56f, 0.42f);
                MatStyle canopyCol = MatStyle::paint(0x3B424Cu, 0.48f);
                MatStyle doorCol = MatStyle::wood(0x4E3320u, 0.68f);
                MatStyle benchWood = MatStyle::wood(0x9A6338u, 0.72f);
                MatStyle win = MatStyle::glass(0xFFE9A8u, 0.15f);

                extra.addBox({-1.53f, 0.10f, mz}, {2.38f, 0.20f, 3.68f}, stone);
                extra.addBox({-0.36f, 0.205f, mz}, {0.06f, 0.02f, 3.68f}, coping);
                extra.addBox({-0.44f, 0.208f, mz}, {0.04f, 0.012f, 3.58f}, white);
                detail.addBox({-1.80f, 0.885f, mz - 0.18f}, {1.56f, 1.19f, 2.38f}, MatStyle::matte(0xFFFFFFu, 0.85f));
                detail.addBox({-1.78f, 0.62f, mz + 1.34f}, {1.26f, 0.84f, 0.78f}, MatStyle::matte(0xE8E2DCu, 0.85f));
                extra.addBox({-1.78f, 1.07f, mz + 1.36f}, {1.38f, 0.08f, 0.90f}, tinRoof);
                extra.addBox({-1.14f, 0.56f, mz + 1.34f}, {0.04f, 0.56f, 0.42f}, doorCol);
                extra.addBox({-1.80f, 0.245f, mz - 0.18f}, {1.62f, 0.09f, 2.44f}, coping);
                const f32 cxs[] = {-2.56f, -1.04f};
                const f32 czs[] = {mz - 1.35f, mz + 0.99f};
                for (f32 cx : cxs) {
                    for (f32 cz : czs) {
                        extra.addBox({cx, 0.8875f, cz}, {0.08f, 1.185f, 0.08f}, white);
                    }
                }
                roofTex = TEX_ROOF_TILES;
                roofM.addGableRoof({-1.80f, 1.48f, mz - 0.18f}, 1.66f, 2.52f, 0.80f, 0.18f, MatStyle::matte(0xFFFFFFu, 0.76f));
                extra.addBox({-1.80f, 2.29f, mz - 0.18f}, {0.10f, 0.07f, 2.86f}, roofDark);
                const f32 chZs[] = {mz - 0.78f, mz + 0.42f};
                for (f32 chz : chZs) {
                    extra.addBox({-1.80f, 2.24f, chz}, {0.22f, 0.54f, 0.22f}, coping);
                    extra.addBox({-1.80f, 2.52f, chz}, {0.28f, 0.06f, 0.28f}, white);
                }
                extra.addBox({-1.26f, 1.82f, mz - 0.18f}, {0.50f, 0.36f, 0.56f}, white);
                extra.addBox({-1.22f, 2.02f, mz - 0.18f}, {0.58f, 0.08f, 0.66f}, roofDark);
                glow.addBox({-1.00f, 1.82f, mz - 0.18f}, {0.03f, 0.20f, 0.22f}, win);
                extra.addBox({-0.72f, 1.06f, mz - 0.18f}, {0.62f, 0.06f, 2.44f}, canopyCol);
                const f32 pzs[] = {mz - 1.18f, mz - 0.18f, mz + 0.82f};
                for (f32 pz : pzs) {
                    extra.addCylinder({-0.52f, 0.63f, pz}, 0.036f, 0.036f, 0.86f, 8, 1, MatStyle::metal(0x334155u));
                }
                extra.addBox({-0.86f, 0.28f, mz - 0.72f}, {0.16f, 0.04f, 0.42f}, benchWood);
                extra.addBox({-0.93f, 0.35f, mz - 0.72f}, {0.04f, 0.12f, 0.42f}, benchWood);
                const f32 pxArr[] = {-0.62f, -0.58f, -0.68f};
                const f32 pzArr[] = {mz + 0.36f, mz - 0.46f, mz + 0.98f};
                const u32 pCols[] = {0x2563EBu, 0xDC2626u, 0xEAB308u};
                for (int i = 0; i < 3; ++i) {
                    extra.addCylinder({pxArr[i], 0.32f, pzArr[i]}, 0.045f, 0.035f, 0.20f, 6, 1, MatStyle::matte(pCols[i], 0.7f));
                    extra.addSphere({pxArr[i], 0.45f, pzArr[i]}, 0.038f, 6, 6, MatStyle::matte(0xF1C9A5u, 0.7f));
                }
                extra.addBox({-1.015f, 0.56f, mz - 0.18f}, {0.04f, 0.56f, 0.34f}, doorCol);
                const f32 wzs[] = {mz - 1.00f, mz - 0.56f, mz + 0.20f, mz + 0.64f};
                for (f32 wz : wzs) {
                    extra.addBox({-1.016f, 0.76f, wz}, {0.03f, 0.40f, 0.34f}, white);
                    glow.addBox({-1.005f, 0.76f, wz}, {0.03f, 0.32f, 0.26f}, win);
                }
                extra.addBox({-1.80f, 0.76f, mz - 1.38f}, {0.42f, 0.40f, 0.03f}, white);
                glow.addBox({-1.80f, 0.76f, mz - 1.39f}, {0.34f, 0.32f, 0.03f}, win);
                extra.addCylinder({-0.46f, 0.96f, mz - 0.18f}, 0.085f, 0.085f, 0.045f, 12, 2, white);
            } else {
                // Iconic open Scandinavian BRIO wooden station: pale beechwood deck, 4 round beechwood corner posts,
                // red central arch portal, curved glossy emerald-green plastic canopy & top sign arch!
                // Keeps exact 2 * RAW_L_BASE track & platform footprint (x in [-2.72, -0.34], topY = 0.20f).
                detailTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF7EBDAu, 0.48f);
                MatStyle redPortal = MatStyle::paint(0xC92622u, 0.26f, 0.05f);
                MatStyle greenCanopy = MatStyle::paint(0x15883Du, 0.22f, 0.05f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.28f);
                MatStyle benchWood = MatStyle::wood(0xE0BE8Eu, 0.56f);
                // Pale beechwood platform deck flush at x = -0.34f, topY = 0.20f
                detail.addBox({-1.53f, 0.10f, mz}, {2.38f, 0.20f, 3.68f}, beech);
                // Subtle red safety stripe along platform edge
                extra.addBox({-0.42f, 0.204f, mz}, {0.06f, 0.012f, 3.60f}, redPortal);
                // 4 sturdy round beechwood corner posts
                const f32 postX[] = {-2.46f, -0.60f};
                const f32 postZ[] = {mz - 1.54f, mz + 1.54f};
                for (f32 px : postX) {
                    for (f32 pz : postZ) {
                        detail.addCylinder({px, 0.86f, pz}, 0.095f, 0.095f, 1.32f, 12, 1, beech);
                    }
                }
                // Iconic glossy red central arch portal & back panel wall
                extra.addBox({-2.36f, 0.82f, mz}, {0.14f, 1.24f, 1.66f}, redPortal);
                extra.addBox({-2.44f, 0.82f, mz}, {0.04f, 0.64f, 0.72f}, white);
                extra.addBox({-2.46f, 0.82f, mz}, {0.03f, 0.54f, 0.62f}, MatStyle::glass(0xFFEBA8u, 0.18f));
                // Curved glossy emerald-green molded plastic canopy over the entire open platform
                const int cSegs = 10;
                for (int i = 0; i < cSegs; ++i) {
                    f32 t = ((f32)i + 0.5f) / (f32)cSegs;
                    f32 u = t * 2.0f - 1.0f;
                    f32 cx = -1.53f + u * 1.08f;
                    f32 cy = 1.50f + 0.30f * (1.0f - u * u);
                    f32 tilt = -m_atan2f(2.0f * 0.30f * u, 1.08f);
                    extra.setTransform(Mat4::translate({cx, cy, mz}) * Mat4::rotateZ(tilt));
                    extra.addBox({0, 0, 0}, {0.36f, 0.095f, 3.60f}, greenCanopy);
                    extra.resetTransform();
                }
                // Green arch header sign atop canopy
                extra.addBox({-1.53f, 1.94f, mz}, {0.14f, 0.24f, 1.48f}, greenCanopy);
                extra.addBox({-1.45f, 1.94f, mz}, {0.03f, 0.14f, 1.20f}, white);
                // Wooden bench, friendly conductor peg figure & black suitcase on open deck
                extra.addBox({-1.88f, 0.30f, mz - 0.96f}, {0.26f, 0.08f, 0.58f}, benchWood);
                extra.addBox({-1.98f, 0.42f, mz - 0.96f}, {0.06f, 0.20f, 0.58f}, benchWood);
                extra.addCylinder({-1.08f, 0.38f, mz + 0.42f}, 0.075f, 0.065f, 0.32f, 8, 1, MatStyle::paint(0x1E5AB8u, 0.30f));
                extra.addSphere({-1.08f, 0.60f, mz + 0.42f}, 0.075f, 8, 8, MatStyle::wood(0xF5D2B2u, 0.42f));
                extra.addCylinder({-1.08f, 0.67f, mz + 0.42f}, 0.08f, 0.07f, 0.05f, 8, 1, redPortal);
                // Tiny black wooden suitcase
                extra.addBox({-0.88f, 0.29f, mz + 0.62f}, {0.18f, 0.18f, 0.12f}, MatStyle::paint(0x181A1Eu, 0.28f));
                extra.addCylinder({-0.48f, 1.24f, mz}, 0.09f, 0.09f, 0.05f, 12, 2, white);
                glow.addSphere({-1.53f, 1.38f, mz}, 0.09f, 8, 8, MatStyle::matte(0xFFEBA8u, 0.18f));
            }
            break;
        }
        case PART_DEPOT: {
            // Hollow drive-through depot spanning 2 straight track lengths with hinged double doors on BOTH ends!
            f32 len = RAW_L_BASE * 2.0f;
            f32 mz = RAW_L_BASE;
            addStraightTrackGeo(bed, extra, marklin, {0, 0, 0}, {0, 0, len});

            MatStyle stone = MatStyle::matte(0x5B6066u, 0.90f);
            MatStyle iron = MatStyle::metal(0x272A30u, 0.45f, 0.72f);
            MatStyle winGlow = MatStyle::glass(0xFFE7A8u, 0.18f);
            MatStyle sillCol = marklin ? MatStyle::matte(0x475569u, 0.85f) : MatStyle::wood(0xE0BE8Eu, 0.56f);

            // Side plinths strictly under side walls (clear of track bed!)
            const f32 pSides[] = {-1.01f, 1.01f};
            for (f32 px : pSides) {
                extra.addBox({px, 0.07f, mz}, {0.36f, 0.14f, len - 0.24f}, stone);
            }

            // Side walls strictly between end frames (z in [0.35, len - 0.35], y in [0.14, 1.72])
            detailTex = marklin ? TEX_BRICK : TEX_BEECHWOOD;
            MatStyle wallSt = marklin ? MatStyle::matte(0xFFFFFFu, 0.85f) : MatStyle::wood(0xF5E7CEu, 0.50f);
            detail.addBox({-0.99f, 0.93f, mz}, {0.30f, 1.58f, len - 0.70f}, wallSt);
            detail.addBox({ 0.99f, 0.93f, mz}, {0.30f, 1.58f, len - 0.70f}, wallSt);

            // End doorway frames at BOTH ends (z = 0.24 and z = len - 0.24, depth = 0.22 -> ZERO overlap with side walls!)
            const f32 zEnds[] = {0.24f, len - 0.24f};
            for (f32 zEnd : zEnds) {
                detail.addBox({-0.86f, 0.93f, zEnd}, {0.56f, 1.58f, 0.22f}, wallSt);
                detail.addBox({ 0.86f, 0.93f, zEnd}, {0.56f, 1.58f, 0.22f}, wallSt);
                detail.addBox({ 0.0f,  1.57f, zEnd}, {1.16f, 0.30f, 0.22f}, wallSt);
            }

            if (marklin) {
                // Tiled gable roof with skylight ridge vent
                roofTex = TEX_ROOF_TILES;
                roofM.addGableRoof({0, 1.72f, mz}, 2.40f, len - 0.22f, 0.78f, 0.16f, MatStyle::matte(0xFFFFFFu, 0.78f));
                extra.addBox({0, 2.52f, mz}, {0.42f, 0.18f, len - 1.40f}, stone);
                extra.addBox({0, 2.63f, mz}, {0.50f, 0.06f, len - 1.28f}, iron);
                const f32 wzs[] = {0.86f, 1.70f, 2.54f, 3.38f};
                for (f32 wz : wzs) {
                    extra.addBox({ 1.155f, 0.72f, wz}, {0.03f, 0.04f, 0.38f}, sillCol);
                    extra.addBox({-1.155f, 0.72f, wz}, {0.03f, 0.04f, 0.38f}, sillCol);
                    glow.addBox({ 1.155f, 0.96f, wz}, {0.025f, 0.44f, 0.34f}, winGlow);
                    glow.addBox({-1.155f, 0.96f, wz}, {0.025f, 0.44f, 0.34f}, winGlow);
                }
            } else {
                // Smooth curved glossy red molded plastic barrel roof (no gaps/slats!)
                MatStyle redRoof = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                const int rSegs = 10;
                for (int i = 0; i < rSegs; ++i) {
                    f32 t = ((f32)i + 0.5f) / (f32)rSegs;
                    f32 u = t * 2.0f - 1.0f;
                    f32 rx = u * 1.12f;
                    f32 ry = 1.68f + 0.54f * (1.0f - u * u);
                    f32 tilt = -m_atan2f(2.0f * 0.54f * u, 1.12f);
                    extra.setTransform(Mat4::translate({rx, ry, mz}) * Mat4::rotateZ(tilt));
                    extra.addBox({0, 0, 0}, {0.36f, 0.13f, len - 0.18f}, redRoof);
                    extra.resetTransform();
                }
                const f32 wzs[] = {1.06f, mz, len - 1.06f};
                for (f32 wz : wzs) {
                    extra.addBox({ 1.155f, 0.72f, wz}, {0.03f, 0.04f, 0.38f}, sillCol);
                    extra.addBox({-1.155f, 0.72f, wz}, {0.03f, 0.04f, 0.38f}, sillCol);
                    glow.addBox({ 1.155f, 0.96f, wz}, {0.025f, 0.44f, 0.34f}, winGlow);
                    glow.addBox({-1.155f, 0.96f, wz}, {0.025f, 0.44f, 0.34f}, winGlow);
                }
            }
            // Warm interior overhead glow strip
            glow.addBox({0, 1.58f, mz}, {0.30f, 0.05f, len - 1.20f}, MatStyle::matte(0xFFEBA8u, 0.18f));

            // Hinged double door leaves (hinge at x=0, z=0; doorLeafL extends +X, doorLeafR extends -X)
            MeshBuilder dL, dR; dL.init(); dR.init();
            if (marklin) {
                MatStyle doorWood = MatStyle::wood(0x5D3D22u, 0.65f);
                MatStyle doorWin = MatStyle::glass(0x28435Au, 0.12f);
                dL.addBox({ 0.285f, 0.785f, 0.0f}, {0.57f, 1.24f, 0.07f}, doorWood);
                dR.addBox({-0.285f, 0.785f, 0.0f}, {0.57f, 1.24f, 0.07f}, doorWood);
                const f32 dfz[] = {-0.042f, 0.042f};
                const f32 hys[] = {0.42f, 1.24f};
                for (f32 fz : dfz) {
                    for (f32 hy : hys) {
                        dL.addBox({ 0.20f, hy, fz}, {0.34f, 0.05f, 0.014f}, iron);
                        dR.addBox({-0.20f, hy, fz}, {0.34f, 0.05f, 0.014f}, iron);
                    }
                    dL.addBox({ 0.55f, 0.785f, fz}, {0.035f, 1.24f, 0.014f}, iron);
                    dR.addBox({-0.55f, 0.785f, fz}, {0.035f, 1.24f, 0.014f}, iron);
                    dL.addBox({ 0.30f, 1.02f, fz}, {0.22f, 0.24f, 0.014f}, doorWin);
                    dR.addBox({-0.30f, 1.02f, fz}, {0.22f, 0.24f, 0.014f}, doorWin);
                }
            } else {
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle panelWood = MatStyle::wood(0xF5E7CEu, 0.48f);
                MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.12f, 0.94f);
                dL.addBox({ 0.285f, 0.785f, 0.0f}, {0.57f, 1.24f, 0.07f}, redGloss);
                dR.addBox({-0.285f, 0.785f, 0.0f}, {0.57f, 1.24f, 0.07f}, redGloss);
                const f32 dfz[] = {-0.042f, 0.042f};
                const f32 hkz[] = {-0.048f, 0.048f};
                for (f32 fz : dfz) {
                    dL.addBox({ 0.285f, 0.785f, fz}, {0.38f, 0.88f, 0.014f}, panelWood);
                    dR.addBox({-0.285f, 0.785f, fz}, {0.38f, 0.88f, 0.014f}, panelWood);
                }
                for (f32 kz : hkz) {
                    dL.addSphere({ 0.48f, 0.74f, kz}, 0.036f, 6, 8, chrome);
                    dR.addSphere({-0.48f, 0.74f, kz}, 0.036f, 6, 8, chrome);
                }
            }
            e.doorLeafL = dL.uploadScaled(PART_SCALE);
            e.doorLeafR = dR.uploadScaled(PART_SCALE);
            dL.freeAll(); dR.freeAll();
            break;
        }
        case PART_FLEX:
            // Per-instance spline geometry is built dynamically by buildFlexTrackMesh()
            break;
    }

    e.base = bed.uploadScaled(PART_SCALE);
    e.baseTex = marklin ? TEX_BALLAST : TEX_BEECHWOOD;
    e.extra = extra.uploadScaled(PART_SCALE);
    e.extraTex = TEX_WHITE;
    e.detail = detail.uploadScaled(PART_SCALE);
    e.detailTex = detailTex;
    e.roof = roofM.uploadScaled(PART_SCALE);
    e.roofTex = roofTex;
    e.glowMesh = glow.uploadScaled(PART_SCALE);
    bed.freeAll(); extra.freeAll(); detail.freeAll(); roofM.freeAll(); glow.freeAll();
}

static void buildSceneryPart(PartMeshEntry& e, bool marklin, i32 partId) {
    MeshBuilder b, ex, dt, rf, g;
    b.init(); ex.init(); dt.init(); rf.init(); g.init();
    TextureId exTex = TEX_BRICK;
    TextureId dtTex = TEX_ROOF_TILES;
    TextureId rfTex = TEX_ROOF_TILES;

    switch (partId) {
        case PART_CRANE: {
            if (marklin) {
                MatStyle yel = MatStyle::paint(0xD99018u, 0.38f, 0.35f);
                MatStyle dark = MatStyle::matte(0x1F2937u, 0.55f);
                b.addBox({0, 0.10f, 0}, {1.15f, 0.20f, 1.15f}, MatStyle::matte(0x6B7280u, 0.85f));
                b.addBox({0, 1.15f, 0}, {0.38f, 2.0f, 0.38f}, yel);
                b.addBox({0, 2.15f, 0.68f}, {0.26f, 0.26f, 2.2f}, yel);
                b.addBox({0, 2.05f, -0.45f}, {0.50f, 0.42f, 0.46f}, dark);
                b.addCylinder({0, 1.48f, 1.48f}, 0.02f, 0.02f, 1.25f, 6, 1, dark);
                b.addBox({0, 0.78f, 1.48f}, {0.42f, 0.34f, 0.56f}, MatStyle::paint(0xB83227u, 0.42f));
            } else {
                // Iconic BRIO harbour/magnetic crane: dark-grey hazard-trimmed pedestal, beechwood base, red cab,
                // black boom arm, rope & shiny chrome magnetic grapple!
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle greyPlast = MatStyle::paint(0x5B626Au, 0.34f, 0.05f);
                MatStyle blackGloss = MatStyle::paint(0x181A1Eu, 0.26f, 0.08f);
                MatStyle yel = MatStyle::paint(0xF5C418u, 0.28f);
                MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
                // Molded dark-grey pedestal with yellow/black hazard trim stripes
                b.addBeveledBox({0, 0.12f, 0}, {1.26f, 0.24f, 1.26f}, 0.04f, greyPlast);
                b.addBox({0, 0.25f,  0.54f}, {1.06f, 0.05f, 0.12f}, yel);
                b.addBox({0, 0.25f, -0.54f}, {1.06f, 0.05f, 0.12f}, yel);
                // Beechwood pillar tower & red rotating cab housing
                ex.addBox({0, 0.92f, 0}, {0.56f, 1.32f, 0.56f}, beech);
                b.addBeveledBox({0, 1.72f, -0.06f}, {0.66f, 0.54f, 0.72f}, 0.04f, redGloss);
                b.addBox({0, 1.76f, 0.31f}, {0.46f, 0.26f, 0.04f}, MatStyle::glass(0x1E3A54u, 0.08f));
                // Black hand-crank knob on side & red counterweight
                b.addCylinder({0.38f, 1.66f, -0.10f}, 0.14f, 0.14f, 0.10f, 12, 0, blackGloss);
                // Chunky black jib boom angled outward over tracks
                b.setTransform(Mat4::translate({0, 2.02f, 0.62f}) * Mat4::rotateX(-0.18f));
                b.addBeveledBox({0, 0, 0}, {0.26f, 0.24f, 1.98f}, 0.03f, blackGloss);
                b.resetTransform();
                b.addCylinder({0, 2.18f, 1.56f}, 0.11f, 0.11f, 0.28f, 10, 0, redGloss);
                // Cable + shiny chrome magnetic hook grapple
                b.addCylinder({0, 1.48f, 1.56f}, 0.024f, 0.024f, 1.24f, 6, 1, blackGloss);
                b.addCylinder({0, 0.86f, 1.56f}, 0.14f, 0.10f, 0.18f, 12, 1, redGloss);
                b.addSphere({0, 0.72f, 1.56f}, 0.125f, 10, 12, chrome);
            }
            break;
        }
        case PART_STUGA: {
            // Authentic Swedish Faluröd Stuga with vertical timber siding, full-width X-ridge tiled roof, chimney & white knutar!
            exTex = TEX_RED_WOOD;
            MatStyle white = MatStyle::matte(0xF3F1EAu, 0.6f);
            MatStyle stone = MatStyle::matte(0x60656Bu, 0.88f);
            b.addBox({0, 0.07f, 0}, {1.74f, 0.14f, 1.34f}, stone);
            if (marklin) {
                ex.addBox({0, 0.66f, 0}, {1.65f, 1.04f, 1.25f}, MatStyle::matte(0xFFFFFFu, 0.82f));
                dt.setTransform(Mat4::translate({0, 1.18f, 0}) * Mat4::rotateY(HALF_PI));
                dt.addGableRoof({0, 0, 0}, 1.38f, 1.76f, 0.72f, 0.22f, MatStyle::matte(0xFFFFFFu, 0.78f));
                dt.resetTransform();
            } else {
                b.addBox({0, 0.66f, 0}, {1.65f, 1.04f, 1.25f}, MatStyle::matte(0x9E2A2Bu, 0.76f));
                b.setTransform(Mat4::translate({0, 1.18f, 0}) * Mat4::rotateY(HALF_PI));
                b.addGableRoof({0, 0, 0}, 1.38f, 1.76f, 0.72f, 0.22f, MatStyle::matte(0x2D3138u, 0.78f));
                b.resetTransform();
            }
            // Ridge beam spanning full X length including overhangs
            b.addBox({0, 1.91f, 0}, {2.20f, 0.055f, 0.08f}, MatStyle::matte(marklin ? 0x6C2A1Bu : 0x22252Au, 0.78f));
            // Brick chimney emerging cleanly from rear slope
            b.addBox({0.36f, 1.82f, -0.20f}, {0.20f, 0.48f, 0.20f}, MatStyle::matte(0x7C2D12u, 0.86f));
            b.addBox({0.36f, 2.06f, -0.20f}, {0.26f, 0.05f, 0.26f}, stone);
            // White corner boards (knutar) strictly above plinth (y in [0.145, 1.180]) and inset cleanly from plinth edge
            const f32 cxa[] = {-0.80f, 0.80f};
            const f32 cza[] = {-0.60f, 0.60f};
            for (f32 cx : cxa) {
                for (f32 cz : cza) {
                    b.addBox({cx, 0.6625f, cz}, {0.10f, 1.035f, 0.10f}, white);
                }
            }
            // Front door & windows cleanly separated in Z
            b.addBox({0, 0.48f, 0.645f}, {0.30f, 0.67f, 0.03f}, white);
            const f32 wxb[] = {-0.48f, 0.48f};
            for (f32 wx : wxb) {
                b.addBox({wx, 0.70f, 0.645f}, {0.32f, 0.32f, 0.03f}, white);
                g.addBox({wx, 0.70f, 0.668f}, {0.24f, 0.24f, 0.012f}, MatStyle::matte(0xFFE799u, 0.2f));
                b.addBox({wx, 0.70f, 0.679f}, {0.025f, 0.25f, 0.008f}, white);
                b.addBox({wx, 0.70f, 0.679f}, {0.25f, 0.025f, 0.008f}, white);
            }
            break;
        }
        case PART_SIGNAL_BOX: {
            // Iconic grey/light-blue rail yard signal tower (ställverkstorn) with wrap-around windows & stairs
            exTex = TEX_PLASTER;
            MatStyle baseCol = MatStyle::matte(0x787E86u, 0.86f);
            MatStyle upperBlue = MatStyle::paint(marklin ? 0x5B7B94u : 0x2563EBu, 0.56f);
            MatStyle roofCol = MatStyle::matte(0x3B4048u, 0.72f);
            MatStyle win = MatStyle::glass(0xFFEBA8u, 0.12f);
            MatStyle rail = MatStyle::metal(0x334155u, 0.45f, 0.72f);
            b.addBox({0, 0.08f, 0}, {1.28f, 0.16f, 1.08f}, MatStyle::matte(0x4B5563u, 0.90f));
            if (marklin) {
                ex.addBox({0, 0.735f, 0}, {1.06f, 1.15f, 0.88f}, MatStyle::matte(0xE8E4DCu, 0.85f));
            } else {
                b.addBox({0, 0.735f, 0}, {1.06f, 1.15f, 0.88f}, baseCol);
            }
            // Overhanging observation room strictly above lower wall (y in [1.31, 1.65] and [1.93, 2.05])
            b.addBox({0, 1.48f, 0}, {1.44f, 0.34f, 1.18f}, upperBlue);
            b.addBox({0, 1.99f, 0}, {1.44f, 0.12f, 1.18f}, upperBlue);
            // Wrap-around glowing panoramic windows strictly between lower & upper blue bands
            g.addBox({0, 1.79f,  0.57f}, {1.30f, 0.27f, 0.03f}, win);
            g.addBox({0, 1.79f, -0.57f}, {1.30f, 0.27f, 0.03f}, win);
            g.addBox({ 0.70f, 1.79f, 0}, {0.03f, 0.27f, 1.06f}, win);
            g.addBox({-0.70f, 1.79f, 0}, {0.03f, 0.27f, 1.06f}, win);
            // Flat overhanging pitched roof
            b.addBox({0, 2.095f, 0}, {1.68f, 0.09f, 1.42f}, roofCol);
            b.addBox({0, 2.17f, 0}, {1.20f, 0.06f, 0.96f}, MatStyle::matte(0x4F565Eu, 0.75f));
            // Exterior staircase landing on right side
            b.addBox({0.78f, 1.32f, 0}, {0.42f, 0.06f, 0.56f}, rail);
            b.setTransform(Mat4::translate({0.78f, 0.68f, -0.45f}) * Mat4::rotateX(0.68f));
            b.addBox({0, 0, 0}, {0.36f, 0.06f, 1.50f}, rail);
            b.resetTransform();
            break;
        }
        case PART_CHURCH: {
            // Classic white Swedish countryside church with bell tower & red tiled roof
            exTex = TEX_PLASTER;
            MatStyle stone = MatStyle::matte(0x6B7075u, 0.90f);
            MatStyle darkWin = MatStyle::glass(0x1E293Bu, 0.14f);
            MatStyle gold = MatStyle::metal(0xE0B84Cu, 0.22f, 0.90f);
            b.addBox({0, 0.08f, 0}, {1.44f, 0.16f, 2.58f}, stone);
            if (marklin) {
                ex.addBox({0, 0.76f, 0.22f}, {1.30f, 1.20f, 1.98f}, MatStyle::matte(0xFFFFFFu, 0.85f));
                ex.addBox({0, 1.36f, -0.92f}, {0.88f, 2.40f, 0.82f}, MatStyle::matte(0xFFFFFFu, 0.85f));
                dt.addGableRoof({0, 1.36f, 0.22f}, 1.40f, 2.12f, 0.84f, 0.14f, MatStyle::matte(0xFFFFFFu, 0.78f));
                dt.addGableRoof({0, 2.56f, -0.92f}, 0.98f, 0.96f, 0.64f, 0.10f, MatStyle::matte(0xFFFFFFu, 0.78f));
            } else {
                b.addBox({0, 0.76f, 0.22f}, {1.30f, 1.20f, 1.98f}, MatStyle::matte(0xF5F4F0u, 0.75f));
                b.addBox({0, 1.36f, -0.92f}, {0.88f, 2.40f, 0.82f}, MatStyle::matte(0xF5F4F0u, 0.75f));
                b.addGableRoof({0, 1.36f, 0.22f}, 1.40f, 2.12f, 0.84f, 0.14f, MatStyle::matte(0xA63428u, 0.65f));
                b.addGableRoof({0, 2.56f, -0.92f}, 0.98f, 0.96f, 0.64f, 0.10f, MatStyle::matte(0xA63428u, 0.65f));
            }
            // Gold cross atop bell tower
            b.addBox({0, 3.42f, -0.92f}, {0.06f, 0.48f, 0.06f}, gold);
            b.addBox({0, 3.50f, -0.92f}, {0.28f, 0.06f, 0.06f}, gold);
            // Side arched nave windows cleanly outside nave walls (±0.65)
            const f32 cws[] = {-0.38f, 0.22f, 0.82f};
            for (f32 cw : cws) {
                b.addBox({ 0.67f, 0.82f, cw}, {0.025f, 0.46f, 0.22f}, darkWin);
                b.addBox({-0.67f, 0.82f, cw}, {0.025f, 0.46f, 0.22f}, darkWin);
            }
            // Entrance door & belfry window cleanly outside tower face (-1.33)
            b.addBox({0, 0.49f, -1.35f}, {0.34f, 0.64f, 0.03f}, MatStyle::wood(0x4E3320u, 0.65f));
            b.addBox({0, 2.04f, -1.35f}, {0.28f, 0.34f, 0.03f}, darkWin);
            break;
        }
        case PART_VILLA: {
            // Classic warm cream/yellow plastered Swedish 70s/80s house with tiled roof & dormer
            exTex = TEX_PLASTER;
            MatStyle stone = MatStyle::matte(0x646A72u, 0.88f);
            MatStyle white = MatStyle::matte(0xF8F7F2u, 0.55f);
            MatStyle win = MatStyle::glass(0xFFEBA8u, 0.16f);
            b.addBox({0, 0.08f, 0}, {2.04f, 0.16f, 1.48f}, stone);
            if (marklin) {
                ex.addBox({0, 0.725f, 0}, {1.92f, 1.13f, 1.36f}, MatStyle::matte(0xF2E2B6u, 0.84f));
                dt.setTransform(Mat4::translate({0, 1.29f, 0}) * Mat4::rotateY(HALF_PI));
                dt.addGableRoof({0, 0, 0}, 1.48f, 2.02f, 0.74f, 0.22f, MatStyle::matte(0xFFFFFFu, 0.78f));
                dt.resetTransform();
            } else {
                b.addBox({0, 0.725f, 0}, {1.92f, 1.13f, 1.36f}, MatStyle::paint(0xE8C872u, 0.55f));
                b.setTransform(Mat4::translate({0, 1.29f, 0}) * Mat4::rotateY(HALF_PI));
                b.addGableRoof({0, 0, 0}, 1.48f, 2.02f, 0.74f, 0.22f, MatStyle::matte(0xB83B28u, 0.65f));
                b.resetTransform();
            }
            // Ridge beam along X
            b.addBox({0, 2.04f, 0}, {2.46f, 0.055f, 0.08f}, MatStyle::matte(0x6C2A1Bu, 0.78f));
            // Dormer & chimney
            b.addBox({0, 1.56f, 0.42f}, {0.62f, 0.36f, 0.48f}, white);
            b.addBox({0, 1.76f, 0.46f}, {0.72f, 0.08f, 0.56f}, MatStyle::matte(0x6C2A1Bu, 0.75f));
            b.addBox({0.58f, 1.88f, -0.18f}, {0.20f, 0.44f, 0.20f}, MatStyle::matte(0x7C2D12u, 0.85f));
            // Door & white-framed windows cleanly separated outside wall (±0.68)
            b.addBox({0, 0.49f, 0.70f}, {0.30f, 0.64f, 0.03f}, MatStyle::wood(0x5C3A21u, 0.65f));
            const f32 vxs[] = {-0.62f, 0.62f};
            for (f32 vx : vxs) {
                b.addBox({vx, 0.72f, 0.70f}, {0.36f, 0.32f, 0.028f}, white);
                g.addBox({vx, 0.72f, 0.724f}, {0.28f, 0.24f, 0.014f}, win);
                b.addBox({vx, 0.72f, -0.70f}, {0.36f, 0.32f, 0.028f}, white);
                g.addBox({vx, 0.72f, -0.724f}, {0.28f, 0.24f, 0.014f}, win);
            }
            break;
        }
        case PART_SIGNAL: {
            if (marklin) {
                MatStyle pole = MatStyle::metal(0x334155u, 0.4f, 0.75f);
                b.addCylinder({0, 0.82f, 0}, 0.05f, 0.05f, 1.64f, 10, 1, pole);
                b.addBox({0, 0.06f, 0}, {0.28f, 0.12f, 0.28f}, pole);
                b.addBox({0, 1.48f, 0.06f}, {0.24f, 0.52f, 0.16f}, MatStyle::matte(0x111827u, 0.5f));
                b.addSphere({0, 1.60f, 0.15f}, 0.06f, 8, 10, MatStyle::matte(0x3B0A0Au, 0.3f));
                g.addSphere({0, 1.38f, 0.15f}, 0.068f, 8, 10, MatStyle::matte(0x22FF66u, 0.12f));
            } else {
                // Classic grey molded Brio toy semaphore signal with chunky red stop paddle
                MatStyle greyPlast = MatStyle::paint(0x6E767Fu, 0.34f, 0.05f);
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.05f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.26f);
                b.addBeveledBox({0, 0.08f, 0}, {0.38f, 0.16f, 0.38f}, 0.03f, greyPlast);
                b.addCylinder({0, 0.82f, 0}, 0.068f, 0.060f, 1.56f, 10, 1, greyPlast);
                b.addBeveledBox({0, 1.50f, 0.05f}, {0.28f, 0.44f, 0.18f}, 0.03f, greyPlast);
                // Red semaphore paddle arm extending sideways
                b.addBox({0.26f, 1.48f, 0.08f}, {0.42f, 0.14f, 0.06f}, redGloss);
                b.addCylinder({0.46f, 1.48f, 0.08f}, 0.11f, 0.11f, 0.06f, 12, 2, redGloss);
                b.addCylinder({0.46f, 1.48f, 0.115f}, 0.055f, 0.055f, 0.02f, 10, 2, white);
                g.addSphere({0, 1.38f, 0.15f}, 0.068f, 8, 10, MatStyle::matte(0x22FF66u, 0.12f));
            }
            break;
        }
        case PART_LAMP: {
            MatStyle pole = MatStyle::metal(0x1E293Bu, 0.35f, 0.75f);
            b.addCylinder({0, 0.90f, 0}, 0.042f, 0.032f, 1.80f, 10, 1, pole);
            b.addCylinder({0, 0.06f, 0}, 0.14f, 0.09f, 0.12f, 10, 1, pole);
            b.addCylinder({0, 1.86f, 0}, 0.14f, 0.05f, 0.10f, 10, 1, pole);
            g.addSphere({0, 1.72f, 0}, 0.11f, 10, 12, MatStyle::matte(0xFFF0B3u, 0.15f));
            break;
        }
        case PART_SIGN_CROSS: {
            MatStyle pole = MatStyle::metal(0x64748Bu, 0.35f, 0.65f);
            MatStyle yel = MatStyle::paint(0xFBBF24u, 0.3f);
            MatStyle red = MatStyle::paint(0xDC2626u, 0.3f);
            b.addCylinder({0, 0.60f, 0}, 0.04f, 0.04f, 1.20f, 8, 1, pole);
            b.addBox({0, 1.18f, 0.04f}, {0.58f, 0.14f, 0.06f}, yel);
            b.addBox({0, 1.18f, 0.06f}, {0.60f, 0.06f, 0.04f}, red);
            b.addBox({0, 1.18f, 0.04f}, {0.14f, 0.58f, 0.06f}, yel);
            break;
        }
        case PART_SIGN_SPEED: {
            MatStyle pole = MatStyle::metal(0x64748Bu, 0.35f, 0.65f);
            b.addCylinder({0, 0.55f, 0}, 0.04f, 0.04f, 1.10f, 8, 1, pole);
            b.addCylinder({0, 1.05f, 0.04f}, 0.24f, 0.24f, 0.06f, 16, 2, MatStyle::paint(0xF8FAFCu, 0.3f));
            b.addCylinder({0, 1.05f, 0.06f}, 0.20f, 0.20f, 0.04f, 16, 2, MatStyle::paint(0x1D4ED8u, 0.3f));
            break;
        }
        case PART_CATENARY: {
            // Classic Märklin green-grey metal H-mast with cantilever arm & overhead wire span
            MatStyle mast = MatStyle::metal(marklin ? 0x4A5952u : 0x64748Bu, 0.42f, 0.72f);
            MatStyle foot = MatStyle::matte(0x787B80u, 0.90f);
            MatStyle wire = MatStyle::metal(0x30363Cu, 0.38f, 0.80f);
            MatStyle ins = MatStyle::paint(0xD8D4CBu, 0.32f);
            b.addBox({0, 0.08f, 0}, {0.26f, 0.16f, 0.26f}, foot);
            b.addBox({0, 1.18f, 0}, {0.10f, 2.20f, 0.10f}, mast);
            b.addBox({0, 1.98f, 0.46f}, {0.045f, 0.045f, 0.96f}, mast);
            b.setTransform(Mat4::translate({0, 1.78f, 0.38f}) * Mat4::rotateX(-0.48f));
            b.addBox({0, 0, 0}, {0.035f, 0.035f, 0.86f}, mast);
            b.resetTransform();
            b.addCylinder({0, 1.98f, 0.18f}, 0.045f, 0.045f, 0.12f, 8, 2, ins);
            b.addBox({0, 1.96f, 0.82f}, {2.12f, 0.022f, 0.022f}, wire);
            b.addBox({0, 2.18f, 0.82f}, {2.12f, 0.018f, 0.018f}, wire);
            b.addBox({0, 2.07f, 0.82f}, {0.018f, 0.22f, 0.018f}, wire);
            break;
        }
        case PART_TREE_PINE: {
            if (marklin) {
                b.addCylinder({0, 0.26f, 0}, 0.11f, 0.075f, 0.54f, 8, 1, MatStyle::wood(0x523722u, 0.88f));
                MatStyle p1 = MatStyle::matte(0x1E3F24u, 0.90f);
                MatStyle p2 = MatStyle::matte(0x28512Eu, 0.90f);
                MatStyle p3 = MatStyle::matte(0x315F34u, 0.90f);
                b.addCone({0, 0.38f, 0}, 0.58f, 0.62f, 10, p1);
                b.addCone({0.02f, 0.74f, -0.02f}, 0.48f, 0.56f, 10, p2);
                b.addCone({-0.02f, 1.08f, 0.02f}, 0.36f, 0.50f, 10, p1);
                b.addCone({0, 1.38f, 0}, 0.24f, 0.46f, 9, p3);
            } else {
                // Authentic BRIO slab-cut beechwood pine plaque with painted green front & back faces + flat base
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle gDark = MatStyle::paint(0x1E7E3Au, 0.28f, 0.04f);
                MatStyle gMid  = MatStyle::paint(0x2E9B47u, 0.28f, 0.04f);
                // Sturdy flat slab base + thick beechwood silhouette edges (non-overlapping tiers & depths)
                ex.addBeveledBox({0, 0.08f, 0}, {0.66f, 0.16f, 0.30f}, 0.025f, beech);
                ex.addBeveledBox({0, 0.29f, 0}, {0.26f, 0.26f, 0.22f}, 0.02f, beech);
                ex.addBeveledBox({0, 0.63f, 0}, {0.86f, 0.42f, 0.24f}, 0.03f, beech);
                ex.addBeveledBox({0, 1.04f, 0}, {0.64f, 0.40f, 0.24f}, 0.03f, beech);
                ex.addBeveledBox({0, 1.42f, 0}, {0.40f, 0.36f, 0.24f}, 0.03f, beech);
                // Inset glossy painted green front & back faces (leaving warm pale beechwood rim!)
                const f32 fz[] = {-0.132f, 0.132f};
                for (f32 z : fz) {
                    b.addBox({0, 0.63f, z}, {0.72f, 0.30f, 0.016f}, gDark);
                    b.addBox({0, 1.04f, z}, {0.50f, 0.28f, 0.016f}, gMid);
                    b.addBox({0, 1.42f, z}, {0.28f, 0.24f, 0.016f}, gDark);
                }
            }
            break;
        }
        case PART_TREE_OAK: {
            if (marklin) {
                b.addCylinder({0, 0.36f, 0}, 0.12f, 0.075f, 0.72f, 8, 1, MatStyle::wood(0x63452Au, 0.86f));
                MatStyle l1 = MatStyle::matte(0x3D5B26u, 0.88f);
                MatStyle l2 = MatStyle::matte(0x526E2Fu, 0.88f);
                MatStyle l3 = MatStyle::matte(0x7A7230u, 0.88f);
                b.addSphere({0, 1.06f, 0}, 0.40f, 9, 11, l1);
                b.addSphere({ 0.28f, 0.92f,  0.16f}, 0.28f, 8, 9, l2);
                b.addSphere({-0.26f, 0.96f, -0.14f}, 0.30f, 8, 9, l2);
                b.addSphere({ 0.12f, 1.24f, -0.18f}, 0.26f, 8, 9, l3);
                b.addSphere({-0.18f, 1.18f,  0.22f}, 0.24f, 8, 9, l1);
                b.addSphere({ 0.02f, 0.86f, -0.26f}, 0.22f, 7, 8, l3);
            } else {
                // Authentic BRIO slab-cut beechwood leafy tree plaque with painted green front & back faces
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle gMid = MatStyle::paint(0x389B42u, 0.28f, 0.04f);
                MatStyle gHi  = MatStyle::paint(0x52B84Cu, 0.28f, 0.04f);
                ex.addBeveledBox({0, 0.08f, 0}, {0.66f, 0.16f, 0.30f}, 0.025f, beech);
                ex.addBeveledBox({0, 0.39f, 0}, {0.24f, 0.46f, 0.20f}, 0.02f, beech);
                ex.addCylinder({0, 1.04f, 0}, 0.48f, 0.48f, 0.24f, 16, 2, beech);
                ex.addCylinder({-0.26f, 0.90f, 0}, 0.28f, 0.28f, 0.216f, 12, 2, beech);
                ex.addCylinder({ 0.26f, 0.90f, 0}, 0.28f, 0.28f, 0.216f, 12, 2, beech);
                const f32 cz[] = {-0.132f, 0.132f};
                for (f32 z : cz) {
                    b.addCylinder({0, 1.04f, z}, 0.40f, 0.40f, 0.014f, 14, 2, gMid);
                }
                const f32 sz[] = {-0.118f, 0.118f};
                for (f32 z : sz) {
                    b.addCylinder({-0.24f, 0.90f, z}, 0.21f, 0.21f, 0.012f, 10, 2, gHi);
                    b.addCylinder({ 0.24f, 0.90f, z}, 0.21f, 0.21f, 0.012f, 10, 2, gHi);
                }
            }
            break;
        }
        case PART_ROCK: {
            MatStyle st = MatStyle::matte(0x78716Cu, 0.94f);
            b.addBeveledBox({0, 0.24f, 0}, {0.95f, 0.48f, 0.78f}, 0.14f, st);
            b.addBeveledBox({0.22f, 0.42f, -0.12f}, {0.55f, 0.36f, 0.52f}, 0.12f, st);
            break;
        }
        case PART_CAR: {
            // Classic boxy 90s Swedish Volvo 740 / glossy red Brio wooden toy car
            MatStyle body = MatStyle::paint(marklin ? 0x1D4ED8u : 0xD92020u, marklin ? 0.26f : 0.22f, marklin ? 0.35f : 0.06f);
            MatStyle glass = MatStyle::glass(0x1E3A54u, 0.08f);
            MatStyle wheel = marklin ? MatStyle::matte(0x18181Bu, 0.75f) : MatStyle::paint(0x1A1D22u, 0.28f, 0.06f);
            MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
            b.addBox({0, 0.20f, 0}, {0.54f, 0.22f, 1.18f}, body);
            b.addBox({0, 0.40f, -0.14f}, {0.50f, 0.22f, 0.74f}, body);
            b.addBox({0, 0.40f, -0.14f}, {0.515f, 0.15f, 0.64f}, glass);
            b.addBox({0, 0.40f, 0.23f}, {0.42f, 0.15f, 0.04f}, glass);
            const f32 sxc[] = {-0.28f, 0.28f};
            for (f32 sx : sxc) {
                const f32 szc[] = {-0.34f, 0.34f};
                for (f32 sz : szc) {
                    b.addCylinder({sx, 0.11f, sz}, 0.11f, 0.11f, 0.07f, 12, 0, wheel);
                    if (!marklin) {
                        b.addCylinder({sx + (sx > 0 ? 0.032f : -0.032f), 0.11f, sz}, 0.042f, 0.042f, 0.02f, 8, 0, chrome);
                    }
                }
            }
            g.addBox({ 0.17f, 0.20f, 0.595f}, {0.10f, 0.06f, 0.03f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            g.addBox({-0.17f, 0.20f, 0.595f}, {0.10f, 0.06f, 0.03f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            break;
        }
        case PART_ROAD_STRAIGHT: {
            // Flat speckled asphalt street (Märklin) OR pale beechwood BRIO roadway with white lines & grey curb edges
            MatStyle white = MatStyle::matte(0xECECE8u, 0.55f);
            if (marklin) {
                exTex = TEX_ASPHALT;
                ex.addBox({0, 0.018f, 0}, {1.52f, 0.036f, RAW_L_BASE}, MatStyle::matte(0xFFFFFFu, 0.92f));
            } else {
                exTex = TEX_BEECHWOOD;
                ex.addBox({0, 0.018f, 0}, {1.52f, 0.036f, RAW_L_BASE}, MatStyle::wood(0xFBF4E8u, 0.52f, 0.65f));
                MatStyle curb = MatStyle::paint(0x8A9199u, 0.36f);
                b.addBox({-0.78f, 0.020f, 0}, {0.06f, 0.040f, RAW_L_BASE}, curb);
                b.addBox({ 0.78f, 0.020f, 0}, {0.06f, 0.040f, RAW_L_BASE}, curb);
            }
            b.addBox({-0.70f, 0.038f, 0}, {0.04f, 0.008f, RAW_L_BASE}, white);
            b.addBox({ 0.70f, 0.038f, 0}, {0.04f, 0.008f, RAW_L_BASE}, white);
            const f32 dz[] = {-0.62f, 0.0f, 0.62f};
            for (f32 z : dz) {
                b.addBox({0, 0.038f, z}, {0.035f, 0.008f, 0.36f}, white);
            }
            break;
        }
        case PART_ROAD_CURVE: {
            // Wide asphalt plaza (Märklin) OR pale beechwood BRIO intersection plaza with grey curbs & white guide lines
            MatStyle curb = MatStyle::matte(marklin ? 0x9CA3AFu : 0x8A9199u, 0.75f);
            if (marklin) {
                exTex = TEX_ASPHALT;
                ex.addBox({0, 0.018f, 0}, {2.24f, 0.036f, 2.24f}, MatStyle::matte(0xFFFFFFu, 0.92f));
            } else {
                exTex = TEX_BEECHWOOD;
                ex.addBox({0, 0.018f, 0}, {2.24f, 0.036f, 2.24f}, MatStyle::wood(0xFBF4E8u, 0.52f, 0.65f));
                MatStyle white = MatStyle::matte(0xECECE8u, 0.55f);
                b.addBox({0, 0.038f, 0}, {0.035f, 0.008f, 1.40f}, white);
                b.addBox({0, 0.038f, 0}, {1.40f, 0.008f, 0.035f}, white);
            }
            b.addBox({0, 0.012f, 0}, {2.34f, 0.024f, 2.34f}, curb);
            break;
        }
        case PART_HEDGE: {
            // Dense bumpy dark-mossy garden hedge
            MatStyle h1 = MatStyle::matte(0x2F4A20u, 0.92f);
            MatStyle h2 = MatStyle::matte(0x3D5E29u, 0.92f);
            b.addBox({0, 0.16f, 0}, {0.32f, 0.32f, 1.54f}, h1);
            const f32 hzs[] = {-0.58f, -0.20f, 0.20f, 0.58f};
            for (int i = 0; i < 4; ++i) {
                b.addSphere({(i & 1) ? 0.03f : -0.03f, 0.28f, hzs[i]}, 0.20f, 7, 8, (i & 1) ? h2 : h1);
            }
            break;
        }
        case PART_FENCE: {
            // Rustic Swedish wooden yard fence
            MatStyle wood = MatStyle::wood(0x8C6B48u, 0.84f);
            const f32 fzs[] = {-0.72f, -0.24f, 0.24f, 0.72f};
            for (f32 fz : fzs) {
                b.addBox({0, 0.22f, fz}, {0.06f, 0.44f, 0.06f}, wood);
            }
            b.addBox({0.03f, 0.16f, 0}, {0.03f, 0.06f, 1.56f}, wood);
            b.addBox({0.03f, 0.34f, 0}, {0.03f, 0.06f, 1.56f}, wood);
            break;
        }
        case PART_BUS: {
            if (marklin) {
                MatStyle white = MatStyle::paint(0xF1F5F9u, 0.28f, 0.15f);
                MatStyle green = MatStyle::paint(0x1E7B3Cu, 0.32f, 0.15f);
                MatStyle glass = MatStyle::glass(0x1E3A54u, 0.08f);
                MatStyle wheel = MatStyle::matte(0x18181Bu, 0.78f);
                b.addBox({0, 0.24f, 0}, {0.60f, 0.22f, 1.88f}, green);
                b.addBox({0, 0.50f, 0}, {0.58f, 0.32f, 1.84f}, white);
                b.addBox({0, 0.52f, 0}, {0.60f, 0.18f, 1.58f}, glass);
                b.addBox({0, 0.50f, 0.92f}, {0.52f, 0.22f, 0.04f}, glass);
                const f32 sxb[] = {-0.30f, 0.30f};
                const f32 szb[] = {-0.56f, 0.56f};
                for (f32 sx : sxb) {
                    for (f32 sz : szb) {
                        b.addCylinder({sx, 0.12f, sz}, 0.12f, 0.12f, 0.07f, 12, 0, wheel);
                    }
                }
            } else {
                // Iconic green & pale beechwood open BRIO wooden bus with chrome wheel hubs
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.48f);
                MatStyle green = MatStyle::paint(0x16A34Au, 0.22f, 0.05f);
                MatStyle glass = MatStyle::glass(0x1E3A54u, 0.08f);
                MatStyle wheel = MatStyle::paint(0x1A1D22u, 0.28f, 0.06f);
                MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
                b.addBeveledBox({0, 0.24f, 0}, {0.62f, 0.24f, 1.86f}, 0.03f, green);
                ex.addBeveledBox({0, 0.50f, 0}, {0.60f, 0.30f, 1.80f}, 0.035f, beech);
                b.addBox({0, 0.52f, 0}, {0.615f, 0.18f, 1.52f}, glass);
                b.addBox({0, 0.50f, 0.91f}, {0.50f, 0.20f, 0.04f}, glass);
                const f32 sxb[] = {-0.31f, 0.31f};
                const f32 szb[] = {-0.54f, 0.54f};
                for (f32 sx : sxb) {
                    for (f32 sz : szb) {
                        b.addCylinder({sx, 0.125f, sz}, 0.125f, 0.125f, 0.075f, 12, 0, wheel);
                        b.addCylinder({sx + (sx > 0 ? 0.035f : -0.035f), 0.125f, sz}, 0.045f, 0.045f, 0.02f, 8, 0, chrome);
                    }
                }
            }
            g.addBox({ 0.20f, 0.22f, 0.945f}, {0.10f, 0.06f, 0.02f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            g.addBox({-0.20f, 0.22f, 0.945f}, {0.10f, 0.06f, 0.02f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            break;
        }
        case PART_TRUCK: {
            if (marklin) {
                MatStyle red = MatStyle::paint(0xC82824u, 0.30f, 0.25f);
                MatStyle box = MatStyle::matte(0xCBD5E1u, 0.65f);
                MatStyle dark = MatStyle::matte(0x18181Bu, 0.78f);
                MatStyle glass = MatStyle::glass(0x1E3A54u, 0.08f);
                b.addBox({0, 0.18f, 0}, {0.58f, 0.14f, 1.62f}, dark);
                b.addBox({0, 0.42f, 0.56f}, {0.58f, 0.44f, 0.46f}, red);
                b.addBox({0, 0.48f, 0.78f}, {0.50f, 0.18f, 0.04f}, glass);
                b.addBox({0, 0.52f, -0.26f}, {0.62f, 0.62f, 1.12f}, box);
                b.addBox({0, 0.52f, -0.26f}, {0.635f, 0.12f, 0.96f}, red);
                const f32 sxt[] = {-0.30f, 0.30f};
                const f32 szt[] = {-0.48f, 0.52f};
                for (f32 sx : sxt) {
                    for (f32 sz : szt) {
                        b.addCylinder({sx, 0.12f, sz}, 0.12f, 0.12f, 0.08f, 12, 0, dark);
                    }
                }
            } else {
                // Red cab & dark-grey flatbed BRIO truck carrying a blue wooden container + chrome hubs
                MatStyle red = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle bedGrey = MatStyle::paint(0x525860u, 0.34f, 0.06f);
                MatStyle crateBlue = MatStyle::paint(0x2563EBu, 0.24f, 0.06f);
                MatStyle wheel = MatStyle::paint(0x1A1D22u, 0.28f, 0.06f);
                MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
                MatStyle glass = MatStyle::glass(0x1E3A54u, 0.08f);
                b.addBox({0, 0.18f, 0}, {0.58f, 0.14f, 1.62f}, bedGrey);
                b.addBeveledBox({0, 0.44f, 0.56f}, {0.58f, 0.46f, 0.46f}, 0.035f, red);
                b.addBox({0, 0.50f, 0.78f}, {0.48f, 0.18f, 0.04f}, glass);
                b.addBox({0, 0.28f, -0.26f}, {0.62f, 0.08f, 1.08f}, bedGrey);
                b.addBeveledBox({0, 0.50f, -0.26f}, {0.48f, 0.36f, 0.86f}, 0.03f, crateBlue);
                b.addCylinder({0, 0.695f, -0.26f}, 0.068f, 0.068f, 0.03f, 10, 1, chrome);
                const f32 sxt[] = {-0.31f, 0.31f};
                const f32 szt[] = {-0.48f, 0.52f};
                for (f32 sx : sxt) {
                    for (f32 sz : szt) {
                        b.addCylinder({sx, 0.125f, sz}, 0.125f, 0.125f, 0.08f, 12, 0, wheel);
                        b.addCylinder({sx + (sx > 0 ? 0.038f : -0.038f), 0.125f, sz}, 0.045f, 0.045f, 0.02f, 8, 0, chrome);
                    }
                }
            }
            g.addBox({ 0.20f, 0.28f, 0.795f}, {0.09f, 0.06f, 0.02f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            g.addBox({-0.20f, 0.28f, 0.795f}, {0.09f, 0.06f, 0.02f}, MatStyle::matte(0xFFF6C2u, 0.15f));
            break;
        }
        case PART_KIOSK: {
            // Classic Swedish station newsstand kiosk (Tidningskiosk) with striped awning & glowing window
            exTex = TEX_PLASTER;
            MatStyle stone = MatStyle::matte(0x6B7075u, 0.88f);
            MatStyle red = MatStyle::paint(0xC82824u, 0.36f);
            MatStyle white = MatStyle::matte(0xF6F5F0u, 0.52f);
            MatStyle darkRoof = MatStyle::matte(0x3B4048u, 0.72f);
            MatStyle wood = MatStyle::wood(0x8C5E35u, 0.72f);
            b.addBox({0, 0.06f, 0}, {1.20f, 0.12f, 1.06f}, stone);
            if (marklin) {
                ex.addBox({0, 0.55f, 0}, {1.06f, 0.86f, 0.90f}, MatStyle::matte(0xF2EAD8u, 0.84f));
            } else {
                b.addBox({0, 0.55f, 0}, {1.06f, 0.86f, 0.90f}, MatStyle::paint(0xF4E2B8u, 0.50f));
            }
            // Sloped pitched kiosk roof with overhanging fascia
            b.setTransform(Mat4::translate({0, 1.05f, 0.02f}) * Mat4::rotateX(0.16f));
            b.addBox({0, 0, 0}, {1.26f, 0.10f, 1.12f}, darkRoof);
            b.resetTransform();
            // Red-and-white striped awning over the serving counter
            b.setTransform(Mat4::translate({0, 0.84f, 0.54f}) * Mat4::rotateX(0.45f));
            for (int i = 0; i < 5; ++i) {
                f32 ax = -0.44f + (f32)i * 0.22f;
                b.addBox({ax, 0, 0}, {0.22f, 0.045f, 0.28f}, (i & 1) ? white : red);
            }
            b.resetTransform();
            // Serving counter ledge, glowing window, and small side newspaper rack
            b.addBox({0, 0.44f, 0.52f}, {0.74f, 0.06f, 0.12f}, wood);
            g.addBox({0, 0.62f, 0.470f}, {0.68f, 0.30f, 0.024f}, MatStyle::glass(0xFFEBA8u, 0.18f));
            b.addBox({-0.59f, 0.33f, 0.22f}, {0.10f, 0.42f, 0.34f}, red);
            b.addBox({-0.65f, 0.38f, 0.22f}, {0.02f, 0.26f, 0.24f}, white);
            break;
        }
        case PART_BARN: {
            // Wide Swedish Faluröd barn (lada) with X-ridge tiled roof, white doors, loft hatch & stacked log pile!
            exTex = TEX_RED_WOOD;
            MatStyle stone = MatStyle::matte(0x5B6066u, 0.90f);
            MatStyle white = MatStyle::matte(0xF3F1EAu, 0.58f);
            MatStyle logWood = MatStyle::wood(0x8C5F34u, 0.84f);
            b.addBox({0, 0.08f, 0}, {2.24f, 0.16f, 1.62f}, stone);
            if (marklin) {
                ex.addBox({0, 0.79f, 0}, {2.14f, 1.26f, 1.52f}, MatStyle::matte(0xFFFFFFu, 0.82f));
                dt.setTransform(Mat4::translate({0, 1.42f, 0}) * Mat4::rotateY(HALF_PI));
                dt.addGableRoof({0, 0, 0}, 1.64f, 2.24f, 0.88f, 0.22f, MatStyle::matte(0xFFFFFFu, 0.78f));
                dt.resetTransform();
            } else {
                b.addBox({0, 0.79f, 0}, {2.14f, 1.26f, 1.52f}, MatStyle::matte(0x9E2A2Bu, 0.76f));
                b.setTransform(Mat4::translate({0, 1.42f, 0}) * Mat4::rotateY(HALF_PI));
                b.addGableRoof({0, 0, 0}, 1.64f, 2.24f, 0.88f, 0.22f, MatStyle::matte(0x7F1D1Du, 0.72f));
                b.resetTransform();
            }
            // Ridge beam along X
            b.addBox({0, 2.31f, 0}, {2.68f, 0.06f, 0.09f}, MatStyle::matte(0x5E2418u, 0.78f));
            // White corner boards (knutar) strictly above stone plinth & proud of walls
            const f32 bxa[] = {-1.05f, 1.05f};
            const f32 bza[] = {-0.74f, 0.74f};
            for (f32 bx : bxa) {
                for (f32 bz : bza) {
                    b.addBox({bx, 0.7925f, bz}, {0.10f, 1.255f, 0.10f}, white);
                }
            }
            // Wide white double barn doors + divider & upper loft hatch
            b.addBox({0, 0.555f, 0.78f}, {0.82f, 0.78f, 0.03f}, white);
            b.addBox({0, 0.555f, 0.803f}, {0.03f, 0.78f, 0.012f}, MatStyle::matte(0x7F1D1Du, 0.72f));
            b.addBox({0, 1.20f, 0.78f}, {0.38f, 0.32f, 0.03f}, white);
            // Neat stacked timber log pile beside the right (+X) gable wall
            for (int row = 0; row < 3; ++row) {
                int cols = 3 - row;
                for (int col = 0; col < cols; ++col) {
                    f32 lz = -0.22f + ((f32)col - (f32)(cols - 1) * 0.5f) * 0.19f;
                    f32 ly = 0.09f + (f32)row * 0.16f;
                    b.addCylinder({1.28f, ly, lz}, 0.09f, 0.09f, 0.88f, 8, 2, logWood);
                }
            }
            break;
        }
        case PART_ROWHOUSE: {
            // Classic pastel two-unit Swedish townhouse/rowhouse (Radhus) with tiled X-ridge roof, 2 dormers & 2 chimneys!
            exTex = TEX_PLASTER;
            MatStyle stone = MatStyle::matte(0x646A72u, 0.88f);
            MatStyle white = MatStyle::matte(0xF8F7F2u, 0.55f);
            MatStyle door = MatStyle::wood(0x5C3A21u, 0.65f);
            MatStyle win = MatStyle::glass(0xFFEBA8u, 0.16f);
            MatStyle darkRoof = MatStyle::matte(0x6C2A1Bu, 0.78f);
            b.addBox({0, 0.08f, 0}, {3.06f, 0.16f, 1.54f}, stone);
            if (marklin) {
                // Two pastel units side by side (warm cream left, soft peach/apricot right)
                ex.addBox({-0.74f, 0.785f, 0}, {1.478f, 1.23f, 1.40f}, MatStyle::matte(0xF4E8C6u, 0.84f));
                ex.addBox({ 0.74f, 0.785f, 0}, {1.478f, 1.23f, 1.40f}, MatStyle::matte(0xF2CEAEu, 0.84f));
                dt.setTransform(Mat4::translate({0, 1.40f, 0}) * Mat4::rotateY(HALF_PI));
                dt.addGableRoof({0, 0, 0}, 1.52f, 3.06f, 0.76f, 0.22f, MatStyle::matte(0xFFFFFFu, 0.78f));
                dt.resetTransform();
            } else {
                b.addBox({-0.74f, 0.785f, 0}, {1.478f, 1.23f, 1.40f}, MatStyle::paint(0xF4D37Du, 0.52f));
                b.addBox({ 0.74f, 0.785f, 0}, {1.478f, 1.23f, 1.40f}, MatStyle::paint(0xE89B72u, 0.52f));
                b.setTransform(Mat4::translate({0, 1.40f, 0}) * Mat4::rotateY(HALF_PI));
                b.addGableRoof({0, 0, 0}, 1.52f, 3.06f, 0.76f, 0.22f, MatStyle::matte(0xB83B28u, 0.65f));
                b.resetTransform();
            }
            // Ridge beam + 2 dormers + 2 brick chimneys
            b.addBox({0, 2.17f, 0}, {3.50f, 0.055f, 0.08f}, darkRoof);
            const f32 ux[] = {-0.74f, 0.74f};
            for (f32 cx : ux) {
                b.addBox({cx, 1.66f, 0.44f}, {0.50f, 0.34f, 0.44f}, white);
                b.addBox({cx, 1.865f, 0.48f}, {0.58f, 0.07f, 0.52f}, darkRoof);
                g.addBox({cx, 1.66f, 0.674f}, {0.28f, 0.20f, 0.016f}, win);
                b.addBox({cx + 0.32f, 1.98f, -0.18f}, {0.19f, 0.44f, 0.19f}, MatStyle::matte(0x7C2D12u, 0.86f));
                b.addBox({cx + 0.32f, 2.225f, -0.18f}, {0.24f, 0.05f, 0.24f}, stone);
                // Front doors & windows (strictly proud of walls & frames)
                b.addBox({cx - 0.34f, 0.47f, 0.722f}, {0.28f, 0.60f, 0.032f}, door);
                b.addBox({cx + 0.26f, 0.62f, 0.720f}, {0.36f, 0.32f, 0.030f}, white);
                g.addBox({cx + 0.26f, 0.62f, 0.743f}, {0.28f, 0.24f, 0.014f}, win);
                b.addBox({cx + 0.26f, 0.62f, -0.720f}, {0.36f, 0.32f, 0.030f}, white);
                g.addBox({cx + 0.26f, 0.62f, -0.743f}, {0.28f, 0.24f, 0.014f}, win);
            }
            break;
        }
        case PART_TREE_AUTUMN: {
            if (marklin) {
                b.addCylinder({0, 0.36f, 0}, 0.12f, 0.075f, 0.72f, 8, 1, MatStyle::wood(0x5E4126u, 0.86f));
                MatStyle a1 = MatStyle::matte(0xC86B1Bu, 0.88f);
                MatStyle a2 = MatStyle::matte(0xE09F24u, 0.88f);
                MatStyle a3 = MatStyle::matte(0xA6441Eu, 0.88f);
                b.addSphere({0, 1.06f, 0}, 0.40f, 9, 11, a1);
                b.addSphere({ 0.28f, 0.92f,  0.16f}, 0.28f, 8, 9, a2);
                b.addSphere({-0.26f, 0.96f, -0.14f}, 0.30f, 8, 9, a3);
                b.addSphere({ 0.12f, 1.24f, -0.18f}, 0.26f, 8, 9, a2);
                b.addSphere({-0.18f, 1.18f,  0.22f}, 0.24f, 8, 9, a1);
                b.addSphere({ 0.02f, 0.86f, -0.26f}, 0.22f, 7, 8, a3);
            } else {
                // Slab-cut beechwood autumn tree plaque with painted amber/orange faces
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle a1 = MatStyle::paint(0xE07A1Bu, 0.28f, 0.04f);
                MatStyle a2 = MatStyle::paint(0xF5B024u, 0.28f, 0.04f);
                ex.addBeveledBox({0, 0.08f, 0}, {0.66f, 0.16f, 0.30f}, 0.025f, beech);
                ex.addBeveledBox({0, 0.39f, 0}, {0.24f, 0.46f, 0.20f}, 0.02f, beech);
                ex.addCylinder({0, 1.04f, 0}, 0.48f, 0.48f, 0.24f, 16, 2, beech);
                ex.addCylinder({-0.26f, 0.90f, 0}, 0.28f, 0.28f, 0.216f, 12, 2, beech);
                ex.addCylinder({ 0.26f, 0.90f, 0}, 0.28f, 0.28f, 0.216f, 12, 2, beech);
                const f32 cz[] = {-0.132f, 0.132f};
                for (f32 z : cz) {
                    b.addCylinder({0, 1.04f, z}, 0.40f, 0.40f, 0.014f, 14, 2, a1);
                }
                const f32 sz[] = {-0.118f, 0.118f};
                for (f32 z : sz) {
                    b.addCylinder({-0.24f, 0.90f, z}, 0.21f, 0.21f, 0.012f, 10, 2, a2);
                    b.addCylinder({ 0.24f, 0.90f, z}, 0.21f, 0.21f, 0.012f, 10, 2, a2);
                }
            }
            break;
        }
        case PART_PEOPLE: {
            // 4 tiny H0-scale Preiser-style miniature figures on a subtle slim paving base
            b.addBox({0, 0.015f, 0}, {0.92f, 0.03f, 0.44f}, MatStyle::matte(0x787B80u, 0.92f));
            const f32 pxs[] = {-0.32f, -0.10f, 0.12f, 0.34f};
            const f32 pzs[] = {-0.06f,  0.08f, -0.05f, 0.06f};
            const f32 phs[] = { 0.36f,  0.34f,  0.30f, 0.35f};
            const u32 pCols[] = {0x2563EBu, 0xDC2626u, 0xEAB308u, 0x0F766Eu};
            MatStyle skin = MatStyle::matte(0xF1C9A5u, 0.72f);
            for (int i = 0; i < 4; ++i) {
                f32 h = phs[i];
                b.addCylinder({pxs[i], 0.03f + h * 0.45f, pzs[i]}, 0.055f, 0.042f, h * 0.80f, 7, 1, MatStyle::matte(pCols[i], 0.68f));
                b.addSphere({pxs[i], 0.03f + h * 0.94f, pzs[i]}, 0.044f, 6, 7, skin);
            }
            break;
        }
        case PART_CARGO_SHIP: {
            if (marklin) {
                // Weathered industrial canal barge with timber cargo & wheelhouse
                MatStyle hull = MatStyle::matte(0x2F3944u, 0.78f);
                MatStyle rustBand = MatStyle::matte(0x6E3B2Cu, 0.82f);
                MatStyle deck = MatStyle::matte(0x525860u, 0.86f);
                MatStyle cabin = MatStyle::matte(0xDCE0E4u, 0.72f);
                MatStyle logWood = MatStyle::wood(0x8C5F34u, 0.82f);
                b.addBeveledBox({0, 0.22f, 0}, {1.16f, 0.44f, 3.04f}, 0.09f, hull);
                b.addBox({0, 0.36f, 0}, {1.18f, 0.09f, 2.86f}, rustBand);
                b.addBox({0, 0.45f, 0}, {1.06f, 0.05f, 2.80f}, deck);
                // Wheelhouse at stern (-Z)
                b.addBox({0, 0.76f, -1.04f}, {0.78f, 0.58f, 0.68f}, cabin);
                b.addBox({0, 0.90f, -0.69f}, {0.64f, 0.20f, 0.04f}, MatStyle::glass(0x1E3A54u, 0.12f));
                b.addBox({0, 1.07f, -1.04f}, {0.86f, 0.06f, 0.76f}, hull);
                // Stacked timber logs in cargo hold
                const f32 lxs[] = {-0.26f, 0.0f, 0.26f};
                for (f32 lx : lxs) {
                    b.addCylinder({lx, 0.57f, 0.42f}, 0.105f, 0.105f, 1.68f, 8, 2, logWood);
                }
                b.addCylinder({-0.13f, 0.74f, 0.42f}, 0.10f, 0.10f, 1.62f, 8, 2, logWood);
                b.addCylinder({ 0.13f, 0.74f, 0.42f}, 0.10f, 0.10f, 1.62f, 8, 2, logWood);
            } else {
                // Iconic BRIO dark-navy & beechwood cargo ship with white wheelhouse, red magnetic containers & green captain!
                exTex = TEX_BEECHWOOD;
                MatStyle navy = MatStyle::paint(0x1E3A5Fu, 0.26f, 0.06f);
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.24f, 0.04f);
                MatStyle redGloss = MatStyle::paint(0xD92020u, 0.22f, 0.06f);
                MatStyle greenCap = MatStyle::paint(0x16A34Au, 0.28f);
                MatStyle chrome = MatStyle::metal(0xE8EEF5u, 0.10f, 0.96f);
                // Sleek rounded dark-navy hull + tapered bow
                b.addBeveledBox({0, 0.22f, -0.08f}, {1.22f, 0.44f, 2.74f}, 0.14f, navy);
                b.addBeveledBox({0, 0.24f, 1.24f}, {0.92f, 0.42f, 0.68f}, 0.16f, navy);
                b.addBeveledBox({0, 0.28f, 1.50f}, {0.56f, 0.38f, 0.34f}, 0.12f, navy);
                // Pale beechwood main cargo deck
                ex.addBox({0, 0.45f, -0.02f}, {1.06f, 0.08f, 2.66f}, beech);
                // White molded wheelhouse at stern (-Z) with dark windows
                b.addBeveledBox({0, 0.78f, -1.04f}, {0.82f, 0.58f, 0.68f}, 0.05f, white);
                b.addBox({0, 0.88f, -0.69f}, {0.62f, 0.20f, 0.04f}, MatStyle::glass(0x1E3A54u, 0.08f));
                b.addBox({ 0.42f, 0.88f, -1.04f}, {0.03f, 0.20f, 0.42f}, MatStyle::glass(0x1E3A54u, 0.08f));
                b.addBox({-0.42f, 0.88f, -1.04f}, {0.03f, 0.20f, 0.42f}, MatStyle::glass(0x1E3A54u, 0.08f));
                b.addBeveledBox({0, 1.10f, -1.04f}, {0.90f, 0.08f, 0.74f}, 0.03f, navy);
                // Two bright glossy red wooden cargo containers with shiny chrome magnetic crane-lift pins
                b.addBeveledBox({0, 0.68f,  0.04f}, {0.72f, 0.38f, 0.82f}, 0.03f, redGloss);
                b.addBeveledBox({0, 0.68f,  0.96f}, {0.72f, 0.38f, 0.82f}, 0.03f, redGloss);
                b.addCylinder({0, 0.885f,  0.04f}, 0.075f, 0.075f, 0.03f, 10, 1, chrome);
                b.addCylinder({0, 0.885f,  0.96f}, 0.075f, 0.075f, 0.03f, 10, 1, chrome);
                // Cute green-coated wooden ship captain peg figure standing beside wheelhouse
                b.addCylinder({0.38f, 0.62f, -0.52f}, 0.072f, 0.064f, 0.26f, 8, 1, greenCap);
                b.addSphere({0.38f, 0.82f, -0.52f}, 0.070f, 8, 8, MatStyle::wood(0xF5D2B2u, 0.42f));
                b.addCylinder({0.38f, 0.89f, -0.52f}, 0.075f, 0.068f, 0.04f, 8, 1, white);
            }
            break;
        }
        case PART_WOOD_ANIMALS: {
            if (marklin) {
                // 3 miniature H0 Swedish pasture cows (brown/white & black/white) on subtle grass patch
                b.addBox({0, 0.015f, 0}, {1.68f, 0.03f, 0.96f}, MatStyle::matte(0x4E6E34u, 0.92f));
                const f32 cxs[] = {-0.52f, 0.06f, 0.56f};
                const f32 czs[] = {-0.14f, 0.20f, -0.10f};
                const f32 cyaw[] = {0.42f, -0.55f, 0.18f};
                const u32 coat[] = {0xF3F2ECu, 0x7A4A2Au, 0xF3F2ECu};
                const u32 spot[] = {0x1E2228u, 0xF3F2ECu, 0x6E3B20u};
                for (int i = 0; i < 3; ++i) {
                    b.setTransform(Mat4::translate({cxs[i], 0.03f, czs[i]}) * Mat4::rotateY(cyaw[i]));
                    b.addBeveledBox({0, 0.20f, 0}, {0.18f, 0.18f, 0.38f}, 0.04f, MatStyle::matte(coat[i], 0.80f));
                    b.addBox({0.02f, 0.22f, -0.02f}, {0.19f, 0.12f, 0.14f}, MatStyle::matte(spot[i], 0.82f));
                    b.addBeveledBox({0, 0.26f, 0.22f}, {0.12f, 0.12f, 0.14f}, 0.03f, MatStyle::matte(coat[i], 0.80f));
                    const f32 lxs[] = {-0.055f, 0.055f};
                    const f32 lzs[] = {-0.12f, 0.12f};
                    for (f32 lx : lxs) {
                        for (f32 lz : lzs) {
                            b.addBox({lx, 0.07f, lz}, {0.04f, 0.14f, 0.04f}, MatStyle::matte(coat[i], 0.82f));
                        }
                    }
                    b.resetTransform();
                }
            } else {
                // Iconic BRIO slab-cut beechwood safari set: elephant, striped zebra & painted acacia tree plaque!
                exTex = TEX_BEECHWOOD;
                MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f);
                MatStyle eleGrey = MatStyle::paint(0x7B838Cu, 0.30f);
                MatStyle white = MatStyle::paint(0xF8FAFCu, 0.26f);
                MatStyle black = MatStyle::paint(0x181A1Eu, 0.28f);
                MatStyle acacia = MatStyle::paint(0x3B9B3Cu, 0.28f);
                MatStyle trunkBrown = MatStyle::paint(0x8C5828u, 0.36f);
                // 1) Slab-cut grey elephant (left, -X)
                ex.addBeveledBox({-0.58f, 0.22f, 0.06f}, {0.58f, 0.38f, 0.24f}, 0.04f, beech);
                ex.addBeveledBox({-0.78f, 0.38f, 0.06f}, {0.26f, 0.28f, 0.216f}, 0.04f, beech);
                ex.addBeveledBox({-0.90f, 0.28f, 0.06f}, {0.14f, 0.26f, 0.16f}, 0.03f, beech); // trunk
                const f32 efzBody[] = {0.06f - 0.134f, 0.06f + 0.134f};
                for (f32 z : efzBody) {
                    b.addBox({-0.58f, 0.24f, z}, {0.48f, 0.28f, 0.014f}, eleGrey);
                }
                const f32 efzHead[] = {0.06f - 0.119f, 0.06f + 0.119f};
                for (f32 z : efzHead) {
                    b.addCylinder({-0.74f, 0.36f, z}, 0.11f, 0.11f, 0.012f, 10, 2, eleGrey);
                }
                // 2) Slab-cut striped white/black zebra (center)
                ex.addBeveledBox({0.02f, 0.20f, -0.10f}, {0.48f, 0.28f, 0.20f}, 0.03f, beech);
                ex.addBeveledBox({0.20f, 0.38f, -0.10f}, {0.16f, 0.24f, 0.176f}, 0.03f, beech);
                ex.addBox({-0.14f, 0.03f, -0.10f}, {0.09f, 0.06f, 0.16f}, beech);
                ex.addBox({ 0.16f, 0.03f, -0.10f}, {0.09f, 0.06f, 0.16f}, beech);
                const f32 zfz[] = {-0.10f - 0.112f, -0.10f + 0.112f};
                for (f32 z : zfz) {
                    b.addBox({0.02f, 0.22f, z}, {0.40f, 0.20f, 0.014f}, white);
                    const f32 szx[] = {-0.11f, -0.02f, 0.07f, 0.15f};
                    f32 szPos = z + (z < -0.10f ? -0.014f : 0.014f);
                    for (f32 sx : szx) {
                        b.addBox({sx, 0.22f, szPos}, {0.038f, 0.19f, 0.012f}, black);
                    }
                }
                // 3) Slab-cut painted acacia savanna tree plaque (right, +X)
                ex.addBeveledBox({0.64f, 0.09f, 0.10f}, {0.56f, 0.18f, 0.28f}, 0.025f, beech);
                ex.addBeveledBox({0.64f, 0.495f, 0.10f}, {0.20f, 0.63f, 0.22f}, 0.02f, beech);
                ex.addBeveledBox({0.64f, 0.96f, 0.10f}, {0.72f, 0.30f, 0.22f}, 0.08f, beech);
                const f32 afz[] = {0.10f - 0.124f, 0.10f + 0.124f};
                for (f32 z : afz) {
                    b.addBox({0.64f, 0.495f, z}, {0.11f, 0.56f, 0.014f}, trunkBrown);
                    b.addBeveledBox({0.64f, 0.96f, z}, {0.60f, 0.20f, 0.014f}, 0.05f, acacia);
                }
            }
            break;
        }
    }

    e.base = b.uploadScaled(PART_SCALE); e.baseTex = TEX_WHITE;
    e.extra = ex.uploadScaled(PART_SCALE); e.extraTex = exTex;
    e.detail = dt.uploadScaled(PART_SCALE); e.detailTex = dtTex;
    e.roof = rf.uploadScaled(PART_SCALE); e.roofTex = rfTex;
    e.glowMesh = g.uploadScaled(PART_SCALE);
    b.freeAll(); ex.freeAll(); dt.freeAll(); rf.freeAll(); g.freeAll();
}

void PartMeshLibrary::init() {
    memset(entries, 0, sizeof(entries));
    built[0] = built[1] = false;
}

void PartMeshLibrary::ensureBuilt(TrainSystem sys) {
    int si = (sys == SYSTEM_MARKLIN) ? 0 : 1;
    if (built[si]) return;
    bool marklin = (sys == SYSTEM_MARKLIN);

    for (i32 p = 0; p < PART_COUNT; ++p) {
        const PartDef* def = get_part_def(sys, p);
        PartMeshEntry& e = entries[si][p];
        if (def->kind == KIND_TRACK) {
            buildTrackPart(e, marklin, p);
        } else if (def->kind == KIND_LOCO) {
            buildLocoMesh(e, marklin, p - PART_LOCO_1);
        } else if (def->kind == KIND_WAGON) {
            buildWagonMesh(e, marklin, p);
        } else {
            buildSceneryPart(e, marklin, p);
        }
    }
    built[si] = true;
}

void buildFlexTrackMesh(GpuMesh& outBase, GpuMesh& outExtra, bool marklin, const TrackPiece& tp) {
    outBase.handle = 0; outBase.indexCount = 0;
    outExtra.handle = 0; outExtra.indexCount = 0;
    if (tp.partId != PART_FLEX || tp.numPaths == 0 || tp.paths[0].length < 1e-4f) return;

    const f32 lenWorld = tp.paths[0].length;
    const f32 invScale = 1.0f / PART_SCALE;
    const f32 lenRaw = lenWorld * invScale;
    const int segs = m_clamp((int)(lenWorld / (0.28f * PART_SCALE)), 8, 48);
    const int ptCount = segs + 1;

    Vec3 pts[49];
    Vec3 tans[49];
    f32 arcRaw[49];
    for (int i = 0; i <= segs; ++i) {
        f32 s = lenWorld * ((f32)i / (f32)segs);
        TrackPointSample samp = TrackGraph::evaluatePath(tp, 0, s);
        pts[i] = (samp.pos - tp.pos) * invScale;
        tans[i] = samp.tangent;
        arcRaw[i] = s * invScale;
    }

    MeshBuilder bed, extra;
    bed.init();
    extra.init();

    if (marklin) {
        MatStyle bal = MatStyle::matte(0xFFFFFFu, 0.94f);
        MatStyle rail = MatStyle::metal(0xDCE3EBu, 0.24f, 0.92f);
        MatStyle sleeper = MatStyle::wood(0x46301Fu, 0.88f);
        MatStyle stud = MatStyle::metal(0x94A3B8u, 0.36f, 0.82f);

        bed.addExtrudedSpline(MARKLIN_BALLAST_PROF, 4, true, pts, tans, ptCount, bal, 0.65f);
        extra.addExtrudedSpline(RAIL_PROF_L, 4, true, pts, tans, ptCount, rail, 0.8f);
        extra.addExtrudedSpline(RAIL_PROF_R, 4, true, pts, tans, ptCount, rail, 0.8f);

        // Wooden sleepers & subtle Märklin center stud along spline
        const f32 stepRaw = 0.34f;
        int nSleep = (int)(lenRaw / stepRaw);
        for (int i = 0; i <= nSleep; ++i) {
            f32 s = m_clamp((f32)i * stepRaw * PART_SCALE + 0.16f * PART_SCALE, 0.08f * PART_SCALE, lenWorld - 0.08f * PART_SCALE);
            TrackPointSample samp = TrackGraph::evaluatePath(tp, 0, s);
            Vec3 pRaw = (samp.pos - tp.pos) * invScale;
            extra.setTransform(Mat4::translate(pRaw) * Mat4::rotateY(samp.yaw) * Mat4::rotateX(samp.pitch));
            extra.addBox({0, 0.108f, 0}, {0.68f, 0.022f, 0.095f}, sleeper);
            extra.addBox({0, 0.123f, 0}, {0.032f, 0.012f, 0.045f}, stud);
            extra.resetTransform();
        }
    } else {
        MatStyle beech = MatStyle::wood(0xF5E7CEu, 0.50f, 0.8f);
        MatStyle groove = MatStyle::matte(0xB8986Bu, 0.84f);
        bed.addExtrudedSpline(BRIO_WOOD_PROF, 16, true, pts, tans, ptCount, beech, 0.42f);
        // Upward-facing groove shading strips (reversed X order so normal points +Y)
        const Vec2 grooveL[] = {{0.280f, 0.0975f}, {0.150f, 0.0975f}};
        const Vec2 grooveR[] = {{-0.150f, 0.0975f}, {-0.280f, 0.0975f}};
        extra.addExtrudedSpline(grooveL, 2, false, pts, tans, ptCount, groove, 0.5f);
        extra.addExtrudedSpline(grooveR, 2, false, pts, tans, ptCount, groove, 0.5f);
    }

    // Automatic elevated piers down to y = 0 & slim side guardrails on elevated spans
    MatStyle pierCol = marklin ? MatStyle::matte(0x787E86u, 0.86f) : MatStyle::matte(0x888F96u, 0.72f);
    MatStyle capCol = marklin ? MatStyle::matte(0x5B6066u, 0.88f) : MatStyle::matte(0x6D747Cu, 0.76f);
    MatStyle guardCol = marklin ? MatStyle::metal(0x64748Bu, 0.36f, 0.78f) : MatStyle::paint(0xD92020u, 0.28f, 0.04f);

    f32 nextPierS = 1.6f;
    for (int i = 0; i <= segs; ++i) {
        f32 dRaw = arcRaw[i];
        f32 yRaw = pts[i].y;
        if (yRaw > 0.25f && dRaw > 0.55f && (lenRaw - dRaw) > 0.55f && dRaw >= nextPierS) {
            f32 yaw = m_atan2f(tans[i].x, tans[i].z);
            f32 h = yRaw + 0.01f;
            extra.setTransform(Mat4::translate({pts[i].x, 0.0f, pts[i].z}) * Mat4::rotateY(yaw));
            if (marklin) {
                extra.addBox({0, h * 0.5f, 0}, {0.68f, h, 0.34f}, pierCol);
                extra.addBox({0, 0.07f, 0}, {0.86f, 0.14f, 0.50f}, capCol);
            } else {
                // Chunky molded Brio-style rock pier
                extra.addBeveledBox({0, h * 0.5f, 0}, {0.72f, h, 0.44f}, 0.05f, pierCol);
                extra.addBeveledBox({0, 0.09f, 0}, {0.90f, 0.18f, 0.62f}, 0.04f, capCol);
            }
            extra.resetTransform();
            nextPierS = dRaw + 2.2f;
        }
        // Guardrails along elevated spans
        if (i < segs && (pts[i].y > 0.30f || pts[i + 1].y > 0.30f)) {
            Vec3 pMid = (pts[i] + pts[i + 1]) * 0.5f;
            Vec3 dv = pts[i + 1] - pts[i];
            f32 segL = dv.length();
            f32 horiz = m_sqrtf(dv.x * dv.x + dv.z * dv.z);
            f32 yaw = m_atan2f(dv.x, dv.z);
            f32 pitch = -m_atan2f(dv.y, horiz);
            extra.setTransform(Mat4::translate(pMid) * Mat4::rotateY(yaw) * Mat4::rotateX(pitch));
            const f32 gx[] = {-0.43f, 0.43f};
            for (f32 x : gx) {
                extra.addBox({x, 0.24f, 0.0f}, {0.06f, 0.16f, segL + 0.04f}, guardCol);
            }
            extra.resetTransform();
        }
    }

    outBase = bed.uploadScaled(PART_SCALE);
    outExtra = extra.uploadScaled(PART_SCALE);
    bed.freeAll();
    extra.freeAll();
}
