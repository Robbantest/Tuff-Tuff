#pragma once

#include "world/catalog.hpp"

// Top horizontal placement surface in an object's local space (already scaled by PART_SCALE).
struct SupportRect {
    f32 minX, maxX;
    f32 minZ, maxZ;
    f32 topY;
};

inline bool canPlaceOnSurface(i32 partId) {
    return partId == PART_PEOPLE ||
           partId == PART_HEDGE ||
           partId == PART_TREE_PINE ||
           partId == PART_TREE_OAK ||
           partId == PART_TREE_AUTUMN ||
           partId == PART_WOOD_ANIMALS;
}

inline int getTrackSupportRects(i32 partId, bool marklin, SupportRect out[8]) {
    const f32 s = PART_SCALE;
    int n = 0;
    switch (partId) {
        case PART_STATION: {
            const f32 mz = RAW_L_BASE;
            // Track-side passenger platform strip (including under canopy — canopy roof omitted so props land on platform floor!)
            out[n++] = {-1.02f * s, -0.36f * s, (mz - 1.82f) * s, (mz + 1.82f) * s, 0.20f * s};
            // North platform end beside building gable
            out[n++] = {-2.70f * s, -1.02f * s, (mz - 1.82f) * s, (mz - 1.37f) * s, 0.20f * s};
            // Back platform rim behind building
            out[n++] = {-2.70f * s, -2.56f * s, (mz - 1.82f) * s, (mz + 1.82f) * s, 0.20f * s};
            // Goods-shed flat tin roof (godsmagasin)
            out[n++] = {-2.44f * s, -1.12f * s, (mz + 0.94f) * s, (mz + 1.78f) * s, 1.11f * s};
            break;
        }
        case PART_TUNNEL: {
            const f32 len = RAW_L_BASE * 2.0f;
            if (marklin) {
                // Back upper moss mound
                out[n++] = {-0.52f * s, 0.88f * s, 2.06f * s, 3.38f * s, 2.21f * s};
                // Front upper moss mound
                out[n++] = {-0.96f * s, 0.52f * s, 0.78f * s, 2.18f * s, 2.13f * s};
                // Main tunnel roof plateau
                out[n++] = {-1.04f * s, 1.04f * s, 0.45f * s, (len - 0.45f) * s, 2.02f * s};
                // Front & rear portal caps
                out[n++] = {-1.05f * s, 1.05f * s, 0.12f * s, 0.45f * s, 1.70f * s};
                out[n++] = {-1.05f * s, 1.05f * s, (len - 0.45f) * s, (len - 0.12f) * s, 1.70f * s};
                // Left & right rock shoulders
                out[n++] = {-1.42f * s, -1.04f * s, 0.55f * s, (len - 0.55f) * s, 1.24f * s};
                out[n++] = { 1.04f * s,  1.42f * s, 0.55f * s, (len - 0.55f) * s, 1.24f * s};
            } else {
                // Brio glossy green molded toy mountain top plateau
                out[n++] = {-0.92f * s, 0.92f * s, 0.45f * s, (len - 0.45f) * s, 1.92f * s};
                out[n++] = {-1.14f * s, 1.14f * s, 0.28f * s, (len - 0.28f) * s, 1.68f * s};
            }
            break;
        }
        case PART_RED_TUNNEL: {
            const f32 len = RAW_L_BASE * 2.0f;
            out[n++] = {-0.76f * s, 0.76f * s, 0.30f * s, (len - 0.30f) * s, 1.72f * s};
            break;
        }
        case PART_METRO_STATION: {
            const f32 len = RAW_L_BASE * 2.0f;
            out[n++] = {-1.08f * s, 1.08f * s, 0.25f * s, (len - 0.25f) * s, 1.96f * s};
            break;
        }
        case PART_LEVEL_CROSSING: {
            const f32 mz = RAW_L_BASE * 0.5f;
            out[n++] = {-1.06f * s, 1.06f * s, (mz - 0.76f) * s, (mz + 0.76f) * s, 0.115f * s};
            break;
        }
        case PART_BRIDGE: {
            const f32 len = RAW_L_BASE * 2.0f;
            out[n++] = {-0.65f * s, 0.65f * s, 0.25f * s, (len - 0.25f) * s, 1.26f * s};
            break;
        }
        case PART_HIGH_BRIDGE: {
            const f32 len = RAW_L_BASE * 2.0f;
            out[n++] = {-0.54f * s, 0.54f * s, 0.0f, len * s, (RAW_H_ELEV + 0.02f) * s};
            break;
        }
        default:
            break;
    }
    return n;
}

inline int getScenerySupportRects(i32 partId, SupportRect out[4]) {
    const f32 s = PART_SCALE;
    int n = 0;
    switch (partId) {
        case PART_ROAD_STRAIGHT:
            out[n++] = {-0.76f * s, 0.76f * s, -RAW_L_BASE * 0.5f * s, RAW_L_BASE * 0.5f * s, 0.036f * s};
            break;
        case PART_ROAD_CURVE:
            out[n++] = {-1.16f * s, 1.16f * s, -1.16f * s, 1.16f * s, 0.036f * s};
            break;
        case PART_ROCK:
            out[n++] = {-0.04f * s, 0.48f * s, -0.36f * s, 0.12f * s, 0.57f * s};
            out[n++] = {-0.45f * s, 0.45f * s, -0.36f * s, 0.36f * s, 0.46f * s};
            break;
        case PART_SIGNAL_BOX:
            out[n++] = {-0.58f * s, 0.58f * s, -0.46f * s, 0.46f * s, 2.19f * s};
            out[n++] = {-0.82f * s, 0.82f * s, -0.69f * s, 0.69f * s, 2.135f * s};
            break;
        case PART_KIOSK:
            out[n++] = {-0.60f * s, 0.60f * s, -0.52f * s, 0.52f * s, 1.09f * s};
            break;
        case PART_HEDGE:
            out[n++] = {-0.18f * s, 0.18f * s, -0.74f * s, 0.74f * s, 0.32f * s};
            break;
        case PART_CRANE:
            out[n++] = {-0.56f * s, 0.56f * s, -0.56f * s, 0.56f * s, 0.20f * s};
            break;
        default:
            break;
    }
    return n;
}

inline bool intersectRaySupportRects(const Ray& worldRay, const Vec3& objPos, f32 objRotY,
                                     const SupportRect* rects, int count,
                                     f32& bestT, Vec3& bestHit) {
    Mat4 invRot = Mat4::rotateY(-objRotY);
    Mat4 invM = invRot * Mat4::translate(-objPos);
    Vec3 lOrig = invM.transformPoint(worldRay.origin);
    Vec3 lDir = invRot.transformDir(worldRay.dir);
    if (lDir.y >= -1e-5f) return false;

    bool hitAny = false;
    Mat4 worldM = Mat4::translate(objPos) * Mat4::rotateY(objRotY);
    for (int r = 0; r < count; ++r) {
        const SupportRect& sr = rects[r];
        f32 t = (sr.topY - lOrig.y) / lDir.y;
        if (t <= 0.0f || t >= bestT) continue;
        f32 lx = lOrig.x + lDir.x * t;
        f32 lz = lOrig.z + lDir.z * t;
        if (lx >= sr.minX && lx <= sr.maxX && lz >= sr.minZ && lz <= sr.maxZ) {
            bestT = t;
            bestHit = worldM.transformPoint({lx, sr.topY, lz});
            hitAny = true;
        }
    }
    return hitAny;
}
