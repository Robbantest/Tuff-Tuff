#include "gfx/textures.hpp"
#include "gfx/gl_imports.hpp"
#include "core/math.hpp"

static inline u32 hash2(i32 x, i32 y, u32 seed) {
    u32 h = (u32)(x * 374761393 + y * 668265263) ^ seed;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static inline f32 valNoise(f32 x, f32 y, u32 seed) {
    i32 xi = (i32)m_floorf(x);
    i32 yi = (i32)m_floorf(y);
    f32 xf = x - (f32)xi;
    f32 yf = y - (f32)yi;
    f32 u = xf * xf * (3.0f - 2.0f * xf);
    f32 v = yf * yf * (3.0f - 2.0f * yf);
    auto h = [&](i32 ix, i32 iy) -> f32 {
        return (f32)(hash2(ix, iy, seed) & 0xFFFFu) / 65535.0f;
    };
    f32 a = h(xi, yi);
    f32 b = h(xi + 1, yi);
    f32 c = h(xi, yi + 1);
    f32 d = h(xi + 1, yi + 1);
    return m_lerp(m_lerp(a, b, u), m_lerp(c, d, u), v);
}

static inline f32 fbm(f32 x, f32 y, u32 seed, int octaves = 4) {
    f32 sum = 0.0f, amp = 0.5f, freq = 1.0f, norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += valNoise(x * freq, y * freq, seed + (u32)(i * 7919)) * amp;
        norm += amp;
        amp *= 0.5f;
        freq *= 2.03f;
    }
    return sum / norm;
}

static inline f32 valNoiseWrap(f32 x, f32 y, i32 period, u32 seed) {
    i32 xi = (i32)m_floorf(x);
    i32 yi = (i32)m_floorf(y);
    f32 xf = x - (f32)xi;
    f32 yf = y - (f32)yi;
    f32 u = xf * xf * (3.0f - 2.0f * xf);
    f32 v = yf * yf * (3.0f - 2.0f * yf);
    auto wrap = [&](i32 k) -> i32 {
        i32 m = k % period;
        return m < 0 ? m + period : m;
    };
    auto h = [&](i32 ix, i32 iy) -> f32 {
        return (f32)(hash2(wrap(ix), wrap(iy), seed) & 0xFFFFu) / 65535.0f;
    };
    f32 a = h(xi, yi);
    f32 b = h(xi + 1, yi);
    f32 c = h(xi, yi + 1);
    f32 d = h(xi + 1, yi + 1);
    return m_lerp(m_lerp(a, b, u), m_lerp(c, d, u), v);
}

static inline f32 fbmWrap(f32 u, f32 v, i32 basePeriod, u32 seed, int octaves = 4) {
    f32 sum = 0.0f, amp = 0.5f, norm = 0.0f;
    i32 p = basePeriod;
    for (int i = 0; i < octaves; ++i) {
        sum += valNoiseWrap(u * (f32)p, v * (f32)p, p, seed + (u32)(i * 7919)) * amp;
        norm += amp;
        amp *= 0.5f;
        p *= 2;
    }
    return sum / norm;
}

static inline void setPx(u8* buf, i32 w, i32 x, i32 y, f32 r, f32 g, f32 b, f32 a = 1.0f) {
    if (x < 0 || y < 0 || x >= w || y >= w) return;
    i32 idx = (y * w + x) * 4;
    buf[idx + 0] = (u8)m_clamp((i32)(r * 255.0f), 0, 255);
    buf[idx + 1] = (u8)m_clamp((i32)(g * 255.0f), 0, 255);
    buf[idx + 2] = (u8)m_clamp((i32)(b * 255.0f), 0, 255);
    buf[idx + 3] = (u8)m_clamp((i32)(a * 255.0f), 0, 255);
}

static void drawRect(u8* buf, i32 w, i32 x0, i32 y0, i32 rw, i32 rh, f32 r, f32 g, f32 b) {
    for (i32 y = y0; y < y0 + rh; ++y) {
        for (i32 x = x0; x < x0 + rw; ++x) {
            setPx(buf, w, x, y, r, g, b);
        }
    }
}

static void drawCircle(u8* buf, i32 w, i32 cx, i32 cy, i32 rad, f32 r, f32 g, f32 b) {
    i32 r2 = rad * rad;
    for (i32 y = cy - rad; y <= cy + rad; ++y) {
        for (i32 x = cx - rad; x <= cx + rad; ++x) {
            i32 dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy <= r2) setPx(buf, w, x, y, r, g, b);
        }
    }
}

// Crisp 5x7 pixel font for procedural 90s Swedish posters
static const u8 FONT_5X7[][7] = {
    // 0: ' '
    {0,0,0,0,0,0,0},
    // 1: 'V'
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
    // 2: 'M'
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
    // 3: '9'
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    // 4: '4'
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
    // 5: 'S'
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
    // 6: 'E'
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
    // 7: 'R'
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    // 8: 'I'
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    // 9: 'G'
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},
    // 10: 'T'
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
    // 11: 'K'
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
    // 12: 'O'
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    // 13: 'N'
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
    // 14: 'F'
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    // 15: '0'
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
    // 16: 'U'
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    // 17: 'B'
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
    // 18: 'A'
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
    // 19: 'L'
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    // 20: 'H'
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
    // 21: 'C'
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    // 22: 'Y'
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
    // 23: 'X'
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    // 24: '2'
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
    // 25: 'D'
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E},
};

static int glyphIndex(char c) {
    switch (c) {
        case 'V': return 1; case 'M': return 2; case '9': return 3; case '4': return 4;
        case 'S': return 5; case 'E': return 6; case 'R': return 7; case 'I': return 8;
        case 'G': return 9; case 'T': return 10; case 'K': return 11; case 'O': return 12;
        case 'N': return 13; case 'F': return 14; case '0': return 15; case 'U': return 16;
        case 'B': return 17; case 'A': return 18; case 'L': return 19; case 'H': return 20;
        case 'C': return 21; case 'Y': return 22; case 'X': return 23; case '2': return 24;
        case 'D': return 25; default: return 0;
    }
}

static void drawText(u8* buf, i32 w, i32 x0, i32 y0, const char* s, i32 scale, f32 r, f32 g, f32 b) {
    i32 cx = x0;
    for (usize i = 0; s[i]; ++i) {
        int gi = glyphIndex(s[i]);
        for (int row = 0; row < 7; ++row) {
            u8 bits = FONT_5X7[gi][row];
            for (int col = 0; col < 5; ++col) {
                if (bits & (1 << (4 - col))) {
                    drawRect(buf, w, cx + col * scale, y0 + (6 - row) * scale, scale, scale, r, g, b);
                }
            }
        }
        cx += 6 * scale;
    }
}

static void drawCrown(u8* buf, i32 w, i32 cx, i32 cy, i32 s, f32 r, f32 g, f32 b) {
    // Stylized Tre Kronor crown
    drawRect(buf, w, cx - 3*s, cy - 2*s, 6*s, 2*s, r, g, b);
    drawRect(buf, w, cx - 3*s, cy, 2*s, 2*s, r, g, b);
    drawRect(buf, w, cx - s, cy, 2*s, 3*s, r, g, b);
    drawRect(buf, w, cx + s, cy, 2*s, 2*s, r, g, b);
    drawCircle(buf, w, cx - 2*s, cy + 2*s + s/2, s/2 + 1, r, g, b);
    drawCircle(buf, w, cx, cy + 3*s + s/2, s/2 + 1, r, g, b);
    drawCircle(buf, w, cx + 2*s, cy + 2*s + s/2, s/2 + 1, r, g, b);
}

void textures_init(i32 out_handles[TEX_COUNT]) {
    constexpr i32 SZ = 256;
    u8* buf = (u8*)alloc_bytes((usize)(SZ * SZ * 4));

    // 0: TEX_WHITE (4x4 pure white)
    {
        u8 white[16 * 4];
        memset(white, 255, sizeof(white));
        out_handles[TEX_WHITE] = gl_create_texture(4, 4, white, 1, 0);
    }

    // 1: TEX_BEECHWOOD (pale creamy Scandinavian Brio beechwood with fine wood grain & subtle flecks)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 u = (f32)x / SZ, v = (f32)y / SZ;
            f32 warp = fbm(u * 4.0f, v * 2.0f, 11, 3) * 0.12f;
            f32 rings = m_sinf((u * 14.0f + warp * 8.0f) * TWO_PI) * 0.5f + 0.5f;
            f32 fine = valNoise(u * 60.0f, v * 12.0f, 31);
            f32 grain = rings * 0.22f + fine * 0.16f;
            f32 r = m_lerp(0.92f, 0.82f, grain);
            f32 g = m_lerp(0.79f, 0.67f, grain);
            f32 b = m_lerp(0.58f, 0.46f, grain);
            // Tiny beechwood ray flecks
            if (valNoise(u * 90.0f, v * 28.0f, 99) > 0.87f) {
                r *= 0.92f; g *= 0.90f; b *= 0.88f;
            }
            setPx(buf, SZ, x, y, r, g, b);
        }
    }
    out_handles[TEX_BEECHWOOD] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 2: TEX_PINE_FLOOR (Swedish 90s light pine floorboards)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            i32 plankIdx = y / 42;
            i32 py = y % 42;
            f32 u = (f32)x / SZ, v = (f32)y / SZ;
            f32 seam = (py == 0 || py == 41 || ((x + plankIdx * 97) % SZ == 0)) ? 0.58f : 1.0f;
            f32 tone = 0.94f + (f32)(hash2(plankIdx, 7, 123) & 255) / 255.0f * 0.12f;
            f32 streak = fbm(u * 3.5f + plankIdx * 1.7f, v * 22.0f, 41, 3);
            // Occasional wood knot
            f32 kx = m_fmodf(u + plankIdx * 0.37f, 1.0f) - 0.5f;
            f32 ky = ((f32)py / 42.0f) - 0.5f;
            f32 kd = m_sqrtf(kx * kx * 8.0f + ky * ky * 2.5f);
            f32 knot = kd < 0.14f ? m_lerp(0.60f, 1.0f, kd / 0.14f) : 1.0f;
            f32 k = seam * tone * knot;
            f32 r = m_lerp(0.79f, 0.66f, streak) * k;
            f32 g = m_lerp(0.64f, 0.50f, streak) * k;
            f32 b = m_lerp(0.42f, 0.31f, streak) * k;
            setPx(buf, SZ, x, y, r, g, b);
        }
    }
    out_handles[TEX_PINE_FLOOR] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 3: TEX_TRASMATTA (classic Swedish striped rag rug)
    for (i32 y = 0; y < SZ; ++y) {
        i32 band = (y / 8) % 16;
        f32 br = 0.85f, bg = 0.82f, bb = 0.76f;
        switch (band) {
            case 0: case 1: br = 0.16f; bg = 0.32f; bb = 0.58f; break; // blue
            case 2: br = 0.90f; bg = 0.87f; bb = 0.78f; break;         // cream
            case 3: br = 0.76f; bg = 0.22f; bb = 0.20f; break;         // red
            case 4: case 5: br = 0.92f; bg = 0.89f; bb = 0.82f; break; // cream
            case 6: br = 0.88f; bg = 0.68f; bb = 0.18f; break;         // ochre yellow
            case 7: br = 0.20f; bg = 0.45f; bb = 0.34f; break;         // forest green
            case 8: case 9: br = 0.16f; bg = 0.32f; bb = 0.58f; break; // blue
            case 10: br = 0.78f; bg = 0.25f; bb = 0.22f; break;        // red
            case 11: br = 0.92f; bg = 0.89f; bb = 0.82f; break;        // cream
            case 12: br = 0.36f; bg = 0.58f; bb = 0.78f; break;        // sky blue
            case 13: br = 0.88f; bg = 0.68f; bb = 0.18f; break;        // yellow
            case 14: case 15: br = 0.86f; bg = 0.82f; bb = 0.74f; break;
        }
        for (i32 x = 0; x < SZ; ++x) {
            f32 weave = ((x + (y / 2)) % 4 == 0) ? 0.84f : 1.04f;
            f32 n = valNoise((f32)x * 0.25f, (f32)y * 0.15f, 77) * 0.14f + 0.93f;
            setPx(buf, SZ, x, y, br * weave * n, bg * weave * n, bb * weave * n);
        }
    }
    out_handles[TEX_TRASMATTA] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 4: TEX_WALLPAPER_90S (soft Swedish 90s sky-blue pinstripe wallpaper)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            i32 stripe = x % 32;
            f32 n = valNoise((f32)x * 0.08f, (f32)y * 0.08f, 202) * 0.03f;
            f32 r = 0.77f + n, g = 0.84f + n, b = 0.90f + n;
            if (stripe < 6) {
                r = 0.66f + n; g = 0.76f + n; b = 0.86f + n;
            } else if (stripe == 16) {
                r = 0.86f; g = 0.89f; b = 0.93f;
            }
            setPx(buf, SZ, x, y, r, g, b);
        }
    }
    out_handles[TEX_WALLPAPER_90S] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 5: TEX_GRASS_MAT (authentic mottled olive/mossy flocked Märklin model grass — seamlessly tiled!)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 u = (f32)x / SZ, v = (f32)y / SZ;
            f32 macro = fbmWrap(u, v, 4, 303, 4);
            f32 patch = fbmWrap(u + 0.31f, v + 0.17f, 8, 347, 3);
            f32 micro = valNoiseWrap(u * 64.0f, v * 64.0f, 64, 313);
            f32 speckle = (f32)(hash2(x, y, 331) & 63) / 63.0f;
            // Base olive-moss turf
            f32 r = m_lerp(0.24f, 0.35f, macro * 0.55f + micro * 0.30f + speckle * 0.15f);
            f32 g = m_lerp(0.32f, 0.43f, macro * 0.55f + micro * 0.30f + speckle * 0.15f);
            f32 b = m_lerp(0.16f, 0.23f, macro * 0.55f + micro * 0.30f + speckle * 0.15f);
            // Dry meadow straw patches for lived-in diorama feel
            if (patch > 0.58f) {
                f32 wt = m_clamp((patch - 0.58f) / 0.26f, 0.0f, 0.55f);
                r = m_lerp(r, 0.46f, wt);
                g = m_lerp(g, 0.44f, wt);
                b = m_lerp(b, 0.26f, wt);
            } else if (patch < 0.36f) {
                f32 mt = m_clamp((0.36f - patch) / 0.22f, 0.0f, 0.45f);
                r = m_lerp(r, 0.17f, mt);
                g = m_lerp(g, 0.24f, mt);
                b = m_lerp(b, 0.13f, mt);
            }
            setPx(buf, SZ, x, y, r, g, b);
        }
    }
    out_handles[TEX_GRASS_MAT] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 6: TEX_BALLAST (richer dark crushed granite & oiled yard gravel)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 p = valNoise((f32)x * 0.9f, (f32)y * 0.9f, 401);
            f32 q = valNoise((f32)x * 2.1f, (f32)y * 2.1f, 409);
            f32 grain = (f32)(hash2(x, y, 421) & 31) / 31.0f;
            f32 g = 0.20f + p * 0.16f + q * 0.12f + grain * 0.11f;
            f32 warm = ((f32)(hash2(x / 2, y / 2, 419) & 15) / 15.0f - 0.3f) * 0.07f;
            setPx(buf, SZ, x, y, g + warm * 1.2f, g + warm * 0.6f, g - warm * 0.4f);
        }
    }
    out_handles[TEX_BALLAST] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 7: TEX_BRICK (warm red brick wall with pale mortar)
    for (i32 y = 0; y < SZ; ++y) {
        i32 row = y / 32;
        i32 ry = y % 32;
        for (i32 x = 0; x < SZ; ++x) {
            i32 ox = (x + (row & 1) * 32) % 64;
            bool mortar = (ry < 3 || ox < 3);
            if (mortar) {
                f32 m = 0.68f + valNoise((f32)x * 0.4f, (f32)y * 0.4f, 501) * 0.08f;
                setPx(buf, SZ, x, y, m, m * 0.97f, m * 0.92f);
            } else {
                f32 bvar = 0.82f + (f32)(hash2(x / 64 + row, row, 509) & 63) / 63.0f * 0.28f;
                f32 n = valNoise((f32)x * 0.35f, (f32)y * 0.35f, 521) * 0.12f;
                setPx(buf, SZ, x, y, (0.58f + n) * bvar, (0.22f + n * 0.45f) * bvar, (0.16f + n * 0.3f) * bvar);
            }
        }
    }
    out_handles[TEX_BRICK] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 8: TEX_ROOF_TILES (terracotta scalloped Swedish roof tile courses)
    for (i32 y = 0; y < SZ; ++y) {
        i32 row = y / 24;
        i32 ry = y % 24;
        f32 overlap = (ry < 3) ? 0.56f : m_lerp(0.82f, 1.08f, (f32)ry / 23.0f);
        for (i32 x = 0; x < SZ; ++x) {
            i32 tx = (x + (row & 1) * 10) % 20;
            f32 arc = m_sinf(((f32)tx / 20.0f) * PI);
            f32 ridge = 0.80f + arc * 0.26f;
            f32 tvar = 0.86f + (f32)(hash2((x + (row & 1) * 10) / 20, row, 607) & 31) / 31.0f * 0.24f;
            f32 moss = fbm((f32)x / 36.0f, (f32)y / 36.0f, 613, 3);
            f32 r = 0.62f * overlap * ridge * tvar;
            f32 g = 0.24f * overlap * ridge * tvar;
            f32 b = 0.14f * overlap * ridge * tvar;
            if (moss > 0.68f) {
                f32 mw = (moss - 0.68f) * 1.1f;
                r = m_lerp(r, 0.28f, mw); g = m_lerp(g, 0.26f, mw); b = m_lerp(b, 0.18f, mw);
            }
            setPx(buf, SZ, x, y, r, g, b);
        }
    }
    out_handles[TEX_ROOF_TILES] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 9: TEX_RED_WOOD (authentic Faluröd vertical Swedish timber board siding)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            i32 board = x / 16;
            i32 bx = x % 16;
            f32 seam = (bx == 0) ? 0.50f : ((bx == 1 || bx == 15) ? 0.84f : 1.0f);
            f32 grain = fbm((f32)x * 0.18f, (f32)y * 0.035f + board * 2.1f, 701, 3);
            f32 bvar = 0.90f + (f32)(hash2(board, 3, 709) & 31) / 31.0f * 0.18f;
            f32 k = seam * bvar;
            setPx(buf, SZ, x, y, m_lerp(0.46f, 0.58f, grain) * k,
                                 m_lerp(0.11f, 0.16f, grain) * k,
                                 m_lerp(0.10f, 0.14f, grain) * k);
        }
    }
    out_handles[TEX_RED_WOOD] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 10: TEX_PLASTER (warm weathered cream stucco plaster)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 macro = fbm((f32)x / 52.0f, (f32)y / 52.0f, 809, 3);
            f32 grit = valNoise((f32)x * 0.85f, (f32)y * 0.85f, 821);
            f32 v = 0.82f + macro * 0.12f + grit * 0.06f;
            setPx(buf, SZ, x, y, v, v * 0.98f, v * 0.93f);
        }
    }
    out_handles[TEX_PLASTER] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 11: TEX_ASPHALT (matte speckled grey tarmac with aggregate)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 wear = fbm((f32)x / 40.0f, (f32)y / 40.0f, 907, 3);
            f32 agg = valNoise((f32)x * 1.4f, (f32)y * 1.4f, 919);
            f32 speck = (f32)(hash2(x, y, 929) & 31) / 31.0f;
            f32 g = 0.24f + wear * 0.09f + agg * 0.07f + speck * 0.06f;
            setPx(buf, SZ, x, y, g, g * 1.01f, g * 1.04f);
        }
    }
    out_handles[TEX_ASPHALT] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 12: TEX_BACKDROP (scenic painted diorama sky & rolling Swedish hills/trees — seamless horizontally)
    for (i32 y = 0; y < SZ; ++y) {
        f32 t = (f32)y / SZ;
        for (i32 x = 0; x < SZ; ++x) {
            f32 u = (f32)x / SZ;
            f32 hillFar = 0.44f + 0.08f * m_sinf(u * TWO_PI * 1.0f + 0.4f) + 0.06f * fbmWrap(u, 0.25f, 4, 101, 3);
            f32 hillNear = 0.28f + 0.07f * m_sinf(u * TWO_PI * 2.0f + 1.8f) + 0.05f * fbmWrap(u, 0.65f, 8, 107, 3);
            f32 cloud = fbmWrap(u, t * 0.5f, 4, 113, 3);
            if (t < hillNear) {
                f32 n = valNoiseWrap(u * 48.0f, t * 48.0f, 48, 127) * 0.09f;
                setPx(buf, SZ, x, y, 0.24f + n, 0.36f + n, 0.19f + n * 0.45f);
            } else if (t < hillFar) {
                f32 n = valNoiseWrap(u * 32.0f, t * 32.0f, 32, 131) * 0.07f;
                setPx(buf, SZ, x, y, 0.36f + n, 0.49f + n, 0.34f + n * 0.8f);
            } else {
                f32 st = (t - hillFar) / m_max(1.0f - hillFar, 0.01f);
                f32 r = m_lerp(0.68f, 0.44f, st);
                f32 g = m_lerp(0.81f, 0.64f, st);
                f32 b = m_lerp(0.92f, 0.86f, st);
                if (cloud > 0.53f && t > 0.52f) {
                    f32 cw = m_clamp((cloud - 0.53f) * 2.5f, 0.0f, 0.78f);
                    r = m_lerp(r, 0.96f, cw); g = m_lerp(g, 0.97f, cw); b = m_lerp(b, 0.98f, cw);
                }
                setPx(buf, SZ, x, y, r, g, b);
            }
        }
    }
    out_handles[TEX_BACKDROP] = gl_create_texture(SZ, SZ, buf, 1, 1);

    // 13: TEX_TRANSFORMER (classic blue Märklin 280 faceplate with crisp dial & bold red Dymo strip)
    for (i32 y = 0; y < SZ; ++y) {
        for (i32 x = 0; x < SZ; ++x) {
            f32 n = valNoise((f32)x * 0.2f, (f32)y * 0.2f, 1103) * 0.04f;
            setPx(buf, SZ, x, y, 0.08f + n, 0.27f + n, 0.62f + n);
        }
    }
    // Crisp bright inner faceplate panel inside blue steel border
    drawRect(buf, SZ, 18, 18, SZ - 36, SZ - 36, 0.92f, 0.94f, 0.97f);
    drawRect(buf, SZ, 24, 24, SZ - 48, SZ - 48, 0.14f, 0.36f, 0.72f);
    // Bold white circular speed dial & dark inner disc
    drawCircle(buf, SZ, 128, 148, 76, 0.97f, 0.97f, 0.98f);
    drawCircle(buf, SZ, 128, 148, 60, 0.11f, 0.13f, 0.16f);
    drawCircle(buf, SZ, 128, 148, 54, 0.17f, 0.20f, 0.25f);
    // High-contrast tick marks around white dial ring
    for (int i = -6; i <= 6; ++i) {
        f32 ang = (f32)i * 0.36f + HALF_PI;
        i32 tx = 128 + (i32)(m_cosf(ang) * 68.0f);
        i32 ty = 148 + (i32)(m_sinf(ang) * 68.0f);
        drawCircle(buf, SZ, tx, ty, (i == 0 || i == -6 || i == 6) ? 5 : 3, 0.06f, 0.07f, 0.09f);
    }
    // Bright directional indicator arrows on left/right of dial
    drawRect(buf, SZ, 38, 142, 10, 12, 0.96f, 0.80f, 0.16f);
    drawRect(buf, SZ, SZ - 48, 142, 10, 12, 0.96f, 0.80f, 0.16f);
    // Bold white/red DRIFT 280 label strip at bottom
    drawRect(buf, SZ, 28, 30, SZ - 56, 38, 0.98f, 0.97f, 0.93f);
    drawRect(buf, SZ, 32, 34, SZ - 64, 30, 0.82f, 0.13f, 0.11f);
    drawText(buf, SZ, 48, 42, "DRIFT 280", 2, 1.0f, 0.98f, 0.94f);
    out_handles[TEX_TRANSFORMER] = gl_create_texture(SZ, SZ, buf, 0, 1);

    // 8: TEX_POSTER_VM94 ("VM 94 SVERIGE" classic Swedish summer football poster!)
    for (i32 y = 0; y < SZ; ++y) {
        f32 t = (f32)y / SZ;
        for (i32 x = 0; x < SZ; ++x) {
            // Vivid blue sky gradient fading into green pitch at bottom
            if (y < 68) {
                f32 stripe = ((y / 14) & 1) ? 0.92f : 1.0f;
                setPx(buf, SZ, x, y, 0.14f * stripe, 0.52f * stripe, 0.20f * stripe);
            } else {
                setPx(buf, SZ, x, y, m_lerp(0.06f, 0.02f, t), m_lerp(0.32f, 0.18f, t), m_lerp(0.72f, 0.50f, t));
            }
        }
    }
    // Yellow Swedish cross band accent
    drawRect(buf, SZ, 0, 122, SZ, 20, 0.98f, 0.82f, 0.10f);
    drawRect(buf, SZ, 82, 68, 20, SZ - 68, 0.98f, 0.82f, 0.10f);
    // Crisp football in center
    drawCircle(buf, SZ, 128, 86, 32, 0.96f, 0.96f, 0.96f);
    drawCircle(buf, SZ, 128, 86, 10, 0.10f, 0.10f, 0.12f);
    drawCircle(buf, SZ, 108, 98, 7, 0.10f, 0.10f, 0.12f);
    drawCircle(buf, SZ, 148, 98, 7, 0.10f, 0.10f, 0.12f);
    drawCircle(buf, SZ, 114, 68, 7, 0.10f, 0.10f, 0.12f);
    drawCircle(buf, SZ, 142, 68, 7, 0.10f, 0.10f, 0.12f);
    // Poster text
    drawText(buf, SZ, 38, 178, "VM 94", 6, 1.0f, 0.86f, 0.12f);
    drawText(buf, SZ, 24, 24, "SVERIGE", 5, 1.0f, 0.96f, 0.85f);
    out_handles[TEX_POSTER_VM94] = gl_create_texture(SZ, SZ, buf, 0, 1);

    // 9: TEX_POSTER_HOCKEY ("TRE KRONOR" iconic Swedish hockey poster!)
    for (i32 y = 0; y < SZ; ++y) {
        f32 t = (f32)y / SZ;
        for (i32 x = 0; x < SZ; ++x) {
            setPx(buf, SZ, x, y, m_lerp(0.03f, 0.08f, t), m_lerp(0.14f, 0.28f, t), m_lerp(0.38f, 0.62f, t));
        }
    }
    // Ice sheen bottom
    drawRect(buf, SZ, 0, 0, SZ, 46, 0.80f, 0.90f, 0.98f);
    drawRect(buf, SZ, 10, 44, SZ - 20, 6, 0.86f, 0.14f, 0.16f);
    // Three golden crowns
    drawCrown(buf, SZ, 94, 152, 8, 1.0f, 0.82f, 0.10f);
    drawCrown(buf, SZ, 162, 152, 8, 1.0f, 0.82f, 0.10f);
    drawCrown(buf, SZ, 128, 102, 8, 1.0f, 0.82f, 0.10f);
    // Text
    drawText(buf, SZ, 82, 206, "TRE", 5, 1.0f, 0.84f, 0.16f);
    drawText(buf, SZ, 38, 58, "KRONOR", 5, 1.0f, 0.96f, 0.88f);
    // White border inside frame
    drawRect(buf, SZ, 6, 6, SZ - 12, 4, 0.95f, 0.84f, 0.22f);
    drawRect(buf, SZ, 6, SZ - 10, SZ - 12, 4, 0.95f, 0.84f, 0.22f);
    out_handles[TEX_POSTER_HOCKEY] = gl_create_texture(SZ, SZ, buf, 0, 1);

    // 10: TEX_POSTER_CAR (classic 90s bedroom red supercar sunset poster)
    for (i32 y = 0; y < SZ; ++y) {
        f32 t = (f32)y / SZ;
        for (i32 x = 0; x < SZ; ++x) {
            if (y < 92) {
                // Dark synth-grid asphalt
                bool line = (y % 18 < 2) || (((x - 128) * 92 / m_max(93 - y, 4)) % 34 == 0);
                setPx(buf, SZ, x, y, line ? 0.88f : 0.08f, line ? 0.28f : 0.07f, line ? 0.58f : 0.15f);
            } else {
                // Warm 90s sunset gradient
                f32 st = (t - 0.36f) / 0.64f;
                setPx(buf, SZ, x, y, m_lerp(0.98f, 0.24f, st), m_lerp(0.42f, 0.10f, st), m_lerp(0.28f, 0.42f, st));
            }
        }
    }
    drawCircle(buf, SZ, 128, 122, 42, 1.0f, 0.86f, 0.28f);
    // Stylized red wedge supercar silhouette
    drawRect(buf, SZ, 42, 74, 172, 26, 0.88f, 0.12f, 0.12f);
    drawRect(buf, SZ, 76, 98, 96, 18, 0.92f, 0.16f, 0.16f);
    drawRect(buf, SZ, 86, 100, 74, 12, 0.14f, 0.18f, 0.26f); // windshield
    drawRect(buf, SZ, 198, 92, 14, 24, 0.82f, 0.08f, 0.08f); // rear wing!
    drawRect(buf, SZ, 190, 114, 28, 6, 0.96f, 0.16f, 0.16f);
    drawCircle(buf, SZ, 78, 72, 16, 0.08f, 0.08f, 0.09f);
    drawCircle(buf, SZ, 78, 72, 8, 0.78f, 0.80f, 0.84f);
    drawCircle(buf, SZ, 178, 72, 16, 0.08f, 0.08f, 0.09f);
    drawCircle(buf, SZ, 178, 72, 8, 0.78f, 0.80f, 0.84f);
    drawText(buf, SZ, 38, 200, "TURBO", 6, 1.0f, 0.95f, 0.80f);
    out_handles[TEX_POSTER_CAR] = gl_create_texture(SZ, SZ, buf, 0, 1);

    // 11: TEX_CRT_SCREEN (glowing 90s Amiga / DOS retro game monitor)
    for (i32 y = 0; y < SZ; ++y) {
        f32 scan = (y & 3) == 0 ? 0.86f : 1.0f;
        for (i32 x = 0; x < SZ; ++x) {
            f32 r = 0.06f, g = 0.18f, b = 0.56f;
            if (y > 220) { r = 0.82f; g = 0.84f; b = 0.88f; }
            setPx(buf, SZ, x, y, r * scan, g * scan, b * scan);
        }
    }
    // Retro game window + score
    drawRect(buf, SZ, 24, 34, 208, 168, 0.04f, 0.06f, 0.12f);
    drawRect(buf, SZ, 24, 186, 208, 16, 0.95f, 0.55f, 0.12f);
    drawRect(buf, SZ, 36, 48, 184, 14, 0.22f, 0.72f, 0.24f);
    drawRect(buf, SZ, 120, 82, 18, 26, 0.96f, 0.88f, 0.22f);
    drawCircle(buf, SZ, 76, 130, 14, 0.96f, 0.28f, 0.26f);
    drawCircle(buf, SZ, 178, 140, 12, 0.24f, 0.90f, 0.96f);
    drawText(buf, SZ, 48, 228, "OS 1994", 3, 0.10f, 0.14f, 0.28f);
    out_handles[TEX_CRT_SCREEN] = gl_create_texture(SZ, SZ, buf, 0, 1);

    free_bytes(buf);
}
