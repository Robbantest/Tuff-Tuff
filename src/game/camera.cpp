#include "game/camera.hpp"

void CameraController::init(i32 w, i32 h) {
    orbitTarget = {0.0f, 0.18f, 0.1f};
    orbitYaw = 0.62f;
    orbitPitch = 0.64f;
    orbitDist = 7.6f;

    curTarget = orbitTarget;
    curYaw = orbitYaw;
    curPitch = orbitPitch;
    curDist = orbitDist;

    fpBobPhase = 0.0f;
    cam.aspect = (f32)m_max(w, 1) / (f32)m_max(h, 1);
    cam.fovDeg = 46.0f;
    cam.zNear = 0.06f;
    cam.zFar = 95.0f;
    cam.up = {0, 1, 0};
    updateOrbit(0.016f, false);
}

void CameraController::resize(i32 w, i32 h) {
    cam.aspect = (f32)m_max(w, 1) / (f32)m_max(h, 1);
}

static Vec3 computeOrbitPos(const Vec3& target, f32 yaw, f32 pitch, f32 dist) {
    f32 cp = m_cosf(pitch);
    Vec3 offset(
        m_sinf(yaw) * cp * dist,
        m_sinf(pitch) * dist,
        m_cosf(yaw) * cp * dist
    );
    Vec3 p = target + offset;
    // Clamp gently inside the 90s Swedish bedroom walls!
    p.x = m_clamp(p.x, -17.6f, 17.6f);
    p.y = m_clamp(p.y, 0.85f, 19.5f);
    p.z = m_clamp(p.z, -14.6f, 14.6f);
    return p;
}

void CameraController::orbitDrag(f32 dx, f32 dy) {
    orbitYaw -= dx * 0.0065f;
    orbitPitch = m_clamp(orbitPitch + dy * 0.0055f, 0.22f, 1.38f);
}

void CameraController::panDrag(f32 dx, f32 dy) {
    f32 scale = curDist * 0.0014f;
    Vec3 fwd(-m_sinf(curYaw), 0.0f, -m_cosf(curYaw));
    Vec3 right(m_cosf(curYaw), 0.0f, -m_sinf(curYaw));
    orbitTarget -= right * (dx * scale);
    orbitTarget += fwd * (dy * scale);
    orbitTarget.x = m_clamp(orbitTarget.x, -12.0f, 12.0f);
    orbitTarget.z = m_clamp(orbitTarget.z, -10.0f, 10.0f);
}

void CameraController::panKeys(f32 fwdInput, f32 rightInput, f32 dt) {
    if (m_fabsf(fwdInput) < 0.01f && m_fabsf(rightInput) < 0.01f) return;
    f32 speed = 9.5f * dt * (curDist / 16.0f);
    Vec3 fwd(-m_sinf(curYaw), 0.0f, -m_cosf(curYaw));
    Vec3 right(m_cosf(curYaw), 0.0f, -m_sinf(curYaw));
    orbitTarget += fwd * (fwdInput * speed) + right * (rightInput * speed);
    orbitTarget.x = m_clamp(orbitTarget.x, -12.0f, 12.0f);
    orbitTarget.z = m_clamp(orbitTarget.z, -10.0f, 10.0f);
}

void CameraController::zoom(f32 dy) {
    orbitDist = m_clamp(orbitDist * (1.0f + dy * 0.0012f), 1.2f, 26.0f);
}

void CameraController::updateOrbit(f32 dt, bool autoRotate) {
    if (autoRotate) {
        orbitYaw += dt * 0.14f;
    }
    f32 k = m_clamp(dt * 11.0f, 0.0f, 1.0f);
    curTarget = v3_lerp(curTarget, orbitTarget, k);
    curYaw = m_lerpAngle(curYaw, orbitYaw, k);
    curPitch = m_lerp(curPitch, orbitPitch, k);
    curDist = m_lerp(curDist, orbitDist, k);

    Vec3 eye = computeOrbitPos(curTarget, curYaw, curPitch, curDist);
    finalizeMatrices(eye, curTarget, 46.0f, 0.12f);
}

void CameraController::startTransitionToFP(f32 duration) {
    transStartPos = cam.pos;
    transStartLook = cam.target;
    transStartFov = cam.fovDeg;
    transTimer = 0.0f;
    transDuration = m_max(duration, 0.1f);
}

void CameraController::startTransitionToBuild(f32 duration) {
    transStartPos = cam.pos;
    transStartLook = cam.target;
    transStartFov = cam.fovDeg;
    transTimer = 0.0f;
    transDuration = m_max(duration, 0.1f);
}

bool CameraController::updateTransitionToFP(f32 dt, const Vec3& targetPos, const Vec3& targetLook, f32 targetFov) {
    transTimer += dt;
    f32 rawT = m_clamp(transTimer / transDuration, 0.0f, 1.0f);
    f32 t = m_smootherstep(rawT);

    // Subtle elevated swooping arc during transition for cinematic feel
    f32 arcLift = m_sinf(rawT * PI) * 0.95f;
    Vec3 p = v3_lerp(transStartPos, targetPos, t);
    p.y += arcLift;
    Vec3 look = v3_lerp(transStartLook, targetLook, m_smoothstep(rawT));
    f32 fov = m_lerp(transStartFov, targetFov, t);

    fpCurPos = targetPos;
    fpCurLook = targetLook;
    finalizeMatrices(p, look, fov, 0.05f);
    return rawT < 1.0f;
}

bool CameraController::updateTransitionToBuild(f32 dt) {
    transTimer += dt;
    f32 rawT = m_clamp(transTimer / transDuration, 0.0f, 1.0f);
    f32 t = m_smootherstep(rawT);

    Vec3 goalPos = computeOrbitPos(orbitTarget, orbitYaw, orbitPitch, orbitDist);
    f32 arcLift = m_sinf(rawT * PI) * 0.8f;
    Vec3 p = v3_lerp(transStartPos, goalPos, t);
    p.y += arcLift;
    Vec3 look = v3_lerp(transStartLook, orbitTarget, t);
    f32 fov = m_lerp(transStartFov, 46.0f, t);

    curTarget = orbitTarget;
    curYaw = orbitYaw;
    curPitch = orbitPitch;
    curDist = orbitDist;

    finalizeMatrices(p, look, fov, 0.10f);
    return rawT < 1.0f;
}

void CameraController::updateFirstPerson(f32 dt, const Vec3& eyeTarget, const Vec3& lookTarget, f32 speedRatio) {
    (void)speedRatio;
    f32 k = m_clamp(dt * 9.5f, 0.0f, 1.0f);
    fpCurPos = v3_lerp(fpCurPos, eyeTarget, k);
    fpCurLook = v3_lerp(fpCurLook, lookTarget, k);
    // Keep chase camera cleanly inside the bedroom walls
    Vec3 clampedEye = fpCurPos;
    clampedEye.x = m_clamp(clampedEye.x, -17.6f, 17.6f);
    clampedEye.y = m_clamp(clampedEye.y, 0.28f, 19.5f);
    clampedEye.z = m_clamp(clampedEye.z, -14.6f, 14.6f);
    finalizeMatrices(clampedEye, fpCurLook, 56.0f, 0.05f);
}

void CameraController::finalizeMatrices(const Vec3& pos, const Vec3& look, f32 fovDeg, f32 zNear) {
    cam.pos = pos;
    cam.target = look;
    cam.fovDeg = fovDeg;
    cam.zNear = zNear;
    cam.view = Mat4::lookAt(pos, look, {0, 1, 0});
    cam.proj = Mat4::perspective(fovDeg * DEG2RAD, cam.aspect, zNear, cam.zFar);
    cam.vp = cam.proj * cam.view;
    cam.vp.inverse(cam.invVP);
}

Ray CameraController::screenToRay(f32 mx, f32 my) const {
    // mx, my are normalized [0, 1] viewport coords (top-left origin)
    f32 ndcX = mx * 2.0f - 1.0f;
    f32 ndcY = 1.0f - my * 2.0f;
    Vec3 pNear = cam.invVP.transformPoint({ndcX, ndcY, -1.0f});
    Vec3 pFar  = cam.invVP.transformPoint({ndcX, ndcY,  1.0f});
    return {pNear, (pFar - pNear).normalized()};
}
