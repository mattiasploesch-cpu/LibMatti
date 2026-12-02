# Base Mod / MattiForge MDK

This is the smallest useful MattiForge mod. It registers `basemod:base_block`
and its `BlockItem` through the same `RegisterEvent` a NeoForge mod uses.

## Build

```bash
cmake -S mods -B mods/build
cmake --build mods/build
```

The build writes `mods/basemod-1.0.so`. Start Matticraft with
`--gameDir <repo root>` and the loader picks it up from `mods/`.

## Make it your mod

1. Copy this folder to `mods/<your-mod>/`.
2. Change the target and `MOD_ID` in `CMakeLists.txt`.
3. Change `modId` and `displayName` in
   `resources/META-INF/mattiforge.mods.toml`, plus `metadata.matti`.
4. Rename `basemod_init` (the macro argument) and the `basemod:` ids in
   `src/base_mod.c`.
5. Put your assets under `resources/assets/<modid>/`.

The only API include is:

```c
#include "libmatti/mod.h"
```
