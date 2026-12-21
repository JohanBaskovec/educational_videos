#version 450

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in vec3 inWorldNormal;

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 camPos;
    vec4 camRight;
    vec4 camUp;
    vec4 bulbLight;    // xyz = world pos, w = intensity
} frame;

layout(push_constant) uniform Push {
    mat4 model;
    vec4 baseColor;    // rgb = albedo, a = opacity
    vec4 emissive;     // rgb = emissive color, a = intensity
    vec4 matParams;    // x = roughness, y = metallic, z = glassFresnel, w = unlit
} pc;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

vec3 sampleStudioEnv(vec3 R, float roughness) {
    vec3 col = mix(vec3(0.03, 0.05, 0.10), vec3(0.08, 0.14, 0.24), clamp(R.y * 0.5 + 0.5, 0.0, 1.0));
    float sharp = mix(28.0, 3.0, roughness);
    col += vec3(1.05, 1.15, 1.30) * pow(max(dot(R, normalize(vec3(0.0, 0.92, 0.35))), 0.0), sharp) * 1.1;
    col += vec3(0.22, 0.78, 1.05) * pow(max(dot(R, normalize(vec3(-0.85, 0.32, 0.40))), 0.0), sharp) * 1.05;
    col += vec3(1.10, 0.84, 0.58) * pow(max(dot(R, normalize(vec3(0.85, 0.28, 0.42))), 0.0), sharp) * 0.95;
    return col;
}

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / max(PI * denom * denom, 0.0001);
}

vec3 evalDirLight(vec3 N, vec3 V, vec3 L, vec3 lightCol, vec3 albedo, float roughness, float metallic, vec3 F0) {
    vec3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    if (NdotL <= 0.0) return vec3(0.0);

    float D = distributionGGX(N, H, roughness);
    vec3 F = F0 + (1.0 - F0) * pow(clamp(1.0 - max(dot(H, V), 0.0), 0.0, 1.0), 5.0);
    float k = (roughness + 1.0);
    k = (k * k) / 8.0;
    float NdotV = max(dot(N, V), 0.001);
    float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
    vec3 spec = (D * G * F) / max(4.0 * NdotV * NdotL, 0.001);
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return (kD * albedo / PI + spec) * lightCol * NdotL;
}

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    if (pc.matParams.w > 0.5) {
        vec3 c = acesToneMap(pc.baseColor.rgb * 1.15);
        outColor = vec4(pow(c, vec3(1.0 / 2.2)), pc.baseColor.a);
        return;
    }

    vec3 N = normalize(inWorldNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(frame.camPos.xyz - inWorldPos);

    float roughness = clamp(pc.matParams.x, 0.05, 0.98);
    float metallic = clamp(pc.matParams.y, 0.0, 1.0);
    // Convert sRGB material colors into linear space for physically accurate PBR lighting!
    vec3 albedo = pow(max(pc.baseColor.rgb, vec3(0.0)), vec3(2.2));
    vec3 emisCol = pow(max(pc.emissive.rgb, vec3(0.0)), vec3(2.2));
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    vec3 Lo = vec3(0.0);
    Lo += evalDirLight(N, V, normalize(vec3(5.0, 8.0, 7.0)), vec3(2.3, 2.2, 2.0), albedo, roughness, metallic, F0);
    Lo += evalDirLight(N, V, normalize(vec3(-7.0, 3.0, -4.0)), vec3(0.45, 1.45, 2.0), albedo, roughness, metallic, F0);
    Lo += evalDirLight(N, V, normalize(vec3(0.0, -4.0, 6.0)), vec3(0.42, 0.58, 0.85), albedo, roughness, metallic, F0);

    if (frame.bulbLight.w > 0.01) {
        vec3 toLight = frame.bulbLight.xyz - inWorldPos;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 0.001);
        float atten = frame.bulbLight.w / (1.0 + 0.30 * dist * dist);
        Lo += evalDirLight(N, V, L, vec3(1.0, 0.80, 0.42) * atten, albedo, roughness, metallic, F0);
    }

    vec3 R = reflect(-V, N);
    vec3 envSpec = sampleStudioEnv(R, roughness);
    float NdotV = max(dot(N, V), 0.0);
    vec3 F_env = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - NdotV, 0.0, 1.0), 5.0);
    vec3 hemiDiff = mix(vec3(0.02, 0.03, 0.07), vec3(0.18, 0.28, 0.46), N.y * 0.5 + 0.5);
    vec3 ambient = (1.0 - metallic) * albedo * hemiDiff * 0.65 + envSpec * F_env * mix(0.65, 1.25, metallic);

    vec3 color = ambient + Lo + emisCol * pc.emissive.a;

    float alpha = pc.baseColor.a;
    if (pc.matParams.z > 0.5) {
        float fresnel = pow(clamp(1.0 - NdotV, 0.0, 1.0), 2.5);
        color += envSpec * (0.45 + 1.35 * fresnel);
        alpha = clamp(alpha + fresnel * 0.55, 0.0, 0.90);
    }

    color = acesToneMap(color * 1.12);
    color = pow(color, vec3(1.0 / 2.2));
    outColor = vec4(color, alpha);
}
