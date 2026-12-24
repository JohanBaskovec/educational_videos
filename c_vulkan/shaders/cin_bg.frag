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
    vec4 dofParams;
    vec4 envParams; // x=envMode, y=fogStart, z=fogEnd, w=timeSec
    vec4 pointLight;
    vec4 pointColor;
} frame;

layout(set = 0, binding = 2) uniform sampler2D uBackdrop;

layout(location = 0) out vec4 outColor;

void main() {
    float t = frame.envParams.w;
    float mode = frame.envParams.x;

    // 2.5D Smooth Documentary Camera: camPos.xy = pan, camPos.z = optical zoom, camPos.w = rotation (rad)
    float zoom = (frame.camPos.z > 0.3) ? frame.camPos.z : 1.0;
    vec2 pan = frame.camPos.xy;
    float rot = frame.camPos.w;

    vec2 p = inUV - 0.5;
    if (abs(rot) > 0.0005) {
        // Aspect-corrected rotation (16:9) so circles never shear!
        float ca = cos(rot), sa = sin(rot);
        p.x *= (16.0 / 9.0);
        p = vec2(ca * p.x - sa * p.y, sa * p.x + ca * p.y);
        p.x *= (9.0 / 16.0);
    }
    vec2 uv = p / zoom + 0.5 + pan;

    // Ultra-subtle organic living motion (canopy breeze in Env 1, underwater caustics ripple in Env 4)
    if (mode < 1.5) {
        float canopyMask = smoothstep(0.58, 0.10, uv.y);
        uv.x += sin(uv.y * 9.0 + t * 0.85) * 0.0014 * canopyMask;
    } else if (mode > 3.5) {
        uv.x += sin(uv.y * 10.0 + t * 0.70) * 0.0012;
        uv.y += cos(uv.x * 8.0 - t * 0.55) * 0.0008;
    }

    // Optical Radial Zoom-Dive Motion Blur when frame.sunDir.w > 0.005!
    float blurStr = clamp(frame.sunDir.w, 0.0, 0.35);
    vec3 srgb;
    if (blurStr > 0.003) {
        vec2 center = (frame.sunDir.x > 0.01 || frame.sunDir.y > 0.01) ? frame.sunDir.xy : vec2(0.5);
        vec2 dir = uv - center;
        vec3 acc = vec3(0.0);
        for (int i = 0; i < 7; i++) {
            float f = (float(i) / 6.0 - 0.5) * blurStr;
            vec2 suv = clamp(uv - dir * f, vec2(0.001), vec2(0.999));
            acc += texture(uBackdrop, suv).rgb;
        }
        srgb = acc * (1.0 / 7.0);
    } else {
        srgb = texture(uBackdrop, clamp(uv, vec2(0.001), vec2(0.999))).rgb;
    }

    vec3 s0 = max(srgb, vec3(0.0));
    vec3 lin = s0 * (s0 * (s0 * 0.305306011 + 0.682171111) + 0.012522878);

    // Delicate living atmospheric light shimmer
    if (mode > 3.5) {
        float caust = pow(0.5 + 0.5 * sin(uv.x * 24.0 + t * 0.9 + sin(uv.y * 10.0 - t * 0.5)), 4.0);
        lin += vec3(0.06, 0.22, 0.20) * caust * smoothstep(0.55, 0.0, uv.y) * 0.24;
    } else if (mode > 2.5) {
        float ray = pow(0.5 + 0.5 * sin((uv.x * 1.4 - uv.y * 0.8) * 12.0 + t * 0.35), 3.0);
        lin += vec3(0.20, 0.24, 0.06) * ray * smoothstep(0.68, 0.0, uv.y) * 0.14;
    } else if (mode < 1.5) {
        float ray = pow(0.5 + 0.5 * sin((uv.x * 1.3 + uv.y * 0.9) * 10.0 - t * 0.3), 4.0);
        lin += vec3(0.24, 0.18, 0.07) * ray * smoothstep(0.80, 0.12, uv.y) * 0.10;
    }

    if (frame.skyHorizon.w > 0.01) {
        lin *= mix(vec3(1.0), frame.skyHorizon.rgb, clamp(frame.skyHorizon.w, 0.0, 1.0));
    }
    // Optional kinetic golden light flash (e.g. shell crack moment!)
    if (frame.pointLight.w > 0.005) {
        float d = length(uv - frame.pointLight.xy);
        lin += frame.pointColor.rgb * exp(-d * d * 12.0) * frame.pointLight.w;
    }

    outColor = vec4(lin, 1.0);
}
