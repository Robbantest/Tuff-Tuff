#pragma once

#include "core/math.hpp"
#include "core/containers.hpp"
#include "world/catalog.hpp"

constexpr f32 SNAP_RADIUS    = 2.4f * PART_SCALE;
constexpr f32 CONNECT_EPS    = 0.18f * PART_SCALE;
constexpr f32 LOOKAHEAD_DIST = 8.0f * PART_SCALE;
constexpr f32 LOCK_DISTANCE  = 0.72f * PART_SCALE;

struct TrackPort {
    Vec3 worldPos;
    Vec3 worldDir;       // Outward unit direction in XZ
    i32 connectedTrackId;
    i32 connectedPortIdx;
};

struct TrackPath {
    i32 portA;
    i32 portB;
    bool isArc;
    bool isRamp;
    bool isSpline;
    // Local frame coordinates (transformed by piece pos/rotY when evaluating)
    Vec3 localP0;
    Vec3 localP1;
    Vec3 localT0;
    Vec3 localT1;
    f32 arcTable[17];
    Vec3 localArcCenter;
    f32 arcRadius;
    f32 startAngle;
    f32 sweepAngle;
    f32 length;
};

struct TrackPiece {
    i32 id;
    i32 partId;
    Vec3 pos;
    f32 rotY;
    i32 numPorts;
    TrackPort ports[4];
    i32 numPaths;
    TrackPath paths[4];
    SwitchKind switchKind;
    i32 numBranches;
    i32 activeBranch; // strictly ordered left-to-right when entering via port 0!
    bool isBumper;
    f32 occludeFade;  // 0=opaque, 1=see-through when blocking camera-to-focus sightline
    f32 doorOpen0;    // 0=closed, 1=open for port 0 end (z = 0)
    f32 doorOpen1;    // 0=closed, 1=open for port 1 end (z = L_BASE * 2)
};

struct SnapResult {
    bool snapped;
    Vec3 pos;
    f32 rotY;
    i32 targetTrackId;
    i32 targetPortIdx;
    i32 myPortIdx;
};

struct UpcomingJunction {
    bool valid;
    i32 trackId;
    SwitchKind switchKind;
    i32 numBranches;
    i32 activeBranch;
    f32 distance;     // distance from loco front bumper to switch stem port 0
    bool locked;      // true when distance <= LOCK_DISTANCE
    Vec3 worldPos;
    Vec3 worldFwd;
    // Outward world direction of each branch for rendering 3D chevrons
    Vec3 branchPos[3];
    Vec3 branchFwd[3];
};

struct TrackPointSample {
    Vec3 pos;
    Vec3 tangent;     // forward unit vector in 3D from portA -> portB
    f32 yaw;
    f32 pitch;
};

struct ClosestTrackHit {
    bool found;
    i32 trackId;
    i32 pathIdx;
    f32 s;
    f32 dist;
    Vec3 pos;
    Vec3 tangent;
};

struct OpenPortHit {
    bool found;
    i32 trackId;
    i32 portIdx;
    Vec3 worldPos;
    Vec3 worldDir;
    f32 dist;
};

struct TrackGraph {
    Vec<TrackPiece> pieces;
    i32 nextId;

    void init();
    void freeAll();
    void clear();

    TrackPiece* findById(i32 id);
    const TrackPiece* findById(i32 id) const;

    static void buildTemplate(i32 partId, TrackPiece& out);
    static bool buildFlexTemplate(const Vec3& posA, const Vec3& dirA, const Vec3& posB, const Vec3& dirB, TrackPiece& out);
    static void updateWorldGeometry(TrackPiece& tp);
    static TrackPointSample evaluatePath(const TrackPiece& tp, i32 pathIdx, f32 s);

    i32 addPiece(i32 partId, const Vec3& pos, f32 rotY, i32 activeBranch = 0);
    i32 addFlexPiece(i32 trackA, i32 portA, i32 trackB, i32 portB);
    bool removePiece(i32 id);
    void reconnectAll();

    // Computes magnetic snap alignment for candidate track piece
    SnapResult computeSnap(i32 partId, const Vec3& cursorWorld, f32 manualRotY, i32 myPortIdx) const;
    // Ray-aware magnetic snap (intersects each open port's own elevation plane!)
    SnapResult computeSnapRay(i32 partId, const Ray& ray, f32 manualRotY, i32 myPortIdx) const;

    // Nearest unconnected track port (used for depot/station/signal/lamp auto-snapping)
    OpenPortHit findOpenPortNear(const Vec3& cursorWorld, f32 maxDist = SNAP_RADIUS) const;
    // Ray-aware nearest unconnected track port (intersects each open port's elevation plane!)
    OpenPortHit findOpenPortRay(const Ray& ray, f32 maxDist = SNAP_RADIUS,
                                i32 excludeTrackId = -1, i32 excludePortIdx = -1) const;

    // Closest point on any track spline (for placing locomotives & wagons)
    ClosestTrackHit findClosestOnTrack(const Vec3& worldPos, f32 maxDist = 1.6f) const;

    // Returns the next path when leaving tp along exitPortIdx into the neighbor track
    bool stepToConnectedTrack(i32 curTrackId, i32 exitPortIdx, i32& nextTrackId, i32& nextPathIdx, f32& nextS, i32& nextDir) const;

    // Facing-point switch lookahead from a locomotive's current state
    UpcomingJunction findUpcomingJunction(i32 curTrackId, i32 curPathIdx, f32 curS, i32 dir, f32 locoHalfLen) const;

    // Safely switches activeBranch by delta (-1 left, +1 right), strictly enforcing lock-in!
    bool trySwitchJunction(i32 curTrackId, i32 curPathIdx, f32 curS, i32 dir, f32 locoHalfLen, i32 delta, i32& outNewBranch);
};
