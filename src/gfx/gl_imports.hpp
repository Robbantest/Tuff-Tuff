#pragma once

#include "core/types.hpp"

// Thin WebGL2 + Audio C ABI imported from web/bridge.js.
// All GPU resources are represented as opaque integer handles (>= 1).
// Zero-copy pointers reference WASM linear memory directly.

#ifdef __wasm__
WASM_IMPORT("gl_create_program")    i32  gl_create_program(const char* vs, i32 vs_len, const char* fs, i32 fs_len);
WASM_IMPORT("gl_use_program")       void gl_use_program(i32 prog);
WASM_IMPORT("gl_get_uniform")       i32  gl_get_uniform(i32 prog, const char* name, i32 name_len);
WASM_IMPORT("gl_uniform1i")         void gl_uniform1i(i32 loc, i32 v);
WASM_IMPORT("gl_uniform1f")         void gl_uniform1f(i32 loc, f32 v);
WASM_IMPORT("gl_uniform2f")         void gl_uniform2f(i32 loc, f32 x, f32 y);
WASM_IMPORT("gl_uniform3f")         void gl_uniform3f(i32 loc, f32 x, f32 y, f32 z);
WASM_IMPORT("gl_uniform4f")         void gl_uniform4f(i32 loc, f32 x, f32 y, f32 z, f32 w);
WASM_IMPORT("gl_uniform_mat4")      void gl_uniform_mat4(i32 loc, const f32* m16);
WASM_IMPORT("gl_uniform_3fv")       void gl_uniform_3fv(i32 loc, const f32* ptr, i32 vec_count);
WASM_IMPORT("gl_uniform_4fv")       void gl_uniform_4fv(i32 loc, const f32* ptr, i32 vec_count);

WASM_IMPORT("gl_create_mesh")       i32  gl_create_mesh(const f32* verts, i32 vert_floats, const u32* indices, i32 idx_count);
WASM_IMPORT("gl_update_mesh")       void gl_update_mesh(i32 mesh, const f32* verts, i32 vert_floats, const u32* indices, i32 idx_count);
WASM_IMPORT("gl_destroy_mesh")      void gl_destroy_mesh(i32 mesh);
WASM_IMPORT("gl_draw_mesh")         void gl_draw_mesh(i32 mesh);

WASM_IMPORT("gl_create_texture")    i32  gl_create_texture(i32 w, i32 h, const u8* rgba, i32 repeat, i32 mipmap);
WASM_IMPORT("gl_bind_texture")      void gl_bind_texture(i32 slot, i32 tex);

WASM_IMPORT("gl_create_shadow_fbo")       i32  gl_create_shadow_fbo(i32 size);
WASM_IMPORT("gl_bind_shadow_fbo")         void gl_bind_shadow_fbo(i32 fbo, i32 size);
WASM_IMPORT("gl_bind_shadow_tex")         void gl_bind_shadow_tex(i32 slot, i32 fbo);

WASM_IMPORT("gl_create_rsm_fbo")          i32  gl_create_rsm_fbo(i32 size);
WASM_IMPORT("gl_bind_rsm_fbo")            void gl_bind_rsm_fbo(i32 fbo, i32 size);
WASM_IMPORT("gl_finish_rsm_and_bind_tex") void gl_finish_rsm_and_bind_tex(i32 fbo, i32 flux_slot, i32 norm_slot);

WASM_IMPORT("gl_bind_default_fb")         void gl_bind_default_fb(i32 w, i32 h);
WASM_IMPORT("gl_clear")             void gl_clear(f32 r, f32 g, f32 b, f32 a, i32 depth_only);
WASM_IMPORT("gl_set_state")         void gl_set_state(i32 depth_test, i32 depth_write, i32 blend_mode, i32 cull_mode, i32 poly_offset);

WASM_IMPORT("js_play_sfx")          void js_play_sfx(i32 sfx_id, f32 vol, f32 pitch);
#else
inline void js_play_sfx(i32, f32, f32) {}
#endif

// Sound effect IDs
enum SfxId : i32 {
    SFX_SNAP = 0,
    SFX_PLACE_WOOD = 1,
    SFX_PLACE_METAL = 2,
    SFX_DELETE = 3,
    SFX_SWITCH_CLICK = 4,
    SFX_SWITCH_LOCK = 5,
    SFX_HORN_STEAM = 6,
    SFX_HORN_ELECTRIC = 7,
    SFX_HORN_BRIO = 8,
    SFX_SELECT_LOCO = 9,
    SFX_CHUG = 10,
    SFX_UI_CLICK = 11
};
