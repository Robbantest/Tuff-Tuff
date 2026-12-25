#include "world/track_graph.hpp"

void TrackGraph::init() {
    pieces.init();
    nextId = 1;
}

void TrackGraph::freeAll() {
    pieces.freeAll();
}

void TrackGraph::clear() {
    pieces.clear();
    nextId = 1;
}

TrackPiece* TrackGraph::findById(i32 id) {
    for (usize i = 0; i < pieces.size(); ++i) {
        if (pieces[i].id == id) return &pieces[i];
    }
    return nullptr;
}

const TrackPiece* TrackGraph::findById(i32 id) const {
    for (usize i = 0; i < pieces.size(); ++i) {
        if (pieces[i].id == id) return &pieces[i];
    }
    return nullptr;
}

static TrackPath makeStraightPath(i32 a, i32 b, const Vec3& p0, const Vec3& p1) {
    TrackPath p;
    memset(&p, 0, sizeof(p));
    p.portA = a; p.portB = b;
    p.isArc = false;
    p.isRamp = false;
    p.localP0 = p0;
    p.localP1 = p1;
    p.length = (p1 - p0).length();
    return p;
}

static TrackPath makeRampPath(i32 a, i32 b, const Vec3& p0, const Vec3& p1) {
    TrackPath p;
    memset(&p, 0, sizeof(p));
    p.portA = a; p.portB = b;
    p.isArc = false;
    p.isRamp = true;
    p.localP0 = p0;
    p.localP1 = p1;
    // Approximate exact smoothstep arc length using 16 linear segments
    f32 total = 0.0f;
    Vec3 prev = p0;
    for (int i = 1; i <= 16; ++i) {
        f32 t = (f32)i / 16.0f;
        Vec3 cur(
            m_lerp(p0.x, p1.x, t),
            m_lerp(p0.y, p1.y, m_smoothstep(t)),
            m_lerp(p0.z, p1.z, t)
        );
        total += (cur - prev).length();
        prev = cur;
    }
    p.length = total;
    return p;
}

static TrackPath makeArcPath(i32 a, i32 b, const Vec3& center, f32 r, f32 startAng, f32 sweep) {
    TrackPath p;
    memset(&p, 0, sizeof(p));
    p.portA = a; p.portB = b;
    p.isArc = true;
    p.isRamp = false;
    p.localArcCenter = center;
    p.arcRadius = r;
    p.startAngle = startAng;
    p.sweepAngle = sweep;
    p.length = m_fabsf(sweep) * r;
    return p;
}

// Compute local port positions & outward unit dirs for each track type
static void getLocalPorts(i32 partId, Vec3 outPos[4], Vec3 outDir[4], i32& outCount) {
    for (int i = 0; i < 4; ++i) { outPos[i] = {0,0,0}; outDir[i] = {0,0,-1}; }
    f32 s45 = INV_SQRT2;
    f32 c45 = INV_SQRT2;

    switch (partId) {
        case PART_STRAIGHT:
        case PART_LEVEL_CROSSING:
            outCount = 2;
            outPos[0] = {0, 0, 0};      outDir[0] = {0, 0, -1};
            outPos[1] = {0, 0, L_BASE}; outDir[1] = {0, 0,  1};
            break;
        case PART_STRAIGHT_SHORT:
            outCount = 2;
            outPos[0] = {0, 0, 0};       outDir[0] = {0, 0, -1};
            outPos[1] = {0, 0, L_SHORT}; outDir[1] = {0, 0,  1};
            break;
        case PART_STRAIGHT_LONG:
        case PART_STATION:
        case PART_DEPOT:
        case PART_TUNNEL:
        case PART_BRIDGE:
        case PART_RED_TUNNEL:
        case PART_METRO_STATION:
            outCount = 2;
            outPos[0] = {0, 0, 0};           outDir[0] = {0, 0, -1};
            outPos[1] = {0, 0, L_BASE * 2};  outDir[1] = {0, 0,  1};
            break;
        case PART_HIGH_BRIDGE:
            outCount = 2;
            outPos[0] = {0, H_ELEV, 0};           outDir[0] = {0, 0, -1};
            outPos[1] = {0, H_ELEV, L_BASE * 2};  outDir[1] = {0, 0,  1};
            break;
        case PART_RAMP_PIER:
        case PART_RAMP_NO_PIER:
            outCount = 2;
            outPos[0] = {0, 0, 0};            outDir[0] = {0, 0, -1};
            outPos[1] = {0, H_ELEV, L_RAMP};  outDir[1] = {0, 0,  1};
            break;
        case PART_CURVE_45:
            outCount = 2;
            outPos[0] = {0, 0, 0};             outDir[0] = {0, 0, -1};
            outPos[1] = {D_OFFSET, 0, L_BASE}; outDir[1] = {s45, 0, c45};
            break;
        case PART_ELEVATED_CURVE_45:
            outCount = 2;
            outPos[0] = {0, H_ELEV, 0};             outDir[0] = {0, 0, -1};
            outPos[1] = {D_OFFSET, H_ELEV, L_BASE}; outDir[1] = {s45, 0, c45};
            break;
        case PART_CURVE_22: {
            f32 s22 = m_sinf(PI * 0.125f);
            f32 c22 = m_cosf(PI * 0.125f);
            outCount = 2;
            outPos[0] = {0, 0, 0};                                  outDir[0] = {0, 0, -1};
            outPos[1] = {CURVE_R * (1.0f - c22), 0, CURVE_R * s22}; outDir[1] = {s22, 0, c22};
            break;
        }
        case PART_CURVE_90:
            outCount = 2;
            outPos[0] = {0, 0, 0};             outDir[0] = {0, 0, -1};
            outPos[1] = {CURVE_R, 0, CURVE_R}; outDir[1] = {1, 0,  0};
            break;
        case PART_CURVE_OUTER_45: {
            f32 dx = CURVE_R_OUTER * (1.0f - c45);
            f32 dz = CURVE_R_OUTER * s45;
            outCount = 2;
            outPos[0] = {0, 0, 0};    outDir[0] = {0, 0, -1};
            outPos[1] = {dx, 0, dz};  outDir[1] = {s45, 0, c45};
            break;
        }
        case PART_SWITCH_LEFT:
            // Port 0: stem, Port 1: left curve (branch 0), Port 2: straight (branch 1)
            outCount = 3;
            outPos[0] = {0, 0, 0};             outDir[0] = {0, 0, -1};
            outPos[1] = {D_OFFSET, 0, L_BASE}; outDir[1] = {s45, 0, c45};
            outPos[2] = {0, 0, L_BASE};        outDir[2] = {0, 0, 1};
            break;
        case PART_SWITCH_RIGHT:
            // Port 0: stem, Port 1: straight (branch 0), Port 2: right curve (branch 1)
            outCount = 3;
            outPos[0] = {0, 0, 0};              outDir[0] = {0, 0, -1};
            outPos[1] = {0, 0, L_BASE};         outDir[1] = {0, 0, 1};
            outPos[2] = {-D_OFFSET, 0, L_BASE}; outDir[2] = {-s45, 0, c45};
            break;
        case PART_SWITCH_Y:
            // Port 0: stem, Port 1: left fork (branch 0), Port 2: right fork (branch 1)
            outCount = 3;
            outPos[0] = {0, 0, 0};              outDir[0] = {0, 0, -1};
            outPos[1] = {D_OFFSET, 0, L_BASE};  outDir[1] = {s45, 0, c45};
            outPos[2] = {-D_OFFSET, 0, L_BASE}; outDir[2] = {-s45, 0, c45};
            break;
        case PART_SWITCH_3WAY:
            // Port 0: stem, Port 1: left (0), Port 2: straight (1), Port 3: right (2)
            outCount = 4;
            outPos[0] = {0, 0, 0};              outDir[0] = {0, 0, -1};
            outPos[1] = {D_OFFSET, 0, L_BASE};  outDir[1] = {s45, 0, c45};
            outPos[2] = {0, 0, L_BASE};         outDir[2] = {0, 0, 1};
            outPos[3] = {-D_OFFSET, 0, L_BASE}; outDir[3] = {-s45, 0, c45};
            break;
        case PART_CROSSING_90: {
            f32 h = L_BASE * 0.5f;
            outCount = 4;
            outPos[0] = {0, 0, 0};      outDir[0] = {0, 0, -1};
            outPos[1] = {0, 0, L_BASE}; outDir[1] = {0, 0,  1};
            outPos[2] = {-h, 0, h};     outDir[2] = {-1, 0, 0};
            outPos[3] = { h, 0, h};     outDir[3] = { 1, 0, 0};
            break;
        }
        case PART_BUMPER:
            outCount = 1;
            outPos[0] = {0, 0, 0}; outDir[0] = {0, 0, -1};
            break;
        default:
            outCount = 0;
            break;
    }
}

void TrackGraph::buildTemplate(i32 partId, TrackPiece& out) {
    memset(&out, 0, sizeof(out));
    out.partId = partId;
    out.switchKind = SW_NONE;
    out.numBranches = 1;
    out.activeBranch = 0;
    out.isBumper = (partId == PART_BUMPER);

    Vec3 lp[4], ld[4];
    getLocalPorts(partId, lp, ld, out.numPorts);
    for (int i = 0; i < out.numPorts; ++i) {
        out.ports[i].connectedTrackId = -1;
        out.ports[i].connectedPortIdx = -1;
    }

    switch (partId) {
        case PART_STRAIGHT:
        case PART_LEVEL_CROSSING:
            out.numPaths = 1;
            out.paths[0] = makeStraightPath(0, 1, {0,0,0}, {0,0,L_BASE});
            break;
        case PART_STRAIGHT_SHORT:
            out.numPaths = 1;
            out.paths[0] = makeStraightPath(0, 1, {0,0,0}, {0,0,L_SHORT});
            break;
        case PART_STRAIGHT_LONG:
        case PART_STATION:
        case PART_DEPOT:
        case PART_TUNNEL:
        case PART_BRIDGE:
        case PART_RED_TUNNEL:
        case PART_METRO_STATION:
            out.numPaths = 1;
            out.paths[0] = makeStraightPath(0, 1, {0,0,0}, {0,0,L_BASE * 2});
            break;
        case PART_HIGH_BRIDGE:
            out.numPaths = 1;
            out.paths[0] = makeStraightPath(0, 1, {0,H_ELEV,0}, {0,H_ELEV,L_BASE * 2});
            break;
        case PART_RAMP_PIER:
        case PART_RAMP_NO_PIER:
            out.numPaths = 1;
            out.paths[0] = makeRampPath(0, 1, {0,0,0}, {0,H_ELEV,L_RAMP});
            break;
        case PART_CURVE_45:
            out.numPaths = 1;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -PI * 0.25f);
            break;
        case PART_ELEVATED_CURVE_45:
            out.numPaths = 1;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, H_ELEV, 0}, CURVE_R, PI, -PI * 0.25f);
            break;
        case PART_CURVE_22:
            out.numPaths = 1;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -PI * 0.125f);
            break;
        case PART_CURVE_90:
            out.numPaths = 1;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -HALF_PI);
            break;
        case PART_CURVE_OUTER_45:
            out.numPaths = 1;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R_OUTER, 0, 0}, CURVE_R_OUTER, PI, -PI * 0.25f);
            break;
        case PART_SWITCH_LEFT:
            out.switchKind = SW_LEFT;
            out.numBranches = 2;
            out.numPaths = 2;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -PI * 0.25f); // branch 0: left
            out.paths[1] = makeStraightPath(0, 2, {0,0,0}, {0,0,L_BASE});               // branch 1: straight
            out.activeBranch = 1; // default straight for smooth starter loop
            break;
        case PART_SWITCH_RIGHT:
            out.switchKind = SW_RIGHT;
            out.numBranches = 2;
            out.numPaths = 2;
            out.paths[0] = makeStraightPath(0, 1, {0,0,0}, {0,0,L_BASE});               // branch 0: straight
            out.paths[1] = makeArcPath(0, 2, {-CURVE_R, 0, 0}, CURVE_R, 0.0f, PI * 0.25f); // branch 1: right
            out.activeBranch = 0; // default straight
            break;
        case PART_SWITCH_Y:
            out.switchKind = SW_Y;
            out.numBranches = 2;
            out.numPaths = 2;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -PI * 0.25f); // branch 0: left
            out.paths[1] = makeArcPath(0, 2, {-CURVE_R, 0, 0}, CURVE_R, 0.0f, PI * 0.25f); // branch 1: right
            out.activeBranch = 0;
            break;
        case PART_SWITCH_3WAY:
            out.switchKind = SW_THREE_WAY;
            out.numBranches = 3;
            out.numPaths = 3;
            out.paths[0] = makeArcPath(0, 1, {CURVE_R, 0, 0}, CURVE_R, PI, -PI * 0.25f);   // 0: left
            out.paths[1] = makeStraightPath(0, 2, {0,0,0}, {0,0,L_BASE});                  // 1: straight
            out.paths[2] = makeArcPath(0, 3, {-CURVE_R, 0, 0}, CURVE_R, 0.0f, PI * 0.25f); // 2: right
            out.activeBranch = 1;
            break;
        case PART_CROSSING_90: {
            f32 h = L_BASE * 0.5f;
            out.numPaths = 2;
            out.paths[0] = makeStraightPath(0, 1, {0,0,0}, {0,0,L_BASE});
            out.paths[1] = makeStraightPath(2, 3, {-h,0,h}, {h,0,h});
            break;
        }
        case PART_BUMPER:
            out.numPaths = 1;
            out.paths[0] = makeStraightPath(0, -1, {0,0,0}, {0,0,L_SHORT * 0.28f});
            break;
    }
}

static Vec3 evalHermitePos(const TrackPath& p, f32 u) {
    f32 u2 = u * u;
    f32 u3 = u2 * u;
    f32 h00 = 2.0f * u3 - 3.0f * u2 + 1.0f;
    f32 h10 = u3 - 2.0f * u2 + u;
    f32 h01 = -2.0f * u3 + 3.0f * u2;
    f32 h11 = u3 - u2;
    return p.localP0 * h00 + p.localT0 * h10 + p.localP1 * h01 + p.localT1 * h11;
}

static Vec3 evalHermiteDeriv(const TrackPath& p, f32 u) {
    f32 u2 = u * u;
    f32 d00 = 6.0f * u2 - 6.0f * u;
    f32 d10 = 3.0f * u2 - 4.0f * u + 1.0f;
    f32 d01 = -6.0f * u2 + 6.0f * u;
    f32 d11 = 3.0f * u2 - 2.0f * u;
    return p.localP0 * d00 + p.localT0 * d10 + p.localP1 * d01 + p.localT1 * d11;
}

bool TrackGraph::buildFlexTemplate(const Vec3& posA, const Vec3& dirA,
                                   const Vec3& posB, const Vec3& dirB, TrackPiece& out) {
    Vec3 delta = posB - posA;
    f32 dist3D = delta.length();
    if (dist3D < 0.04f * PART_SCALE) return false;

    memset(&out, 0, sizeof(out));
    out.partId = PART_FLEX;
    out.pos = posA;
    out.rotY = 0.0f;
    out.switchKind = SW_NONE;
    out.numBranches = 1;
    out.activeBranch = 0;
    out.isBumper = false;
    out.numPorts = 2;
    out.numPaths = 1;
    for (int i = 0; i < 2; ++i) {
        out.ports[i].connectedTrackId = -1;
        out.ports[i].connectedPortIdx = -1;
    }

    Vec3 d0 = Vec3(dirA.x, 0.0f, dirA.z);
    if (d0.lengthSq() < 1e-6f) d0 = {0, 0, 1};
    else d0 = d0.normalized();

    Vec3 d1 = Vec3(-dirB.x, 0.0f, -dirB.z);
    if (d1.lengthSq() < 1e-6f) d1 = {0, 0, 1};
    else d1 = d1.normalized();

    f32 distXZ = m_sqrtf(delta.x * delta.x + delta.z * delta.z);
    f32 align = 1.0f;
    if (distXZ > 1e-4f) {
        Vec3 chord(delta.x / distXZ, 0.0f, delta.z / distXZ);
        align = 0.5f * (d0.dot(chord) + d1.dot(chord));
    }
    f32 factor = 1.0f + (1.0f - m_clamp(align, -0.5f, 1.0f)) * 0.85f;
    f32 k = m_max(dist3D * factor, 0.15f * PART_SCALE);
    if (align < 0.1f) {
        k = m_max(k, CURVE_R * 1.25f);
    }

    TrackPath& p = out.paths[0];
    p.portA = 0;
    p.portB = 1;
    p.isArc = false;
    p.isRamp = false;
    p.isSpline = true;
    p.localP0 = {0, 0, 0};
    p.localP1 = delta;
    p.localT0 = d0 * k;
    p.localT1 = d1 * k;

    p.arcTable[0] = 0.0f;
    Vec3 prev = p.localP0;
    f32 accum = 0.0f;
    for (int i = 1; i <= 16; ++i) {
        f32 u = (f32)i / 16.0f;
        Vec3 cur = evalHermitePos(p, u);
        accum += (cur - prev).length();
        p.arcTable[i] = accum;
        prev = cur;
    }
    p.length = accum;

    updateWorldGeometry(out);
    return true;
}

void TrackGraph::updateWorldGeometry(TrackPiece& tp) {
    if (tp.partId == PART_FLEX) {
        tp.numPorts = 2;
        const TrackPath& p = tp.paths[0];
        tp.ports[0].worldPos = tp.pos + p.localP0;
        Vec3 t0XZ(p.localT0.x, 0.0f, p.localT0.z);
        tp.ports[0].worldDir = (t0XZ.lengthSq() > 1e-6f) ? (-t0XZ.normalized()) : Vec3(0, 0, -1);
        tp.ports[1].worldPos = tp.pos + p.localP1;
        Vec3 t1XZ(p.localT1.x, 0.0f, p.localT1.z);
        tp.ports[1].worldDir = (t1XZ.lengthSq() > 1e-6f) ? t1XZ.normalized() : Vec3(0, 0, 1);
        return;
    }
    Vec3 lp[4], ld[4];
    i32 cnt = 0;
    getLocalPorts(tp.partId, lp, ld, cnt);
    tp.numPorts = cnt;
    Mat4 m = Mat4::translate(tp.pos) * Mat4::rotateY(tp.rotY);
    Mat4 r = Mat4::rotateY(tp.rotY);
    for (int i = 0; i < cnt; ++i) {
        tp.ports[i].worldPos = m.transformPoint(lp[i]);
        tp.ports[i].worldDir = r.transformDir(ld[i]).normalized();
    }
}

TrackPointSample TrackGraph::evaluatePath(const TrackPiece& tp, i32 pathIdx, f32 s) {
    if (pathIdx < 0 || pathIdx >= tp.numPaths) pathIdx = 0;
    const TrackPath& p = tp.paths[pathIdx];
    f32 clampedS = m_clamp(s, 0.0f, p.length);
    f32 t = (p.length > 1e-5f) ? (clampedS / p.length) : 0.0f;

    Vec3 lPos, lTan;
    if (p.isSpline) {
        // Invert arcTable[17] for uniform-speed sampling along cubic Hermite spline
        f32 u = t;
        for (int i = 0; i < 16; ++i) {
            f32 s0 = p.arcTable[i];
            f32 s1 = p.arcTable[i + 1];
            if (clampedS <= s1 || i == 15) {
                f32 seg = s1 - s0;
                f32 frac = (seg > 1e-6f) ? ((clampedS - s0) / seg) : 0.0f;
                u = ((f32)i + m_clamp(frac, 0.0f, 1.0f)) / 16.0f;
                break;
            }
        }
        lPos = evalHermitePos(p, u);
        Vec3 deriv = evalHermiteDeriv(p, u);
        if (deriv.lengthSq() > 1e-8f) lTan = deriv.normalized();
        else lTan = (p.localP1 - p.localP0).normalized();
    } else if (p.isRamp) {
        f32 st = m_smoothstep(t);
        f32 dst = 6.0f * t * (1.0f - t);
        lPos = {
            m_lerp(p.localP0.x, p.localP1.x, t),
            m_lerp(p.localP0.y, p.localP1.y, st),
            m_lerp(p.localP0.z, p.localP1.z, t)
        };
        Vec3 deriv(
            p.localP1.x - p.localP0.x,
            (p.localP1.y - p.localP0.y) * dst,
            p.localP1.z - p.localP0.z
        );
        lTan = deriv.normalized();
    } else if (!p.isArc) {
        lPos = v3_lerp(p.localP0, p.localP1, t);
        lTan = (p.localP1 - p.localP0).normalized();
    } else {
        f32 ang = p.startAngle + p.sweepAngle * t;
        lPos = {
            p.localArcCenter.x + m_cosf(ang) * p.arcRadius,
            p.localArcCenter.y,
            p.localArcCenter.z + m_sinf(ang) * p.arcRadius
        };
        f32 sign = (p.sweepAngle >= 0.0f) ? 1.0f : -1.0f;
        lTan = Vec3(-m_sinf(ang) * sign, 0.0f, m_cosf(ang) * sign).normalized();
    }

    Mat4 m = Mat4::translate(tp.pos) * Mat4::rotateY(tp.rotY);
    Mat4 r = Mat4::rotateY(tp.rotY);
    TrackPointSample out;
    out.pos = m.transformPoint(lPos);
    out.tangent = r.transformDir(lTan).normalized();
    out.yaw = m_atan2f(out.tangent.x, out.tangent.z);
    f32 horizLen = m_sqrtf(out.tangent.x * out.tangent.x + out.tangent.z * out.tangent.z);
    out.pitch = -m_atan2f(out.tangent.y, horizLen);
    return out;
}

i32 TrackGraph::addPiece(i32 partId, const Vec3& pos, f32 rotY, i32 activeBranch) {
    TrackPiece tp;
    buildTemplate(partId, tp);
    tp.id = nextId++;
    tp.pos = pos;
    tp.rotY = rotY;
    if (tp.switchKind != SW_NONE) {
        tp.activeBranch = m_clamp(activeBranch, 0, tp.numBranches - 1);
    }
    updateWorldGeometry(tp);
    pieces.push(tp);
    reconnectAll();
    return tp.id;
}

i32 TrackGraph::addFlexPiece(i32 trackA, i32 portA, i32 trackB, i32 portB) {
    if (trackA == trackB && portA == portB) return -1;
    const TrackPiece* ta = findById(trackA);
    const TrackPiece* tb = findById(trackB);
    if (!ta || !tb) return -1;
    if (portA < 0 || portA >= ta->numPorts) return -1;
    if (portB < 0 || portB >= tb->numPorts) return -1;
    if (ta->ports[portA].connectedTrackId != -1) return -1;
    if (tb->ports[portB].connectedTrackId != -1) return -1;

    TrackPiece tp;
    if (!buildFlexTemplate(ta->ports[portA].worldPos, ta->ports[portA].worldDir,
                           tb->ports[portB].worldPos, tb->ports[portB].worldDir, tp)) {
        return -1;
    }
    tp.id = nextId++;
    pieces.push(tp);
    reconnectAll();
    return tp.id;
}

bool TrackGraph::removePiece(i32 id) {
    for (usize i = 0; i < pieces.size(); ++i) {
        if (pieces[i].id == id) {
            pieces.eraseAt(i);
            reconnectAll();
            return true;
        }
    }
    return false;
}

void TrackGraph::reconnectAll() {
    for (usize i = 0; i < pieces.size(); ++i) {
        for (int p = 0; p < pieces[i].numPorts; ++p) {
            pieces[i].ports[p].connectedTrackId = -1;
            pieces[i].ports[p].connectedPortIdx = -1;
        }
    }
    for (usize i = 0; i < pieces.size(); ++i) {
        TrackPiece& a = pieces[i];
        for (int pa = 0; pa < a.numPorts; ++pa) {
            if (a.ports[pa].connectedTrackId != -1) continue;
            for (usize j = i + 1; j < pieces.size(); ++j) {
                TrackPiece& b = pieces[j];
                for (int pb = 0; pb < b.numPorts; ++pb) {
                    if (b.ports[pb].connectedTrackId != -1) continue;
                    // Full 3D distance check so ground tracks never falsely connect to elevated tracks overhead!
                    f32 dist = (a.ports[pa].worldPos - b.ports[pb].worldPos).length();
                    f32 dot = a.ports[pa].worldDir.dot(b.ports[pb].worldDir);
                    if (dist <= CONNECT_EPS && dot <= -0.90f) {
                        a.ports[pa].connectedTrackId = b.id;
                        a.ports[pa].connectedPortIdx = pb;
                        b.ports[pb].connectedTrackId = a.id;
                        b.ports[pb].connectedPortIdx = pa;
                    }
                }
            }
        }
    }
}

static bool trySnapToPort(i32 partId, const Vec3 lp[4], const Vec3 ld[4], i32 myCount,
                          const TrackPiece& tp, i32 p, i32 myPortIdx, SnapResult& out) {
    i32 mp = ((myPortIdx % myCount) + myCount) % myCount;
    bool isRamp = (partId == PART_RAMP_PIER || partId == PART_RAMP_NO_PIER);
    if (isRamp && tp.ports[p].worldPos.y >= H_ELEV * 0.5f && myCount >= 2) {
        // Default to descending smoothly when snapping a ramp onto an elevated port
        mp = 1 - mp;
    }

    for (int attempt = 0; attempt < 2; ++attempt) {
        Vec3 wantDir = -tp.ports[p].worldDir;
        f32 angWant = m_atan2f(wantDir.x, wantDir.z);
        f32 angLocal = m_atan2f(ld[mp].x, ld[mp].z);
        f32 rotY = m_wrapAngle(angWant - angLocal);
        Vec3 rotLp = Mat4::rotateY(rotY).transformDir(lp[mp]);
        Vec3 pos = tp.ports[p].worldPos - rotLp;
        if (pos.y < -0.02f) {
            if (myCount > 1 && attempt == 0) {
                mp = (mp + 1) % myCount;
                continue;
            }
            return false;
        }
        if (pos.y < 0.005f) pos.y = 0.0f;

        out.snapped = true;
        out.pos = pos;
        out.rotY = rotY;
        out.targetTrackId = tp.id;
        out.targetPortIdx = p;
        out.myPortIdx = mp;
        return true;
    }
    return false;
}

static bool otherPortClosesGap(const Vec<TrackPiece>& pieces, const Vec3 lp[4], const Vec3 ld[4],
                               const SnapResult& cand) {
    i32 other = 1 - cand.myPortIdx;
    Mat4 m = Mat4::translate(cand.pos) * Mat4::rotateY(cand.rotY);
    Mat4 r = Mat4::rotateY(cand.rotY);
    Vec3 opPos = m.transformPoint(lp[other]);
    Vec3 opDir = r.transformDir(ld[other]).normalized();
    const f32 tol = CONNECT_EPS * 1.5f;
    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int p = 0; p < tp.numPorts; ++p) {
            if (tp.ports[p].connectedTrackId != -1) continue;
            if (tp.id == cand.targetTrackId && p == cand.targetPortIdx) continue;
            if ((opPos - tp.ports[p].worldPos).length() <= tol &&
                opDir.dot(tp.ports[p].worldDir) <= -0.90f) {
                return true;
            }
        }
    }
    return false;
}

SnapResult TrackGraph::computeSnap(i32 partId, const Vec3& cursorWorld, f32 manualRotY, i32 myPortIdx) const {
    SnapResult res;
    res.snapped = false;
    res.pos = cursorWorld;
    res.rotY = manualRotY;
    res.targetTrackId = -1;
    res.targetPortIdx = -1;
    res.myPortIdx = 0;

    Vec3 lp[4], ld[4];
    i32 myCount = 0;
    getLocalPorts(partId, lp, ld, myCount);
    if (myCount == 0) return res;
    res.myPortIdx = ((myPortIdx % myCount) + myCount) % myCount;

    f32 bestDist = SNAP_RADIUS;
    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int p = 0; p < tp.numPorts; ++p) {
            if (tp.ports[p].connectedTrackId != -1) continue;
            f32 d = v3_distXZ(cursorWorld, tp.ports[p].worldPos);
            if (d < bestDist) {
                SnapResult cand;
                if (trySnapToPort(partId, lp, ld, myCount, tp, p, myPortIdx, cand)) {
                    // Dual-port auto-orient: prefer flipping 2-port pieces when that closes both ends!
                    if (myCount == 2 && !otherPortClosesGap(pieces, lp, ld, cand)) {
                        SnapResult alt;
                        if (trySnapToPort(partId, lp, ld, myCount, tp, p, 1 - cand.myPortIdx, alt) &&
                            otherPortClosesGap(pieces, lp, ld, alt)) {
                            cand = alt;
                        }
                    }
                    bestDist = d;
                    res = cand;
                }
            }
        }
    }
    return res;
}

SnapResult TrackGraph::computeSnapRay(i32 partId, const Ray& ray, f32 manualRotY, i32 myPortIdx) const {
    SnapResult res;
    res.snapped = false;
    Vec3 floorHit = {0, 0, 0};
    rayIntersectsPlaneY(ray, 0.0f, floorHit);
    res.pos = floorHit;
    res.rotY = manualRotY;
    res.targetTrackId = -1;
    res.targetPortIdx = -1;
    res.myPortIdx = 0;

    Vec3 lp[4], ld[4];
    i32 myCount = 0;
    getLocalPorts(partId, lp, ld, myCount);
    if (myCount == 0) return res;
    res.myPortIdx = ((myPortIdx % myCount) + myCount) % myCount;

    f32 bestDist = SNAP_RADIUS;
    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int p = 0; p < tp.numPorts; ++p) {
            if (tp.ports[p].connectedTrackId != -1) continue;
            Vec3 planeHit;
            if (!rayIntersectsPlaneY(ray, tp.ports[p].worldPos.y, planeHit)) continue;
            f32 d = v3_distXZ(planeHit, tp.ports[p].worldPos);
            if (d < bestDist) {
                SnapResult cand;
                if (trySnapToPort(partId, lp, ld, myCount, tp, p, myPortIdx, cand)) {
                    // Dual-port auto-orient: prefer flipping 2-port pieces when that closes both ends!
                    if (myCount == 2 && !otherPortClosesGap(pieces, lp, ld, cand)) {
                        SnapResult alt;
                        if (trySnapToPort(partId, lp, ld, myCount, tp, p, 1 - cand.myPortIdx, alt) &&
                            otherPortClosesGap(pieces, lp, ld, alt)) {
                            cand = alt;
                        }
                    }
                    bestDist = d;
                    res = cand;
                }
            }
        }
    }
    return res;
}

OpenPortHit TrackGraph::findOpenPortNear(const Vec3& cursorWorld, f32 maxDist) const {
    OpenPortHit res;
    res.found = false;
    res.trackId = -1;
    res.portIdx = -1;
    res.worldPos = {0, 0, 0};
    res.worldDir = {0, 0, 1};
    res.dist = maxDist;

    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int p = 0; p < tp.numPorts; ++p) {
            if (tp.ports[p].connectedTrackId != -1) continue;
            f32 d = v3_distXZ(cursorWorld, tp.ports[p].worldPos);
            if (d < res.dist) {
                res.found = true;
                res.trackId = tp.id;
                res.portIdx = p;
                res.worldPos = tp.ports[p].worldPos;
                res.worldDir = tp.ports[p].worldDir;
                res.dist = d;
            }
        }
    }
    return res;
}

OpenPortHit TrackGraph::findOpenPortRay(const Ray& ray, f32 maxDist,
                                        i32 excludeTrackId, i32 excludePortIdx) const {
    OpenPortHit res;
    res.found = false;
    res.trackId = -1;
    res.portIdx = -1;
    res.worldPos = {0, 0, 0};
    res.worldDir = {0, 0, 1};
    res.dist = maxDist;

    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int p = 0; p < tp.numPorts; ++p) {
            if (tp.ports[p].connectedTrackId != -1) continue;
            if (tp.id == excludeTrackId && p == excludePortIdx) continue;
            Vec3 planeHit;
            if (!rayIntersectsPlaneY(ray, tp.ports[p].worldPos.y, planeHit)) continue;
            f32 d = v3_distXZ(planeHit, tp.ports[p].worldPos);
            if (d < res.dist) {
                res.found = true;
                res.trackId = tp.id;
                res.portIdx = p;
                res.worldPos = tp.ports[p].worldPos;
                res.worldDir = tp.ports[p].worldDir;
                res.dist = d;
            }
        }
    }
    return res;
}

ClosestTrackHit TrackGraph::findClosestOnTrack(const Vec3& worldPos, f32 maxDist) const {
    ClosestTrackHit hit;
    hit.found = false;
    hit.dist = maxDist;
    hit.trackId = -1;
    hit.pathIdx = 0;
    hit.s = 0;

    for (usize i = 0; i < pieces.size(); ++i) {
        const TrackPiece& tp = pieces[i];
        for (int pi = 0; pi < tp.numPaths; ++pi) {
            f32 len = tp.paths[pi].length;
            const int SAMPLES = 12;
            for (int k = 0; k <= SAMPLES; ++k) {
                f32 s = len * ((f32)k / (f32)SAMPLES);
                TrackPointSample samp = evaluatePath(tp, pi, s);
                f32 d = v3_distXZ(worldPos, samp.pos);
                if (d < hit.dist) {
                    hit.found = true;
                    hit.dist = d;
                    hit.trackId = tp.id;
                    hit.pathIdx = pi;
                    hit.s = s;
                    hit.pos = samp.pos;
                    hit.tangent = samp.tangent;
                }
            }
        }
    }
    return hit;
}

bool TrackGraph::stepToConnectedTrack(i32 curTrackId, i32 exitPortIdx,
                                      i32& nextTrackId, i32& nextPathIdx, f32& nextS, i32& nextDir) const {
    const TrackPiece* cur = findById(curTrackId);
    if (!cur || exitPortIdx < 0 || exitPortIdx >= cur->numPorts) return false;
    i32 nId = cur->ports[exitPortIdx].connectedTrackId;
    i32 nPort = cur->ports[exitPortIdx].connectedPortIdx;
    if (nId == -1 || nPort == -1) return false;
    const TrackPiece* nxt = findById(nId);
    if (!nxt) return false;

    nextTrackId = nId;

    // Facing-point switch entry via stem port 0 -> follow activeBranch!
    if (nxt->switchKind != SW_NONE && nPort == 0) {
        nextPathIdx = m_clamp(nxt->activeBranch, 0, nxt->numPaths - 1);
        nextS = 0.0f;
        nextDir = 1;
        return true;
    }

    // Trailing switch or normal track / crossing: find the path touching nPort
    for (int i = 0; i < nxt->numPaths; ++i) {
        if (nxt->paths[i].portA == nPort) {
            nextPathIdx = i;
            nextS = 0.0f;
            nextDir = 1;
            return true;
        }
        if (nxt->paths[i].portB == nPort) {
            nextPathIdx = i;
            nextS = nxt->paths[i].length;
            nextDir = -1;
            return true;
        }
    }
    return false;
}

UpcomingJunction TrackGraph::findUpcomingJunction(i32 curTrackId, i32 curPathIdx, f32 curS, i32 dir, f32 locoHalfLen) const {
    UpcomingJunction res;
    memset(&res, 0, sizeof(res));
    res.valid = false;
    res.trackId = -1;

    const TrackPiece* cur = findById(curTrackId);
    if (!cur) return res;

    // Distance remaining on current piece from loco center to exit port
    f32 pathLen = cur->paths[curPathIdx].length;
    f32 remFromCenter = (dir >= 0) ? (pathLen - curS) : curS;
    f32 distFromFront = remFromCenter - locoHalfLen;
    i32 exitPort = (dir >= 0) ? cur->paths[curPathIdx].portB : cur->paths[curPathIdx].portA;

    i32 tid = curTrackId;
    i32 pidx = curPathIdx;
    i32 cdir = dir;
    (void)pidx;

    for (int step = 0; step < 12; ++step) {
        if (distFromFront > LOOKAHEAD_DIST) break;
        if (exitPort < 0) break;

        const TrackPiece* curP = findById(tid);
        if (!curP) break;
        i32 nxtId = curP->ports[exitPort].connectedTrackId;
        i32 nxtPort = curP->ports[exitPort].connectedPortIdx;
        if (nxtId == -1 || nxtPort == -1) break;
        const TrackPiece* nxt = findById(nxtId);
        if (!nxt) break;

        // Is this a FACING-POINT junction (entering through stem port 0)?
        if (nxt->switchKind != SW_NONE && nxtPort == 0) {
            res.valid = true;
            res.trackId = nxt->id;
            res.switchKind = nxt->switchKind;
            res.numBranches = nxt->numBranches;
            res.activeBranch = nxt->activeBranch;
            res.distance = m_max(0.0f, distFromFront);
            res.locked = (distFromFront <= LOCK_DISTANCE);

            TrackPointSample stem = evaluatePath(*nxt, nxt->activeBranch, 0.0f);
            res.worldPos = stem.pos;
            res.worldFwd = stem.tangent;
            for (int b = 0; b < nxt->numBranches && b < 3; ++b) {
                TrackPointSample bs = evaluatePath(*nxt, b, nxt->paths[b].length * 0.72f);
                res.branchPos[b] = bs.pos;
                res.branchFwd[b] = bs.tangent;
            }
            return res;
        }

        // Advance through non-junction (or trailing junction)
        i32 nextTid = -1, nextPath = 0, nextDir = 1;
        f32 nextS = 0.0f;
        if (!stepToConnectedTrack(tid, exitPort, nextTid, nextPath, nextS, nextDir)) break;
        (void)nextS;
        tid = nextTid;
        pidx = nextPath;
        cdir = nextDir;
        distFromFront += nxt->paths[nextPath].length;
        exitPort = (cdir >= 0) ? nxt->paths[nextPath].portB : nxt->paths[nextPath].portA;
    }

    return res;
}

bool TrackGraph::trySwitchJunction(i32 curTrackId, i32 curPathIdx, f32 curS, i32 dir, f32 locoHalfLen, i32 delta, i32& outNewBranch) {
    UpcomingJunction j = findUpcomingJunction(curTrackId, curPathIdx, curS, dir, locoHalfLen);
    if (!j.valid || j.locked) return false;
    TrackPiece* tp = findById(j.trackId);
    if (!tp || tp->switchKind == SW_NONE) return false;
    i32 nb = m_clamp(tp->activeBranch + delta, 0, tp->numBranches - 1);
    if (nb == tp->activeBranch) return false;
    tp->activeBranch = nb;
    outNewBranch = nb;
    return true;
}
