#pragma once

// GLSL ES 3.00 shaders for our custom WebGL2 forward renderer.
// Features: 2048x2048 3x3 PCF directional shadows, hemisphere ambient,
// 8 dynamic point lights, PBR-lite GGX-inspired metallic/roughness shading,
// Fresnel highlight/ghost modes, ACES filmic tone mapping, and sRGB output.

static const char* SHADOW_VS = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uLightVP;
uniform mat4 uModel;
void main() {
    gl_Position = uLightVP * uModel * vec4(aPos, 1.0);
}
)";

static const char* SHADOW_FS = R"(#version 300 es
precision highp float;
void main() {
    // Depth written automatically to shadow texture
}
)";

// Reflective Shadow Map (RSM) MRT shader: renders sunlit + emissive radiant flux
// (plus normalized light-space depth in alpha) and world normals for single-bounce GI.
static const char* RSM_VS = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNorm;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;

uniform mat4 uLightVP;
uniform mat4 uModel;

out vec3 vWorldNorm;
out vec2 vUV;
out vec4 vColor;
out float vLightDepth;

void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vec4 lp = uLightVP * wp;
    vWorldNorm = normalize(mat3(uModel) * aNorm);
    vUV = aUV;
    vColor = aColor;
    vLightDepth = lp.z * 0.5 + 0.5;
    gl_Position = lp;
}
)";

static const char* RSM_FS = R"(#version 300 es
precision highp float;

in vec3 vWorldNorm;
in vec2 vUV;
in vec4 vColor;
in float vLightDepth;

uniform sampler2D uTex;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform float uEmissiveBoost;

layout(location = 0) out vec4 outFlux;
layout(location = 1) out vec4 outNorm;

void main() {
    vec3 N = normalize(vWorldNorm);
    vec3 L = normalize(uSunDir);
    float NdotL = max(dot(N, L), 0.0);
    vec4 texCol = texture(uTex, vUV);
    vec3 baseSRGB = texCol.rgb * vColor.rgb;
    vec3 albedo = pow(max(baseSRGB, vec3(0.0001)), vec3(2.2));
    vec3 fluxLin = albedo * uSunColor * (0.14 + 0.86 * NdotL) + albedo * uEmissiveBoost * 0.55;
    // Soft Reinhard-style compression + sRGB encoding keeps RGBA8 MRT free of harsh clipping
    vec3 fluxEnc = pow(clamp(fluxLin / (1.0 + fluxLin * 0.25), 0.0, 1.0), vec3(1.0 / 2.2));
    outFlux = vec4(fluxEnc, clamp(vLightDepth, 0.0, 1.0));
    outNorm = vec4(N * 0.5 + 0.5, 1.0);
}
)";

static const char* MAIN_VS = R"(#version 300 es
precision highp float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNorm;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;
layout(location = 4) in vec2 aMat; // x = roughness, y = metallic

uniform mat4 uVP;
uniform mat4 uModel;
uniform mat4 uLightVP;

out vec3 vWorldPos;
out vec3 vWorldNorm;
out vec2 vUV;
out vec4 vColor;
out vec2 vMat;
out vec4 vLightPos;

void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    // Uniform-scale-safe normal transform (cofactor of 3x3 for non-uniform scale)
    mat3 m3 = mat3(uModel);
    vWorldNorm = normalize(m3 * aNorm);
    vUV = aUV;
    vColor = aColor;
    vMat = aMat;
    vLightPos = uLightVP * wp;
    gl_Position = uVP * wp;
}
)";

static const char* MAIN_FS = R"(#version 300 es
precision highp float;

in vec3 vWorldPos;
in vec3 vWorldNorm;
in vec2 vUV;
in vec4 vColor;
in vec2 vMat;
in vec4 vLightPos;

uniform sampler2D uTex;
uniform sampler2D uShadowMap;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uPointPos[8];
uniform vec4 uPointColor[8]; // rgb = color*intensity, w = radius
uniform int uPointCount;
uniform int uEffectMode; // 0=normal, 1=loco highlight, 2=ghost valid, 3=ghost invalid, 4=delete hover
uniform float uHighlightIntensity;
uniform float uTime;
uniform float uEmissiveBoost;
uniform float uAlpha;
uniform vec4 uCutawayTarget; // xyz = target world pos, w = cutaway radius (0 = disabled)
uniform int uCutawayEnabled; // 1 = apply dithered cutaway cone (room walls/furniture)
uniform mat4 uInvLightVP;
uniform sampler2D uRsmFlux;
uniform sampler2D uRsmNorm;
uniform int uGiEnabled;
uniform int uIsMarklin;

out vec4 fragColor;

float bayer4x4(vec2 p) {
    ivec2 ip = ivec2(mod(p, 4.0));
    int idx = ip.y * 4 + ip.x;
    float m[16] = float[16](
         0.0,  8.0,  2.0, 10.0,
        12.0,  4.0, 14.0,  6.0,
         3.0, 11.0,  1.0,  9.0,
        15.0,  7.0, 13.0,  5.0
    );
    return (m[idx] + 0.5) / 16.0;
}

float calcShadow(vec4 lightPos, vec3 norm, vec3 lightDir) {
    vec3 proj = lightPos.xyz / lightPos.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0) {
        return 1.0;
    }
    float bias = max(0.0022 * (1.0 - max(dot(norm, lightDir), 0.0)), 0.00055);
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float d = texture(uShadowMap, proj.xy + vec2(float(x), float(y)) * texel * 1.45).r;
            shadow += (proj.z - bias <= d) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

// Wide diagonal shadow-map occlusion probe for deeply sheltered interiors (tunnels, canopies, viaducts)
float calcMacroSkyAO(vec4 lightPos, vec3 norm, vec3 lightDir) {
    vec3 proj = lightPos.xyz / lightPos.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0) {
        return 1.0;
    }
    float bias = max(0.004 * (1.0 - max(dot(norm, lightDir), 0.0)), 0.0015);
    vec2 off = vec2(14.0) / vec2(textureSize(uShadowMap, 0));
    float vis = 0.0;
    vis += (proj.z - bias <= texture(uShadowMap, proj.xy + vec2( off.x,  off.y)).r) ? 1.0 : 0.0;
    vis += (proj.z - bias <= texture(uShadowMap, proj.xy + vec2(-off.x,  off.y)).r) ? 1.0 : 0.0;
    vis += (proj.z - bias <= texture(uShadowMap, proj.xy + vec2( off.x, -off.y)).r) ? 1.0 : 0.0;
    vis += (proj.z - bias <= texture(uShadowMap, proj.xy + vec2(-off.x, -off.y)).r) ? 1.0 : 0.0;
    return vis * 0.25;
}

// 6-axis Ambient Cube radiosity modeling the sunlit 1990s Swedish bedroom
vec3 evalRoomRadiosity(vec3 dir, vec3 worldPos) {
    vec3 w = dir * dir;
    // +Y: warm-white ceiling with subtle glow from central hanging lamp (0, 16.5, 0)
    float lampDist = length(worldPos.xz);
    float lampBoost = exp(-lampDist * lampDist * 0.012) * 0.14;
    vec3 cTop = vec3(0.56, 0.56, 0.58) + vec3(0.28, 0.22, 0.12) * lampBoost;

    // -Y: smooth blend between Märklin olive-moss grass bounce and warm pinewood floor bounce
    float onBoardX = 1.0 - smoothstep(9.6, 10.9, abs(worldPos.x));
    float onBoardZ = 1.0 - smoothstep(7.6, 8.9, abs(worldPos.z));
    float onGrass = float(uIsMarklin) * onBoardX * onBoardZ;
    vec3 cBot = mix(vec3(0.46, 0.35, 0.21), vec3(0.24, 0.30, 0.15), onGrass);

    // -X: bright cool Nordic daylight window; +X: warm bounced opposite wall
    float winProx = 1.0 - smoothstep(-16.0, 10.0, worldPos.x);
    vec3 cNegX = vec3(0.62, 0.70, 0.80) * (0.90 + 0.24 * winProx);
    vec3 cPosX = vec3(0.42, 0.44, 0.48);

    // -Z: warm pine backboard / back bedroom wall; +Z: front striped bedroom wall
    vec3 cNegZ = vec3(0.46, 0.42, 0.36);
    vec3 cPosZ = vec3(0.36, 0.39, 0.44);

    vec3 colY = dir.y >= 0.0 ? cTop : cBot;
    vec3 colX = dir.x >= 0.0 ? cPosX : cNegX;
    vec3 colZ = dir.z >= 0.0 ? cPosZ : cNegZ;
    return w.x * colX + w.y * colY + w.z * colZ;
}

// Single-bounce indirect color-bleed gather from the 256x256 mipmapped Reflective Shadow Map
vec3 calcRsmGI(vec3 worldPos, vec3 N, vec4 lightPos) {
    vec3 proj = lightPos.xyz / lightPos.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0 || proj.x < 0.01 || proj.x > 0.99 || proj.y < 0.01 || proj.y > 0.99) {
        return vec3(0.0);
    }

    // 12 precomputed Vogel-disk taps spanning near/mid/far radii across mip levels 1, 2, 3
    vec2 taps[12] = vec2[12](
        vec2( 0.016,  0.000), vec2(-0.015,  0.014), vec2( 0.002, -0.025), vec2( 0.026,  0.018),
        vec2(-0.036, -0.006), vec2( 0.014,  0.044), vec2( 0.046, -0.028), vec2(-0.048,  0.034),
        vec2(-0.012, -0.068), vec2( 0.072,  0.022), vec2(-0.066, -0.056), vec2( 0.028,  0.088)
    );
    float mips[12] = float[12](
        1.0, 1.0, 1.0, 1.0,
        2.0, 2.0, 2.0, 2.0,
        3.0, 3.0, 3.0, 3.0
    );
    float weights[12] = float[12](
        0.80, 0.80, 0.85, 0.85,
        1.10, 1.10, 1.15, 1.15,
        1.45, 1.45, 1.50, 1.50
    );

    vec3 sum = vec3(0.0);
    float wSum = 0.0;
    for (int i = 0; i < 12; ++i) {
        vec2 suv = proj.xy + taps[i];
        if (suv.x < 0.0 || suv.x > 1.0 || suv.y < 0.0 || suv.y > 1.0) continue;
        vec4 fSample = textureLod(uRsmFlux, suv, mips[i]);
        vec3 vplNorm = normalize(textureLod(uRsmNorm, suv, mips[i]).rgb * 2.0 - 1.0);

        // Reconstruct VPL world position from light-space UV & stored depth
        vec4 ndc = vec4(suv * 2.0 - 1.0, fSample.a * 2.0 - 1.0, 1.0);
        vec4 wp4 = uInvLightVP * ndc;
        vec3 vplPos = wp4.xyz / max(wp4.w, 1e-4);

        vec3 toVpl = vplPos - worldPos;
        float distSq = dot(toVpl, toVpl);
        float dist = sqrt(max(distSq, 1e-4));
        vec3 dir = toVpl / dist;

        float recv = max(dot(N, dir), 0.0);
        float emit = max(dot(vplNorm, -dir), 0.0);
        // Gentle attenuation prevents self-glowing hotspots while preserving rich local color bleed
        float nearFade = smoothstep(0.08, 0.42, dist);
        float atten = 1.0 / (0.35 + distSq * 0.65);
        float w = weights[i] * emit * recv * atten * nearFade;

        vec3 fluxLin = pow(max(fSample.rgb, vec3(0.0)), vec3(2.2));
        // Uncompress gentle soft clamp from RSM_FS
        fluxLin = fluxLin / max(vec3(1.0) - fluxLin * 0.25, vec3(0.25));
        sum += fluxLin * w;
        wSum += weights[i];
    }
    return (wSum > 0.0) ? (sum / wSum) * 2.15 : vec3(0.0);
}

vec3 evalLight(vec3 N, vec3 V, vec3 L, vec3 lightCol, vec3 albedo, float roughness, float metallic) {
    float NdotL = max(dot(N, L), 0.0);
    if (NdotL <= 0.0) return vec3(0.0);
    vec3 H = normalize(L + V);
    float NdotH = max(dot(N, H), 0.0);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);

    float rough = clamp(roughness, 0.06, 0.98);
    float shininess = mix(128.0, 4.0, rough * rough);
    float specNorm = (shininess + 2.0) / 8.0;
    float spec = pow(NdotH, shininess) * specNorm * mix(0.28, 1.0, metallic + (1.0 - rough) * 0.35);

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return (kD * albedo / 3.14159265 + F * spec * 0.35) * lightCol * NdotL;
}

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    // Ordered-dither cutaway window for bedroom walls/furniture blocking the camera-to-focus sightline
    if (uCutawayEnabled == 1 && uCutawayTarget.w > 0.0) {
        vec3 camToTarget = uCutawayTarget.xyz - uCamPos;
        float targetDist = length(camToTarget);
        vec3 camDir = camToTarget / max(targetDist, 0.001);
        float proj = dot(vWorldPos - uCamPos, camDir);
        if (proj > 0.05 && proj < targetDist - 0.16) {
            float perpDist = length(vWorldPos - (uCamPos + camDir * proj));
            float rad = uCutawayTarget.w * mix(0.65, 1.0, clamp(proj / max(targetDist, 0.001), 0.0, 1.0));
            float cut = (1.0 - smoothstep(rad * 0.45, rad, perpDist))
                      * smoothstep(targetDist - 0.04, targetDist - 0.28, proj)
                      * smoothstep(0.02, 0.25, proj);
            if (cut * 0.88 > bayer4x4(gl_FragCoord.xy)) discard;
        }
    }

    vec4 texCol = texture(uTex, vUV);
    // Convert sampled sRGB texture + vertex color to linear space
    vec3 baseSRGB = texCol.rgb * vColor.rgb;
    vec3 albedo = pow(max(baseSRGB, vec3(0.0001)), vec3(2.2));
    float alpha = texCol.a * vColor.a * uAlpha;

    vec3 N = normalize(vWorldNorm);
    vec3 V = normalize(uCamPos - vWorldPos);
    float camDist = length(uCamPos - vWorldPos);
    float roughness = clamp(vMat.x, 0.05, 1.0);
    float metallic = clamp(vMat.y, 0.0, 1.0);

    // Safe screen-space derivative micro-bump from texture luminance (gives roofs/brick/grass/asphalt crisp relief!)
    float bumpFade = (1.0 - smoothstep(6.0, 14.0, camDist)) * (1.0 - metallic * 0.85);
    if (bumpFade > 0.02 && uEffectMode == 0 && uEmissiveBoost <= 0.0) {
        float luma = dot(texCol.rgb, vec3(0.299, 0.587, 0.114));
        vec3 dPdx = dFdx(vWorldPos);
        vec3 dPdy = dFdy(vWorldPos);
        float dHdx = dFdx(luma);
        float dHdy = dFdy(luma);
        vec3 r1 = cross(dPdy, N);
        vec3 r2 = cross(N, dPdx);
        float det = dot(dPdx, r1);
        if (abs(det) > 1e-6) {
            vec3 surfGrad = (r1 * dHdx + r2 * dHdy) / det;
            float gLen = length(surfGrad);
            float maxG = 1.8;
            if (gLen > maxG) surfGrad *= (maxG / gLen);
            N = normalize(N - surfGrad * (0.16 * bumpFade));
        }
    }

    // Zero-cost ground contact Ambient Occlusion where vertical walls/structures meet y = 0
    float isVert = 1.0 - abs(vWorldNorm.y);
    float contactAO = mix(1.0, 0.66 + 0.34 * smoothstep(0.0, 0.22, max(vWorldPos.y, 0.0)), isVert);

    // Soft diffused indoor daylight streaming from bedroom window
    vec3 L = normalize(uSunDir);
    float shadow = calcShadow(vLightPos, N, L);
    float litFactor = mix(0.30, 1.0, shadow);
    vec3 R = reflect(-V, N);
    vec3 color;

    if (uGiEnabled == 1) {
        float eaveAO = mix(0.76, 1.0, smoothstep(-0.6, 0.1, N.y));
        float giAO = contactAO * eaveAO;
        float macroOcc = calcMacroSkyAO(vLightPos, N, L);
        float skyAO = mix(0.46, 1.0, macroOcc);
        vec3 rsmBounce = (uEffectMode == 0) ? calcRsmGI(vWorldPos, N, vLightPos) : vec3(0.0);

        color = evalLight(N, V, L, uSunColor * 1.70, albedo, roughness, metallic) * litFactor * giAO;
        vec3 radDiff = evalRoomRadiosity(N, vWorldPos) * albedo * (1.0 - metallic * 0.45) * 0.84 * skyAO * giAO;
        vec3 giBounce = rsmBounce * albedo * (1.0 - metallic * 0.50) * giAO;
        vec3 radSpec = evalRoomRadiosity(R, vWorldPos) * mix(0.03, 0.56, metallic) * (1.0 - roughness * 0.70) * skyAO * giAO;
        color += radDiff + giBounce + radSpec;
    } else {
        color = evalLight(N, V, L, uSunColor * 1.85, albedo, roughness, metallic) * litFactor * contactAO;

        // Warm-neutral indoor hemisphere ambient (non-GI fallback)
        float hemi = N.y * 0.5 + 0.5;
        vec3 skyAmb = vec3(0.54, 0.56, 0.60);
        vec3 groundAmb = vec3(0.32, 0.28, 0.22);
        vec3 ambient = mix(groundAmb, skyAmb, hemi) * albedo * (1.0 - metallic * 0.45) * contactAO;
        float envUp = R.y * 0.5 + 0.5;
        vec3 envCol = mix(vec3(0.24, 0.21, 0.18), vec3(0.75, 0.80, 0.88), envUp);
        ambient += envCol * mix(0.02, 0.52, metallic) * (1.0 - roughness * 0.72) * contactAO;
        color += ambient;
    }

    // Dynamic point lights (ceiling lamp, loco headlights, streetlights, signals)
    for (int i = 0; i < 8; ++i) {
        if (i >= uPointCount) break;
        vec3 toL = uPointPos[i] - vWorldPos;
        float dist = length(toL);
        float radius = max(uPointColor[i].w, 0.5);
        if (dist < radius) {
            float att = 1.0 - (dist / radius);
            att = att * att * (1.0 / (1.0 + 0.08 * dist * dist));
            color += evalLight(N, V, toL / max(dist, 0.001), uPointColor[i].rgb * att * 2.5, albedo, roughness, metallic);
        }
    }

    // Gentle distance fog tuned for cozy sunlit bedroom scale
    float fog = clamp((camDist - 26.0) / 36.0, 0.0, 0.35);
    vec3 fogColor = vec3(0.50, 0.54, 0.62);
    color = mix(color, fogColor, fog);

    // Emissive boost for headlights, glowing CRT, signals, windows
    if (uEmissiveBoost > 0.0) {
        color += albedo * uEmissiveBoost;
    }

    // Special visual modes: locomotive highlight pulse, ghost preview, delete hover, see-through occluder
    if (uEffectMode == 1) {
        float pulse = 0.55 + 0.45 * sin(uTime * 5.2);
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.2);
        float k = (0.30 + 0.70 * uHighlightIntensity) * (0.65 + 0.35 * pulse);
        vec3 glowCol = mix(vec3(1.0, 0.72, 0.14), vec3(1.0, 0.96, 0.55), uHighlightIntensity);
        color += glowCol * (0.28 + 1.35 * fresnel) * k;
    } else if (uEffectMode == 2) {
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.0);
        color = mix(color, vec3(0.18, 0.95, 0.52), 0.32 + 0.35 * fresnel);
        alpha = min(alpha, 0.72);
    } else if (uEffectMode == 3) {
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.0);
        color = mix(color, vec3(1.0, 0.22, 0.20), 0.42 + 0.30 * fresnel);
        alpha = min(alpha, 0.68);
    } else if (uEffectMode == 4) {
        float pulse = 0.5 + 0.5 * sin(uTime * 10.0);
        color = mix(color, vec3(1.0, 0.16, 0.14), 0.45 + 0.22 * pulse);
    } else if (uEffectMode == 5) {
        // Smooth glassy see-through occluder with subtle Fresnel silhouette edge
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.2);
        color = mix(color, vec3(0.76, 0.88, 1.0), 0.12 + 0.30 * fresnel);
        alpha = clamp(uAlpha * (0.62 + 1.45 * fresnel), 0.08, 0.68);
    }

    // ACES filmic tone mapping + sRGB gamma encode
    vec3 mapped = acesToneMap(color * 1.08);
    mapped = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
    fragColor = vec4(mapped, alpha);
}
)";

// Billboard particle & additive glow shader (steam puffs, sunbeam dust, junction chevrons)
static const char* PARTICLE_VS = R"(#version 300 es
precision highp float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNorm;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;
layout(location = 4) in vec2 aMat; // x = softMode (0=soft sphere, 1=chevron/solid)

uniform mat4 uVP;

out vec2 vUV;
out vec4 vColor;
out float vMode;

void main() {
    vUV = aUV;
    vColor = aColor;
    vMode = aMat.x;
    gl_Position = uVP * vec4(aPos, 1.0);
}
)";

static const char* PARTICLE_FS = R"(#version 300 es
precision highp float;

in vec2 vUV;
in vec4 vColor;
in float vMode;

out vec4 fragColor;

void main() {
    if (vMode > 0.5) {
        // Crisp glowing chevron / directional arrow in 3D space
        fragColor = vColor;
        return;
    }
    vec2 p = vUV * 2.0 - 1.0;
    float r2 = dot(p, p);
    if (r2 > 1.0) discard;
    float falloff = pow(1.0 - r2, 1.8);
    fragColor = vec4(vColor.rgb, vColor.a * falloff);
}
)";
