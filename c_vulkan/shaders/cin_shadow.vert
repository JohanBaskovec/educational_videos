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
    vec4 matParams; // x=roughScale, y=metallic, z=mode(0=std,1=foliageCutout,2=glass,3=bio,4=terrainBlend), w=uvScale
} pc;

layout(location = 0) out vec2 outUV;

void main() {
    vec4 wp = pc.model * vec4(inPos, 1.0);
    outUV = inUV * max(pc.matParams.w, 0.001);
    gl_Position = frame.lightViewProj * wp;
}
