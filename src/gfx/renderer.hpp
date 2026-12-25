#pragma once

#include "gfx/mesh.hpp"
#include "gfx/textures.hpp"

struct DrawCmd {
    i32 mesh;
    i32 tex;
    Mat4 model;
    i32 effectMode;       // 0=normal, 1=loco highlight, 2=ghost valid, 3=ghost invalid, 4=delete hover, 5=see-through occluder
    f32 highlight;        // 0..1
    f32 emissive;         // emissive boost
    f32 alpha;            // 0..1
    bool castsShadow;
    bool transparent;
    bool cutaway;
};

struct PointLight {
    Vec3 pos;
    Vec3 color;
    f32 radius;
};

struct Particle {
    Vec3 pos;
    Vec3 vel;
    Vec4 color;
    f32 size;
    f32 grow;
    f32 age;
    f32 life;
    bool active;
};

struct CameraData {
    Vec3 pos;
    Vec3 target;
    Vec3 up;
    f32 fovDeg;
    f32 aspect;
    f32 zNear;
    f32 zFar;
    Mat4 view;
    Mat4 proj;
    Mat4 vp;
    Mat4 invVP;
};

struct Renderer {
    i32 progShadow;
    i32 progRsm;
    i32 progMain;
    i32 progParticle;
    i32 shadowFbo;
    i32 rsmFbo;
    i32 texHandles[TEX_COUNT];

    // Uniform locations: shadow
    i32 uSh_LightVP;
    i32 uSh_Model;

    // Uniform locations: RSM GI pass
    i32 uRsm_LightVP, uRsm_Model, uRsm_Tex, uRsm_SunDir, uRsm_SunColor, uRsm_Emissive;

    // Uniform locations: main
    i32 uM_VP, uM_Model, uM_LightVP, uM_InvLightVP, uM_CamPos, uM_SunDir, uM_SunColor;
    i32 uM_Tex, uM_ShadowMap, uM_RsmFlux, uM_RsmNorm, uM_GiEnabled, uM_IsMarklin;
    i32 uM_PointPos, uM_PointColor, uM_PointCount;
    i32 uM_EffectMode, uM_Highlight, uM_Time, uM_Emissive, uM_Alpha;
    i32 uM_CutawayTarget, uM_CutawayEnabled;

    // Per-frame cutaway cone for bedroom walls/furniture
    Vec3 cutawayTarget;
    f32 cutawayRadius;

    // Uniform locations: particle
    i32 uP_VP;

    // Per-frame queues
    Vec<DrawCmd> opaqueCmds;
    Vec<DrawCmd> transpCmds;
    Vec<PointLight> lights;

    // Dynamic billboard & 3D chevron geometry
    static constexpr int MAX_PARTICLES = 220;
    Particle particles[MAX_PARTICLES];
    int nextParticle;
    MeshBuilder particleMB;
    GpuMesh particleMesh;

    MeshBuilder chevronMB;
    GpuMesh chevronMesh;

    Vec3 sunDir;
    Vec3 sunColor;
    Mat4 lightVP;
    Mat4 invLightVP;
    bool giEnabled;
    bool isMarklin;
    i32 frameCount;
    i32 qualityLevel;     // 0=Prestanda, 1=Medel, 2=Hög
    bool shadowDirty;
    bool rsmDirty;
    bool sceneDynamic;
    i32 viewportW;
    i32 viewportH;

    void init(i32 w, i32 h);
    void resize(i32 w, i32 h);
    void beginFrame();
    void markLightingDirty();
    void setCutaway(const Vec3& target, f32 radius);
    void submit(const GpuMesh& mesh, TextureId tex, const Mat4& model,
                i32 effectMode = 0, f32 highlight = 0.0f, f32 emissive = 0.0f,
                f32 alpha = 1.0f, bool castsShadow = true, bool transparent = false,
                bool cutaway = false);
    void addPointLight(const Vec3& pos, const Vec3& color, f32 radius);
    void spawnSteam(const Vec3& pos, const Vec3& vel, f32 size = 0.14f, f32 life = 1.4f, f32 alpha = 0.55f);
    void addChevron3D(const Vec3& pos, const Vec3& fwd, f32 scale, const Vec4& col);
    void clearChevrons();
    void updateParticles(f32 dt, const Vec3& camPos, f32 time);
    void render(const CameraData& cam, f32 time);
    i32 tex(TextureId id) const { return texHandles[id]; }
};
