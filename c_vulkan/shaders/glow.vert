#version 450

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 bulbLight;
} frame;

layout(push_constant) uniform GlowPush {
    vec4 centerAndSize; // xyz = world center, w = billboard radius
    vec4 colorInner;    // rgb = hot center color, a = opacity
    vec4 colorOuter;    // rgb = outer halo color
} pc;                   // Total: 48 bytes!

layout(location = 0) out vec2 outUV;

const vec2 QUAD[6] = vec2[6](
    vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
    vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
);

void main() {
    vec2 uv = QUAD[gl_VertexIndex];
    outUV = uv;
    vec3 worldPos = pc.centerAndSize.xyz
                  + frame.camRight.xyz * (uv.x * pc.centerAndSize.w)
                  + frame.camUp.xyz    * (uv.y * pc.centerAndSize.w);
    gl_Position = frame.viewProj * vec4(worldPos, 1.0);
}
