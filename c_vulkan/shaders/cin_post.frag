#version 450

layout(location = 0) in vec2 inUV;

layout(set = 0, binding = 0) uniform CinFrameUBO {
    mat4 viewProj;
    mat4 lightViewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 sunDir;
    vec4 sunColor;
    vec4 skyZenith;
    vec4 skyHorizon;
    vec4 groundBounce;
    vec4 dofParams; // x=focusDist, y=focusRange, z=maxBokehPx, w=bloomStrength
    vec4 envParams;
    vec4 pointLight;
    vec4 pointColor;
} frame;

layout(set = 2, binding = 0) uniform sampler2D uSceneColor;
layout(set = 2, binding = 1) uniform sampler2D uSceneDepth;

layout(location = 0) out vec4 outColor;

// Linearize depth for perspective (near=0.08, far=120.0)
float linearDepth(float d) {
    float n = 0.08;
    float f = 120.0;
    return (n * f) / max(f - d * (f - n), 1e-4);
}

vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

float luma(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

// Crisp edge-directed FXAA on HDR scene buffer to smooth fine twigs, leaf cutouts, and root hairs!
vec3 sampleFXAA(vec2 uv, vec2 texel) {
    vec3 rgbM  = texture(uSceneColor, uv).rgb;
    vec3 rgbNW = texture(uSceneColor, uv + vec2(-1.0, -1.0) * texel).rgb;
    vec3 rgbNE = texture(uSceneColor, uv + vec2( 1.0, -1.0) * texel).rgb;
    vec3 rgbSW = texture(uSceneColor, uv + vec2(-1.0,  1.0) * texel).rgb;
    vec3 rgbSE = texture(uSceneColor, uv + vec2( 1.0,  1.0) * texel).rgb;

    // Tone-compress luminance slightly so HDR highlights don't break edge detection
    float lM  = luma(rgbM  / (1.0 + rgbM));
    float lNW = luma(rgbNW / (1.0 + rgbNW));
    float lNE = luma(rgbNE / (1.0 + rgbNE));
    float lSW = luma(rgbSW / (1.0 + rgbSW));
    float lSE = luma(rgbSE / (1.0 + rgbSE));

    float lMin = min(lM, min(min(lNW, lNE), min(lSW, lSE)));
    float lMax = max(lM, max(max(lNW, lNE), max(lSW, lSE)));
    if (lMax - lMin < max(0.0312, lMax * 0.125)) return rgbM;

    vec2 dir = vec2(
        -((lNW + lNE) - (lSW + lSE)),
         ((lNW + lSW) - (lNE + lSE))
    );
    float dirReduce = max((lNW + lNE + lSW + lSE) * 0.03125, 0.0078125);
    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, vec2(-4.0), vec2(4.0)) * texel;

    vec3 rgbA = 0.5 * (
        texture(uSceneColor, uv + dir * (1.0 / 3.0 - 0.5)).rgb +
        texture(uSceneColor, uv + dir * (2.0 / 3.0 - 0.5)).rgb
    );
    vec3 rgbB = rgbA * 0.5 + 0.25 * (
        texture(uSceneColor, uv + dir * -0.5).rgb +
        texture(uSceneColor, uv + dir *  0.5).rgb
    );
    float lB = luma(rgbB / (1.0 + rgbB));
    return (lB < lMin || lB > lMax) ? rgbA : rgbB;
}

void main() {
    vec2 texel = 1.0 / vec2(textureSize(uSceneColor, 0));
    bool is25d = (frame.dofParams.x < 0.0);
    vec3 centerCol = is25d ? texture(uSceneColor, inUV).rgb : sampleFXAA(inUV, texel);
    float centerD = is25d ? 1.0 : texture(uSceneDepth, inUV).r;

    // 1) True Optical Depth-of-Field Bokeh Blur (3D mesh mode)
    float focusDist = frame.dofParams.x;
    float focusRange = max(frame.dofParams.y, 0.2);
    float maxBokeh = frame.dofParams.z;

    vec3 col = centerCol;
    if (!is25d && maxBokeh > 0.2 && centerD < 0.9999) {
        float linD = linearDepth(centerD);
        float coc = clamp((abs(linD - focusDist) - focusRange * 0.35) / focusRange, 0.0, 1.0);
        float radPx = coc * maxBokeh;
        if (radPx > 0.45) {
            vec3 acc = centerCol;
            float wSum = 1.0;
            const float GOLDEN = 2.39996323;
            for (int i = 1; i <= 16; i++) {
                float r = sqrt(float(i) / 16.0) * radPx;
                float a = float(i) * GOLDEN;
                vec2 suv = clamp(inUV + vec2(cos(a), sin(a)) * r * texel, vec2(0.001), vec2(0.999));
                float sd = texture(uSceneDepth, suv).r;
                float sLin = (sd < 0.9999) ? linearDepth(sd) : 80.0;
                float sCoc = clamp((abs(sLin - focusDist) - focusRange * 0.35) / focusRange, 0.0, 1.0);
                float w = (sLin >= linD - 0.35) ? 1.0 : sCoc;
                vec3 sc = texture(uSceneColor, suv).rgb;
                float lum = dot(sc, vec3(0.2126, 0.7152, 0.0722));
                w *= (1.0 + 0.35 * smoothstep(0.9, 2.5, lum));
                acc += sc * w;
                wSum += w;
            }
            col = acc / wSum;
        }
    }

    // 2) Optical HDR Bloom (warm solar halation & bioluminescent glow!)
    float bloomStr = frame.dofParams.w;
    if (bloomStr > 0.005) {
        vec3 bloom = vec3(0.0);
        if (is25d) {
            const vec2 offs[4] = vec2[4](
                vec2( 7.0,  5.0),
                vec2(-7.0,  5.0),
                vec2( 5.0, -7.0),
                vec2(-5.0, -7.0)
            );
            for (int i = 0; i < 4; i++) {
                vec2 suv = clamp(inUV + offs[i] * texel, vec2(0.001), vec2(0.999));
                vec3 sc = texture(uSceneColor, suv).rgb;
                float lum = dot(sc, vec3(0.2126, 0.7152, 0.0722));
                bloom += sc * max(lum - 0.92, 0.0) / max(lum, 0.001);
            }
            col += (bloom * 0.25) * bloomStr;
        } else {
            const float GOLDEN = 2.39996323;
            for (int i = 0; i < 16; i++) {
                float r = (4.0 + 16.0 * (float(i) / 15.0));
                float a = float(i) * GOLDEN;
                vec2 suv = clamp(inUV + vec2(cos(a), sin(a)) * r * texel, vec2(0.001), vec2(0.999));
                vec3 sc = texture(uSceneColor, suv).rgb;
                float lum = dot(sc, vec3(0.2126, 0.7152, 0.0722));
                bloom += sc * max(lum - 0.92, 0.0) / max(lum, 0.001);
            }
            col += (bloom * (1.0 / 16.0)) * bloomStr;
        }
    }

    // 3) Cinema Color Grading + Tone Mapping + Delicate Lens Vignette (fast exact 2-sqrt sRGB!)
    vec3 srgb;
    if (frame.dofParams.x < 0.0) {
        // 2.5D Studio Plate mode: preserve exact path-traced plate fidelity & roll off additive HDR particle bloom cleanly!
        vec3 rolled = clamp(col / (1.0 + max(col - 0.90, 0.0) * 0.48), 0.0, 1.0);
        vec3 s1 = sqrt(rolled);
        vec3 s2 = sqrt(s1);
        vec3 s3 = sqrt(s2);
        srgb = 0.585122381 * s1 + 0.783140355 * s2 - 0.368262736 * s3;
        vec2 vig = (inUV - 0.5) * vec2(1.35, 1.10);
        srgb *= (1.0 - 0.07 * dot(vig, vig));
    } else {
        col = acesFilm(col * 1.04);
        vec3 c0 = max(col, vec3(0.0));
        vec3 s1 = sqrt(c0);
        vec3 s2 = sqrt(s1);
        vec3 s3 = sqrt(s2);
        srgb = 0.585122381 * s1 + 0.783140355 * s2 - 0.368262736 * s3;
        vec2 vig = (inUV - 0.5) * vec2(1.45, 1.15);
        srgb *= (1.0 - 0.14 * dot(vig, vig));
    }

    outColor = vec4(clamp(srgb, 0.0, 1.0), 1.0);
}
