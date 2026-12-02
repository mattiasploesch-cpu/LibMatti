#version 450

// Shared fragment stage for the Vulkan sky/cloud layers. Untextured layers use
// a 1x1 white texture, so the vertex colour and tint carry the whole colour;
// clouds discard the transparent cells like the GL cloud shader.

layout(set = 0, binding = 0) uniform sampler2D tex;

layout(location = 0) in vec2 vUv;
layout(location = 1) in vec4 vColor;

layout(location = 0) out vec4 outColor;

void main()
{
    vec4 sampled = texture(tex, vUv);
    if (sampled.a * vColor.a < 0.004)
        discard;
    outColor = sampled * vColor;
}
