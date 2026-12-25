#pragma once

#include <stdint.h>
#include <stddef.h>

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i32 = int32_t;
using i64 = int64_t;
using f32 = float;
using f64 = double;
using usize = size_t;

#ifdef __wasm__
#define WASM_EXPORT(name) extern "C" __attribute__((export_name(name), visibility("default")))
#define WASM_IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(name)))
#else
#define WASM_EXPORT(name) extern "C"
#define WASM_IMPORT(name) extern "C"
#endif

extern "C" {
    void* memcpy(void* dst, const void* src, size_t n);
    void* memset(void* dst, int c, size_t n);
    void* memmove(void* dst, const void* src, size_t n);
    void* alloc_bytes(size_t size);
    void  free_bytes(void* ptr);
    void* realloc_bytes(void* ptr, size_t new_size);
}

#ifdef HOST_TEST
#include <stdlib.h>
inline void* alloc_bytes(size_t size) { return malloc(size ? size : 1); }
inline void  free_bytes(void* ptr) { free(ptr); }
inline void* realloc_bytes(void* ptr, size_t new_size) { return realloc(ptr, new_size ? new_size : 1); }
#endif

inline usize cstr_len(const char* s) {
    usize n = 0;
    while (s && s[n]) ++n;
    return n;
}

inline char to_lower_ascii(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c + 32);
    return c;
}
