#version 450

// Samples the 2D UI overlay. Untouched pixels are fully transparent, so a
// straight alpha blend leaves the rendered world visible underneath.

layout(set = 0, binding = 0) uniform sampler2D uiTex;

layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = texture(uiTex, vUv);
}
