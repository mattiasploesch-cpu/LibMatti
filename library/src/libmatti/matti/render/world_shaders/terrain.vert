#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec4 color;
layout(location = 2) in vec2 uv0;

layout(push_constant) uniform PushConstants {
    mat4 mvp;
    // xyz = camera world position, w = daylight factor (1.0 at noon).
    vec4 camera;
    vec4 fogColor;
    // x = fog start, y = fog end.
    vec4 fogRange;
} pc;

layout(location = 0) out vec4 vColor;
layout(location = 1) out vec2 vUv;
layout(location = 2) out float vBrightness;
layout(location = 3) out vec3 vWorldPos;

void main() {
    gl_Position = pc.mvp * vec4(position, 1.0);
    vColor = color;
    vUv = uv0;
    vBrightness = pc.camera.w;
    vWorldPos = position;
}
