#pragma once

#include "gfx/renderer.hpp"
#include "world/room_90s.hpp"
#include "world/part_meshes.hpp"
#include "world/track_graph.hpp"
#include "world/train_sim.hpp"
#include "game/camera.hpp"

enum GameState : i32 {
    STATE_SYSTEM_SELECT       = 0,
    STATE_BUILD               = 1,
    STATE_SELECT_LOCO         = 2,
    STATE_TRANSITION_TO_FP    = 3,
    STATE_DRIVE_FP            = 4,
    STATE_TRANSITION_TO_BUILD = 5
};

enum BuildTool : i32 {
    TOOL_PLACE  = 0,
    TOOL_DELETE = 1
};

struct SceneryInstance {
    i32 id;
    i32 partId;
    Vec3 pos;
    f32 rotY;
    f32 occludeFade;
};

struct UndoEntry {
    i32 kind; // 0=track, 1=scenery, 2=stock
    i32 id;
};

struct GameEngine {
    GameState state;
    TrainSystem system;
    BuildTool tool;
    i32 selectedPartId;
    f32 previewRotY;
    i32 snapPortIdx;
    bool flipLocoDir;

    Renderer renderer;
    Room90s room;
    PartMeshLibrary partMeshes;
    TrackGraph track;
    TrainSim trains;
    CameraController camera;

    Vec<SceneryInstance> scenery;
    Vec<UndoEntry> undoStack;
    i32 nextSceneryId;

    // Input state
    f32 mouseNormX;
    f32 mouseNormY;
    f32 lastMouseX;
    f32 lastMouseY;
    bool draggingOrbit;
    bool draggingPan;
    bool leftMouseMoved;
    bool keys[16]; // 0=Up,1=Down,2=Left,3=Right,4=W,5=S,6=A,7=D,8=Space

    // Hover & selection
    i32 hoveredLocoId;
    i32 activeLocoId;
    i32 deleteHoverKind; // -1 none, 0 track, 1 scenery, 2 stock
    i32 deleteHoverId;
    bool previewValid;
    Vec3 previewPos;
    f32 previewYaw;
    SnapResult lastSnap;
    ClosestTrackHit lastTrackHit;
    bool lastJunctionLocked;

    f32 time;
    f32 hornCooldown;

    // Exported JSON buffers (reused without churn)
    StrBuf catalogJson;
    StrBuf hudJson;

    void init(i32 w, i32 h);
    void resize(i32 w, i32 h);
    void selectSystem(TrainSystem sys);
    void loadDemoLayout();
    void clearLayout();
    void undo();

    void frame(f32 dt);
    void updateHover();
    void handleLeftClick();
    void handleKey(i32 code, bool down);

    i32 enterDriveMode();
    void exitDriveMode();
    void switchLocoMode();

    void buildCatalogJson();
    void buildHudJson();
};

// Key codes sent from JS bridge
enum GameKey : i32 {
    KEY_UP = 0,
    KEY_DOWN = 1,
    KEY_LEFT = 2,
    KEY_RIGHT = 3,
    KEY_W = 4,
    KEY_S = 5,
    KEY_A = 6,
    KEY_D = 7,
    KEY_SPACE = 8,
    KEY_R = 9,
    KEY_F = 10,
    KEY_ESC = 11,
    KEY_DEL = 12
};
