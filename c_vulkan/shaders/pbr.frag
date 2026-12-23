#version 450

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in vec3 inWorldNormal;

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 bulbLight;    // xyz = world pos, w = intensity
} frame;

layout(push_constant) uniform Push {
    mat4 model;
    vec4 baseColor;    // rgb = albedo, a = opacity
    vec4 emissive;     // rgb = emissive color, a = intensity
    vec4 matParams;    // x = roughness, y = metallic, z = mode (>0.5 glass, -1.5..-0.5 cloud/SSS, <-1.5 floor/grid fade), w = unlit
} pc;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;
const vec3 BG_SRGB = vec3(0.028, 0.045, 0.095);

// Pre-normalized constant studio softbox & directional light vectors (avoids per-pixel normalize/sqrt)
const vec3 ENV_L0 = vec3(0.0, 0.9345819, 0.3557481);
const vec3 ENV_L1 = vec3(-0.8551387, 0.3219346, 0.4024182);
const vec3 ENV_L2 = vec3(0.8594299, 0.2831063, 0.4246595);
const vec3 DIR_L0 = vec3(0.4271211, 0.6833938, 0.5979695);
const vec3 DIR_L1 = vec3(-0.8140916, 0.3488964, -0.4651952);
const vec3 DIR_L2 = vec3(0.0, -0.5547002, 0.8320503);
const vec3 CLOUD_LTOP = vec3(0.4055939, 0.8498159, 0.3379949);

float fastPow5(float x) {
    float x2 = x * x;
    return x2 * x2 * x;
}

// Fast linear -> sRGB (x^(1/2.2)): 2 hardware sqrt instructions instead of 3 transcendental pow(), max err < 0.004 (~1/255)
vec3 fastLinearToSrgb(vec3 x) {
    vec3 c = max(x, vec3(0.0));
    vec3 s1 = sqrt(c);
    vec3 s2 = sqrt(s1);
    return clamp(-0.05077 * c + 0.95526 * s1 + 0.09551 * s2, 0.0, 1.0);
}

vec3 sampleStudioEnv(vec3 R, float roughness, float envAtten) {
    vec3 col = mix(vec3(0.025, 0.042, 0.088), vec3(0.075, 0.135, 0.235), clamp(R.y * 0.5 + 0.5, 0.0, 1.0));
    float sharp = mix(36.0, 2.5, roughness);
    // Since d^sharp <= exp(-(1-d)*sharp), skip pow() whenever (1-d)*sharp > 6.5 (contribution < 0.0015, invisible in 8-bit)
    float d0 = dot(R, ENV_L0);
    if (d0 > 0.0 && (1.0 - d0) * sharp < 6.5) col += vec3(1.05, 1.14, 1.28) * (pow(d0, sharp) * (1.15 * envAtten));
    float d1 = dot(R, ENV_L1);
    if (d1 > 0.0 && (1.0 - d1) * sharp < 6.5) col += vec3(0.20, 0.76, 1.05) * (pow(d1, sharp) * (1.05 * envAtten));
    float d2 = dot(R, ENV_L2);
    if (d2 > 0.0 && (1.0 - d2) * sharp < 6.5) col += vec3(1.10, 0.84, 0.58) * (pow(d2, sharp) * (0.95 * envAtten));
    return col;
}

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / max(PI * denom * denom, 0.0001);
}

vec3 evalDirLight(vec3 N, vec3 V, vec3 L, vec3 lightCol, vec3 albedo, float roughness, float metallic, vec3 F0, float specDamp, float k, float NdotV) {
    float NdotL = dot(N, L);
    if (NdotL <= 0.0) return vec3(0.0);
    vec3 H = normalize(V + L);

    float D = distributionGGX(N, H, roughness);
    vec3 F = F0 + (1.0 - F0) * fastPow5(clamp(1.0 - max(dot(H, V), 0.0), 0.0, 1.0));
    float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
    vec3 spec = (D * G * F) * (specDamp / max(4.0 * NdotV * NdotL, 0.001));
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return (kD * albedo * (1.0 / PI) + spec) * lightCol * NdotL;
}

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

// Smooth 3D value noise for organic matte cloud & stone micro-shading
float hash31(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float noise3d(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash31(i + vec3(0,0,0));
    float n100 = hash31(i + vec3(1,0,0));
    float n010 = hash31(i + vec3(0,1,0));
    float n110 = hash31(i + vec3(1,1,0));
    float n001 = hash31(i + vec3(0,0,1));
    float n101 = hash31(i + vec3(1,0,1));
    float n011 = hash31(i + vec3(0,1,1));
    float n111 = hash31(i + vec3(1,1,1));
    float nx00 = mix(n000, n100, f.x);
    float nx10 = mix(n010, n110, f.x);
    float nx01 = mix(n001, n101, f.x);
    float nx11 = mix(n011, n111, f.x);
    return mix(mix(nx00, nx10, f.y), mix(nx01, nx11, f.y), f.z);
}

float fbm3(vec3 p) {
    float v = 0.0;
    float amp = 0.55;
    for (int i = 0; i < 3; i++) {
        v += amp * noise3d(p);
        p = p * 2.07 + vec3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

void main() {
    bool isFloorFade = (pc.matParams.z < -1.5);
    bool isCloudSSS  = (pc.matParams.z < -0.5 && pc.matParams.z >= -1.5);

    if (pc.matParams.w > 0.5) {
        if (pc.matParams.z < -2.5) {
            // Soft Gaussian contact shadow on studio floor: emissive.xyz = center, emissive.a = radius
            vec2 dp = inWorldPos.xz - pc.emissive.xz;
            float invR = 1.0 / max(pc.emissive.a, 0.05);
            float rad2 = dot(dp, dp) * (invR * invR);
            if (rad2 >= 1.0) discard;
            float rad = sqrt(rad2);
            float sh = exp(-rad2 * 3.2) * (1.0 - smoothstep(0.75, 1.0, rad));
            outColor = vec4(pc.baseColor.rgb, pc.baseColor.a * sh);
            return;
        }
        float a = pc.baseColor.a;
        if (isFloorFade) {
            float rad2 = dot(inWorldPos.xz, inWorldPos.xz);
            if (rad2 >= 60.84) discard; // 7.8 * 7.8 -> alpha == 0
            a *= 1.0 - smoothstep(3.8, 7.8, sqrt(rad2));
        }
        vec3 c = acesToneMap(pc.baseColor.rgb * 1.15);
        vec3 srgb = fastLinearToSrgb(c);
        outColor = vec4(srgb, a);
        return;
    }

    // Early-out for outer studio cyclorama floor pixels completely faded into BG_SRGB (rad >= 8.8)
    float floorRad = 0.0;
    if (isFloorFade) {
        float rad2 = dot(inWorldPos.xz, inWorldPos.xz);
        if (rad2 >= 77.44) {
            outColor = vec4(BG_SRGB, pc.baseColor.a);
            return;
        }
        floorRad = sqrt(rad2);
    }

    vec3 N = normalize(inWorldNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(frame.camPos.xyz - inWorldPos);
    float NdotV = max(dot(N, V), 0.0);

    // Already pre-linearized & pre-scaled once per draw call on CPU!
    vec3 albedo = pc.baseColor.rgb;
    vec3 emisTerm = pc.emissive.rgb;

    // Special Volumetric / Subsurface Matte Shading for Storm Clouds!
    if (isCloudSSS) {
        float n = fbm3(inWorldPos * 1.75 + vec3(0.0, 2.3, 0.0));
        // Dramatic top-right silver moonlight key + deep brooding slate-indigo storm shadows
        float ndl = max(dot(N, CLOUD_LTOP), 0.0);
        float wrapTop = clamp((dot(N, CLOUD_LTOP) + 0.28) / 1.28, 0.0, 1.0);
        float heightGrad = clamp((inWorldPos.y - 1.20) / 1.55, 0.0, 1.0);
        vec3 bellyCol = albedo * vec3(0.18, 0.24, 0.38);
        vec3 crownCol = albedo * vec3(1.45, 1.58, 1.82);
        // Crevice darkening based on normal pointing slightly down + fBm texture
        float puffLit = clamp(heightGrad * 0.55 + wrapTop * 0.58 + ndl * 0.22 + (n - 0.5) * 0.38, 0.0, 1.0);
        vec3 baseCloud = mix(bellyCol, crownCol, puffLit);

        // Crisp silver-blue moonlit rim translucency on upper puffs
        float omv = clamp(1.0 - NdotV, 0.0, 1.0);
        float rim = (omv * omv * sqrt(omv)) * (0.25 + 0.75 * heightGrad);
        vec3 color = baseCloud * (0.28 + 0.85 * wrapTop) + vec3(0.46, 0.66, 0.96) * rim * 0.52;

        // Localized electric under-scattering concentrated near the center strike exit (0, 1.22, 0.1)!
        float strikeDist = length((inWorldPos - vec3(0.0, 1.22, 0.15)) * vec3(0.65, 1.05, 0.85));
        float strikeMask = exp(-strikeDist * strikeDist * 0.62) * clamp(1.15 - heightGrad * 0.85, 0.08, 1.0);
        float bellyFace = clamp((dot(N, vec3(0.0, -1.0, 0.25)) + 0.65) / 1.65, 0.0, 1.0);
        if (frame.bulbLight.w > 0.01) {
            float pulse = clamp((frame.bulbLight.w - 3.5) / 38.0, 0.0, 1.0);
            vec3 stormLight = mix(vec3(0.18, 0.56, 1.0), vec3(0.72, 0.92, 1.0), strikeMask);
            color += stormLight * pulse * (0.14 * bellyFace + 0.95 * strikeMask * (0.55 + 0.45 * bellyFace)) * (0.75 + 0.45 * n);
        }
        // Subtle localized internal rumble glow driven by pc.emissive
        color += emisTerm * (0.18 + 0.82 * strikeMask) * (0.72 + 0.50 * n);

        color = acesToneMap(color * 1.08);
        color = fastLinearToSrgb(color);
        outColor = vec4(color, pc.baseColor.a);
        return;
    }

    float roughness = clamp(pc.matParams.x, 0.05, 0.98);
    float metallic = clamp(pc.matParams.y, 0.0, 1.0);
    float envAtten = max(-pc.matParams.w, 0.0);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float specDamp = mix(1.0, 0.18, smoothstep(0.65, 0.96, roughness));
    float k_dir = (roughness + 1.0);
    k_dir = (k_dir * k_dir) * 0.125;
    float NdotV_safe = max(NdotV, 0.001);

    vec3 Lo = vec3(0.0);
    Lo += evalDirLight(N, V, DIR_L0, vec3(2.35, 2.22, 2.02), albedo, roughness, metallic, F0, specDamp, k_dir, NdotV_safe);
    Lo += evalDirLight(N, V, DIR_L1, vec3(0.45, 1.45, 2.05), albedo, roughness, metallic, F0, specDamp, k_dir, NdotV_safe);
    Lo += evalDirLight(N, V, DIR_L2, vec3(0.38, 0.54, 0.82), albedo, roughness, metallic, F0, specDamp, k_dir, NdotV_safe);

    if (frame.bulbLight.w > 0.01) {
        vec3 toLight = frame.bulbLight.xyz - inWorldPos;
        float distSq = dot(toLight, toLight);
        float invDist = inversesqrt(max(distSq, 1e-6));
        vec3 L = toLight * invDist;
        float atten = frame.bulbLight.w / (1.0 + 0.30 * distSq);
        Lo += evalDirLight(N, V, L, vec3(1.0, 0.80, 0.42) * atten, albedo, roughness, metallic, F0, specDamp, k_dir, NdotV_safe);
    }

    vec3 R = reflect(-V, N);
    vec3 envSpec = sampleStudioEnv(R, roughness, envAtten);
    float oneMinusNdotV = clamp(1.0 - NdotV, 0.0, 1.0);
    vec3 F_env = F0 + (max(vec3(1.0 - roughness), F0) - F0) * fastPow5(oneMinusNdotV);
    vec3 hemiDiff = mix(vec3(0.025, 0.038, 0.082), vec3(0.19, 0.29, 0.48), N.y * 0.5 + 0.5);
    float envScale = mix(0.62, 1.28, metallic) * mix(1.0, 0.25, smoothstep(0.60, 0.96, roughness));
    vec3 ambient = (1.0 - metallic) * albedo * hemiDiff * 0.68 + envSpec * F_env * envScale;

    // Subtle cool studio rim light (t^3.4 approximated by t^3 * (0.55 + 0.45*t), max err 0.0028, zero pow!)
    vec3 rimCol = vec3(0.0);
    if (!isFloorFade) {
        float t3 = oneMinusNdotV * oneMinusNdotV * oneMinusNdotV;
        float rim = t3 * (0.55 + 0.45 * oneMinusNdotV) * (1.0 - 0.55 * roughness);
        rimCol = vec3(0.14, 0.36, 0.62) * (rim * 0.38);
    }

    vec3 color = ambient + Lo + rimCol + emisTerm;

    float alpha = pc.baseColor.a;
    if (pc.matParams.z > 0.5) {
        // Exact t^2.5 == t*t*sqrt(t) without pow()
        float fresnel = oneMinusNdotV * oneMinusNdotV * sqrt(oneMinusNdotV);
        color += envSpec * (0.45 + 1.35 * fresnel);
        alpha = clamp(alpha + fresnel * 0.55, 0.0, 0.90);
    }

    color = acesToneMap(color * 1.12);
    vec3 srgb = fastLinearToSrgb(color);

    // Seamless infinite cyclorama studio floor fade (reuses floorRad from early-out!)
    if (isFloorFade) {
        float fog = smoothstep(4.2, 8.8, floorRad);
        srgb = mix(srgb, BG_SRGB, fog);
    }

    outColor = vec4(srgb, alpha);
}
