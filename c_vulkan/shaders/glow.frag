#version 450

layout(location = 0) in vec2 inUV;

layout(push_constant) uniform GlowPush {
    vec4 centerAndSize;
    vec4 colorInner;
    vec4 colorOuter;
} pc;

layout(location = 0) out vec4 outColor;

void main() {
    float r = length(inUV);
    if (r >= 1.0) discard;
    float core = exp(-r * r * 11.0);
    float halo = pow(1.0 - r, 2.35);
    vec3 col = mix(pc.colorOuter.rgb, pc.colorInner.rgb, clamp(core * 1.4, 0.0, 1.0));
    float alpha = clamp((core * 0.85 + halo * 0.55) * pc.colorInner.a, 0.0, 1.0);
    outColor = vec4(col, alpha);
}
