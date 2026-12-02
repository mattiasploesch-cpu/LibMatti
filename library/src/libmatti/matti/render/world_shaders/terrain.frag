#version 450

layout(set = 0, binding = 0) uniform sampler2D atlas;

layout(location = 0) in vec4 vColor;
layout(location = 1) in vec2 vUv;
layout(location = 2) in float vBrightness;
layout(location = 3) in vec3 vWorldPos;

layout(push_constant) uniform PushConstants {
    mat4 mvp;
    vec4 camera;
    vec4 fogColor;
    vec4 fogRange;
} pc;

layout(location = 0) out vec4 fragColor;

void main() {
    vec4 texel = texture(atlas, vUv) * vColor;
    // The terrain vertex lightmap is sky=15/block=0, so a single daylight
    // factor reproduces the vanilla day/night curve for the section pass.
    texel.rgb *= vBrightness;
    // Cutout sprites (leaves, grass overlays) discard fully transparent
    // texels. A 0.5 cutoff also removed the semi-transparent edge texels that
    // the atlas carries, which punched sky-coloured triangular holes through
    // distant grass sides. Vanilla's cutout cutoff is 0.1.
    if (texel.a < 0.1)
        discard;
    // Java: the level fog pass - fade the last chunks into the sky instead of
    // showing a hard cut at the edge of the streamed chunk window.
    float distanceToCamera = length(vWorldPos - pc.camera.xyz);
    float fog = clamp((distanceToCamera - pc.fogRange.x)
                          / max(pc.fogRange.y - pc.fogRange.x, 1.0),
                      0.0, 1.0);
    fragColor = mix(texel, vec4(pc.fogColor.rgb, 1.0), fog);
}
