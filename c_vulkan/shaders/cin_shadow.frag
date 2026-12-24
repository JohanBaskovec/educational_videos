#version 450

layout(location = 0) in vec2 inUV;

layout(set = 1, binding = 0) uniform sampler2D uAlbedo;

layout(push_constant) uniform CinPush {
    mat4 model;
    vec4 baseColor;
    vec4 emissive;
    vec4 matParams; // z==1 => alpha-cutout foliage
} pc;

void main() {
    if (pc.matParams.z > 0.5 && pc.matParams.z < 1.5) {
        float a = texture(uAlbedo, inUV).a;
        if (a < 0.45) discard;
    }
}
