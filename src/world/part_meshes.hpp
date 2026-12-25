#pragma once

#include "gfx/mesh.hpp"
#include "gfx/textures.hpp"
#include "world/catalog.hpp"

struct PartMeshEntry {
    GpuMesh base;
    TextureId baseTex;
    GpuMesh extra;        // Optional second texture layer (e.g. steel rails over ballast, platform & roof)
    TextureId extraTex;
    GpuMesh detail;       // Optional third texture layer (e.g. brick walls on integrated station)
    TextureId detailTex;
    GpuMesh roof;         // Optional fourth texture layer (e.g. tiled roof on station, grass mound on tunnel)
    TextureId roofTex;
    // Switch blade meshes for each branch (rendered brightly for active branch!)
    GpuMesh switchBlade[3];
    GpuMesh doorLeafL;    // Left hinged depot door leaf (hinge at local x=0, z=0, extends +X)
    GpuMesh doorLeafR;    // Right hinged depot door leaf (hinge at local x=0, z=0, extends -X)
    GpuMesh glowMesh;     // Headlight lens / glowing lamp bulb / signal lens
};

struct TrackPiece;

void buildFlexTrackMesh(GpuMesh& outBase, GpuMesh& outExtra, bool marklin, const TrackPiece& tp);

struct PartMeshLibrary {
    PartMeshEntry entries[2][PART_COUNT]; // [TrainSystem][PartId]
    bool built[2];

    void init();
    void ensureBuilt(TrainSystem sys);
    const PartMeshEntry& get(TrainSystem sys, i32 partId) const {
        return entries[sys == SYSTEM_MARKLIN ? 0 : 1][partId];
    }
};
