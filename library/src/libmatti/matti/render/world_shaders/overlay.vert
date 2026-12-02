#version 450

// Shared vertex stage for the Vulkan sky/cloud layers. The geometry is baked in
// model space and transformed by the per-draw MVP; `origin` carries the cloud
// world anchor and `tint` the sky/cloud colour multiplier.

layout(push_constant) uniform PushConstants
{
    mat4 mvp;
    vec4 origin;
    vec4 tint;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inColor;

layout(location = 0) out vec2 vUv;
layout(location = 1) out vec4 vColor;

void main()
{
    gl_Position = pc.mvp * vec4(inPosition + pc.origin.xyz, 1.0);
    vUv = inUv;
    vColor = inColor * pc.tint;
}
