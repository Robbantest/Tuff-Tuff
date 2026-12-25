#pragma once

#include "world/track_graph.hpp"

constexpr f32 MAX_FWD_SPEED = 6.6f * PART_SCALE;
constexpr f32 MAX_REV_SPEED = -2.7f * PART_SCALE;
constexpr f32 WAGON_SPACING = 1.38f * PART_SCALE;
constexpr int MAX_HIST_SEGS = 48;

struct PathHistSeg {
    i32 trackId;
    i32 pathIdx;
    i32 dir;       // direction train traveled along path (1: A->B, -1: B->A)
    f32 length;
    f32 startS;    // where this segment started (0 or path length)
};

struct RollingStock {
    i32 id;
    i32 partId;
    bool isLoco;
    i32 trackId;
    i32 pathIdx;
    f32 s;
    i32 dir;            // 1 = moving toward portB, -1 = moving toward portA
    f32 speed;          // units/sec (+ forward along dir, - reverse)
    f32 reverseHold;    // 0.8-second countdown timer while paused at 0 during direction change
    i32 pauseBlockDir;  // -1: block reverse, +1: block forward during pause, 0: none
    i32 coupledToLocoId;// -1 if uncoupled/loco itself
    i32 trainOrder;     // 0 = loco, 1 = first wagon behind loco, etc.
    Vec3 worldPos;
    Vec3 worldFwd;
    f32 worldYaw;
    f32 worldPitch;
    f32 steamTimer;

    // Ring buffer of previously visited track segments for perfect wagon following
    PathHistSeg hist[MAX_HIST_SEGS];
    i32 histHead;
    i32 histCount;
};

struct TrainSim {
    Vec<RollingStock> stock;
    i32 nextId;

    void init();
    void freeAll();
    void clear();

    RollingStock* findById(i32 id);
    const RollingStock* findById(i32 id) const;

    i32 addLoco(TrainSystem sys, const TrackGraph& graph, i32 partId, i32 trackId, i32 pathIdx, f32 s, i32 dir);
    i32 addWagon(TrainSystem sys, const TrackGraph& graph, i32 partId, i32 trackId, i32 pathIdx, f32 s, i32 dir);
    bool removeStock(i32 id);
    void syncTransforms(const TrackGraph& graph);
    void autoCoupleAll(const TrackGraph& graph);
    void removeOnTrack(i32 trackId);

    // Advances a single locomotive and its coupled wagons by signed distance delta
    void advanceLoco(const TrackGraph& graph, RollingStock& loco, f32 ds);

    void update(TrainSystem sys, const TrackGraph& graph, f32 dt, i32 activeLocoId, bool keyUp, bool keyDown);
};
