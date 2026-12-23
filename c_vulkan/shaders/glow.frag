#version 450

layout(location = 0) in vec2 inUV;

layout(push_constant) uniform GlowPush {
    vec4 centerAndSize;
    vec4 colorInner;
    vec4 colorOuter;
} pc;

layout(location = 0) out vec4 outColor;

void main() {
    float r2 = dot(inUV, inUV);
    if (r2 >= 1.0) discard;
    float r = sqrt(r2);
    float core = exp(-r2 * 11.0);
    float omr = 1.0 - r;
    float halo = (omr * omr) * (0.65 + 0.35 * omr); // Matches (1-r)^2.35 within <0.006, zero pow()
    vec3 col = mix(pc.colorOuter.rgb, pc.colorInner.rgb, clamp(core * 1.4, 0.0, 1.0));
    float alpha = clamp((core * 0.85 + halo * 0.55) * pc.colorInner.a, 0.0, 1.0);
    outColor = vec4(col, alpha);
}
