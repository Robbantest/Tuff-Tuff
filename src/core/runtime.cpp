#ifdef __wasm__

#include "core/types.hpp"

extern "C" {
    extern unsigned char __heap_base;

    void* memcpy(void* dst, const void* src, size_t n) {
        u8* d = (u8*)dst;
        const u8* s = (const u8*)src;
        while (n--) *d++ = *s++;
        return dst;
    }

    void* memset(void* dst, int c, size_t n) {
        u8* d = (u8*)dst;
        u8 v = (u8)c;
        while (n--) *d++ = v;
        return dst;
    }

    void* memmove(void* dst, const void* src, size_t n) {
        u8* d = (u8*)dst;
        const u8* s = (const u8*)src;
        if (d < s) {
            while (n--) *d++ = *s++;
        } else if (d > s) {
            d += n;
            s += n;
            while (n--) *--d = *--s;
        }
        return dst;
    }

    // Simple aligned free-list allocator backed by WASM linear memory.
    struct BlockHeader {
        size_t size;
        BlockHeader* next;
        u32 magic;
        u32 used;
    };

    static constexpr u32 BLOCK_MAGIC = 0x54414739u; // "TAG9"
    static constexpr size_t ALIGN = 16;

    static size_t align_up(size_t x) {
        return (x + (ALIGN - 1)) & ~(ALIGN - 1);
    }

    static u8* g_heap_ptr = nullptr;
    static u8* g_heap_end = nullptr;
    static BlockHeader* g_free_list = nullptr;

    static void ensure_heap() {
        if (!g_heap_ptr) {
            size_t base = align_up((size_t)&__heap_base);
            g_heap_ptr = (u8*)base;
            size_t pages = __builtin_wasm_memory_size(0);
            g_heap_end = (u8*)(pages * 65536u);
        }
    }

    static void grow_heap(size_t needed) {
        size_t cur_avail = (size_t)(g_heap_end - g_heap_ptr);
        if (needed <= cur_avail) return;
        size_t extra = needed - cur_avail;
        size_t pages = (extra + 65535u) / 65536u;
        if (pages < 16) pages = 16; // grow in >= 1MB chunks
        size_t prev = __builtin_wasm_memory_grow(0, pages);
        if (prev == (size_t)-1) {
            // Try exact pages if large grow failed
            size_t min_pages = (extra + 65535u) / 65536u;
            prev = __builtin_wasm_memory_grow(0, min_pages);
            if (prev == (size_t)-1) __builtin_trap();
            g_heap_end = (u8*)((prev + min_pages) * 65536u);
            return;
        }
        g_heap_end = (u8*)((prev + pages) * 65536u);
    }

    void* alloc_bytes(size_t size) {
        ensure_heap();
        size_t total_payload = align_up(size ? size : 16);

        // First-fit search in free list
        BlockHeader** prev = &g_free_list;
        BlockHeader* cur = g_free_list;
        while (cur) {
            if (cur->size >= total_payload) {
                *prev = cur->next;
                cur->next = nullptr;
                cur->used = 1;
                return (u8*)cur + sizeof(BlockHeader);
            }
            prev = &cur->next;
            cur = cur->next;
        }

        size_t header_size = align_up(sizeof(BlockHeader));
        size_t needed = header_size + total_payload;
        grow_heap(needed);

        BlockHeader* blk = (BlockHeader*)g_heap_ptr;
        g_heap_ptr += needed;
        blk->size = total_payload;
        blk->next = nullptr;
        blk->magic = BLOCK_MAGIC;
        blk->used = 1;
        return (u8*)blk + header_size;
    }

    void free_bytes(void* ptr) {
        if (!ptr) return;
        size_t header_size = align_up(sizeof(BlockHeader));
        BlockHeader* blk = (BlockHeader*)((u8*)ptr - header_size);
        if (blk->magic != BLOCK_MAGIC || !blk->used) return;
        blk->used = 0;
        blk->next = g_free_list;
        g_free_list = blk;
    }

    void* realloc_bytes(void* ptr, size_t new_size) {
        if (!ptr) return alloc_bytes(new_size);
        size_t header_size = align_up(sizeof(BlockHeader));
        BlockHeader* blk = (BlockHeader*)((u8*)ptr - header_size);
        if (blk->size >= new_size) return ptr;
        void* np = alloc_bytes(new_size);
        memcpy(np, ptr, blk->size);
        free_bytes(ptr);
        return np;
    }
}

void* operator new(size_t size) { return alloc_bytes(size); }
void* operator new[](size_t size) { return alloc_bytes(size); }
void operator delete(void* ptr) noexcept { free_bytes(ptr); }
void operator delete[](void* ptr) noexcept { free_bytes(ptr); }
void operator delete(void* ptr, size_t) noexcept { free_bytes(ptr); }
void operator delete[](void* ptr, size_t) noexcept { free_bytes(ptr); }

// Dummy guard functions for static locals if ever emitted
extern "C" int __cxa_guard_acquire(long long* g) { return !(*((char*)g)); }
extern "C" void __cxa_guard_release(long long* g) { *((char*)g) = 1; }
extern "C" void __cxa_guard_abort(long long*) {}

#endif // __wasm__
