#include "game/game.hpp"
#include "gfx/gl_imports.hpp"
#include "world/surface_snap.hpp"

// Single static POD-safe engine instance (initialized inside game_init)
static GameEngine g_game;
static_assert(__is_trivially_constructible(GameEngine), "GameEngine must be trivially default-constructible");

static i32 addTrackFromPort(TrackGraph& g, i32 prevTrackId, i32 prevPortIdx, i32 partId, i32 myPort = 0, i32 branch = 0) {
    TrackPiece* prev = g.findById(prevTrackId);
    if (!prev || prevPortIdx < 0 || prevPortIdx >= prev->numPorts) return -1;
    SnapResult sr = g.computeSnap(partId, prev->ports[prevPortIdx].worldPos, 0.0f, myPort);
    if (!sr.snapped) {
        return -1;
    }
    return g.addPiece(partId, sr.pos, sr.rotY, branch);
}

static i32 addScenery(Vec<SceneryInstance>& list, i32& nextId, i32 partId, const Vec3& pos, f32 rotY) {
    SceneryInstance sc;
    sc.id = nextId++;
    sc.partId = partId;
    sc.pos = pos;
    sc.rotY = rotY;
    sc.occludeFade = 0.0f;
    list.push(sc);
    return sc.id;
}

static bool getTrackOccluderAABB(i32 partId, Vec3& bMin, Vec3& bMax) {
    const f32 s = PART_SCALE;
    switch (partId) {
        case PART_TUNNEL:
            bMin = {-1.22f * s, 0.0f, 0.08f * s};
            bMax = { 1.22f * s, 1.98f * s, (RAW_L_BASE * 2.0f - 0.08f) * s};
            return true;
        case PART_RED_TUNNEL:
            bMin = {-1.08f * s, 0.0f, 0.08f * s};
            bMax = { 1.08f * s, 1.82f * s, (RAW_L_BASE * 2.0f - 0.08f) * s};
            return true;
        case PART_METRO_STATION:
            bMin = {-1.22f * s, 0.0f, 0.08f * s};
            bMax = { 1.22f * s, 2.02f * s, (RAW_L_BASE * 2.0f - 0.08f) * s};
            return true;
        case PART_STATION:
            // Building & canopy box only — keep track bed & rails solid opaque!
            bMin = {-2.80f * s, 0.16f * s, (RAW_L_BASE - 1.50f) * s};
            bMax = {-0.30f * s, 2.34f * s, (RAW_L_BASE + 1.50f) * s};
            return true;
        case PART_DEPOT:
            bMin = {-1.18f * s, 0.0f, 0.08f * s};
            bMax = { 1.18f * s, 2.52f * s, (RAW_L_BASE * 2.0f - 0.08f) * s};
            return true;
        case PART_BRIDGE:
            bMin = {-0.72f * s, 0.0f, 0.10f * s};
            bMax = { 0.72f * s, 1.32f * s, (RAW_L_BASE * 2.0f - 0.10f) * s};
            return true;
        case PART_HIGH_BRIDGE:
            bMin = {-0.68f * s, 0.0f, 0.08f * s};
            bMax = { 0.68f * s, (RAW_H_ELEV + 0.45f) * s, (RAW_L_BASE * 2.0f - 0.08f) * s};
            return true;
        case PART_LEVEL_CROSSING:
            bMin = {-1.28f * s, 0.14f * s, (RAW_L_BASE * 0.5f - 0.96f) * s};
            bMax = { 1.28f * s, 1.48f * s, (RAW_L_BASE * 0.5f + 0.96f) * s};
            return true;
        case PART_RAMP_PIER:
        case PART_RAMP_NO_PIER:
            bMin = {-0.62f * s, 0.0f, 0.25f * s};
            bMax = { 0.62f * s, (RAW_H_ELEV + 0.16f) * s, RAW_L_RAMP * s};
            return true;
        default:
            return false;
    }
}

static bool getSceneryOccluderAABB(i32 partId, Vec3& bMin, Vec3& bMax) {
    const f32 s = PART_SCALE;
    switch (partId) {
        case PART_STUGA:
            bMin = {-0.96f * s, 0.0f, -1.16f * s};
            bMax = { 0.96f * s, 1.98f * s, 1.16f * s};
            return true;
        case PART_CRANE:
            bMin = {-0.58f * s, 0.0f, -0.74f * s};
            bMax = { 0.58f * s, 2.35f * s, 1.76f * s};
            return true;
        case PART_TREE_PINE:
            bMin = {-0.72f * s, 0.0f, -0.72f * s};
            bMax = { 0.72f * s, 2.25f * s, 0.72f * s};
            return true;
        case PART_TREE_OAK:
            bMin = {-0.84f * s, 0.0f, -0.84f * s};
            bMax = { 0.84f * s, 2.05f * s, 0.84f * s};
            return true;
        case PART_ROCK:
            bMin = {-0.56f * s, 0.0f, -0.48f * s};
            bMax = { 0.56f * s, 0.68f * s, 0.48f * s};
            return true;
        case PART_CAR:
            bMin = {-0.34f * s, 0.0f, -0.64f * s};
            bMax = { 0.34f * s, 0.56f * s, 0.64f * s};
            return true;
        case PART_SIGNAL:
            bMin = {-0.24f * s, 0.0f, -0.24f * s};
            bMax = { 0.24f * s, 1.72f * s, 0.24f * s};
            return true;
        case PART_LAMP:
            bMin = {-0.22f * s, 0.0f, -0.22f * s};
            bMax = { 0.22f * s, 1.92f * s, 0.22f * s};
            return true;
        case PART_SIGN_CROSS:
        case PART_SIGN_SPEED:
            bMin = {-0.28f * s, 0.0f, -0.24f * s};
            bMax = { 0.28f * s, 1.48f * s, 0.24f * s};
            return true;
        case PART_SIGNAL_BOX:
            bMin = {-0.84f * s, 0.0f, -0.71f * s};
            bMax = { 1.00f * s, 2.20f * s, 0.71f * s};
            return true;
        case PART_CHURCH:
            bMin = {-0.72f * s, 0.0f, -1.38f * s};
            bMax = { 0.72f * s, 3.66f * s, 1.32f * s};
            return true;
        case PART_VILLA:
            bMin = {-1.04f * s, 0.0f, -0.76f * s};
            bMax = { 1.04f * s, 2.12f * s, 0.76f * s};
            return true;
        case PART_CATENARY:
            bMin = {-0.18f * s, 0.0f, -0.18f * s};
            bMax = { 0.18f * s, 2.28f * s, 0.96f * s};
            return true;
        case PART_HEDGE:
            bMin = {-0.24f * s, 0.0f, -0.80f * s};
            bMax = { 0.24f * s, 0.48f * s, 0.80f * s};
            return true;
        case PART_FENCE:
            bMin = {-0.08f * s, 0.0f, -0.80f * s};
            bMax = { 0.08f * s, 0.46f * s, 0.80f * s};
            return true;
        case PART_BUS:
            bMin = {-0.32f * s, 0.0f, -0.96f * s};
            bMax = { 0.32f * s, 0.68f * s, 0.96f * s};
            return true;
        case PART_TRUCK:
            bMin = {-0.34f * s, 0.0f, -0.84f * s};
            bMax = { 0.34f * s, 0.86f * s, 0.84f * s};
            return true;
        case PART_KIOSK:
            bMin = {-0.62f * s, 0.0f, -0.58f * s};
            bMax = { 0.62f * s, 1.38f * s, 0.58f * s};
            return true;
        case PART_BARN:
            bMin = {-1.18f * s, 0.0f, -0.92f * s};
            bMax = { 1.48f * s, 2.38f * s, 0.92f * s};
            return true;
        case PART_ROWHOUSE:
            bMin = {-1.56f * s, 0.0f, -0.84f * s};
            bMax = { 1.56f * s, 2.28f * s, 0.84f * s};
            return true;
        case PART_TREE_AUTUMN:
            bMin = {-0.84f * s, 0.0f, -0.84f * s};
            bMax = { 0.84f * s, 2.05f * s, 0.84f * s};
            return true;
        case PART_CARGO_SHIP:
            bMin = {-0.68f * s, 0.0f, -1.68f * s};
            bMax = { 0.68f * s, 1.24f * s, 1.68f * s};
            return true;
        case PART_WOOD_ANIMALS:
            bMin = {-0.96f * s, 0.0f, -0.58f * s};
            bMax = { 0.96f * s, 1.32f * s, 0.58f * s};
            return true;
        default:
            return false;
    }
}

void GameEngine::init(i32 w, i32 h) {
    memset(this, 0, sizeof(*this));
    state = STATE_SYSTEM_SELECT;
    system = SYSTEM_MARKLIN;
    tool = TOOL_PLACE;
    selectedPartId = PART_STRAIGHT;
    previewRotY = 0.0f;
    snapPortIdx = 0;
    hoveredLocoId = -1;
    activeLocoId = -1;
    deleteHoverKind = -1;
    deleteHoverId = -1;
    nextSceneryId = 1;

    renderer.init(w, h);
    room.init();
    partMeshes.init();
    partMeshes.ensureBuilt(SYSTEM_MARKLIN);
    track.init();
    trains.init();
    camera.init(w, h);
    scenery.init();
    undoStack.init();
    flexMeshes.init();
    connectStartTrackId = -1;
    connectStartPortIdx = -1;
    memset(&connectHoverPort, 0, sizeof(connectHoverPort));
    connectHoverPort.trackId = -1;
    connectHoverPort.portIdx = -1;
    flexPreviewValid = false;
    flexPreviewPos = {0, 0, 0};
    flexPreviewTargetTrackId = -1;
    flexPreviewTargetPortIdx = -1;
    flexPreviewBase = {0, 0, {{0,0,0},{0,0,0}}};
    flexPreviewExtra = {0, 0, {{0,0,0},{0,0,0}}};
    catalogJson.init();
    hudJson.init();

    loadDemoLayout();
    buildCatalogJson();
    buildHudJson();
    renderer.markLightingDirty();
}

void GameEngine::clearFlexMeshes() {
    for (usize i = 0; i < flexMeshes.size(); ++i) {
        if (flexMeshes[i].base.handle) gl_destroy_mesh(flexMeshes[i].base.handle);
        if (flexMeshes[i].extra.handle) gl_destroy_mesh(flexMeshes[i].extra.handle);
    }
    flexMeshes.clear();
}

void GameEngine::destroyFlexMeshForTrack(i32 trackId) {
    for (usize i = 0; i < flexMeshes.size(); ++i) {
        if (flexMeshes[i].trackId == trackId) {
            if (flexMeshes[i].base.handle) gl_destroy_mesh(flexMeshes[i].base.handle);
            if (flexMeshes[i].extra.handle) gl_destroy_mesh(flexMeshes[i].extra.handle);
            flexMeshes.eraseAt(i);
            return;
        }
    }
}

void GameEngine::rebuildAllFlexMeshes() {
    clearFlexMeshes();
    bool marklin = (system == SYSTEM_MARKLIN);
    for (usize i = 0; i < track.pieces.size(); ++i) {
        const TrackPiece& tp = track.pieces[i];
        if (tp.partId != PART_FLEX) continue;
        FlexMeshRecord rec;
        rec.trackId = tp.id;
        buildFlexTrackMesh(rec.base, rec.extra, marklin, tp);
        flexMeshes.push(rec);
    }
}

void GameEngine::destroyFlexPreview() {
    if (flexPreviewBase.handle) { gl_destroy_mesh(flexPreviewBase.handle); flexPreviewBase.handle = 0; flexPreviewBase.indexCount = 0; }
    if (flexPreviewExtra.handle) { gl_destroy_mesh(flexPreviewExtra.handle); flexPreviewExtra.handle = 0; flexPreviewExtra.indexCount = 0; }
    flexPreviewValid = false;
    flexPreviewTargetTrackId = -1;
    flexPreviewTargetPortIdx = -1;
}

void GameEngine::resize(i32 w, i32 h) {
    renderer.resize(w, h);
    camera.resize(w, h);
}

void GameEngine::selectSystem(TrainSystem sys) {
    system = (sys == SYSTEM_BRIO) ? SYSTEM_BRIO : SYSTEM_MARKLIN;
    partMeshes.ensureBuilt(system);
    rebuildAllFlexMeshes();
    destroyFlexPreview();
    if (state == STATE_SYSTEM_SELECT) {
        state = STATE_BUILD;
    }
    buildCatalogJson();
    renderer.markLightingDirty();
    js_play_sfx(SFX_UI_CLICK, 0.5f, 1.0f);
}

void GameEngine::clearLayout() {
    clearFlexMeshes();
    destroyFlexPreview();
    connectStartTrackId = -1;
    track.clear();
    trains.clear();
    scenery.clear();
    undoStack.clear();
    activeLocoId = -1;
    hoveredLocoId = -1;
    renderer.markLightingDirty();
    js_play_sfx(SFX_DELETE, 0.45f, 0.9f);
}

void GameEngine::loadDemoLayout() {
    clearFlexMeshes();
    destroyFlexPreview();
    connectStartTrackId = -1;
    track.clear();
    trains.clear();
    scenery.clear();
    undoStack.clear();
    activeLocoId = -1;
    hoveredLocoId = -1;
    nextSceneryId = 1;

    // Closed 8-corner loop built by exact port-to-port snapping (scaled by PART_SCALE = 0.28f)
    // Integrated PART_STATION replaces two straight tracks on the front stretch!
    i32 t0 = track.addPiece(PART_SWITCH_LEFT, {-4.24f * PART_SCALE, 0, 4.95f * PART_SCALE}, HALF_PI, 1);
    i32 st = addTrackFromPort(track, t0, 2, PART_STATION, 0);
    i32 t3 = addTrackFromPort(track, st, 1, PART_LEVEL_CROSSING);
    i32 c0 = addTrackFromPort(track, t3, 1, PART_SWITCH_LEFT, 0, 0);
    i32 c1 = addTrackFromPort(track, c0, 1, PART_CURVE_45);
    i32 r0 = addTrackFromPort(track, c1, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 c2 = addTrackFromPort(track, r0, 1, PART_CURVE_45);
    i32 c3 = addTrackFromPort(track, c2, 1, PART_CURVE_45);
    i32 b0 = addTrackFromPort(track, c3, 1, PART_TUNNEL);
    i32 b1 = addTrackFromPort(track, b0, 1, PART_STRAIGHT);
    i32 b2 = addTrackFromPort(track, b1, 1, PART_STRAIGHT);
    i32 c4 = addTrackFromPort(track, b2, 1, PART_CURVE_45);
    i32 c5 = addTrackFromPort(track, c4, 1, PART_CURVE_45);
    // Replace left straight under Ånglok BR 89 with PART_SWITCH_RIGHT so you can also branch right/outward!
    i32 lMatch = addTrackFromPort(track, c5, 1, PART_SWITCH_RIGHT, 0, 0);
    i32 c6 = addTrackFromPort(track, lMatch, 1, PART_CURVE_45);
    i32 c7 = addTrackFromPort(track, c6, 1, PART_CURVE_45);
    (void)c7;

    // Inner branch from front-left SWITCH_LEFT (port 1) -> Y-SWITCH -> two scenic spurs (sp2 shortened clear of crossing)
    i32 sp0 = addTrackFromPort(track, t0, 1, PART_SWITCH_Y, 0, 0);
    i32 sp1 = addTrackFromPort(track, sp0, 1, PART_STRAIGHT);
    addTrackFromPort(track, sp1, 1, PART_BUMPER);
    i32 sp2 = addTrackFromPort(track, sp0, 2, PART_STRAIGHT_SHORT);
    addTrackFromPort(track, sp2, 1, PART_BUMPER);

    // Outer depot spur from right-side SWITCH_RIGHT (port 2): drive-through Lokstall connects flush onto end!
    i32 dp0 = addTrackFromPort(track, r0, 2, PART_STRAIGHT);
    addTrackFromPort(track, dp0, 1, PART_DEPOT, 0);

    track.reconnectAll();

    // Start with only the grey steam locomotive parked right at the station house
    trains.addLoco(system, track, PART_LOCO_1, st, 0, L_BASE * 1.0f, 1);

    // Volvo 740 waiting neatly in the right-hand lane south of the level crossing (no standalone Kryssmärke!)
    if (TrackPiece* t3Piece = track.findById(t3)) {
        addScenery(scenery, nextSceneryId, PART_CAR,
                   t3Piece->pos + Vec3(L_BASE * 0.5f + 0.34f * PART_SCALE, 0.0f, 2.08f * PART_SCALE), PI);
    }

    // Scaled Swedish diorama scenery — all relative to PART_SCALE!
    addScenery(scenery, nextSceneryId, PART_LAMP, {-1.95f * PART_SCALE, 0, 5.55f * PART_SCALE}, 0.0f);
    addScenery(scenery, nextSceneryId, PART_LAMP, {1.95f * PART_SCALE, 0, 5.55f * PART_SCALE}, 0.0f);
    addScenery(scenery, nextSceneryId, PART_SIGNAL, {-4.9f * PART_SCALE, 0, 4.15f * PART_SCALE}, -HALF_PI);
    addScenery(scenery, nextSceneryId, PART_SIGNAL, {4.9f * PART_SCALE, 0, -4.15f * PART_SCALE}, HALF_PI);
    addScenery(scenery, nextSceneryId, PART_SIGN_SPEED, {-2.1f * PART_SCALE, 0, -4.15f * PART_SCALE}, PI);
    addScenery(scenery, nextSceneryId, PART_CRANE, {0.8f * PART_SCALE, 0, 0.35f * PART_SCALE}, 0.9f);
    // Black-roofed cottage (PART_STUGA) & neighboring oak tree in open left-center courtyard
    addScenery(scenery, nextSceneryId, PART_STUGA, {-3.89f * PART_SCALE, 0, -0.44f * PART_SCALE}, 0.25f);
    addScenery(scenery, nextSceneryId, PART_TREE_OAK, {-5.22f * PART_SCALE, 0, 1.22f * PART_SCALE}, 1.5f);

    // Trees & rock placed clear of the tunnel mouth, right turnout, and straight switch exit from platform
    addScenery(scenery, nextSceneryId, PART_TREE_PINE, {2.33f * PART_SCALE, 0, -1.00f * PART_SCALE}, 0.2f);
    addScenery(scenery, nextSceneryId, PART_TREE_PINE, {4.11f * PART_SCALE, 0, -1.11f * PART_SCALE}, 1.1f);
    addScenery(scenery, nextSceneryId, PART_TREE_PINE, {-3.4f * PART_SCALE, 0, -2.6f * PART_SCALE}, 0.6f);
    addScenery(scenery, nextSceneryId, PART_TREE_PINE, {-11.5f * PART_SCALE, 0, 5.5f * PART_SCALE}, 2.0f);
    addScenery(scenery, nextSceneryId, PART_TREE_PINE, {-8.2f * PART_SCALE, 0, -3.5f * PART_SCALE}, 0.4f);
    addScenery(scenery, nextSceneryId, PART_TREE_OAK, {5.6f * PART_SCALE, 0, 7.8f * PART_SCALE}, 0.9f);
    addScenery(scenery, nextSceneryId, PART_ROCK, {-4.4f * PART_SCALE, 0, -1.8f * PART_SCALE}, 1.9f);
    addScenery(scenery, nextSceneryId, PART_LAMP, {1.2f * PART_SCALE, 0, -4.15f * PART_SCALE}, 0.0f);
    addScenery(scenery, nextSceneryId, PART_LAMP, {-6.2f * PART_SCALE, 0, 0.2f * PART_SCALE}, 0.0f);
    renderer.markLightingDirty();
}

void GameEngine::undo() {
    if (undoStack.empty()) return;
    UndoEntry u = undoStack.pop();
    if (u.kind == 0) {
        trains.removeOnTrack(u.id);
        destroyFlexMeshForTrack(u.id);
        track.removePiece(u.id);
    } else if (u.kind == 1) {
        for (usize i = 0; i < scenery.size(); ++i) {
            if (scenery[i].id == u.id) { scenery.eraseAt(i); break; }
        }
    } else if (u.kind == 2) {
        trains.removeStock(u.id);
    }
    renderer.markLightingDirty();
    js_play_sfx(SFX_DELETE, 0.4f, 1.05f);
}

i32 GameEngine::enterDriveMode() {
    i32 locoCount = 0;
    for (usize i = 0; i < trains.stock.size(); ++i) {
        if (trains.stock[i].isLoco) ++locoCount;
    }
    if (locoCount == 0) return 0;
    state = STATE_SELECT_LOCO;
    hoveredLocoId = -1;
    js_play_sfx(SFX_UI_CLICK, 0.55f, 1.15f);
    return locoCount;
}

void GameEngine::exitDriveMode() {
    if (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP) {
        state = STATE_TRANSITION_TO_BUILD;
        camera.startTransitionToBuild(0.55f);
    } else if (state == STATE_SELECT_LOCO) {
        state = STATE_BUILD;
    }
    hoveredLocoId = -1;
    js_play_sfx(SFX_UI_CLICK, 0.45f, 0.9f);
}

void GameEngine::switchLocoMode() {
    if (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP) {
        camera.startTransitionToBuild(0.55f);
        state = STATE_SELECT_LOCO;
    }
}

static void getLocoCameraVectors(TrainSystem sys, const RollingStock& loco, Vec3& eyeOut, Vec3& lookOut) {
    const PartDef* def = get_part_def(sys, loco.partId);
    Mat4 m = Mat4::translate(loco.worldPos) * Mat4::rotateY(loco.worldYaw);
    Vec3 localEye = def ? def->fpCamLocalPos : Vec3(0, 0.72f, 0.15f);
    Vec3 localLook = def ? def->fpLookOffset : Vec3(0, 0.54f, 2.8f);
    eyeOut = m.transformPoint(localEye);
    lookOut = m.transformPoint(localLook);
}

void GameEngine::updateHover() {
    Ray ray = camera.screenToRay(mouseNormX, mouseNormY);
    hoveredLocoId = -1;
    deleteHoverKind = -1;
    deleteHoverId = -1;
    previewValid = false;

    if (state == STATE_SELECT_LOCO) {
        f32 bestT = 1e20f;
        for (usize i = 0; i < trains.stock.size(); ++i) {
            const RollingStock& rs = trains.stock[i];
            if (!rs.isLoco) continue;
            f32 t;
            if (rayIntersectsSphere(ray, rs.worldPos + Vec3(0, 0.54f * PART_SCALE, 0), 1.05f * PART_SCALE, t)) {
                if (t < bestT) { bestT = t; hoveredLocoId = rs.id; }
            }
        }
        return;
    }

    if (state != STATE_BUILD) return;

    Vec3 hit;
    bool hitFloor = rayIntersectsPlaneY(ray, 0.0f, hit);
    if (!hitFloor) return;

    if (tool == TOOL_DELETE) {
        f32 bestT = 1e20f;
        for (usize i = 0; i < trains.stock.size(); ++i) {
            f32 t;
            if (rayIntersectsSphere(ray, trains.stock[i].worldPos + Vec3(0, 0.49f * PART_SCALE, 0), 0.94f * PART_SCALE, t) && t < bestT) {
                bestT = t; deleteHoverKind = 2; deleteHoverId = trains.stock[i].id;
            }
        }
        for (usize i = 0; i < scenery.size(); ++i) {
            i32 sp = scenery[i].partId;
            bool isShort = (sp == PART_PEOPLE || sp == PART_HEDGE || sp == PART_FENCE ||
                            sp == PART_CAR || sp == PART_ROCK ||
                            sp == PART_ROAD_STRAIGHT || sp == PART_ROAD_CURVE);
            f32 cy = isShort ? (0.26f * PART_SCALE) : (0.66f * PART_SCALE);
            f32 rad = isShort ? (0.68f * PART_SCALE) : (1.02f * PART_SCALE);
            f32 t;
            if (rayIntersectsSphere(ray, scenery[i].pos + Vec3(0, cy, 0), rad, t) && t < bestT) {
                bestT = t; deleteHoverKind = 1; deleteHoverId = scenery[i].id;
            }
        }
        if (deleteHoverKind == -1) {
            ClosestTrackHit th = track.findClosestOnTrack(hit, 1.08f * PART_SCALE);
            if (th.found) {
                deleteHoverKind = 0;
                deleteHoverId = th.trackId;
            }
        }
        return;
    }

    if (tool == TOOL_CONNECT) {
        // Validate start port still exists and is open
        if (connectStartTrackId != -1) {
            const TrackPiece* stp = track.findById(connectStartTrackId);
            if (!stp || connectStartPortIdx < 0 || connectStartPortIdx >= stp->numPorts ||
                stp->ports[connectStartPortIdx].connectedTrackId != -1) {
                connectStartTrackId = -1;
                connectStartPortIdx = -1;
                destroyFlexPreview();
            }
        }
        connectHoverPort = track.findOpenPortRay(ray, SNAP_RADIUS * 1.8f, connectStartTrackId, connectStartPortIdx);
        if (connectStartTrackId != -1 && connectHoverPort.found) {
            if (connectHoverPort.trackId != flexPreviewTargetTrackId ||
                connectHoverPort.portIdx != flexPreviewTargetPortIdx ||
                !flexPreviewValid) {
                destroyFlexPreview();
                const TrackPiece* stp = track.findById(connectStartTrackId);
                if (stp) {
                    TrackPiece temp;
                    if (TrackGraph::buildFlexTemplate(
                            stp->ports[connectStartPortIdx].worldPos, stp->ports[connectStartPortIdx].worldDir,
                            connectHoverPort.worldPos, connectHoverPort.worldDir, temp)) {
                        buildFlexTrackMesh(flexPreviewBase, flexPreviewExtra, system == SYSTEM_MARKLIN, temp);
                        flexPreviewPos = temp.pos;
                        flexPreviewTargetTrackId = connectHoverPort.trackId;
                        flexPreviewTargetPortIdx = connectHoverPort.portIdx;
                        flexPreviewValid = true;
                    }
                }
            }
        } else if (flexPreviewValid) {
            destroyFlexPreview();
        }
        return;
    }

    const PartDef* def = get_part_def(system, selectedPartId);
    if (!def) return;

    bool inBounds = (hit.x > -10.2f && hit.x < 10.2f && hit.z > -8.2f && hit.z < 8.2f);
    lastSnap.snapped = false;

    if (def->kind == KIND_TRACK) {
        lastSnap = track.computeSnapRay(selectedPartId, ray, previewRotY, snapPortIdx);
        previewPos = lastSnap.pos;
        previewYaw = lastSnap.rotY;
        previewValid = (previewPos.x > -10.4f && previewPos.x < 10.4f && previewPos.z > -8.4f && previewPos.z < 8.4f);
    } else if (def->kind == KIND_LOCO || def->kind == KIND_WAGON) {
        lastTrackHit = track.findClosestOnTrack(hit, 2.6f * PART_SCALE);
        previewValid = lastTrackHit.found;
        if (lastTrackHit.found) {
            previewPos = lastTrackHit.pos;
            Vec3 fwd = flipLocoDir ? -lastTrackHit.tangent : lastTrackHit.tangent;
            previewYaw = m_atan2f(fwd.x, fwd.z);
            lastSnap.snapped = true;

            // Snap cleanly behind nearest existing train car along the track when close!
            f32 bestStockDist = 2.4f * PART_SCALE;
            const RollingStock* nearRs = nullptr;
            for (usize i = 0; i < trains.stock.size(); ++i) {
                f32 d = v3_distXZ(hit, trains.stock[i].worldPos);
                if (d < bestStockDist) {
                    bestStockDist = d;
                    nearRs = &trains.stock[i];
                }
            }
            if (nearRs) {
                Vec3 wantPos = nearRs->worldPos - nearRs->worldFwd * WAGON_SPACING;
                ClosestTrackHit tailHit = track.findClosestOnTrack(wantPos, 1.8f * PART_SCALE);
                if (tailHit.found) {
                    lastTrackHit = tailHit;
                    previewPos = tailHit.pos;
                    Vec3 tfwd = nearRs->worldFwd;
                    previewYaw = m_atan2f(tfwd.x, tfwd.z);
                }
            }
        } else {
            previewPos = hit;
            previewYaw = previewRotY;
        }
    } else if (selectedPartId == PART_CRANE || selectedPartId == PART_CATENARY ||
               selectedPartId == PART_SIGNAL || selectedPartId == PART_LAMP ||
               selectedPartId == PART_SIGN_CROSS || selectedPartId == PART_SIGN_SPEED) {
        // Trackside crane, catenary masts, signals, lamps & signs snap cleanly beside the nearest track!
        ClosestTrackHit th = track.findClosestOnTrack(hit, 2.4f * PART_SCALE);
        if (th.found) {
            f32 latOff = (selectedPartId == PART_CRANE) ? (1.34f * PART_SCALE)
                       : (selectedPartId == PART_CATENARY) ? (0.72f * PART_SCALE)
                       : (0.80f * PART_SCALE);
            Vec3 right = th.tangent.cross({0, 1, 0}).normalized();
            f32 sideSign = ((hit - th.pos).dot(right) >= 0.0f) ? 1.0f : -1.0f;
            previewPos = th.pos + right * (latOff * sideSign);
            previewPos.y = 0.0f;
            // Face toward the track!
            Vec3 toTrack = right * (-sideSign);
            previewYaw = m_atan2f(toTrack.x, toTrack.z);
            lastSnap.snapped = true;
            previewValid = (previewPos.x > -10.2f && previewPos.x < 10.2f && previewPos.z > -8.2f && previewPos.z < 8.2f);
        } else {
            previewPos = hit;
            previewYaw = previewRotY;
            previewValid = inBounds;
        }
    } else if (canPlaceOnSurface(selectedPartId)) {
        f32 bestT = (0.0f - ray.origin.y) / ray.dir.y;
        Vec3 bestHit = hit;
        bool onSurface = false;
        const bool isMarklin = (system == SYSTEM_MARKLIN);
        SupportRect tRects[8];
        for (usize i = 0; i < track.pieces.size(); ++i) {
            const TrackPiece& tp = track.pieces[i];
            int n = getTrackSupportRects(tp.partId, isMarklin, tRects);
            if (n > 0 && intersectRaySupportRects(ray, tp.pos, tp.rotY, tRects, n, bestT, bestHit)) {
                onSurface = true;
            }
        }
        SupportRect sRects[4];
        for (usize i = 0; i < scenery.size(); ++i) {
            const SceneryInstance& sc = scenery[i];
            int n = getScenerySupportRects(sc.partId, sRects);
            if (n > 0 && intersectRaySupportRects(ray, sc.pos, sc.rotY, sRects, n, bestT, bestHit)) {
                onSurface = true;
            }
        }
        previewPos = bestHit;
        previewYaw = previewRotY;
        lastSnap.snapped = onSurface;
        previewValid = (previewPos.x > -10.2f && previewPos.x < 10.2f && previewPos.z > -8.2f && previewPos.z < 8.2f);
    } else {
        previewPos = hit;
        previewYaw = previewRotY;
        previewValid = inBounds;
    }
}

void GameEngine::handleLeftClick() {
    updateHover();

    if (state == STATE_SELECT_LOCO) {
        if (hoveredLocoId != -1) {
            activeLocoId = hoveredLocoId;
            state = STATE_TRANSITION_TO_FP;
            camera.startTransitionToFP(1.05f);
            js_play_sfx(SFX_SELECT_LOCO, 0.7f, 1.0f);
        }
        return;
    }

    if (state != STATE_BUILD) return;

    if (tool == TOOL_DELETE) {
        if (deleteHoverKind == 0) {
            trains.removeOnTrack(deleteHoverId);
            destroyFlexMeshForTrack(deleteHoverId);
            track.removePiece(deleteHoverId);
            renderer.markLightingDirty();
            js_play_sfx(SFX_DELETE, 0.55f, 1.0f);
        } else if (deleteHoverKind == 1) {
            for (usize i = 0; i < scenery.size(); ++i) {
                if (scenery[i].id == deleteHoverId) { scenery.eraseAt(i); break; }
            }
            renderer.markLightingDirty();
            js_play_sfx(SFX_DELETE, 0.55f, 1.0f);
        } else if (deleteHoverKind == 2) {
            trains.removeStock(deleteHoverId);
            renderer.markLightingDirty();
            js_play_sfx(SFX_DELETE, 0.55f, 1.0f);
        }
        return;
    }

    if (tool == TOOL_CONNECT) {
        if (connectStartTrackId == -1) {
            if (connectHoverPort.found) {
                connectStartTrackId = connectHoverPort.trackId;
                connectStartPortIdx = connectHoverPort.portIdx;
                js_play_sfx(SFX_UI_CLICK, 0.5f, 1.15f);
            }
        } else if (connectHoverPort.found) {
            i32 tid = track.addFlexPiece(connectStartTrackId, connectStartPortIdx,
                                         connectHoverPort.trackId, connectHoverPort.portIdx);
            if (tid != -1) {
                const TrackPiece* tp = track.findById(tid);
                if (tp) {
                    FlexMeshRecord rec;
                    rec.trackId = tid;
                    buildFlexTrackMesh(rec.base, rec.extra, system == SYSTEM_MARKLIN, *tp);
                    flexMeshes.push(rec);
                }
                undoStack.push({0, tid});
                connectStartTrackId = -1;
                connectStartPortIdx = -1;
                destroyFlexPreview();
                renderer.markLightingDirty();
                js_play_sfx(SFX_SNAP, 0.7f, 1.0f);
            }
        }
        return;
    }

    if (!previewValid) return;
    const PartDef* def = get_part_def(system, selectedPartId);
    if (!def) return;

    if (def->kind == KIND_TRACK) {
        i32 tid = track.addPiece(selectedPartId, previewPos, previewYaw, 0);
        undoStack.push({0, tid});
        js_play_sfx(lastSnap.snapped ? SFX_SNAP : (system == SYSTEM_BRIO ? SFX_PLACE_WOOD : SFX_PLACE_METAL), 0.65f, 1.0f);
    } else if (def->kind == KIND_LOCO) {
        i32 lid = trains.addLoco(system, track, selectedPartId, lastTrackHit.trackId, lastTrackHit.pathIdx, lastTrackHit.s, flipLocoDir ? -1 : 1);
        undoStack.push({2, lid});
        js_play_sfx(SFX_PLACE_METAL, 0.6f, 1.05f);
    } else if (def->kind == KIND_WAGON) {
        i32 wid = trains.addWagon(system, track, selectedPartId, lastTrackHit.trackId, lastTrackHit.pathIdx, lastTrackHit.s, flipLocoDir ? -1 : 1);
        undoStack.push({2, wid});
        js_play_sfx(SFX_SNAP, 0.55f, 1.2f);
    } else {
        i32 sid = addScenery(scenery, nextSceneryId, selectedPartId, previewPos, previewYaw);
        undoStack.push({1, sid});
        js_play_sfx(system == SYSTEM_BRIO ? SFX_PLACE_WOOD : SFX_PLACE_METAL, 0.5f, 0.95f);
    }
    renderer.markLightingDirty();
}

void GameEngine::handleKey(i32 code, bool down) {
    if (code >= 0 && code < 16) keys[code] = down;

    if (!down) return;

    if (code == KEY_ESC) {
        if (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP || state == STATE_SELECT_LOCO) {
            exitDriveMode();
        } else if (tool == TOOL_CONNECT) {
            if (connectStartTrackId != -1) {
                connectStartTrackId = -1;
                connectStartPortIdx = -1;
                destroyFlexPreview();
            } else {
                tool = TOOL_PLACE;
            }
        } else if (tool == TOOL_DELETE) {
            tool = TOOL_PLACE;
        }
        return;
    }

    if (code == KEY_C && state == STATE_BUILD) {
        tool = (tool == TOOL_CONNECT) ? TOOL_PLACE : TOOL_CONNECT;
        connectStartTrackId = -1;
        connectStartPortIdx = -1;
        destroyFlexPreview();
        js_play_sfx(SFX_UI_CLICK, 0.45f, 1.05f);
        return;
    }

    // ArrowLeft / ArrowRight: rotate held part (or cycle snap port / flip loco) in BUILD mode!
    if ((code == KEY_LEFT || code == KEY_RIGHT) && state == STATE_BUILD) {
        i32 dir = (code == KEY_LEFT) ? 1 : -1;
        const PartDef* def = get_part_def(system, selectedPartId);
        if (def && def->kind == KIND_TRACK) {
            if (lastSnap.snapped) {
                snapPortIdx = (snapPortIdx + (dir > 0 ? 3 : 1)) % 4;
            }
            previewRotY = m_wrapAngle(previewRotY + (f32)dir * (PI * 0.25f));
        } else if (def && (def->kind == KIND_LOCO || def->kind == KIND_WAGON)) {
            flipLocoDir = !flipLocoDir;
            previewRotY = m_wrapAngle(previewRotY + PI);
        } else {
            previewRotY = m_wrapAngle(previewRotY + (f32)dir * (PI * 0.125f));
        }
        js_play_sfx(SFX_UI_CLICK, 0.35f, dir > 0 ? 1.08f : 0.95f);
        return;
    }

    if (code == KEY_F && state == STATE_BUILD) {
        const PartDef* def = get_part_def(system, selectedPartId);
        if (def && def->kind == KIND_TRACK) {
            snapPortIdx = (snapPortIdx + 1) % 4;
        }
        flipLocoDir = !flipLocoDir;
        previewRotY = m_wrapAngle(previewRotY + PI);
        js_play_sfx(SFX_UI_CLICK, 0.35f, 0.95f);
        return;
    }

    if (code == KEY_DEL && state == STATE_BUILD) {
        tool = (tool == TOOL_DELETE) ? TOOL_PLACE : TOOL_DELETE;
        return;
    }

    // Junction switching with ArrowLeft / ArrowRight during 3rd-person driving!
    if ((code == KEY_LEFT || code == KEY_RIGHT) && (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP)) {
        RollingStock* loco = trains.findById(activeLocoId);
        if (loco) {
            const PartDef* def = get_part_def(system, loco->partId);
            i32 delta = (code == KEY_LEFT) ? -1 : 1;
            i32 newBranch = 0;
            bool ok = track.trySwitchJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, def ? def->locoHalfLen : (0.68f * PART_SCALE), delta, newBranch);
            if (ok) {
                js_play_sfx(SFX_SWITCH_CLICK, 0.7f, (newBranch == 0) ? 0.94f : 1.08f);
            } else {
                // Locked or already at edge branch
                js_play_sfx(SFX_SWITCH_LOCK, 0.35f, 0.85f);
            }
        }
        return;
    }

    // Train horn / whistle on Spacebar!
    if (code == KEY_SPACE && state == STATE_DRIVE_FP && hornCooldown <= 0.0f) {
        hornCooldown = 0.75f;
        RollingStock* loco = trains.findById(activeLocoId);
        if (loco) {
            const PartDef* def = get_part_def(system, loco->partId);
            SfxId sfx = (system == SYSTEM_BRIO) ? SFX_HORN_BRIO : (def && def->emitsSteam ? SFX_HORN_STEAM : SFX_HORN_ELECTRIC);
            js_play_sfx(sfx, 0.75f, 1.0f);
            if (def && def->emitsSteam) {
                Vec3 right = loco->worldFwd.cross({0, 1, 0}).normalized();
                for (int i = 0; i < 4; ++i) {
                    Vec3 stack = loco->worldPos + loco->worldFwd * (0.42f * PART_SCALE) + Vec3(0, 0.98f * PART_SCALE, 0);
                    renderer.spawnSteam(stack, right * ((0.94f + 0.18f * (f32)i) * PART_SCALE) + Vec3(0, 0.80f * PART_SCALE, 0), 0.12f * PART_SCALE, 0.78f, 0.38f);
                }
            }
        }
    }
}

static void submitDepotDoors(Renderer& renderer, const PartMeshEntry& pm, const Mat4& m,
                             f32 open0, f32 open1, i32 fx, f32 alpha, bool castSh, bool transparent) {
    if (!pm.doorLeafL.handle || !pm.doorLeafR.handle) return;
    const f32 hx = 0.58f * PART_SCALE;
    const f32 z0 = 0.16f * PART_SCALE;
    const f32 z1 = (RAW_L_BASE * 2.0f - 0.16f) * PART_SCALE;
    f32 ang0 = m_smoothstep(m_clamp(open0, 0.0f, 1.0f)) * 1.95f;
    f32 ang1 = m_smoothstep(m_clamp(open1, 0.0f, 1.0f)) * 1.95f;
    // Mat4::rotateY(+a) maps (+1,0,0) -> (cos a, 0, -sin a) outward toward -Z (End 0)
    // End 0 (z = 0.16): swing outward toward -Z
    renderer.submit(pm.doorLeafL, TEX_WHITE, m * Mat4::translate({-hx, 0.0f, z0}) * Mat4::rotateY( ang0), fx, 0, 0, alpha, castSh, transparent);
    renderer.submit(pm.doorLeafR, TEX_WHITE, m * Mat4::translate({ hx, 0.0f, z0}) * Mat4::rotateY(-ang0), fx, 0, 0, alpha, castSh, transparent);
    // End 1 (z = len - 0.16): swing outward toward +Z
    renderer.submit(pm.doorLeafL, TEX_WHITE, m * Mat4::translate({-hx, 0.0f, z1}) * Mat4::rotateY(-ang1), fx, 0, 0, alpha, castSh, transparent);
    renderer.submit(pm.doorLeafR, TEX_WHITE, m * Mat4::translate({ hx, 0.0f, z1}) * Mat4::rotateY( ang1), fx, 0, 0, alpha, castSh, transparent);
}

void GameEngine::frame(f32 dt) {
    dt = m_clamp(dt, 0.001f, 0.05f);
    time += dt;
    if (hornCooldown > 0.0f) hornCooldown -= dt;

    // 0. Keep all moving trains running across build mode, transitions, loco select, and driving!
    bool dyn = false;
    if (state != STATE_SYSTEM_SELECT) {
        bool driving = (state == STATE_DRIVE_FP);
        trains.update(system, track, dt, driving ? activeLocoId : -1,
                      driving && keys[KEY_UP], driving && keys[KEY_DOWN]);
        for (usize k = 0; k < trains.stock.size(); ++k) {
            if (m_fabsf(trains.stock[k].speed) > 0.001f) { dyn = true; break; }
        }
    }

    // 0b. Animate automatic double doors on both ends of every PART_DEPOT when any loco or wagon approaches
    for (usize i = 0; i < track.pieces.size(); ++i) {
        TrackPiece& tp = track.pieces[i];
        if (tp.partId != PART_DEPOT) continue;
        Mat4 invM = Mat4::rotateY(-tp.rotY) * Mat4::translate(-tp.pos);
        const f32 len = L_BASE * 2.0f;
        const f32 marginZ = 2.8f * PART_SCALE;
        const f32 halfW = 1.4f * PART_SCALE;
        bool want0 = false, want1 = false;
        for (usize k = 0; k < trains.stock.size(); ++k) {
            const RollingStock& rs = trains.stock[k];
            const PartDef* rdef = get_part_def(system, rs.partId);
            f32 hl = (rdef && rdef->locoHalfLen > 0.01f) ? rdef->locoHalfLen : (0.60f * PART_SCALE);
            const Vec3 pts[3] = {
                rs.worldPos,
                rs.worldPos + rs.worldFwd * hl,
                rs.worldPos - rs.worldFwd * hl
            };
            for (int p = 0; p < 3; ++p) {
                Vec3 lp = invM.transformPoint(pts[p]);
                if (m_fabsf(lp.y) < 1.2f * PART_SCALE && m_fabsf(lp.x) < halfW) {
                    if (lp.z >= -marginZ && lp.z <= len * 0.72f) want0 = true;
                    if (lp.z >= len * 0.28f && lp.z <= len + marginZ) want1 = true;
                }
            }
        }
        f32 old0 = tp.doorOpen0;
        f32 old1 = tp.doorOpen1;
        tp.doorOpen0 = m_clamp(tp.doorOpen0 + (want0 ? (dt * 3.4f) : (-dt * 1.8f)), 0.0f, 1.0f);
        tp.doorOpen1 = m_clamp(tp.doorOpen1 + (want1 ? (dt * 3.4f) : (-dt * 1.8f)), 0.0f, 1.0f);
        if (m_fabsf(tp.doorOpen0 - old0) > 1e-4f || m_fabsf(tp.doorOpen1 - old1) > 1e-4f) {
            dyn = true;
        }
    }
    renderer.sceneDynamic = dyn;

    // 1. Update camera according to state
    if (state == STATE_SYSTEM_SELECT) {
        camera.updateOrbit(dt, true);
    } else if (state == STATE_BUILD || state == STATE_SELECT_LOCO) {
        f32 fwd = (keys[KEY_W] ? 1.0f : 0.0f) - (keys[KEY_S] ? 1.0f : 0.0f);
        f32 rgt = (keys[KEY_D] ? 1.0f : 0.0f) - (keys[KEY_A] ? 1.0f : 0.0f);
        camera.panKeys(fwd, rgt, dt);
        camera.updateOrbit(dt, false);
    } else if (state == STATE_TRANSITION_TO_FP) {
        RollingStock* loco = trains.findById(activeLocoId);
        if (!loco) { state = STATE_BUILD; }
        else {
            Vec3 eye, look;
            getLocoCameraVectors(system, *loco, eye, look);
            if (!camera.updateTransitionToFP(dt, eye, look, 56.0f)) {
                state = STATE_DRIVE_FP;
            }
        }
    } else if (state == STATE_DRIVE_FP) {
        RollingStock* loco = trains.findById(activeLocoId);
        if (!loco) {
            exitDriveMode();
        } else {
            Vec3 eye, look;
            getLocoCameraVectors(system, *loco, eye, look);
            camera.updateFirstPerson(dt, eye, look, loco->speed / MAX_FWD_SPEED);
        }
    } else if (state == STATE_TRANSITION_TO_BUILD) {
        if (!camera.updateTransitionToBuild(dt)) {
            state = STATE_BUILD;
        }
    }

    // 2. Small, translucent steam puffs drifting gently off to the side so smoke never blocks 3rd-person view
    for (usize i = 0; i < trains.stock.size(); ++i) {
        RollingStock& rs = trains.stock[i];
        if (!rs.isLoco) continue;
        const PartDef* def = get_part_def(system, rs.partId);
        if (!def || !def->emitsSteam) continue;
        f32 interval = (m_fabsf(rs.speed) > 0.1f) ? m_clamp(0.20f - m_fabsf(rs.speed) * 0.04f, 0.08f, 0.20f) : 0.45f;
        rs.steamTimer += dt;
        if (rs.steamTimer >= interval) {
            rs.steamTimer = 0.0f;
            Vec3 right = rs.worldFwd.cross({0, 1, 0}).normalized();
            Vec3 stack = rs.worldPos + rs.worldFwd * (0.42f * PART_SCALE) + Vec3(0, 1.02f * PART_SCALE, 0);
            Vec3 vel = right * ((0.80f + 0.18f * m_sinf(time * 2.5f + (f32)i)) * PART_SCALE) + rs.worldFwd * (rs.speed * -0.10f) + Vec3(0, 0.49f * PART_SCALE, 0);
            renderer.spawnSteam(stack, vel, 0.105f * PART_SCALE, 0.72f, 0.30f);
        }
    }

    // 3. Hover raycast
    updateHover();

    // 4. Begin 3D render frame
    renderer.beginFrame();

    // Collect active camera-to-focus sightline targets for see-through occlusion
    Vec3 focusPts[4];
    int focusCount = 0;
    const Vec3 camPos = camera.cam.pos;
    if (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP) {
        const RollingStock* loco = trains.findById(activeLocoId);
        if (loco) {
            focusPts[focusCount++] = loco->worldPos + Vec3(0, 0.48f * PART_SCALE, 0);
            focusPts[focusCount++] = loco->worldPos + loco->worldFwd * (1.35f * PART_SCALE) + Vec3(0, 0.42f * PART_SCALE, 0);
            const PartDef* def = get_part_def(system, loco->partId);
            UpcomingJunction j = track.findUpcomingJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, def ? def->locoHalfLen : (0.68f * PART_SCALE));
            if (j.valid && focusCount < 4) {
                focusPts[focusCount++] = j.worldPos + Vec3(0, 0.25f * PART_SCALE, 0);
            }
            renderer.setCutaway(focusPts[0], 3.2f * PART_SCALE);
        }
    } else if (state == STATE_SELECT_LOCO) {
        if (hoveredLocoId != -1) {
            if (const RollingStock* hl = trains.findById(hoveredLocoId)) {
                focusPts[focusCount++] = hl->worldPos + Vec3(0, 0.48f * PART_SCALE, 0);
            }
        }
        for (usize i = 0; i < trains.stock.size() && focusCount < 4; ++i) {
            if (!trains.stock[i].isLoco || trains.stock[i].id == hoveredLocoId) continue;
            focusPts[focusCount++] = trains.stock[i].worldPos + Vec3(0, 0.48f * PART_SCALE, 0);
        }
        if (focusCount > 0) {
            renderer.setCutaway(focusPts[0], 3.2f * PART_SCALE);
        }
    } else if (state == STATE_BUILD) {
        if (tool == TOOL_PLACE && previewValid) {
            focusPts[focusCount++] = previewPos + Vec3(0, 0.35f * PART_SCALE, 0);
            renderer.setCutaway(focusPts[0], 2.8f * PART_SCALE);
        } else if (tool == TOOL_DELETE && deleteHoverKind != -1) {
            if (deleteHoverKind == 0) {
                if (const TrackPiece* tp = track.findById(deleteHoverId)) {
                    focusPts[focusCount++] = tp->pos + Vec3(0, 0.35f * PART_SCALE, 0);
                }
            } else if (deleteHoverKind == 1) {
                for (usize i = 0; i < scenery.size(); ++i) {
                    if (scenery[i].id == deleteHoverId) {
                        focusPts[focusCount++] = scenery[i].pos + Vec3(0, 0.55f * PART_SCALE, 0);
                        break;
                    }
                }
            } else if (deleteHoverKind == 2) {
                if (const RollingStock* rs = trains.findById(deleteHoverId)) {
                    focusPts[focusCount++] = rs->worldPos + Vec3(0, 0.48f * PART_SCALE, 0);
                }
            }
            if (focusCount > 0) renderer.setCutaway(focusPts[0], 2.8f * PART_SCALE);
        }
    }

    // Update smooth per-object see-through fade for tracks & structures
    for (usize i = 0; i < track.pieces.size(); ++i) {
        TrackPiece& tp = track.pieces[i];
        bool isDelHover = (tool == TOOL_DELETE && deleteHoverKind == 0 && deleteHoverId == tp.id);
        bool blocked = false;
        Vec3 bMin, bMax;
        if (!isDelHover && focusCount > 0 && getTrackOccluderAABB(tp.partId, bMin, bMax)) {
            Mat4 invM = Mat4::rotateY(-tp.rotY) * Mat4::translate(-tp.pos);
            Vec3 lCam = invM.transformPoint(camPos);
            bool isRamp = (tp.partId == PART_RAMP_PIER || tp.partId == PART_RAMP_NO_PIER);
            f32 maxT = (tp.partId == PART_TUNNEL || tp.partId == PART_RED_TUNNEL ||
                        tp.partId == PART_STATION || tp.partId == PART_METRO_STATION ||
                        tp.partId == PART_DEPOT ||
                        tp.partId == PART_BRIDGE || tp.partId == PART_HIGH_BRIDGE) ? 0.99f : 0.95f;
            for (int k = 0; k < focusCount; ++k) {
                if (isRamp && focusPts[k].y >= tp.pos.y + H_ELEV * 0.65f) continue;
                Vec3 lFocus = invM.transformPoint(focusPts[k]);
                if (segmentIntersectsAABB(lCam, lFocus, bMin, bMax, maxT)) {
                    blocked = true;
                    break;
                }
            }
        }
        tp.occludeFade = m_clamp(tp.occludeFade + (blocked ? (dt * 8.5f) : (-dt * 4.5f)), 0.0f, 1.0f);
    }

    // Update smooth per-object see-through fade for scenery items
    for (usize i = 0; i < scenery.size(); ++i) {
        SceneryInstance& sc = scenery[i];
        bool isDelHover = (tool == TOOL_DELETE && deleteHoverKind == 1 && deleteHoverId == sc.id);
        bool blocked = false;
        Vec3 bMin, bMax;
        if (!isDelHover && focusCount > 0 && getSceneryOccluderAABB(sc.partId, bMin, bMax)) {
            Mat4 invM = Mat4::rotateY(-sc.rotY) * Mat4::translate(-sc.pos);
            Vec3 lCam = invM.transformPoint(camPos);
            f32 maxT = 0.96f;
            for (int k = 0; k < focusCount; ++k) {
                Vec3 lFocus = invM.transformPoint(focusPts[k]);
                if (segmentIntersectsAABB(lCam, lFocus, bMin, bMax, maxT)) {
                    blocked = true;
                    break;
                }
            }
        }
        sc.occludeFade = m_clamp(sc.occludeFade + (blocked ? (dt * 8.5f) : (-dt * 4.5f)), 0.0f, 1.0f);
    }

    room.draw(renderer, system == SYSTEM_MARKLIN, time);

    // Draw Tracks + Movable Switch Blades + Integrated Station & Drive-through Depot
    for (usize i = 0; i < track.pieces.size(); ++i) {
        const TrackPiece& tp = track.pieces[i];
        const PartMeshEntry& pm = partMeshes.get(system, tp.partId);
        const PartDef* def = get_part_def(system, tp.partId);
        Mat4 m = Mat4::translate(tp.pos) * Mat4::rotateY(tp.rotY);
        bool isDel = (tool == TOOL_DELETE && deleteHoverKind == 0 && deleteHoverId == tp.id);
        i32 fx = isDel ? 4 : 0;
        bool isOccl = (!isDel && tp.occludeFade > 0.02f);
        bool isRamp = (tp.partId == PART_RAMP_PIER || tp.partId == PART_RAMP_NO_PIER);

        bool isElevated = (isRamp || tp.partId == PART_HIGH_BRIDGE || tp.partId == PART_ELEVATED_CURVE_45);
        bool castExtra = isElevated || (tp.partId == PART_STATION || tp.partId == PART_METRO_STATION ||
                                        tp.partId == PART_DEPOT ||
                                        tp.partId == PART_TUNNEL || tp.partId == PART_RED_TUNNEL ||
                                        tp.partId == PART_BRIDGE || tp.partId == PART_LEVEL_CROSSING ||
                                        tp.partId == PART_BUMPER);

        i32 occlFx = isOccl ? 5 : fx;
        f32 occlAlpha = isOccl ? m_lerp(1.0f, 0.20f, tp.occludeFade) : 1.0f;

        if (tp.partId == PART_FLEX) {
            bool flexElev = (tp.pos.y > 0.05f || (tp.numPorts > 1 && tp.ports[1].worldPos.y > 0.05f));
            TextureId fBaseTex = (system == SYSTEM_MARKLIN) ? TEX_BALLAST : TEX_BEECHWOOD;
            for (usize fi = 0; fi < flexMeshes.size(); ++fi) {
                if (flexMeshes[fi].trackId == tp.id) {
                    const FlexMeshRecord& rec = flexMeshes[fi];
                    if (rec.base.handle) {
                        renderer.submit(rec.base, fBaseTex, m, isOccl ? 5 : fx, 0, 0, occlAlpha, flexElev, isOccl);
                    }
                    if (rec.extra.handle) {
                        renderer.submit(rec.extra, TEX_WHITE, m, occlFx, 0, 0, occlAlpha, flexElev, isOccl);
                    }
                    break;
                }
            }
            continue;
        }

        if (isOccl && isRamp) {
            renderer.submit(pm.base, pm.baseTex, m, 5, 0, 0, occlAlpha, true, true);
        } else {
            renderer.submit(pm.base, pm.baseTex, m, fx, 0, 0, 1, isElevated);
        }
        if (pm.extra.handle) {
            renderer.submit(pm.extra, pm.extraTex, m, occlFx, 0, 0, occlAlpha, castExtra, isOccl);
        }
        if (pm.detail.handle) {
            renderer.submit(pm.detail, pm.detailTex, m, occlFx, 0, 0, occlAlpha, castExtra, isOccl);
        }
        if (pm.roof.handle) {
            renderer.submit(pm.roof, pm.roofTex, m, occlFx, 0, 0, occlAlpha, castExtra, isOccl);
        }
        if (tp.partId == PART_DEPOT) {
            submitDepotDoors(renderer, pm, m, tp.doorOpen0, tp.doorOpen1, occlFx, occlAlpha, true, isOccl);
        }
        if (pm.glowMesh.handle) {
            f32 pulse = (tp.partId == PART_STATION || tp.partId == PART_DEPOT) ? 1.0f : (0.7f + 0.3f * m_sinf(time * 5.0f));
            f32 gAlpha = isOccl ? m_lerp(1.0f, 0.22f, tp.occludeFade) : 1.0f;
            renderer.submit(pm.glowMesh, TEX_WHITE, m, 0, 0, 1.35f * pulse, gAlpha, false, isOccl);
        }
        if (tp.switchKind != SW_NONE) {
            i32 ab = m_clamp(tp.activeBranch, 0, tp.numBranches - 1);
            if (pm.switchBlade[ab].handle) {
                renderer.submit(pm.switchBlade[ab], TEX_WHITE, m, 0, 0, 0.35f, 1, false);
            }
        }
        // Level crossing red point light
        if (tp.partId == PART_LEVEL_CROSSING) {
            Vec3 lp = m.transformPoint({-1.14f * PART_SCALE, 0.98f * PART_SCALE, L_BASE * 0.5f + 0.82f * PART_SCALE});
            f32 blink = (m_sinf(time * 6.5f) > 0.0f) ? 1.0f : 0.15f;
            renderer.addPointLight(lp, {1.0f * blink, 0.18f * blink, 0.12f * blink}, 1.8f);
        } else if (def && def->emitsLight) {
            Vec3 lp = m.transformPoint(def->lightLocalPos);
            renderer.addPointLight(lp, def->lightColor, def->lightRadius);
        }
    }

    // Draw Scenery (cranes, signals, lamps, trees, Volvo 740)
    for (usize i = 0; i < scenery.size(); ++i) {
        const SceneryInstance& sc = scenery[i];
        const PartMeshEntry& pm = partMeshes.get(system, sc.partId);
        const PartDef* def = get_part_def(system, sc.partId);
        Mat4 m = Mat4::translate(sc.pos) * Mat4::rotateY(sc.rotY);
        bool isDel = (tool == TOOL_DELETE && deleteHoverKind == 1 && deleteHoverId == sc.id);
        i32 fx = isDel ? 4 : 0;
        bool isOccl = (!isDel && sc.occludeFade > 0.02f);
        i32 occlFx = isOccl ? 5 : fx;
        f32 occlAlpha = isOccl ? m_lerp(1.0f, 0.20f, sc.occludeFade) : 1.0f;

        renderer.submit(pm.base, pm.baseTex, m, occlFx, 0, 0, occlAlpha, true, isOccl);
        if (pm.extra.handle) {
            renderer.submit(pm.extra, pm.extraTex, m, occlFx, 0, 0, occlAlpha, true, isOccl);
        }
        if (pm.detail.handle) {
            renderer.submit(pm.detail, pm.detailTex, m, occlFx, 0, 0, occlAlpha, true, isOccl);
        }
        if (pm.roof.handle) {
            renderer.submit(pm.roof, pm.roofTex, m, occlFx, 0, 0, occlAlpha, true, isOccl);
        }
        if (pm.glowMesh.handle) {
            f32 gAlpha = isOccl ? m_lerp(1.0f, 0.22f, sc.occludeFade) : 1.0f;
            renderer.submit(pm.glowMesh, TEX_WHITE, m, 0, 0, 1.45f, gAlpha, false, isOccl);
        }
        if (def && def->emitsLight) {
            Vec3 lp = m.transformPoint(def->lightLocalPos);
            renderer.addPointLight(lp, def->lightColor, def->lightRadius);
        }
    }

    // Draw Rolling Stock (locomotives & wagons with 3D pitch on ramps!)
    for (usize i = 0; i < trains.stock.size(); ++i) {
        const RollingStock& rs = trains.stock[i];
        const PartMeshEntry& pm = partMeshes.get(system, rs.partId);
        const PartDef* def = get_part_def(system, rs.partId);
        Mat4 m = Mat4::translate(rs.worldPos) * Mat4::rotateY(rs.worldYaw) * Mat4::rotateX(rs.worldPitch);

        i32 fx = 0;
        f32 hl = 0.0f;
        if (tool == TOOL_DELETE && deleteHoverKind == 2 && deleteHoverId == rs.id) {
            fx = 4;
        } else if (state == STATE_SELECT_LOCO && rs.isLoco) {
            fx = 1; // Highlight pulsing golden rim on EVERY locomotive!
            hl = (rs.id == hoveredLocoId) ? 1.0f : 0.45f;
        }

        renderer.submit(pm.base, pm.baseTex, m, fx, hl, 0, 1, true);
        if (pm.glowMesh.handle) {
            renderer.submit(pm.glowMesh, TEX_WHITE, m, fx, hl, 1.6f, 1, false);
        }
        if (rs.isLoco && def && def->emitsLight) {
            Vec3 lp = m.transformPoint(def->headlightLocalPos + Vec3(0, 0, 0.45f * PART_SCALE));
            f32 boost = (rs.id == activeLocoId && state == STATE_DRIVE_FP) ? 1.6f : 0.8f;
            renderer.addPointLight(lp, def->lightColor * boost, def->lightRadius);
        }
    }

    // Draw Build Placement Ghost Preview + Glowing Open-Port Snap Indicators
    if (state == STATE_BUILD && tool == TOOL_PLACE) {
        const PartMeshEntry& pm = partMeshes.get(system, selectedPartId);
        const PartDef* def = get_part_def(system, selectedPartId);
        Mat4 m = Mat4::translate(previewPos) * Mat4::rotateY(previewYaw);
        i32 fx = previewValid ? 2 : 3;
        renderer.submit(pm.base, pm.baseTex, m, fx, 0, 0, 0.72f, false, true);
        if (pm.extra.handle) {
            renderer.submit(pm.extra, pm.extraTex, m, fx, 0, 0, 0.65f, false, true);
        }
        if (pm.detail.handle) {
            renderer.submit(pm.detail, pm.detailTex, m, fx, 0, 0, 0.65f, false, true);
        }
        if (pm.roof.handle) {
            renderer.submit(pm.roof, pm.roofTex, m, fx, 0, 0, 0.65f, false, true);
        }
        if (selectedPartId == PART_DEPOT) {
            submitDepotDoors(renderer, pm, m, 0.0f, 0.0f, fx, 0.65f, false, true);
        }

        // Highlight unconnected open track ends with subtle glowing chevrons while placing tracks
        if (def && def->kind == KIND_TRACK) {
            f32 pulse = 0.78f + 0.22f * m_sinf(time * 6.0f);
            for (usize i = 0; i < track.pieces.size(); ++i) {
                const TrackPiece& tp = track.pieces[i];
                for (int p = 0; p < tp.numPorts; ++p) {
                    if (tp.ports[p].connectedTrackId != -1) continue;
                    bool isTarget = lastSnap.snapped && (def && def->kind == KIND_TRACK) &&
                                    (tp.id == lastSnap.targetTrackId && p == lastSnap.targetPortIdx);
                    Vec4 col = isTarget ? Vec4(0.16f, 0.96f, 0.56f, 0.95f) : Vec4(0.32f, 0.76f, 1.0f, 0.58f);
                    renderer.addChevron3D(tp.ports[p].worldPos + Vec3(0, 0.26f * PART_SCALE, 0), tp.ports[p].worldDir, (isTarget ? 1.15f : 0.80f) * PART_SCALE * pulse, col);
                }
            }
        }
    } else if (state == STATE_BUILD && tool == TOOL_CONNECT) {
        f32 pulse = 0.80f + 0.20f * m_sinf(time * 6.5f);
        for (usize i = 0; i < track.pieces.size(); ++i) {
            const TrackPiece& tp = track.pieces[i];
            for (int p = 0; p < tp.numPorts; ++p) {
                if (tp.ports[p].connectedTrackId != -1) continue;
                bool isStart = (tp.id == connectStartTrackId && p == connectStartPortIdx);
                bool isHov = connectHoverPort.found && (tp.id == connectHoverPort.trackId && p == connectHoverPort.portIdx);
                Vec4 col = isStart ? Vec4(1.0f, 0.80f, 0.14f, 0.98f)
                         : isHov   ? Vec4(0.14f, 0.98f, 0.52f, 0.98f)
                                   : Vec4(0.24f, 0.86f, 1.0f, 0.78f);
                f32 sc = (isStart || isHov ? 1.32f : 0.95f) * PART_SCALE * pulse;
                renderer.addChevron3D(tp.ports[p].worldPos + Vec3(0, 0.30f * PART_SCALE, 0), tp.ports[p].worldDir, sc, col);
            }
        }
        if (flexPreviewValid) {
            Mat4 fm = Mat4::translate(flexPreviewPos);
            TextureId fBaseTex = (system == SYSTEM_MARKLIN) ? TEX_BALLAST : TEX_BEECHWOOD;
            if (flexPreviewBase.handle) {
                renderer.submit(flexPreviewBase, fBaseTex, fm, 2, 0, 0, 0.76f, false, true);
            }
            if (flexPreviewExtra.handle) {
                renderer.submit(flexPreviewExtra, TEX_WHITE, fm, 2, 0, 0, 0.72f, false, true);
            }
        }
    }

    // Draw 3D Glowing Directional Chevron Indicators at Upcoming Junction in 3rd-Person Driving!
    if (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP) {
        const RollingStock* loco = trains.findById(activeLocoId);
        if (loco) {
            const PartDef* def = get_part_def(system, loco->partId);
            UpcomingJunction j = track.findUpcomingJunction(loco->trackId, loco->pathIdx, loco->s, loco->dir, def ? def->locoHalfLen : (0.68f * PART_SCALE));
            if (j.valid) {
                bool justLocked = j.locked && !lastJunctionLocked;
                if (justLocked) js_play_sfx(SFX_SWITCH_LOCK, 0.4f, 1.25f);
                lastJunctionLocked = j.locked;

                f32 pulse = 0.75f + 0.25f * m_sinf(time * 8.0f);
                for (int b = 0; b < j.numBranches && b < 3; ++b) {
                    bool isAct = (b == j.activeBranch);
                    Vec4 col = isAct
                        ? (j.locked ? Vec4(1.0f, 0.76f, 0.14f, 0.96f) : Vec4(0.18f, 0.96f, 0.56f, 0.96f))
                        : Vec4(0.95f, 0.95f, 0.98f, 0.30f);
                    f32 sc = (isAct ? (1.15f * pulse) : 0.85f) * 1.12f * PART_SCALE;
                    renderer.addChevron3D(j.branchPos[b] + Vec3(0, 0.34f * PART_SCALE, 0), j.branchFwd[b], sc, col);
                }
            } else {
                lastJunctionLocked = false;
            }
        }
    }

    renderer.updateParticles(dt, camera.cam.pos, time);
    renderer.isMarklin = (system == SYSTEM_MARKLIN);
    renderer.render(camera.cam, time);
    buildHudJson();
}

void GameEngine::buildCatalogJson() {
    build_catalog_json(system, catalogJson);
}

void GameEngine::buildHudJson() {
    StrBuf& o = hudJson;
    o.clear();
    i32 locoCount = 0;
    for (usize i = 0; i < trains.stock.size(); ++i) if (trains.stock[i].isLoco) ++locoCount;

    o.append("{\"state\":"); o.appendInt((i32)state);
    o.append(",\"sys\":"); o.appendInt((i32)system);
    o.append(",\"tool\":"); o.appendInt((i32)tool);
    o.append(",\"selPart\":"); o.appendInt(selectedPartId);
    o.append(",\"locoCount\":"); o.appendInt(locoCount);
    o.append(",\"trackCount\":"); o.appendInt((i32)track.pieces.size());
    o.append(",\"undoCount\":"); o.appendInt((i32)undoStack.size());
    o.append(",\"snapped\":"); o.appendBool(lastSnap.snapped);
    o.append(",\"gi\":"); o.appendBool(renderer.giEnabled);
    i32 cStep = (tool != TOOL_CONNECT) ? 0 : (connectStartTrackId == -1 ? 1 : 2);
    o.append(",\"connectStep\":"); o.appendInt(cStep);
    o.append(",\"connectReady\":"); o.appendBool(flexPreviewValid);

    // Hovered loco name in SELECT_LOCO mode
    o.append(",\"hoverLoco\":");
    if (hoveredLocoId != -1) {
        const RollingStock* rs = trains.findById(hoveredLocoId);
        const PartDef* d = rs ? get_part_def(system, rs->partId) : nullptr;
        o.appendJsonStr(d ? d->name : "");
    } else {
        o.append("\"\"");
    }

    // Active loco telemetry & upcoming junction info
    const RollingStock* act = trains.findById(activeLocoId);
    if (act && (state == STATE_DRIVE_FP || state == STATE_TRANSITION_TO_FP)) {
        const PartDef* d = get_part_def(system, act->partId);
        f32 kmh = act->speed * 33.0f; // Cozy scale km/h readout
        o.append(",\"locoName\":"); o.appendJsonStr(d ? d->name : "Lok");
        o.append(",\"speedKmh\":"); o.appendFloat(kmh, 0);
        o.append(",\"throttle\":"); o.appendFloat(act->speed / MAX_FWD_SPEED, 2);

        UpcomingJunction j = track.findUpcomingJunction(act->trackId, act->pathIdx, act->s, act->dir, d ? d->locoHalfLen : (0.68f * PART_SCALE));
        o.append(",\"junc\":{\"valid\":"); o.appendBool(j.valid);
        if (j.valid) {
            o.append(",\"kind\":"); o.appendInt((i32)j.switchKind);
            o.append(",\"branches\":"); o.appendInt(j.numBranches);
            o.append(",\"active\":"); o.appendInt(j.activeBranch);
            o.append(",\"dist\":"); o.appendFloat(j.distance, 2);
            o.append(",\"lockDist\":"); o.appendFloat(LOCK_DISTANCE, 2);
            o.append(",\"maxDist\":"); o.appendFloat(LOOKAHEAD_DIST, 2);
            o.append(",\"locked\":"); o.appendBool(j.locked);
        }
        o.appendChar('}');
    } else {
        o.append(",\"locoName\":\"\",\"speedKmh\":0,\"throttle\":0,\"junc\":{\"valid\":false}");
    }
    o.appendChar('}');
}

// ======================= WASM Exports =======================
WASM_EXPORT("game_init") void game_init(i32 w, i32 h) { g_game.init(w, h); }
WASM_EXPORT("game_resize") void game_resize(i32 w, i32 h) { g_game.resize(w, h); }
WASM_EXPORT("game_frame") void game_frame(f32 dt) { g_game.frame(dt); }
WASM_EXPORT("game_set_gi") void game_set_gi(i32 enabled) {
    g_game.renderer.giEnabled = (enabled != 0);
    g_game.renderer.markLightingDirty();
}
WASM_EXPORT("game_set_quality") void game_set_quality(i32 q) {
    g_game.renderer.qualityLevel = m_clamp(q, 0, 2);
    g_game.renderer.markLightingDirty();
}
WASM_EXPORT("game_return_to_menu") void game_return_to_menu() {
    g_game.state = STATE_SYSTEM_SELECT;
    g_game.activeLocoId = -1;
    g_game.hoveredLocoId = -1;
    g_game.renderer.markLightingDirty();
}

WASM_EXPORT("game_select_system") void game_select_system(i32 sysId) { g_game.selectSystem((TrainSystem)sysId); }
WASM_EXPORT("game_set_selected_part") void game_set_selected_part(i32 partId) {
    if (partId >= 0 && partId < PART_COUNT) {
        g_game.selectedPartId = partId;
        g_game.connectStartTrackId = -1;
        g_game.connectStartPortIdx = -1;
        g_game.destroyFlexPreview();
        g_game.tool = (partId == PART_FLEX) ? TOOL_CONNECT : TOOL_PLACE;
        g_game.snapPortIdx = 0;
    }
}
WASM_EXPORT("game_set_tool") void game_set_tool(i32 toolId) {
    g_game.tool = (BuildTool)toolId;
    g_game.connectStartTrackId = -1;
    g_game.connectStartPortIdx = -1;
    g_game.destroyFlexPreview();
}
WASM_EXPORT("game_rotate_left") void game_rotate_left() { g_game.handleKey(KEY_LEFT, true); }
WASM_EXPORT("game_rotate_right") void game_rotate_right() { g_game.handleKey(KEY_RIGHT, true); }
WASM_EXPORT("game_rotate_preview") void game_rotate_preview() { g_game.handleKey(KEY_RIGHT, true); }
WASM_EXPORT("game_flip_preview") void game_flip_preview() { g_game.handleKey(KEY_F, true); }
WASM_EXPORT("game_undo") void game_undo() { g_game.undo(); }
WASM_EXPORT("game_clear_layout") void game_clear_layout() { g_game.clearLayout(); }
WASM_EXPORT("game_load_demo") void game_load_demo() { g_game.loadDemoLayout(); }

WASM_EXPORT("game_enter_drive_mode") i32 game_enter_drive_mode() { return g_game.enterDriveMode(); }
WASM_EXPORT("game_exit_drive_mode") void game_exit_drive_mode() { g_game.exitDriveMode(); }
WASM_EXPORT("game_switch_loco_mode") void game_switch_loco_mode() { g_game.switchLocoMode(); }

WASM_EXPORT("game_mouse_move") void game_mouse_move(f32 normX, f32 normY) {
    f32 dx = (normX - g_game.lastMouseX) * (f32)g_game.renderer.viewportW;
    f32 dy = (normY - g_game.lastMouseY) * (f32)g_game.renderer.viewportH;
    g_game.mouseNormX = normX;
    g_game.mouseNormY = normY;
    g_game.lastMouseX = normX;
    g_game.lastMouseY = normY;

    if (g_game.state == STATE_BUILD || g_game.state == STATE_SELECT_LOCO) {
        if (g_game.draggingOrbit) {
            g_game.camera.orbitDrag(dx, dy);
            if (m_fabsf(dx) + m_fabsf(dy) > 2.0f) g_game.leftMouseMoved = true;
        } else if (g_game.draggingPan) {
            g_game.camera.panDrag(dx, dy);
            if (m_fabsf(dx) + m_fabsf(dy) > 2.0f) g_game.leftMouseMoved = true;
        }
    }
}

WASM_EXPORT("game_mouse_down") void game_mouse_down(f32 normX, f32 normY, i32 btn, i32 shift) {
    g_game.mouseNormX = normX;
    g_game.mouseNormY = normY;
    g_game.lastMouseX = normX;
    g_game.lastMouseY = normY;
    g_game.leftMouseMoved = false;

    if (btn == 2 || (btn == 0 && shift)) {
        g_game.draggingOrbit = true;
    } else if (btn == 1) {
        g_game.draggingPan = true;
    }
}

WASM_EXPORT("game_mouse_up") void game_mouse_up(f32 normX, f32 normY, i32 btn) {
    g_game.mouseNormX = normX;
    g_game.mouseNormY = normY;
    if (btn == 0 && !g_game.draggingOrbit && !g_game.leftMouseMoved) {
        g_game.handleLeftClick();
    }
    if (btn == 2 || btn == 0) g_game.draggingOrbit = false;
    if (btn == 1) g_game.draggingPan = false;
}

WASM_EXPORT("game_wheel") void game_wheel(f32 dy) {
    if (g_game.state == STATE_BUILD || g_game.state == STATE_SELECT_LOCO) {
        g_game.camera.zoom(dy);
    }
}

WASM_EXPORT("game_key_event") void game_key_event(i32 code, i32 down) {
    g_game.handleKey(code, down != 0);
}

WASM_EXPORT("game_get_catalog_ptr") const char* game_get_catalog_ptr() { return g_game.catalogJson.cstr(); }
WASM_EXPORT("game_get_catalog_len") i32 game_get_catalog_len() { return (i32)g_game.catalogJson.len; }
WASM_EXPORT("game_get_hud_ptr") const char* game_get_hud_ptr() { return g_game.hudJson.cstr(); }
WASM_EXPORT("game_get_hud_len") i32 game_get_hud_len() { return (i32)g_game.hudJson.len; }
