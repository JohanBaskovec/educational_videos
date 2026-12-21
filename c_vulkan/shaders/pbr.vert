#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 bulbLight;    // xyz = world pos, w = intensity
} frame;

layout(push_constant) uniform Push {
    mat4 model;        // 64B
    vec4 baseColor;    // 16B: rgb = albedo, a = opacity
    vec4 emissive;     // 16B: rgb = emissive color, a = intensity
    vec4 matParams;    // 16B: x = roughness, y = metallic, z = glassFresnel, w = unlit
} pc;                  // Total: 112 bytes (<= 128B Vulkan guaranteed limit!)

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out vec3 outWorldNormal;

void main() {
    vec4 wp = pc.model * vec4(inPos, 1.0);
    outWorldPos = wp.xyz;
    mat3 nmat = transpose(inverse(mat3(pc.model)));
    outWorldNormal = normalize(nmat * inNormal);
    gl_Position = frame.viewProj * wp;
}
