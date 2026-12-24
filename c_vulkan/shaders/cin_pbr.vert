#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec2 inAOTint;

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
    vec4 dofParams;
    vec4 envParams;
    vec4 pointLight;
    vec4 pointColor;
} frame;

layout(push_constant) uniform CinPush {
    mat4 model;
    vec4 baseColor;
    vec4 emissive;
    vec4 matParams; // x=roughScale, y=metallic, z=mode, w=uvScale
} pc;

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out vec3 outWorldNormal;
layout(location = 2) out vec2 outUV;
layout(location = 3) out vec2 outAOTint;
layout(location = 4) out vec4 outShadowCoord;
layout(location = 5) out vec3 outLocalPos;
layout(location = 6) out vec3 outLocalNormal;

void main() {
    vec4 wp = pc.model * vec4(inPos, 1.0);
    outWorldPos = wp.xyz;
    outLocalPos = inPos;
    outLocalNormal = inNormal;

    mat3 m3 = mat3(pc.model);
    vec3 c0 = cross(m3[1], m3[2]);
    vec3 c1 = cross(m3[2], m3[0]);
    vec3 c2 = cross(m3[0], m3[1]);
    outWorldNormal = normalize(c0 * inNormal.x + c1 * inNormal.y + c2 * inNormal.z);

    outUV = inUV * max(abs(pc.matParams.w), 0.001);
    outAOTint = inAOTint;
    // Normal-offset shadow coordinates eliminate shadow acne cleanly
    vec4 swp = vec4(wp.xyz + outWorldNormal * 0.025, 1.0);
    outShadowCoord = frame.lightViewProj * swp;

    gl_Position = frame.viewProj * wp;
}
