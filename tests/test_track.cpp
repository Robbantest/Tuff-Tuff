#include <stdio.h>
#include <math.h>
#include <assert.h>
#include "world/track_graph.hpp"
#include "world/train_sim.hpp"
#include "world/surface_snap.hpp"

static i32 snapNext(TrackGraph& g, i32 prevId, i32 prevPort, i32 partId, i32 myPort = 0, i32 branch = 0) {
    TrackPiece* p = g.findById(prevId);
    assert(p != nullptr);
    SnapResult sr = g.computeSnap(partId, p->ports[prevPort].worldPos, 0.0f, myPort);
    assert(sr.snapped);
    return g.addPiece(partId, sr.pos, sr.rotY, branch);
}

int main() {
    printf("Running Tågbana '94 track & junction unit tests (PART_SCALE=%.2f)...\n", PART_SCALE);

    // Test 1: Exact 8-corner oval loop closure
    TrackGraph g;
    g.init();
    i32 t0 = g.addPiece(PART_SWITCH_LEFT, {-4.24f * PART_SCALE, 0, 4.95f * PART_SCALE}, HALF_PI, 1);
    i32 t1 = snapNext(g, t0, 2, PART_STRAIGHT);
    i32 t2 = snapNext(g, t1, 1, PART_LEVEL_CROSSING);
    i32 t3 = snapNext(g, t2, 1, PART_STRAIGHT);
    i32 c0 = snapNext(g, t3, 1, PART_CURVE_45);
    i32 c1 = snapNext(g, c0, 1, PART_CURVE_45);
    i32 r0 = snapNext(g, c1, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 c2 = snapNext(g, r0, 1, PART_CURVE_45);
    i32 c3 = snapNext(g, c2, 1, PART_CURVE_45);
    i32 b0 = snapNext(g, c3, 1, PART_TUNNEL);
    i32 b1 = snapNext(g, b0, 1, PART_STRAIGHT);
    i32 b2 = snapNext(g, b1, 1, PART_STRAIGHT);
    i32 c4 = snapNext(g, b2, 1, PART_CURVE_45);
    i32 c5 = snapNext(g, c4, 1, PART_CURVE_45);
    i32 l0 = snapNext(g, c5, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 c6 = snapNext(g, l0, 1, PART_CURVE_45);
    i32 c7 = snapNext(g, c6, 1, PART_CURVE_45);

    TrackPiece* pt0 = g.findById(t0);
    TrackPiece* pc7 = g.findById(c7);
    f32 err = v3_distXZ(pt0->ports[0].worldPos, pc7->ports[1].worldPos);
    printf("  [1] Oval loop closure error: %.6f\n", err);
    assert(err < 1e-3f);
    assert(pt0->ports[0].connectedTrackId == c7);
    assert(pc7->ports[1].connectedTrackId == t0);

    // Test 2: Facing-point junction lookahead & lock-in enforcement
    TrainSim sim;
    sim.init();
    const f32 halfLen = 0.68f * PART_SCALE;
    i32 locoId = sim.addLoco(SYSTEM_MARKLIN, g, PART_LOCO_1, l0, 0, 0.5f * PART_SCALE, 1);
    RollingStock* loco = sim.findById(locoId);
    assert(loco != nullptr);

    sim.advanceLoco(g, *loco, L_BASE + 2.0f * PART_SCALE);
    UpcomingJunction j = g.findUpcomingJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, halfLen);
    assert(j.valid);
    assert(j.trackId == t0);
    assert(j.switchKind == SW_LEFT);
    assert(j.numBranches == 2);
    assert(!j.locked);
    printf("  [2] Detected facing-point SW_LEFT ahead at dist=%.2f (locked=%d)\n", j.distance, j.locked);

    i32 newBr = -1;
    bool ok = g.trySwitchJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, halfLen, -1, newBr);
    assert(ok && newBr == 0);
    printf("  [3] Switched to branch %d (left spur) cleanly\n", newBr);

    sim.advanceLoco(g, *loco, j.distance - 0.08f);
    j = g.findUpcomingJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, halfLen);
    assert(j.valid && j.locked);
    bool blocked = g.trySwitchJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, halfLen, +1, newBr);
    assert(!blocked);
    printf("  [4] Lock-in strictly rejected late switch at dist=%.2f\n", j.distance);

    // Test 3: Coupled wagon follows exact locomotive branch through 3-way switch
    TrackGraph g2; g2.init();
    i32 s0 = g2.addPiece(PART_STRAIGHT, {0,0,0}, 0, 0);
    i32 sw = snapNext(g2, s0, 1, PART_SWITCH_3WAY, 0, 0);
    i32 bl = snapNext(g2, sw, 1, PART_STRAIGHT);
    i32 bm = snapNext(g2, sw, 2, PART_STRAIGHT);
    i32 br = snapNext(g2, sw, 3, PART_STRAIGHT);
    (void)bm; (void)br;

    TrainSim sim2; sim2.init();
    i32 lid2 = sim2.addLoco(SYSTEM_BRIO, g2, PART_LOCO_1, s0, 0, 1.4f * PART_SCALE, 1);
    i32 wid2 = sim2.addWagon(SYSTEM_BRIO, g2, PART_WAGON_PASSENGER, s0, 0, 0.1f * PART_SCALE, 1);
    RollingStock* l2 = sim2.findById(lid2);
    sim2.advanceLoco(g2, *l2, 4.0f * PART_SCALE);
    sim2.syncTransforms(g2);
    RollingStock* w2 = sim2.findById(wid2);
    assert(l2->trackId == bl);
    assert(w2->trackId == sw && w2->pathIdx == 0);
    printf("  [5] 3-way switch & coupled wagon branch history verified!\n");

    // Test 4: Verify Y-switch detection
    TrackGraph g3; g3.init();
    i32 ys0 = g3.addPiece(PART_STRAIGHT, {0,0,0}, 0, 0);
    i32 ysw = snapNext(g3, ys0, 1, PART_SWITCH_Y, 0, 0);
    snapNext(g3, ysw, 1, PART_STRAIGHT);
    snapNext(g3, ysw, 2, PART_STRAIGHT);
    UpcomingJunction yj = g3.findUpcomingJunction(ys0, 0, 0.5f * PART_SCALE, 1, 0.64f * PART_SCALE);
    assert(yj.valid && yj.switchKind == SW_Y && yj.numBranches == 2);
    printf("  [6] Y-switch facing-point detection verified!\n");

    // Test 5: Universal auto-snap aligns direction onto open end for myPortIdx=0 and 1
    TrackGraph g4; g4.init();
    i32 a0 = g4.addPiece(PART_STRAIGHT, {0, 0, 0}, HALF_PI * 0.5f, 0); // angled track
    TrackPiece* pa0 = g4.findById(a0);
    SnapResult sr0 = g4.computeSnap(PART_CURVE_45, pa0->ports[1].worldPos + Vec3(0.15f, 0, 0.05f), 0.0f, 0);
    SnapResult sr1 = g4.computeSnap(PART_CURVE_45, pa0->ports[1].worldPos + Vec3(0.15f, 0, 0.05f), 0.0f, 1);
    assert(sr0.snapped && sr1.snapped);
    assert(m_fabsf(m_wrapAngle(sr0.rotY - sr1.rotY)) > 0.5f);
    OpenPortHit op = g4.findOpenPortNear(pa0->ports[1].worldPos + Vec3(0.2f, 0, 0.0f), SNAP_RADIUS);
    assert(op.found && op.trackId == a0 && op.portIdx == 1);
    printf("  [7] Auto-snap direction alignment & open-port lookup verified!\n");

    // Test 6: Catalog JSON sanity check + enum/index invariant for both systems
    for (int s = 0; s < 2; ++s) {
        TrainSystem sys = (s == 0) ? SYSTEM_MARKLIN : SYSTEM_BRIO;
        for (i32 i = 0; i < PART_COUNT; ++i) {
            const PartDef* pd = get_part_def(sys, i);
            assert(pd != nullptr && pd->id == i);
        }
    }
    StrBuf jb; jb.init();
    build_catalog_json(SYSTEM_MARKLIN, jb);
    assert(jb.len > 1500);
    build_catalog_json(SYSTEM_BRIO, jb);
    assert(jb.len > 1500);
    printf("  [8] Catalog JSON export & enum invariant verified (%zu bytes, %d parts)\n", jb.len, (int)PART_COUNT);

    // Test 7: 5-switch diagonal crossover fits PART_STRAIGHT_SHORT (L_SHORT == D_OFFSET) cleanly on BOTH ends!
    TrackGraph g5; g5.init();
    i32 sw1 = g5.addPiece(PART_SWITCH_LEFT, {0, 0, 0}, 0.0f, 0);
    i32 sw2 = snapNext(g5, sw1, 2, PART_SWITCH_LEFT, 0, 0);
    i32 sw3 = snapNext(g5, sw1, 1, PART_SWITCH_LEFT, 0, 0);
    i32 sw4 = snapNext(g5, sw2, 1, PART_SWITCH_LEFT, 0, 0);
    i32 sw5 = snapNext(g5, sw4, 1, PART_SWITCH_RIGHT, 1, 0); // attach straight port 1 to sw4 curve port 1
    i32 gapShort = snapNext(g5, sw3, 2, PART_STRAIGHT_SHORT, 0, 0);
    TrackPiece* pGap = g5.findById(gapShort);
    TrackPiece* pSw5 = g5.findById(sw5);
    f32 crossErr = v3_distXZ(pGap->ports[1].worldPos, pSw5->ports[2].worldPos);
    printf("  [9] 5-switch crossover PART_STRAIGHT_SHORT gap error: %.6f\n", crossErr);
    assert(crossErr < 1e-4f);
    assert(pGap->ports[0].connectedTrackId == sw3);
    assert(pGap->ports[1].connectedTrackId == sw5);

    // Test 10: Integrated PART_STATION replaces two straight tracks (t1 + t2) with exact oval closure
    TrackGraph g6; g6.init();
    i32 s_t0 = g6.addPiece(PART_SWITCH_LEFT, {-4.24f * PART_SCALE, 0, 4.95f * PART_SCALE}, HALF_PI, 1);
    i32 s_st = snapNext(g6, s_t0, 2, PART_STATION, 0);
    i32 s_t3 = snapNext(g6, s_st, 1, PART_LEVEL_CROSSING);
    i32 s_c0 = snapNext(g6, s_t3, 1, PART_CURVE_45);
    i32 s_c1 = snapNext(g6, s_c0, 1, PART_CURVE_45);
    i32 s_r0 = snapNext(g6, s_c1, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 s_c2 = snapNext(g6, s_r0, 1, PART_CURVE_45);
    i32 s_c3 = snapNext(g6, s_c2, 1, PART_CURVE_45);
    i32 s_b0 = snapNext(g6, s_c3, 1, PART_TUNNEL);
    i32 s_b1 = snapNext(g6, s_b0, 1, PART_STRAIGHT);
    i32 s_b2 = snapNext(g6, s_b1, 1, PART_STRAIGHT);
    i32 s_c4 = snapNext(g6, s_b2, 1, PART_CURVE_45);
    i32 s_c5 = snapNext(g6, s_c4, 1, PART_CURVE_45);
    i32 s_l0 = snapNext(g6, s_c5, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 s_c6 = snapNext(g6, s_l0, 1, PART_CURVE_45);
    i32 s_c7 = snapNext(g6, s_c6, 1, PART_CURVE_45);
    f32 stErr = v3_distXZ(g6.findById(s_t0)->ports[0].worldPos, g6.findById(s_c7)->ports[1].worldPos);
    printf("  [10] Integrated PART_STATION oval closure error: %.6f\n", stErr);
    assert(stErr < 1e-4f);
    assert(g6.findById(s_st)->ports[0].connectedTrackId == s_t0);
    assert(g6.findById(s_st)->ports[1].connectedTrackId == s_t3);

    // Test 11: 3D overpass (ramp up w/ pier -> high bridge -> ramp down w/o pier -> ground) + pitch & separation
    TrackGraph g7; g7.init();
    i32 o_start = g7.addPiece(PART_STRAIGHT, {0, 0, 0}, 0.0f, 0);
    i32 o_up = snapNext(g7, o_start, 1, PART_RAMP_PIER, 0, 0);
    i32 o_br = snapNext(g7, o_up, 1, PART_HIGH_BRIDGE, 0, 0);
    i32 o_dn = snapNext(g7, o_br, 1, PART_RAMP_NO_PIER, 0, 0); // auto-flips to descend cleanly!
    i32 o_end = snapNext(g7, o_dn, 0, PART_STRAIGHT, 0, 0);
    assert(fabsf(g7.findById(o_br)->ports[0].worldPos.y - H_ELEV) < 1e-4f);
    assert(fabsf(g7.findById(o_end)->ports[0].worldPos.y) < 1e-4f);
    assert(fabsf(g7.findById(o_end)->ports[1].worldPos.y) < 1e-4f);
    // Add ground track directly underneath bridge port; must NOT falsely connect!
    i32 o_under = g7.addPiece(PART_STRAIGHT, {0, 0, L_BASE + L_RAMP}, 0.0f, 0);
    assert(g7.findById(o_under)->ports[0].connectedTrackId == -1);
    assert(g7.findById(o_br)->ports[0].connectedTrackId == o_up);
    // Drive a locomotive across the overpass and check pitch signs
    TrainSim sim7; sim7.init();
    i32 lid7 = sim7.addLoco(SYSTEM_MARKLIN, g7, PART_LOCO_1, o_start, 0, L_BASE * 0.5f, 1);
    RollingStock* l7 = sim7.findById(lid7);
    sim7.advanceLoco(g7, *l7, L_BASE * 0.5f + L_RAMP * 0.5f);
    sim7.syncTransforms(g7);
    assert(l7->trackId == o_up && l7->worldPitch < -0.1f); // climbing uphill!
    sim7.advanceLoco(g7, *l7, L_RAMP * 0.5f + L_BASE);
    sim7.syncTransforms(g7);
    assert(l7->trackId == o_br && fabsf(l7->worldPos.y - H_ELEV) < 1e-3f && fabsf(l7->worldPitch) < 1e-3f);
    sim7.advanceLoco(g7, *l7, L_BASE + L_RAMP * 0.5f);
    sim7.syncTransforms(g7);
    assert(l7->trackId == o_dn && l7->worldPitch > 0.1f); // descending downhill!
    sim7.advanceLoco(g7, *l7, L_RAMP * 0.5f + L_BASE * 0.5f);
    sim7.syncTransforms(g7);
    assert(l7->trackId == o_end && fabsf(l7->worldPos.y) < 1e-3f && fabsf(l7->worldPitch) < 1e-3f);
    printf("  [11] 3D overpass, ramp auto-descent, elevation isolation & pitch verified!\n");

    // Test 12: New curve variants (2x CURVE_22 == CURVE_45, 4x CURVE_90 closes circle, ELEVATED_CURVE_45 at H_ELEV)
    TrackGraph g8; g8.init();
    i32 q0 = g8.addPiece(PART_CURVE_90, {0, 0, 0}, 0.0f, 0);
    i32 q1 = snapNext(g8, q0, 1, PART_CURVE_90);
    i32 q2 = snapNext(g8, q1, 1, PART_CURVE_90);
    i32 q3 = snapNext(g8, q2, 1, PART_CURVE_90);
    f32 qErr = v3_distXZ(g8.findById(q0)->ports[0].worldPos, g8.findById(q3)->ports[1].worldPos);
    assert(qErr < 1e-4f);
    TrackGraph g9; g9.init();
    i32 e0 = g9.addPiece(PART_CURVE_22, {0, 0, 0}, 0.0f, 0);
    i32 e1 = snapNext(g9, e0, 1, PART_CURVE_22);
    TrackPiece ref45; TrackGraph::buildTemplate(PART_CURVE_45, ref45); TrackGraph::updateWorldGeometry(ref45);
    f32 c22Err = v3_distXZ(g9.findById(e1)->ports[1].worldPos, ref45.ports[1].worldPos);
    assert(c22Err < 1e-4f);
    // Elevated curve snaps onto high bridge end at H_ELEV
    i32 hb = g9.addPiece(PART_HIGH_BRIDGE, {5.0f, 0.0f, 0.0f}, 0.0f, 0);
    i32 ec = snapNext(g9, hb, 1, PART_ELEVATED_CURVE_45);
    assert(fabsf(g9.findById(ec)->ports[1].worldPos.y - H_ELEV) < 1e-4f);
    printf("  [12] Curves (90° err=%.6f, 2×22.5° err=%.6f, elevated 45° at H_ELEV) verified!\n", qErr, c22Err);

    // Test 13: segmentIntersectsAABB for camera-to-target see-through occlusion
    Vec3 bMin(-1.0f, 0.0f, -1.0f), bMax(1.0f, 2.0f, 1.0f);
    assert(segmentIntersectsAABB({0, 1, 5}, {0, 1, -5}, bMin, bMax, 0.98f));    // box blocks target
    assert(segmentIntersectsAABB({0, 1, 5}, {0, 1,  0}, bMin, bMax, 0.99f));    // target inside tunnel box
    assert(!segmentIntersectsAABB({0, 1, 5}, {0, 1, 2}, bMin, bMax, 0.98f));    // box is behind target
    assert(!segmentIntersectsAABB({3, 1, 5}, {3, 1, -5}, bMin, bMax, 0.98f));   // ray misses off to the side
    assert(segmentIntersectsAABB({0, 0.5f, 5}, {0, 0.5f, -5}, bMin, bMax, 0.98f)); // axis-parallel hit
    assert(!segmentIntersectsAABB({0, 3.0f, 5}, {0, 3.0f, -5}, bMin, bMax, 0.98f)); // axis-parallel miss above
    printf("  [13] segmentIntersectsAABB occlusion tests verified!\n");

    // Test 14: Speed hold on release + 1-second pause at 0 when switching direction
    TrackGraph g14; g14.init();
    i32 t14 = g14.addPiece(PART_STRAIGHT_LONG, {0, 0, 0}, 0.0f, 0);
    i32 t14b = snapNext(g14, t14, 1, PART_STRAIGHT_LONG);
    i32 t14c = snapNext(g14, t14b, 1, PART_STRAIGHT_LONG);
    (void)t14c;
    TrainSim sim14; sim14.init();
    i32 lid14 = sim14.addLoco(SYSTEM_MARKLIN, g14, PART_LOCO_1, t14, 0, L_BASE, 1);
    const f32 dt14 = 1.0f / 30.0f;
    // Accelerate forward for 0.5s
    for (int i = 0; i < 15; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, true, false);
    f32 heldFwd = sim14.findById(lid14)->speed;
    assert(heldFwd > 0.2f);
    // Release for 2.0s: speed must hold constant!
    for (int i = 0; i < 60; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, false);
    assert(fabsf(sim14.findById(lid14)->speed - heldFwd) < 1e-5f);
    // Hold ArrowDown until stopped at 0
    int brakeGuard = 0;
    while (sim14.findById(lid14)->speed > 0.0f && brakeGuard++ < 120) {
        sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, true);
    }
    assert(sim14.findById(lid14)->speed == 0.0f);
    // Continue holding ArrowDown: must stay stopped through 0.70s (21 steps)
    for (int i = 0; i < 21; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, true);
    assert(sim14.findById(lid14)->speed == 0.0f);
    // Continue to ~0.97s total (29 steps): must now be reversing!
    for (int i = 0; i < 8; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, true);
    assert(sim14.findById(lid14)->speed < -0.05f);
    // Continue reversing slightly and release for 2.0s: reverse speed must hold constant!
    for (int i = 0; i < 10; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, true);
    f32 heldRev = sim14.findById(lid14)->speed;
    assert(heldRev < -0.1f);
    for (int i = 0; i < 60; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, false, false);
    assert(fabsf(sim14.findById(lid14)->speed - heldRev) < 1e-5f);
    // Hold ArrowUp until stopped at 0, then verify 0.8-second pause before going forward
    brakeGuard = 0;
    while (sim14.findById(lid14)->speed < 0.0f && brakeGuard++ < 120) {
        sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, true, false);
    }
    assert(sim14.findById(lid14)->speed == 0.0f);
    for (int i = 0; i < 21; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, true, false); // ~0.70s
    assert(sim14.findById(lid14)->speed == 0.0f);
    for (int i = 0; i < 8; ++i) sim14.update(SYSTEM_MARKLIN, g14, dt14, lid14, true, false); // ~0.97s
    assert(sim14.findById(lid14)->speed > 0.05f);
    printf("  [14] Cruise-control speed hold & 0.8s direction-change pause verified!\n");

    // Test 15: Locomotives keep cruising in build mode (activeLocoId = -1) & while driving another loco
    i32 lid15a = sim.addLoco(SYSTEM_MARKLIN, g, PART_LOCO_1, b1, 0, 0.2f * PART_SCALE, 1);
    i32 lid15b = sim.addLoco(SYSTEM_MARKLIN, g, PART_LOCO_2, t1, 0, 0.2f * PART_SCALE, 1);
    for (int i = 0; i < 15; ++i) sim.update(SYSTEM_MARKLIN, g, dt14, lid15a, true, false);
    f32 speed15a = sim.findById(lid15a)->speed;
    Vec3 pos15aBefore = sim.findById(lid15a)->worldPos;
    assert(speed15a > 0.2f);
    // Simulate build mode (no active loco, no keys) for 1.0s
    for (int i = 0; i < 30; ++i) sim.update(SYSTEM_MARKLIN, g, dt14, -1, false, false);
    assert(fabsf(sim.findById(lid15a)->speed - speed15a) < 1e-5f);
    assert(v3_distXZ(sim.findById(lid15a)->worldPos, pos15aBefore) > 0.1f);
    // Switch active control to lid15b and accelerate it: lid15a must STILL keep cruising!
    Vec3 pos15aMid = sim.findById(lid15a)->worldPos;
    for (int i = 0; i < 15; ++i) sim.update(SYSTEM_MARKLIN, g, dt14, lid15b, true, false);
    assert(fabsf(sim.findById(lid15a)->speed - speed15a) < 1e-5f);
    assert(v3_distXZ(sim.findById(lid15a)->worldPos, pos15aMid) > 0.05f);
    assert(sim.findById(lid15b)->speed > 0.2f);
    printf("  [15] Non-active locomotives keep cruising in build & multi-train mode!\n");

    // Test 16: Surface placement raycasting for Passagerargrupp, Trädgårdshäck & trees
    assert(canPlaceOnSurface(PART_PEOPLE));
    assert(canPlaceOnSurface(PART_HEDGE));
    assert(canPlaceOnSurface(PART_TREE_PINE));
    assert(canPlaceOnSurface(PART_TREE_OAK));
    assert(canPlaceOnSurface(PART_TREE_AUTUMN));
    assert(!canPlaceOnSurface(PART_STUGA));
    assert(!canPlaceOnSurface(PART_STRAIGHT));

    SupportRect tRects[8];
    SupportRect sRects[4];

    // Rotated PART_STATION platform check (ray aimed straight down at local (-0.65*s, *, RAW_L_BASE*s))
    const Vec3 stPos(1.0f, 0.0f, 2.0f);
    const f32 stRot = HALF_PI;
    Mat4 stWorld = Mat4::translate(stPos) * Mat4::rotateY(stRot);
    Vec3 stPlatWorld = stWorld.transformPoint({-0.65f * PART_SCALE, 0.0f, RAW_L_BASE * PART_SCALE});
    Ray stRay = {{stPlatWorld.x, 5.0f, stPlatWorld.z}, {0.0f, -1.0f, 0.0f}};
    f32 bestT = 5.0f;
    Vec3 bestHit(stPlatWorld.x, 0.0f, stPlatWorld.z);
    int stCount = getTrackSupportRects(PART_STATION, true, tRects);
    assert(intersectRaySupportRects(stRay, stPos, stRot, tRects, stCount, bestT, bestHit));
    assert(fabsf(bestHit.y - 0.20f * PART_SCALE) < 1e-4f);

    // PART_TUNNEL top moss mounds (Märklin): lower plateau & higher rear mound & miss outside
    const Vec3 tnPos(0.0f, 0.0f, 0.0f);
    int tnCount = getTrackSupportRects(PART_TUNNEL, true, tRects);
    Ray tnHighRay = {{0.2f * PART_SCALE, 5.0f, 2.7f * PART_SCALE}, {0.0f, -1.0f, 0.0f}};
    f32 tnBestT = 5.0f; Vec3 tnHit(0, 0, 0);
    assert(intersectRaySupportRects(tnHighRay, tnPos, 0.0f, tRects, tnCount, tnBestT, tnHit));
    assert(fabsf(tnHit.y - 2.21f * PART_SCALE) < 1e-4f);

    Ray tnMidRay = {{0.7f * PART_SCALE, 5.0f, 1.0f * PART_SCALE}, {0.0f, -1.0f, 0.0f}};
    tnBestT = 5.0f; tnHit = {0, 0, 0};
    assert(intersectRaySupportRects(tnMidRay, tnPos, 0.0f, tRects, tnCount, tnBestT, tnHit));
    assert(tnHit.y >= 2.02f * PART_SCALE - 1e-4f);

    Ray tnMissRay = {{3.0f * PART_SCALE, 5.0f, 2.0f * PART_SCALE}, {0.0f, -1.0f, 0.0f}};
    tnBestT = 5.0f; tnHit = {3.0f * PART_SCALE, 0.0f, 2.0f * PART_SCALE};
    assert(!intersectRaySupportRects(tnMissRay, tnPos, 0.0f, tRects, tnCount, tnBestT, tnHit));
    assert(fabsf(tnHit.y) < 1e-4f);

    // PART_ROAD_CURVE asphalt plaza top surface
    const Vec3 rdPos(-2.0f, 0.0f, -1.0f);
    int rdCount = getScenerySupportRects(PART_ROAD_CURVE, sRects);
    Ray rdRay = {{rdPos.x, 5.0f, rdPos.z}, {0.0f, -1.0f, 0.0f}};
    f32 rdBestT = 5.0f; Vec3 rdHit(rdPos.x, 0.0f, rdPos.z);
    assert(intersectRaySupportRects(rdRay, rdPos, 0.35f, sRects, rdCount, rdBestT, rdHit));
    assert(fabsf(rdHit.y - 0.036f * PART_SCALE) < 1e-4f);
    printf("  [16] Surface placement raycasting (station platform, tunnel roof, plaza) verified!\n");

    // [17] Drive-through PART_DEPOT: KIND_TRACK in both systems, 2 ports spaced 2*L_BASE, full loco traversal
    const PartDef* depM = get_part_def(SYSTEM_MARKLIN, PART_DEPOT);
    const PartDef* depB = get_part_def(SYSTEM_BRIO, PART_DEPOT);
    assert(depM && depM->kind == KIND_TRACK);
    assert(depB && depB->kind == KIND_TRACK);
    TrackGraph depG; depG.init();
    i32 dIn = depG.addPiece(PART_STRAIGHT, {0, 0, 0}, 0.0f);
    i32 dMid = snapNext(depG, dIn, 1, PART_DEPOT, 0);
    i32 dOut = snapNext(depG, dMid, 1, PART_STRAIGHT, 0);
    depG.reconnectAll();
    const TrackPiece* dp = depG.findById(dMid);
    assert(dp && dp->numPorts == 2);
    assert(fabsf(v3_distXZ(dp->ports[0].worldPos, dp->ports[1].worldPos) - L_BASE * 2.0f) < 1e-4f);
    assert(dp->ports[0].connectedTrackId == dIn && dp->ports[1].connectedTrackId == dOut);
    TrainSim depSim; depSim.init();
    i32 dLocoId = depSim.addLoco(SYSTEM_MARKLIN, depG, PART_LOCO_1, dIn, 0, L_BASE * 0.5f, 1);
    RollingStock* dl = depSim.findById(dLocoId);
    assert(dl);
    depSim.advanceLoco(depG, *dl, L_BASE * 3.0f);
    assert(dl->trackId == dOut);
    depSim.freeAll();
    depG.freeAll();
    printf("  [17] Drive-through PART_DEPOT ports, snapping & traversal verified!\n");

    // [18] Demo front stretch with c0 as PART_SWITCH_LEFT: oval closes on branch 0 & port 2 points straight +X
    TrackGraph dmG; dmG.init();
    i32 dt0 = dmG.addPiece(PART_SWITCH_LEFT, {-4.24f * PART_SCALE, 0, 4.95f * PART_SCALE}, HALF_PI, 1);
    i32 dst = snapNext(dmG, dt0, 2, PART_STATION, 0);
    i32 dt3 = snapNext(dmG, dst, 1, PART_LEVEL_CROSSING);
    i32 dc0 = snapNext(dmG, dt3, 1, PART_SWITCH_LEFT, 0, 0);
    i32 dc1 = snapNext(dmG, dc0, 1, PART_CURVE_45);
    i32 dr0 = snapNext(dmG, dc1, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 dc2 = snapNext(dmG, dr0, 1, PART_CURVE_45);
    i32 dc3 = snapNext(dmG, dc2, 1, PART_CURVE_45);
    i32 db0 = snapNext(dmG, dc3, 1, PART_TUNNEL);
    i32 db1 = snapNext(dmG, db0, 1, PART_STRAIGHT);
    i32 db2 = snapNext(dmG, db1, 1, PART_STRAIGHT);
    i32 dc4 = snapNext(dmG, db2, 1, PART_CURVE_45);
    i32 dc5 = snapNext(dmG, dc4, 1, PART_CURVE_45);
    i32 dlm = snapNext(dmG, dc5, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 dc6 = snapNext(dmG, dlm, 1, PART_CURVE_45);
    i32 dc7 = snapNext(dmG, dc6, 1, PART_CURVE_45);
    dmG.reconnectAll();
    const TrackPiece* pdt0 = dmG.findById(dt0);
    const TrackPiece* pdc7 = dmG.findById(dc7);
    const TrackPiece* pdc0 = dmG.findById(dc0);
    f32 dmErr = v3_distXZ(pdt0->ports[0].worldPos, pdc7->ports[1].worldPos);
    assert(dmErr < 1e-3f);
    assert(pdc0 && pdc0->activeBranch == 0);
    assert(pdc0->ports[1].connectedTrackId == dc1);
    assert(pdc0->ports[2].connectedTrackId == -1);
    assert(pdc0->ports[2].worldDir.x > 0.999f);
    assert(fabsf(pdc0->ports[2].worldDir.z) < 1e-4f);
    i32 dStraightOut = snapNext(dmG, dc0, 2, PART_STRAIGHT, 0);
    dmG.reconnectAll();
    assert(dmG.findById(dc0)->ports[2].connectedTrackId == dStraightOut);
    dmG.freeAll();
    printf("  [18] Demo Växel vänster straight exit from platform verified (err=%.6f)!\n", dmErr);

    // [19] PART_FLEX closes an arbitrary mixed 3D gap (X, Z, yaw, elevation) + bidirectional loco/wagon traversal + Dual-Port Auto-Orient
    TrackGraph fg; fg.init();
    i32 fa = fg.addPiece(PART_STRAIGHT, {0.0f, 0.0f, 0.0f}, 0.0f);
    i32 f1 = snapNext(fg, fa, 1, PART_CURVE_22);
    i32 f2 = snapNext(fg, f1, 1, PART_CURVE_OUTER_45);
    i32 f3 = snapNext(fg, f2, 1, PART_STRAIGHT_SHORT);
    i32 f4 = snapNext(fg, f3, 1, PART_RAMP_PIER);
    i32 f5 = snapNext(fg, f4, 1, PART_HIGH_BRIDGE);
    i32 f6 = snapNext(fg, f5, 1, PART_ELEVATED_CURVE_45);
    const TrackPiece* pA = fg.findById(f6);
    const TrackPiece* pB = fg.findById(fa);
    assert(pA && pB);
    assert(pA->ports[1].connectedTrackId == -1);
    assert(pB->ports[0].connectedTrackId == -1);
    // Verify genuine 3D mismatch (elevation + lateral/angle gap)
    assert(fabsf(pA->ports[1].worldPos.y - pB->ports[0].worldPos.y) > H_ELEV * 0.9f);
    i32 fx = fg.addFlexPiece(f6, 1, fa, 0);
    assert(fx > 0);
    const TrackPiece* pfx = fg.findById(fx);
    const TrackPiece* pA2 = fg.findById(f6);
    const TrackPiece* pB2 = fg.findById(fa);
    assert(pfx && pfx->partId == PART_FLEX && pfx->numPorts == 2 && pfx->numPaths == 1);
    assert(pfx->paths[0].isSpline);
    assert(pA2->ports[1].connectedTrackId == fx && pB2->ports[0].connectedTrackId == fx);
    assert(pfx->ports[0].connectedTrackId == f6 && pfx->ports[1].connectedTrackId == fa);
    f32 endErrA = (pfx->ports[0].worldPos - pA2->ports[1].worldPos).length();
    f32 endErrB = (pfx->ports[1].worldPos - pB2->ports[0].worldPos).length();
    assert(endErrA < 1e-4f && endErrB < 1e-4f);
    f32 dotA = pfx->ports[0].worldDir.dot(pA2->ports[1].worldDir);
    f32 dotB = pfx->ports[1].worldDir.dot(pB2->ports[0].worldDir);
    assert(dotA <= -0.999f && dotB <= -0.999f);
    // Verify spline tangent & endpoint continuity via evaluatePath
    TrackPointSample fs0 = TrackGraph::evaluatePath(*pfx, 0, 0.0f);
    TrackPointSample fs1 = TrackGraph::evaluatePath(*pfx, 0, pfx->paths[0].length);
    assert((fs0.pos - pA2->ports[1].worldPos).length() < 1e-4f);
    assert((fs1.pos - pB2->ports[0].worldPos).length() < 1e-4f);
    // Drive a loco + coupled wagon across the flex piece in both directions
    TrainSim fSim; fSim.init();
    i32 fLocoId = fSim.addLoco(SYSTEM_MARKLIN, fg, PART_LOCO_1, f6, 0, pA2->paths[0].length * 0.5f, 1);
    i32 fWagonId = fSim.addWagon(SYSTEM_MARKLIN, fg, PART_WAGON_PASSENGER, f6, 0, pA2->paths[0].length * 0.1f, 1);
    fSim.autoCoupleAll(fg);
    RollingStock* fl = fSim.findById(fLocoId);
    RollingStock* fw = fSim.findById(fWagonId);
    assert(fl && fw && fw->coupledToLocoId == fLocoId);
    f32 flexLen = pfx->paths[0].length;
    fSim.advanceLoco(fg, *fl, pA2->paths[0].length * 0.5f + flexLen + L_BASE * 0.5f);
    assert(fl->trackId == fa);
    // Reverse back across the flex piece into f6
    fSim.advanceLoco(fg, *fl, -(L_BASE * 0.5f + flexLen + pA2->paths[0].length * 0.5f));
    assert(fl->trackId == f6);
    // Also verify driving onto the flex mid-span keeps finite coords
    fSim.advanceLoco(fg, *fl, pA2->paths[0].length * 0.5f + flexLen * 0.5f);
    assert(fl->trackId == fx);
    assert(isfinite(fl->worldPos.x) && isfinite(fl->worldPos.y) && isfinite(fl->worldPos.z));
    fSim.freeAll();
    fg.freeAll();

    // Dual-Port Auto-Orient: snap a 2-port PART_CURVE_45 to close a 2-port gap even with flipped manualRotY/myPortIdx
    TrackGraph ag; ag.init();
    i32 ao0 = ag.addPiece(PART_CURVE_45, {0.0f, 0.0f, 0.0f}, 0.0f);
    i32 ao1 = snapNext(ag, ao0, 1, PART_CURVE_45);
    i32 ao2 = snapNext(ag, ao1, 1, PART_CURVE_45);
    i32 ao3 = snapNext(ag, ao2, 1, PART_CURVE_45);
    i32 ao4 = snapNext(ag, ao3, 1, PART_CURVE_45);
    i32 ao5 = snapNext(ag, ao4, 1, PART_CURVE_45);
    i32 ao6 = snapNext(ag, ao5, 1, PART_CURVE_45);
    // Gap between ao6.port[1] and ao0.port[0] is exactly one PART_CURVE_45.
    // Snap using the *opposite* port index (myPortIdx = 1) and arbitrary manual rot; auto-orient must close BOTH ends!
    const TrackPiece* pao6 = ag.findById(ao6);
    const TrackPiece* pao0 = ag.findById(ao0);
    SnapResult srClose = ag.computeSnap(PART_CURVE_45, pao6->ports[1].worldPos, 1.23f, 1);
    assert(srClose.snapped);
    i32 ao7 = ag.addPiece(PART_CURVE_45, srClose.pos, srClose.rotY, 0);
    ag.reconnectAll();
    assert(ag.findById(ao7)->ports[0].connectedTrackId >= 0);
    assert(ag.findById(ao7)->ports[1].connectedTrackId >= 0);
    assert(pao6->ports[1].connectedTrackId == ao7);
    assert(pao0->ports[0].connectedTrackId == ao7);
    ag.freeAll();
    printf("  [19] PART_FLEX 3D spline closure, bidirectional traversal & dual-port auto-orient verified (len=%.3f, err=%.6f/%.6f)!\n",
           flexLen, endErrA, endErrB);

    printf("ALL TESTS PASSED!\n");
    return 0;
}
