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
    // Cofactor matrix == det(M) * transpose(inverse(M)): exact for non-uniform scale & shear without determinant division
    mat3 m3 = mat3(pc.model);
    vec3 c0 = cross(m3[1], m3[2]);
    vec3 c1 = cross(m3[2], m3[0]);
    vec3 c2 = cross(m3[0], m3[1]);
    outWorldNormal = normalize(c0 * inNormal.x + c1 * inNormal.y + c2 * inNormal.z);
    gl_Position = frame.viewProj * wp;
}
