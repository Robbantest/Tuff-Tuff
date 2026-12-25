#pragma once

#include "core/types.hpp"

enum TextureId : i32 {
    TEX_WHITE = 0,
    TEX_BEECHWOOD,
    TEX_PINE_FLOOR,
    TEX_TRASMATTA,
    TEX_WALLPAPER_90S,
    TEX_GRASS_MAT,
    TEX_BALLAST,
    TEX_BRICK,
    TEX_ROOF_TILES,
    TEX_RED_WOOD,
    TEX_PLASTER,
    TEX_ASPHALT,
    TEX_BACKDROP,
    TEX_TRANSFORMER,
    TEX_POSTER_VM94,
    TEX_POSTER_HOCKEY,
    TEX_POSTER_CAR,
    TEX_CRT_SCREEN,
    TEX_COUNT
};

void textures_init(i32 out_handles[TEX_COUNT]);
