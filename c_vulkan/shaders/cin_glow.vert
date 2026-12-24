#version 450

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

layout(push_constant) uniform GlowPush {
    vec4 centerAndSize;
    vec4 colorInner;
    vec4 colorOuter;
} pc;

layout(location = 0) out vec2 outUV;

const vec2 QUAD[6] = vec2[6](
    vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
    vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
);

void main() {
    vec2 uv = QUAD[gl_VertexIndex];
    outUV = uv;
    vec3 wp = pc.centerAndSize.xyz
            + frame.camRight.xyz * (uv.x * pc.centerAndSize.w)
            + frame.camUp.xyz    * (uv.y * pc.centerAndSize.w);
    gl_Position = frame.viewProj * vec4(wp, 1.0);
}
