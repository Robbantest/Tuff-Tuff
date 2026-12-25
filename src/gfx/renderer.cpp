#include "gfx/renderer.hpp"
#include "gfx/shaders.hpp"
#include "gfx/gl_imports.hpp"

static i32 getUni(i32 prog, const char* name) {
    return gl_get_uniform(prog, name, (i32)cstr_len(name));
}

void Renderer::init(i32 w, i32 h) {
    viewportW = m_max(w, 1);
    viewportH = m_max(h, 1);

    progShadow = gl_create_program(SHADOW_VS, (i32)cstr_len(SHADOW_VS), SHADOW_FS, (i32)cstr_len(SHADOW_FS));
    progRsm = gl_create_program(RSM_VS, (i32)cstr_len(RSM_VS), RSM_FS, (i32)cstr_len(RSM_FS));
    progMain = gl_create_program(MAIN_VS, (i32)cstr_len(MAIN_VS), MAIN_FS, (i32)cstr_len(MAIN_FS));
    progParticle = gl_create_program(PARTICLE_VS, (i32)cstr_len(PARTICLE_VS), PARTICLE_FS, (i32)cstr_len(PARTICLE_FS));

    uSh_LightVP = getUni(progShadow, "uLightVP");
    uSh_Model   = getUni(progShadow, "uModel");

    uRsm_LightVP  = getUni(progRsm, "uLightVP");
    uRsm_Model    = getUni(progRsm, "uModel");
    uRsm_Tex      = getUni(progRsm, "uTex");
    uRsm_SunDir   = getUni(progRsm, "uSunDir");
    uRsm_SunColor = getUni(progRsm, "uSunColor");
    uRsm_Emissive = getUni(progRsm, "uEmissiveBoost");

    uM_VP         = getUni(progMain, "uVP");
    uM_Model      = getUni(progMain, "uModel");
    uM_LightVP    = getUni(progMain, "uLightVP");
    uM_InvLightVP = getUni(progMain, "uInvLightVP");
    uM_CamPos     = getUni(progMain, "uCamPos");
    uM_SunDir     = getUni(progMain, "uSunDir");
    uM_SunColor   = getUni(progMain, "uSunColor");
    uM_Tex        = getUni(progMain, "uTex");
    uM_ShadowMap  = getUni(progMain, "uShadowMap");
    uM_RsmFlux    = getUni(progMain, "uRsmFlux");
    uM_RsmNorm    = getUni(progMain, "uRsmNorm");
    uM_GiEnabled  = getUni(progMain, "uGiEnabled");
    uM_IsMarklin  = getUni(progMain, "uIsMarklin");
    uM_PointPos   = getUni(progMain, "uPointPos");
    uM_PointColor = getUni(progMain, "uPointColor");
    uM_PointCount = getUni(progMain, "uPointCount");
    uM_EffectMode     = getUni(progMain, "uEffectMode");
    uM_Highlight      = getUni(progMain, "uHighlightIntensity");
    uM_Time           = getUni(progMain, "uTime");
    uM_Emissive       = getUni(progMain, "uEmissiveBoost");
    uM_Alpha          = getUni(progMain, "uAlpha");
    uM_CutawayTarget  = getUni(progMain, "uCutawayTarget");
    uM_CutawayEnabled = getUni(progMain, "uCutawayEnabled");

    cutawayTarget = {0, 0, 0};
    cutawayRadius = 0.0f;

    uP_VP = getUni(progParticle, "uVP");

    shadowFbo = gl_create_shadow_fbo(2048);
    rsmFbo = gl_create_rsm_fbo(256);
    textures_init(texHandles);

    opaqueCmds.init();
    opaqueCmds.reserve(256);
    transpCmds.init();
    transpCmds.reserve(64);
    lights.init();
    lights.reserve(32);

    memset(particles, 0, sizeof(particles));
    nextParticle = 0;
    particleMB.init();
    particleMesh.handle = 0; particleMesh.indexCount = 0;
    chevronMB.init();
    chevronMesh.handle = 0; chevronMesh.indexCount = 0;

    // Warm afternoon Nordic sun streaming through the left bedroom window
    sunDir = Vec3(-0.62f, 0.72f, 0.31f).normalized();
    sunColor = Vec3(1.0f, 0.93f, 0.80f);
    Mat4 lView = Mat4::lookAt(sunDir * 24.0f, {0, 0, 0}, {0, 1, 0});
    Mat4 lProj = Mat4::ortho(-16.0f, 16.0f, -15.0f, 15.0f, 4.0f, 52.0f);
    lightVP = lProj * lView;
    lightVP.inverse(invLightVP);
    giEnabled = true;
    isMarklin = true;
    frameCount = 0;
    qualityLevel = 2;
    shadowDirty = true;
    rsmDirty = true;
    sceneDynamic = true;
}

void Renderer::resize(i32 w, i32 h) {
    viewportW = m_max(w, 1);
    viewportH = m_max(h, 1);
}

void Renderer::beginFrame() {
    opaqueCmds.clear();
    transpCmds.clear();
    lights.clear();
    chevronMB.clear();
    cutawayRadius = 0.0f;
}

void Renderer::markLightingDirty() {
    shadowDirty = true;
    rsmDirty = true;
}

void Renderer::setCutaway(const Vec3& target, f32 radius) {
    cutawayTarget = target;
    cutawayRadius = radius;
}

void Renderer::submit(const GpuMesh& mesh, TextureId texId, const Mat4& model,
                      i32 effectMode, f32 highlight, f32 emissive,
                      f32 alpha, bool castsShadow, bool transparent, bool cutaway) {
    if (mesh.handle == 0 || mesh.indexCount == 0) return;
    DrawCmd c;
    c.mesh = mesh.handle;
    c.tex = texHandles[texId];
    c.model = model;
    c.effectMode = effectMode;
    c.highlight = highlight;
    c.emissive = emissive;
    c.alpha = alpha;
    c.castsShadow = castsShadow;
    c.cutaway = cutaway;
    c.transparent = transparent || (alpha < 0.99f) || (effectMode == 2) || (effectMode == 3) || (effectMode == 5);
    if (c.transparent) transpCmds.push(c);
    else opaqueCmds.push(c);
}

void Renderer::addPointLight(const Vec3& pos, const Vec3& color, f32 radius) {
    lights.push({pos, color, radius});
}

void Renderer::spawnSteam(const Vec3& pos, const Vec3& vel, f32 size, f32 life, f32 alpha) {
    Particle& p = particles[nextParticle];
    nextParticle = (nextParticle + 1) % MAX_PARTICLES;
    p.pos = pos;
    p.vel = vel;
    p.color = {0.96f, 0.96f, 0.98f, alpha};
    p.size = size;
    p.grow = 0.07f;
    p.age = 0.0f;
    p.life = life;
    p.active = true;
}

void Renderer::clearChevrons() {
    chevronMB.clear();
}

void Renderer::addChevron3D(const Vec3& pos, const Vec3& fwd, f32 scale, const Vec4& col) {
    Vec3 f = Vec3(fwd.x, 0, fwd.z).normalized();
    Vec3 r = f.cross({0, 1, 0}).normalized();
    MatStyle st;
    st.color = col;
    st.roughness = 1.0f; // >0.5 signals solid glowing chevron mode in PARTICLE_FS
    st.metallic = 0.0f;
    st.uvScale = 1.0f;

    f32 w = 0.38f * scale;
    f32 len = 0.50f * scale;
    f32 thick = 0.14f * scale;
    Vec3 tip = pos + f * len;
    Vec3 leftOuter = pos - r * w;
    Vec3 rightOuter = pos + r * w;
    Vec3 innerTip = pos + f * (len - thick * 1.4f);
    Vec3 leftInner = pos - r * (w - thick) - f * (thick * 0.4f);
    Vec3 rightInner = pos + r * (w - thick) - f * (thick * 0.4f);

    u32 b = (u32)chevronMB.verts.size();
    chevronMB.addVert(leftOuter, {0,1,0}, {0,0}, st);
    chevronMB.addVert(tip, {0,1,0}, {0.5f,1}, st);
    chevronMB.addVert(innerTip, {0,1,0}, {0.5f,0.7f}, st);
    chevronMB.addVert(leftInner, {0,1,0}, {0.1f,0}, st);
    chevronMB.addTri(b, b + 1, b + 2);
    chevronMB.addTri(b, b + 2, b + 3);

    b = (u32)chevronMB.verts.size();
    chevronMB.addVert(tip, {0,1,0}, {0.5f,1}, st);
    chevronMB.addVert(rightOuter, {0,1,0}, {1,0}, st);
    chevronMB.addVert(rightInner, {0,1,0}, {0.9f,0}, st);
    chevronMB.addVert(innerTip, {0,1,0}, {0.5f,0.7f}, st);
    chevronMB.addTri(b, b + 1, b + 2);
    chevronMB.addTri(b, b + 2, b + 3);
}

void Renderer::updateParticles(f32 dt, const Vec3& camPos, f32 time) {
    particleMB.clear();
    Vec3 fwd = (camPos * -1.0f);
    (void)fwd;

    // Build billboards using simple world-up/right camera basis from current camera
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        Particle& p = particles[i];
        if (!p.active) continue;
        p.age += dt;
        if (p.age >= p.life) { p.active = false; continue; }
        p.pos += p.vel * dt;
        p.vel.x *= (1.0f - dt * 1.1f);
        p.vel.z *= (1.0f - dt * 1.1f);
        p.vel.y += 0.04f * dt;
        p.size += p.grow * dt;

        f32 lifeT = p.age / p.life;
        f32 distToCam = (camPos - p.pos).length();
        f32 camFade = m_clamp((distToCam - 0.55f) / 0.55f, 0.0f, 1.0f);
        f32 alpha = p.color.w * (1.0f - lifeT) * (lifeT < 0.12f ? (lifeT / 0.12f) : 1.0f) * camFade;
        if (alpha <= 0.01f) continue;

        Vec3 toCam = (camPos - p.pos).normalized();
        Vec3 right = Vec3(0, 1, 0).cross(toCam);
        if (right.lengthSq() < 1e-4f) right = {1, 0, 0};
        else right = right.normalized();
        Vec3 up = toCam.cross(right).normalized();

        f32 hs = p.size * 0.5f;
        MatStyle st;
        st.color = {p.color.x, p.color.y, p.color.z, alpha};
        st.roughness = 0.0f; // soft sphere
        st.metallic = 0.0f;
        st.uvScale = 1.0f;

        u32 base = (u32)particleMB.verts.size();
        particleMB.addVert(p.pos - right * hs - up * hs, toCam, {0, 0}, st);
        particleMB.addVert(p.pos + right * hs - up * hs, toCam, {1, 0}, st);
        particleMB.addVert(p.pos + right * hs + up * hs, toCam, {1, 1}, st);
        particleMB.addVert(p.pos - right * hs + up * hs, toCam, {0, 1}, st);
        particleMB.addTri(base, base + 1, base + 2);
        particleMB.addTri(base, base + 2, base + 3);
    }

    // Add gentle floating sunlit dust motes in the bedroom sunbeam
    for (int i = 0; i < 24; ++i) {
        f32 fi = (f32)i;
        Vec3 dp(
            m_sinf(time * 0.18f + fi * 2.13f) * 8.5f,
            1.4f + m_fmodf(fi * 0.71f + time * 0.06f, 6.5f),
            m_cosf(time * 0.14f + fi * 1.67f) * 7.5f
        );
        Vec3 toCam = (camPos - dp).normalized();
        Vec3 right = Vec3(0, 1, 0).cross(toCam);
        if (right.lengthSq() < 1e-4f) right = {1, 0, 0};
        else right = right.normalized();
        Vec3 up = toCam.cross(right).normalized();
        f32 hs = 0.045f + 0.02f * m_sinf(time * 1.5f + fi);
        f32 a = 0.18f + 0.10f * m_sinf(time * 0.9f + fi * 3.1f);
        MatStyle st = {{1.0f, 0.95f, 0.80f, a}, 0.0f, 0.0f, 1.0f};
        u32 base = (u32)particleMB.verts.size();
        particleMB.addVert(dp - right * hs - up * hs, toCam, {0, 0}, st);
        particleMB.addVert(dp + right * hs - up * hs, toCam, {1, 0}, st);
        particleMB.addVert(dp + right * hs + up * hs, toCam, {1, 1}, st);
        particleMB.addVert(dp - right * hs + up * hs, toCam, {0, 1}, st);
        particleMB.addTri(base, base + 1, base + 2);
        particleMB.addTri(base, base + 2, base + 3);
    }

    particleMB.updateGpu(particleMesh);
    if (!chevronMB.verts.empty()) {
        chevronMB.updateGpu(chevronMesh);
    }
}

void Renderer::render(const CameraData& cam, f32 time) {
    ++frameCount;

    // Insertion-sort opaque draw calls by texture handle to minimize texture rebinds
    for (usize i = 1; i < opaqueCmds.size(); ++i) {
        DrawCmd key = opaqueCmds[i];
        usize j = i;
        while (j > 0 && opaqueCmds[j - 1].tex > key.tex) {
            opaqueCmds[j] = opaqueCmds[j - 1];
            --j;
        }
        opaqueCmds[j] = key;
    }

    // --- Pass 1: 2048x2048 Directional Shadow Map (cached when scene is static) ---
    bool runShadow = shadowDirty || (frameCount <= 2) ||
                     (sceneDynamic && (qualityLevel > 0 || (frameCount & 1) == 0));
    if (runShadow) {
        gl_bind_shadow_fbo(shadowFbo, 2048);
        gl_set_state(1, 1, 0, 1, 1); // depth test, depth write, no blend, cull back, poly offset
        gl_clear(1, 1, 1, 1, 1);
        gl_use_program(progShadow);
        gl_uniform_mat4(uSh_LightVP, lightVP.m);

        for (usize i = 0; i < opaqueCmds.size(); ++i) {
            const DrawCmd& c = opaqueCmds[i];
            if (!c.castsShadow) continue;
            gl_uniform_mat4(uSh_Model, c.model.m);
            gl_draw_mesh(c.mesh);
        }
        // Keep shadows casting even when tunnels/buildings turn see-through
        for (usize i = 0; i < transpCmds.size(); ++i) {
            const DrawCmd& c = transpCmds[i];
            if (!c.castsShadow) continue;
            gl_uniform_mat4(uSh_Model, c.model.m);
            gl_draw_mesh(c.mesh);
        }
        shadowDirty = false;
    }

    // --- Pass 1b: 256x256 Reflective Shadow Map (RSM) Global Illumination Pass (throttled/cached) ---
    if (giEnabled && rsmFbo != 0) {
        bool runRsm = rsmDirty || (frameCount <= 2) || (sceneDynamic && (frameCount % 3 == 0));
        if (runRsm) {
            gl_bind_rsm_fbo(rsmFbo, 256);
            gl_set_state(1, 1, 0, 1, 0);
            gl_clear(0, 0, 0, 0, 0);
            gl_use_program(progRsm);
            gl_uniform_mat4(uRsm_LightVP, lightVP.m);
            gl_uniform3f(uRsm_SunDir, sunDir.x, sunDir.y, sunDir.z);
            gl_uniform3f(uRsm_SunColor, sunColor.x, sunColor.y, sunColor.z);
            gl_uniform1i(uRsm_Tex, 0);

            i32 lastRsmTex = -1;
            f32 lastRsmEm = -1.0f;
            for (usize i = 0; i < opaqueCmds.size(); ++i) {
                const DrawCmd& c = opaqueCmds[i];
                if (c.tex != lastRsmTex) { gl_bind_texture(0, c.tex); lastRsmTex = c.tex; }
                gl_uniform_mat4(uRsm_Model, c.model.m);
                if (c.emissive != lastRsmEm) { gl_uniform1f(uRsm_Emissive, c.emissive); lastRsmEm = c.emissive; }
                gl_draw_mesh(c.mesh);
            }
            gl_finish_rsm_and_bind_tex(rsmFbo, 2, 3);
            rsmDirty = false;
        }
    }

    // --- Pass 2: Main Forward PBR-Lite + Global Illumination Scene ---
    gl_bind_default_fb(viewportW, viewportH);
    gl_set_state(1, 1, 0, 1, 0);
    gl_clear(0.56f, 0.64f, 0.74f, 1.0f, 0);
    gl_use_program(progMain);

    gl_uniform_mat4(uM_VP, cam.vp.m);
    gl_uniform_mat4(uM_LightVP, lightVP.m);
    gl_uniform_mat4(uM_InvLightVP, invLightVP.m);
    gl_uniform3f(uM_CamPos, cam.pos.x, cam.pos.y, cam.pos.z);
    gl_uniform3f(uM_SunDir, sunDir.x, sunDir.y, sunDir.z);
    gl_uniform3f(uM_SunColor, sunColor.x, sunColor.y, sunColor.z);
    gl_uniform1f(uM_Time, time);
    gl_uniform4f(uM_CutawayTarget, cutawayTarget.x, cutawayTarget.y, cutawayTarget.z, cutawayRadius);
    gl_uniform1i(uM_CutawayEnabled, 0);
    gl_uniform1i(uM_GiEnabled, giEnabled ? 1 : 0);
    gl_uniform1i(uM_IsMarklin, isMarklin ? 1 : 0);

    gl_bind_shadow_tex(1, shadowFbo);
    gl_uniform1i(uM_ShadowMap, 1);
    gl_uniform1i(uM_RsmFlux, 2);
    gl_uniform1i(uM_RsmNorm, 3);
    gl_uniform1i(uM_Tex, 0);

    // Select up to 8 closest/highest priority point lights
    f32 pPos[8 * 3];
    f32 pCol[8 * 4];
    int pCount = 0;
    Vec3 focus = cam.target;
    int totalL = (int)lights.size();
    bool used[64];
    memset(used, 0, sizeof(used));
    int limit = m_min(totalL, 64);
    for (int k = 0; k < 8 && k < limit; ++k) {
        int best = -1;
        f32 bestDist = 1e20f;
        for (int j = 0; j < limit; ++j) {
            if (used[j]) continue;
            f32 d = (lights[j].pos - focus).lengthSq() / m_max(lights[j].radius * 0.25f, 1.0f);
            if (d < bestDist) { bestDist = d; best = j; }
        }
        if (best < 0) break;
        used[best] = true;
        pPos[pCount * 3 + 0] = lights[best].pos.x;
        pPos[pCount * 3 + 1] = lights[best].pos.y;
        pPos[pCount * 3 + 2] = lights[best].pos.z;
        pCol[pCount * 4 + 0] = lights[best].color.x;
        pCol[pCount * 4 + 1] = lights[best].color.y;
        pCol[pCount * 4 + 2] = lights[best].color.z;
        pCol[pCount * 4 + 3] = lights[best].radius;
        ++pCount;
    }
    gl_uniform1i(uM_PointCount, pCount);
    if (pCount > 0) {
        gl_uniform_3fv(uM_PointPos, pPos, pCount);
        gl_uniform_4fv(uM_PointColor, pCol, pCount);
    }

    // Opaque draw calls with uniform state deduplication
    i32 lastTex = -1;
    i32 lastCut = 0;
    i32 lastEffect = -999;
    f32 lastHighlight = -1.0f;
    f32 lastEmissive = -1.0f;
    f32 lastAlpha = -1.0f;
    for (usize i = 0; i < opaqueCmds.size(); ++i) {
        const DrawCmd& c = opaqueCmds[i];
        if (c.tex != lastTex) { gl_bind_texture(0, c.tex); lastTex = c.tex; }
        i32 wantCut = c.cutaway ? 1 : 0;
        if (wantCut != lastCut) { gl_uniform1i(uM_CutawayEnabled, wantCut); lastCut = wantCut; }
        gl_uniform_mat4(uM_Model, c.model.m);
        if (c.effectMode != lastEffect) { gl_uniform1i(uM_EffectMode, c.effectMode); lastEffect = c.effectMode; }
        if (c.highlight != lastHighlight) { gl_uniform1f(uM_Highlight, c.highlight); lastHighlight = c.highlight; }
        if (c.emissive != lastEmissive) { gl_uniform1f(uM_Emissive, c.emissive); lastEmissive = c.emissive; }
        if (c.alpha != lastAlpha) { gl_uniform1f(uM_Alpha, c.alpha); lastAlpha = c.alpha; }
        gl_draw_mesh(c.mesh);
    }
    if (lastCut != 0) gl_uniform1i(uM_CutawayEnabled, 0);

    // --- Pass 3: Transparent Ghosts/Glows first, then Back-Face-Culled See-Through Occluders ---
    if (!transpCmds.empty()) {
        gl_set_state(1, 0, 1, 0, 0); // depth test, no depth write, alpha blend, no cull
        bool hasOccl = false;
        for (usize i = 0; i < transpCmds.size(); ++i) {
            const DrawCmd& c = transpCmds[i];
            if (c.effectMode == 5) { hasOccl = true; continue; }
            if (c.tex != lastTex) { gl_bind_texture(0, c.tex); lastTex = c.tex; }
            gl_uniform_mat4(uM_Model, c.model.m);
            if (c.effectMode != lastEffect) { gl_uniform1i(uM_EffectMode, c.effectMode); lastEffect = c.effectMode; }
            if (c.highlight != lastHighlight) { gl_uniform1f(uM_Highlight, c.highlight); lastHighlight = c.highlight; }
            if (c.emissive != lastEmissive) { gl_uniform1f(uM_Emissive, c.emissive); lastEmissive = c.emissive; }
            if (c.alpha != lastAlpha) { gl_uniform1f(uM_Alpha, c.alpha); lastAlpha = c.alpha; }
            gl_draw_mesh(c.mesh);
        }
        if (hasOccl) {
            gl_set_state(1, 0, 1, 1, 0); // cull back faces so translucent walls don't double-blend!
            for (usize i = 0; i < transpCmds.size(); ++i) {
                const DrawCmd& c = transpCmds[i];
                if (c.effectMode != 5) continue;
                if (c.tex != lastTex) { gl_bind_texture(0, c.tex); lastTex = c.tex; }
                gl_uniform_mat4(uM_Model, c.model.m);
                if (c.effectMode != lastEffect) { gl_uniform1i(uM_EffectMode, c.effectMode); lastEffect = c.effectMode; }
                if (c.highlight != lastHighlight) { gl_uniform1f(uM_Highlight, c.highlight); lastHighlight = c.highlight; }
                if (c.emissive != lastEmissive) { gl_uniform1f(uM_Emissive, c.emissive); lastEmissive = c.emissive; }
                if (c.alpha != lastAlpha) { gl_uniform1f(uM_Alpha, c.alpha); lastAlpha = c.alpha; }
                gl_draw_mesh(c.mesh);
            }
        }
    }

    // --- Pass 4: 3D Junction Chevrons & Steam/Dust Particles ---
    gl_use_program(progParticle);
    gl_uniform_mat4(uP_VP, cam.vp.m);
    gl_set_state(1, 0, 1, 0, 0);
    if (!chevronMB.verts.empty() && chevronMesh.handle != 0) {
        gl_draw_mesh(chevronMesh.handle);
    }
    if (!particleMB.verts.empty() && particleMesh.handle != 0) {
        gl_draw_mesh(particleMesh.handle);
    }

    gl_set_state(1, 1, 0, 1, 0);
}
