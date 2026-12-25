#pragma once

#include "gfx/renderer.hpp"

struct Room90s {
    // Batched static meshes grouped by texture for minimal draw calls
    GpuMesh floorBrio;
    GpuMesh floorMarklin;
    GpuMesh grassBoard;
    GpuMesh boardFrame;
    GpuMesh marklinBackdrop;
    GpuMesh marklinTransformers;
    GpuMesh marklinTransFaces;
    GpuMesh walls;
    GpuMesh rug;
    GpuMesh decorWhite;
    GpuMesh decorWood;
    GpuMesh posterVM94;
    GpuMesh posterHockey;
    GpuMesh posterCar;
    GpuMesh crtScreen;
    GpuMesh windowGlow;
    GpuMesh ceilingLampBulb;
    GpuMesh hangingPlane;

    void init();
    void draw(Renderer& r, bool isMarklin, f32 time);
};
