#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITY_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITY_H
//
// Port of net.minecraft.world.level.levelgen.Density.
//
// Java: public class Density {
//   public static final double SURFACE = 0.0;
//   public static final double UNRECOVERABLY_DENSE = 64.0;
//   public static final double UNRECOVERABLY_THIN = -64.0;
// }
//
// Constants used to clamp density functions to reasonable bounds.
//
#ifdef __cplusplus
extern "C" {
#endif

// Java: public static final double SURFACE = 0.0
#define LIBMATTI_MC_Density_SURFACE 0.0

// Java: public static final double UNRECOVERABLY_DENSE = 64.0
#define LIBMATTI_MC_Density_UNRECOVERABLY_DENSE 64.0

// Java: public static final double UNRECOVERABLY_THIN = -64.0
#define LIBMATTI_MC_Density_UNRECOVERABLY_THIN -64.0

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITY_H