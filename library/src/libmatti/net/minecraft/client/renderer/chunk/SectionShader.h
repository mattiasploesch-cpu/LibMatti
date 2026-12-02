// The terrain draw program the SectionRenderDispatcher's render layer uses
// (Java: RenderPipelines.SOLID_TERRAIN's shader - position + color + lightmap
// through the fog setup; the port keeps the uniform set the skeleton needs).

#ifndef MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_SECTIONSHADER_H
#define MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_SECTIONSHADER_H

#ifdef __cplusplus
extern "C" {
#endif




unsigned int LIBMATTI_MC_SectionShader_Compile(int *mvpLocation, int *originLocation, int *useTextureLocation);

// Java: CutoutShader's alpha discard. SOLID and TRANSLUCENT draw with 0;
// CUTOUT/TRIPWIRE draw with 1 so leaves keep their transparent pixels.
void LIBMATTI_MC_SectionShader_SetAlphaCutout(unsigned int program, int enabled);

// Java: the terrain pass's fog setup (RenderSystem.setShaderFog) - distance
// fog toward the sky colour gives the generated hills a horizon instead of a
// hard streamed-chunk edge.
void LIBMATTI_MC_SectionShader_ConfigureFog(unsigned int program, float cameraX, float cameraY,
                                            float cameraZ, float red, float green, float blue,
                                            float start, float end);

#ifdef __cplusplus
}
#endif

#endif
