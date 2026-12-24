#version 450

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in vec3 inWorldNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec2 inAOTint;
layout(location = 4) in vec4 inShadowCoord;
layout(location = 5) in vec3 inLocalPos;
layout(location = 6) in vec3 inLocalNormal;

layout(set = 0, binding = 0) uniform CinFrameUBO {
    mat4 viewProj;
    mat4 lightViewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 sunDir;       // xyz = normalized toward sun, w = sunIntensity
    vec4 sunColor;     // rgb = linear sunlight color, w = shadowStrength
    vec4 skyZenith;    // rgb = upper sky hemisphere, w = envIntensity
    vec4 skyHorizon;   // rgb = horizon / aerial fog color, w = sssBoost
    vec4 groundBounce; // rgb = lower bounce color, w = normalStrength
    vec4 dofParams;
    vec4 envParams;    // x=envMode, y=fogStart, z=fogEnd, w=timeSec
    vec4 pointLight;   // xyz = world pos, w = intensity
    vec4 pointColor;   // rgb = color, w = radius
} frame;

layout(set = 0, binding = 1) uniform sampler2D uShadowMap;
layout(set = 1, binding = 0) uniform sampler2D uAlbedo;
layout(set = 1, binding = 1) uniform sampler2D uNormalRough;

layout(push_constant) uniform CinPush {
    mat4 model;
    vec4 baseColor; // rgb = tint multiplier (1,1,1 = pure texture), a = opacity
    vec4 emissive;  // rgb = emissive color, a = intensity
    vec4 matParams; // x=roughScale, y=metallic, z=mode(0=std,1=foliageCutout,2=glass,3=bio/CryoEM,4=terrainBlend), w=uvScale (<0 => seamless object-space triplanar!)
} pc;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

// 16-tap Vogel disk PCF soft shadows!
const vec2 POISSON16[16] = vec2[16](
    vec2(-0.94201624, -0.39906216), vec2( 0.94558609, -0.76890725),
    vec2(-0.09418410, -0.92938870), vec2( 0.34495938,  0.29387760),
    vec2(-0.91588581,  0.45771432), vec2(-0.81544232, -0.87912464),
    vec2(-0.38277543,  0.27676845), vec2( 0.97484398,  0.75648379),
    vec2( 0.44323325, -0.97511554), vec2( 0.53742981, -0.47373420),
    vec2(-0.26496911, -0.41893023), vec2( 0.79197514,  0.19090188),
    vec2(-0.24188840,  0.99706507), vec2(-0.81409955,  0.91437590),
    vec2( 0.19984126,  0.78641367), vec2( 0.14383161, -0.14100790)
);

float fastPow5(float x) {
    float x2 = x * x;
    return x2 * x2 * x;
}

// Cheap smooth 3D organic value noise for macro anti-tiling variation!
float hash31(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float noise3(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash31(i + vec3(0,0,0)), n100 = hash31(i + vec3(1,0,0));
    float n010 = hash31(i + vec3(0,1,0)), n110 = hash31(i + vec3(1,1,0));
    float n001 = hash31(i + vec3(0,0,1)), n101 = hash31(i + vec3(1,0,1));
    float n011 = hash31(i + vec3(0,1,1)), n111 = hash31(i + vec3(1,1,1));
    return mix(
        mix(mix(n000, n100, f.x), mix(n010, n110, f.x), f.y),
        mix(mix(n001, n101, f.x), mix(n011, n111, f.x), f.y),
        f.z
    );
}

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / max(PI * denom * denom, 0.0001);
}

vec3 evalDirLight(vec3 N, vec3 V, vec3 L, vec3 lightCol, vec3 albedo, float roughness, float metallic, vec3 F0, float k, float NdotV) {
    float NdotL = dot(N, L);
    if (NdotL <= 0.0) return vec3(0.0);
    vec3 H = normalize(V + L);
    float D = distributionGGX(N, H, roughness);
    vec3 F = F0 + (1.0 - F0) * fastPow5(clamp(1.0 - max(dot(H, V), 0.0), 0.0, 1.0));
    float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
    vec3 spec = (D * G * F) / max(4.0 * NdotV * NdotL, 0.001);
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return (kD * albedo * (1.0 / PI) + spec) * lightCol * NdotL;
}

// Physical wet clearcoat GGX specular lobe (hydration film on living cells, wet leaves, polished acorn, Cryo-EM proteins!)
vec3 evalClearcoat(vec3 N, vec3 V, vec3 L, vec3 lightCol, float coatRough, float coatStrength) {
    float NdotL = dot(N, L);
    if (NdotL <= 0.0 || coatStrength <= 0.001) return vec3(0.0);
    vec3 H = normalize(V + L);
    float NdotV = max(dot(N, V), 0.001);
    float D = distributionGGX(N, H, coatRough);
    float F = 0.04 + 0.96 * fastPow5(clamp(1.0 - max(dot(H, V), 0.0), 0.0, 1.0));
    float k = (coatRough + 1.0);
    k = (k * k) * 0.125;
    float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
    return vec3((D * G * F) / max(4.0 * NdotV * NdotL, 0.001)) * lightCol * NdotL * coatStrength;
}

mat3 cotangentFrame(vec3 N, vec3 p, vec2 uv) {
    vec3 dp1 = dFdx(p);
    vec3 dp2 = dFdy(p);
    vec2 duv1 = dFdx(uv);
    vec2 duv2 = dFdy(uv);
    vec3 dp2perp = cross(dp2, N);
    vec3 dp1perp = cross(N, dp1);
    vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
    vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;
    float invmax = inversesqrt(max(dot(T, T), dot(B, B)) + 1e-8);
    return mat3(T * invmax, B * invmax, N);
}

float calcSoftShadow(vec4 sc, float NdotL) {
    if (frame.sunColor.w <= 0.01) return 1.0;
    vec3 proj = sc.xyz / max(sc.w, 1e-5);
    vec2 suv = proj.xy * 0.5 + 0.5;
    if (suv.x <= 0.002 || suv.x >= 0.998 || suv.y <= 0.002 || suv.y >= 0.998 || proj.z <= 0.0 || proj.z >= 1.0) {
        return 1.0;
    }
    float bias = max(0.0018 * (1.0 - NdotL), 0.00045);
    float radius = 2.6 / 2048.0;
    float ang = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
    float ca = cos(ang), sa = sin(ang);
    mat2 rot = mat2(ca, -sa, sa, ca);

    float lit = 0.0;
    for (int i = 0; i < 16; i++) {
        vec2 off = (rot * POISSON16[i]) * radius;
        float d = texture(uShadowMap, suv + off).r;
        lit += (proj.z - bias <= d) ? 1.0 : 0.0;
    }
    float sh = lit * (1.0 / 16.0);
    return mix(1.0, sh, frame.sunColor.w);
}

void main() {
    float mode = pc.matParams.z;
    bool isFoliage   = (mode > 0.5 && mode < 1.5);
    bool isGlass     = (mode >= 1.5 && mode < 2.5);
    bool isBio       = (mode >= 2.5 && mode < 3.5);
    bool isTerrain   = (mode >= 3.5 && mode < 4.5);
    bool useTriplanar = (pc.matParams.w < -0.001 && !isFoliage);

    vec3 geoN = normalize(inWorldNormal);
    if (!gl_FrontFacing) geoN = -geoN;
    vec3 V = normalize(frame.camPos.xyz - inWorldPos);

    float nStr = (frame.groundBounce.w > 0.01) ? frame.groundBounce.w : 1.0;
    if (isFoliage) nStr *= 0.60;

    vec4 texAlb;
    float texRough;
    vec3 N;

    if (useTriplanar) {
        // TRUE SEAMLESS OBJECT-SPACE TRIPLANAR MAPPING + WHITE-OUT NORMAL BLENDING (ZERO UV SEAMS!)
        float ts = abs(pc.matParams.w);
        vec3 ln = normalize(inLocalNormal);
        if (!gl_FrontFacing) ln = -ln;
        vec3 bw = pow(abs(ln), vec3(4.5));
        bw /= max(bw.x + bw.y + bw.z, 1e-5);

        vec2 uvX = inLocalPos.zy * ts;
        vec2 uvY = inLocalPos.xz * ts;
        vec2 uvZ = inLocalPos.xy * ts;

        vec4 aX = texture(uAlbedo, uvX);
        vec4 aY = texture(uAlbedo, uvY);
        vec4 aZ = texture(uAlbedo, uvZ);
        texAlb = aX * bw.x + aY * bw.y + aZ * bw.z;

        vec4 nrX = texture(uNormalRough, uvX);
        vec4 nrY = texture(uNormalRough, uvY);
        vec4 nrZ = texture(uNormalRough, uvZ);
        texRough = nrX.a * bw.x + nrY.a * bw.y + nrZ.a * bw.z;

        // White-out triplanar normal swizzling in object space -> exact world normal
        vec3 tX = (nrX.xyz * 2.0 - 1.0); tX.xy *= nStr; tX = normalize(tX);
        vec3 tY = (nrY.xyz * 2.0 - 1.0); tY.xy *= nStr; tY = normalize(tY);
        vec3 tZ = (nrZ.xyz * 2.0 - 1.0); tZ.xy *= nStr; tZ = normalize(tZ);

        vec3 nX = vec3(tX.xy + ln.zy, abs(tX.z) * ln.x).zyx;
        vec3 nY = vec3(tY.xy + ln.xz, abs(tY.z) * ln.y).xzy;
        vec3 nZ = vec3(tZ.xy + ln.xy, abs(tZ.z) * ln.z);
        vec3 objN = normalize(nX * bw.x + nY * bw.y + nZ * bw.z);

        mat3 m3 = mat3(pc.model);
        vec3 c0 = cross(m3[1], m3[2]);
        vec3 c1 = cross(m3[2], m3[0]);
        vec3 c2 = cross(m3[0], m3[1]);
        N = normalize(c0 * objN.x + c1 * objN.y + c2 * objN.z);
    } else {
        texAlb = texture(uAlbedo, inUV);
        if (isFoliage && texAlb.a < 0.42) discard;
        vec4 texNR = texture(uNormalRough, inUV);
        texRough = texNR.a;

        vec3 mapN = texNR.xyz * 2.0 - 1.0;
        mapN.xy *= nStr;
        mapN = normalize(mapN);
        mat3 TBN = cotangentFrame(geoN, inWorldPos, inUV);
        N = normalize(TBN * mapN);
    }

    // 3D Procedural atomic/molecular micro-relief normal perturbation in Env 4 (gives Cryo-EM proteins tactile porcelain micro-bumps & crisp wet specular!)
    if (isBio && frame.envParams.x > 3.5) {
        vec3 mp = inLocalPos * 14.0;
        float e = 0.08;
        float n0 = noise3(mp) * 0.65 + noise3(mp * 2.3 + vec3(5.1, 2.7, 9.3)) * 0.35;
        float nx = (noise3(mp + vec3(e, 0, 0)) * 0.65 + noise3((mp + vec3(e, 0, 0)) * 2.3 + vec3(5.1, 2.7, 9.3)) * 0.35) - n0;
        float ny = (noise3(mp + vec3(0, e, 0)) * 0.65 + noise3((mp + vec3(0, e, 0)) * 2.3 + vec3(5.1, 2.7, 9.3)) * 0.35) - n0;
        float nz = (noise3(mp + vec3(0, 0, e)) * 0.65 + noise3((mp + vec3(0, 0, e)) * 2.3 + vec3(5.1, 2.7, 9.3)) * 0.35) - n0;
        vec3 grad = vec3(nx, ny, nz) * (1.0 / e);
        vec3 tangGrad = grad - N * dot(grad, N);
        N = normalize(N - tangGrad * 0.24);
    }

    float NdotV = max(dot(N, V), 0.001);

    // Linearize albedo & apply subtle organic 3D macro breakup (eliminates repetitive wallpaper look!)
    vec3 albedo = pow(max(texAlb.rgb * pc.baseColor.rgb, vec3(0.0)), vec3(2.2));
    float macroN = noise3(inLocalPos * 1.35 + vec3(4.2, 1.7, 8.9));
    float tint = inAOTint.y;
    if (isFoliage) {
        vec3 leafShift = mix(vec3(0.76, 0.90, 0.70), vec3(1.28, 1.22, 0.70), tint);
        albedo *= leafShift;
    } else if (isBio) {
        float bioVar = (frame.envParams.x > 3.5) ? (0.82 + 0.32 * noise3(inLocalPos * 6.5)) : mix(0.88, 1.12, macroN);
        albedo *= bioVar * mix(0.90, 1.12, tint);
    } else if (!isTerrain) {
        albedo *= mix(0.88, 1.12, macroN);
    }

    float roughness = clamp(texRough * pc.matParams.x + (macroN - 0.5) * 0.06, 0.06, 0.98);
    float metallic = clamp(pc.matParams.y, 0.0, 1.0);
    float ao = clamp(inAOTint.x, 0.14, 1.0);
    float aoVis = pow(ao, (isBio && frame.envParams.x > 3.5) ? 1.85 : (isBio ? 1.50 : 1.25));

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float k = (roughness + 1.0);
    k = (k * k) * 0.125;

    vec3 sunD = normalize(frame.sunDir.xyz);
    float sunInt = max(frame.sunDir.w, 0.0);
    float NdotL_geo = max(dot(geoN, sunD), 0.0);
    float shadow = calcSoftShadow(inShadowCoord, NdotL_geo);

    vec3 Lo = vec3(0.0);
    Lo += evalDirLight(N, V, sunD, frame.sunColor.rgb * sunInt, albedo, roughness, metallic, F0, k, NdotV) * shadow;

    vec3 fillD = normalize(vec3(-sunD.x * 0.75, 0.58, -sunD.z * 0.75));
    Lo += evalDirLight(N, V, fillD, mix(frame.skyZenith.rgb, frame.skyHorizon.rgb, 0.45) * 0.65, albedo, roughness, metallic, F0, k, NdotV) * aoVis;

    if (frame.pointLight.w > 0.01) {
        vec3 toL = frame.pointLight.xyz - inWorldPos;
        float d2 = dot(toL, toL);
        float invD = inversesqrt(max(d2, 1e-6));
        float att = frame.pointLight.w / (1.0 + 0.22 * d2);
        Lo += evalDirLight(N, V, toL * invD, frame.pointColor.rgb * att, albedo, roughness, metallic, F0, k, NdotV);
    }

    // Dual-lobe Wet Biological Clearcoat GGX (adds tactile hydration sheen to living cells, Cryo-EM proteins, glossy acorns & waxy leaves!)
    float coatStr = isBio ? 0.52 : (isFoliage ? 0.24 : (roughness < 0.36 && metallic < 0.2 ? 0.48 : 0.0));
    if (coatStr > 0.01) {
        Lo += evalClearcoat(N, V, sunD, frame.sunColor.rgb * sunInt, 0.14, coatStr) * shadow;
        Lo += evalClearcoat(N, V, fillD, frame.skyZenith.rgb * 0.85, 0.18, coatStr * 0.45) * aoVis;
    }

    // Physical Foliage Translucency / Backlit SSS & Velvety Confocal/Cryo-EM Bio Rim
    vec3 sss = vec3(0.0);
    if (isFoliage) {
        float back = pow(clamp(dot(V, -sunD), 0.0, 1.0), 2.4);
        float wrap = clamp((dot(-N, sunD) + 0.55) / 1.55, 0.0, 1.0);
        vec3 transCol = albedo * vec3(1.75, 2.05, 0.48) + vec3(0.08, 0.14, 0.01);
        sss = transCol * (0.28 * wrap + 0.85 * back) * sunInt * mix(0.22, 1.0, shadow) * max(frame.skyHorizon.w, 0.7) * aoVis;
    } else if (isBio) {
        float rim = pow(clamp(1.0 - NdotV, 0.0, 1.0), 2.6);
        float wrap = clamp((dot(N, sunD) + 0.42) / 1.42, 0.0, 1.0);
        vec3 rimCol = mix(albedo * 1.55, vec3(0.88, 1.0, 0.94) * max(albedo, vec3(0.12)), 0.18);
        sss = (albedo * 0.22 * wrap * mix(0.28, 1.0, shadow) + rimCol * rim * 0.44 * aoVis) * max(frame.skyHorizon.w, 0.85);
    }

    // Hemisphere IBL ambient + specular reflection + wet clearcoat Fresnel reflection
    vec3 hemiDiff = mix(frame.groundBounce.rgb, frame.skyZenith.rgb, clamp(N.y * 0.5 + 0.5, 0.0, 1.0));
    vec3 R = reflect(-V, N);
    vec3 envSpec = mix(frame.groundBounce.rgb * 0.85, mix(frame.skyHorizon.rgb, frame.skyZenith.rgb, clamp(R.y * 0.65 + 0.35, 0.0, 1.0)), smoothstep(-0.15, 0.35, R.y));
    envSpec += frame.sunColor.rgb * pow(max(dot(R, sunD), 0.0), mix(64.0, 4.0, roughness)) * (0.75 * (1.0 - roughness * 0.78) * shadow);
    vec3 F_env = F0 + (max(vec3(1.0 - roughness), F0) - F0) * fastPow5(clamp(1.0 - NdotV, 0.0, 1.0));
    float envScale = mix(0.55, 1.25, metallic) * mix(1.0, 0.20, smoothstep(0.55, 0.96, roughness));
    vec3 coatEnv = (coatStr > 0.01) ? (envSpec * (0.04 + 0.42 * fastPow5(clamp(1.0 - NdotV, 0.0, 1.0))) * coatStr * aoVis) : vec3(0.0);
    vec3 ambient = ((1.0 - metallic) * albedo * hemiDiff * 0.82 + envSpec * F_env * envScale) * aoVis * max(frame.skyZenith.w, 0.5) + coatEnv;

    vec3 emis = (pc.emissive.a > 0.001) ? (pow(max(pc.emissive.rgb, vec3(0.0)), vec3(2.2)) * pc.emissive.a) : vec3(0.0);
    vec3 color = ambient + Lo + sss + emis;

    float alpha = pc.baseColor.a;
    if (isGlass) {
        float fr = pow(clamp(1.0 - NdotV, 0.0, 1.0), 2.4);
        color += envSpec * (0.55 + 1.45 * fr);
        alpha = clamp(alpha + fr * 0.52, 0.0, 0.94);
    }

    // Seamless Photorealistic Meadow Shadow-Catcher: blends invisibly into sunlit woodland backdrop while preserving rich root-base moss & crisp dappled oak shadows!
    if (isTerrain) {
        float rad = length(inWorldPos.xz);
        float rootMoss = 1.0 - smoothstep(0.8, 3.2, rad);
        float outerMask = 1.0 - smoothstep(4.6, 8.2, rad);
        float shMask = clamp((1.0 - shadow) * 1.15, 0.0, 0.88) * outerMask;
        float terrainAlpha = max(rootMoss * 0.92, shMask);
        if (terrainAlpha < 0.01) discard;
        // Slightly lift sunlit meadow grass warmth so transitions have zero dark halo
        color *= mix(vec3(1.12, 1.20, 0.88), vec3(0.76, 0.82, 0.68), 1.0 - shadow);
        alpha *= terrainAlpha;
    }

    float fStart = frame.envParams.y;
    float fEnd   = frame.envParams.z;
    if (fEnd > fStart + 0.01 && !isTerrain) {
        float dist = length(frame.camPos.xyz - inWorldPos);
        float ft = smoothstep(fStart, fEnd, dist);
        color = mix(color, frame.skyHorizon.rgb, ft * 0.72);
    }

    outColor = vec4(color, alpha);
}
