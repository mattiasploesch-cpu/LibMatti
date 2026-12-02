# Minimal MattiForge mod / MDK example.
#
# Build from the repository root:
#
#     cmake -S mods -B mods/build
#     cmake --build mods/build
#
# The result is mods/basemod-1.0.so. Copy this folder as the starting point
# for a new mod: rename the target, MOD_ID, metadata and source file.

matti_add_mod(basemod
        MOD_ID basemod
        MOD_VERSION 1.0
        SOURCES src/base_mod.c
        RESOURCES resources
)
