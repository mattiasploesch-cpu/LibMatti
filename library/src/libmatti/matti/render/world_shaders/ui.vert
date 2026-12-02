#version 450

// Fullscreen triangle for the CPU-composited 2D UI overlay (loading screen,
// title, F3). The texture is uploaded from the renderer's ARGB framebuffer,
// which is top-down, so v = 0 maps to the top of the screen.

layout(location = 0) out vec2 vUv;

void main()
{
    vec2 positions[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    vec2 position = positions[gl_VertexIndex];
    gl_Position = vec4(position, 0.0, 1.0);
    vUv = vec2((position.x + 1.0) * 0.5, (position.y + 1.0) * 0.5);
}
