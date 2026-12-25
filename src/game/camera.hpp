#pragma once

#include "gfx/renderer.hpp"

struct CameraController {
    // Orbit state (used in SYSTEM_SELECT, BUILD, SELECT_LOCO)
    Vec3 orbitTarget;
    f32 orbitYaw;
    f32 orbitPitch;
    f32 orbitDist;

    Vec3 curTarget;
    f32 curYaw;
    f32 curPitch;
    f32 curDist;

    // Transition snapshot
    Vec3 transStartPos;
    Vec3 transStartLook;
    f32 transStartFov;
    f32 transTimer;
    f32 transDuration;

    // Smooth FP cab state
    Vec3 fpCurPos;
    Vec3 fpCurLook;
    f32 fpBobPhase;

    CameraData cam;

    void init(i32 w, i32 h);
    void resize(i32 w, i32 h);
    void startTransitionToFP(f32 duration = 1.05f);
    void startTransitionToBuild(f32 duration = 0.85f);

    void orbitDrag(f32 dx, f32 dy);
    void panDrag(f32 dx, f32 dy);
    void panKeys(f32 fwd, f32 right, f32 dt);
    void zoom(f32 dy);

    void updateOrbit(f32 dt, bool autoRotate);
    // Returns true while transition is still running
    bool updateTransitionToFP(f32 dt, const Vec3& targetPos, const Vec3& targetLook, f32 targetFov);
    bool updateTransitionToBuild(f32 dt);
    void updateFirstPerson(f32 dt, const Vec3& eyeTarget, const Vec3& lookTarget, f32 speedRatio);

    void finalizeMatrices(const Vec3& pos, const Vec3& look, f32 fovDeg, f32 zNear = 0.08f);
    Ray screenToRay(f32 mx, f32 my) const;
};
