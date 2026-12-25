#pragma once

#include "core/types.hpp"

// Simple POD-friendly dynamic array (avoids non-trivial global constructors)
template<typename T>
struct Vec {
    T* data_ptr;
    usize len;
    usize cap;

    void init() {
        data_ptr = nullptr;
        len = 0;
        cap = 0;
    }

    void freeAll() {
        if (data_ptr) {
            free_bytes(data_ptr);
            data_ptr = nullptr;
        }
        len = 0;
        cap = 0;
    }

    void clear() { len = 0; }

    void reserve(usize needed) {
        if (needed <= cap) return;
        usize ncap = cap ? cap * 2 : 16;
        if (ncap < needed) ncap = needed;
        data_ptr = (T*)realloc_bytes(data_ptr, ncap * sizeof(T));
        cap = ncap;
    }

    void resize(usize n) {
        reserve(n);
        if (n > len) {
            memset(data_ptr + len, 0, (n - len) * sizeof(T));
        }
        len = n;
    }

    void push(const T& v) {
        if (len >= cap) reserve(cap ? cap * 2 : 16);
        data_ptr[len++] = v;
    }

    T pop() {
        return data_ptr[--len];
    }

    void eraseAt(usize idx) {
        if (idx >= len) return;
        for (usize i = idx + 1; i < len; ++i) {
            data_ptr[i - 1] = data_ptr[i];
        }
        --len;
    }

    void eraseSwap(usize idx) {
        if (idx >= len) return;
        data_ptr[idx] = data_ptr[len - 1];
        --len;
    }

    usize size() const { return len; }
    bool empty() const { return len == 0; }
    T* data() { return data_ptr; }
    const T* data() const { return data_ptr; }
    T& operator[](usize i) { return data_ptr[i]; }
    const T& operator[](usize i) const { return data_ptr[i]; }
    T& back() { return data_ptr[len - 1]; }
    const T& back() const { return data_ptr[len - 1]; }
    T* begin() { return data_ptr; }
    T* end() { return data_ptr + len; }
    const T* begin() const { return data_ptr; }
    const T* end() const { return data_ptr + len; }
};

struct StrBuf {
    char* buf;
    usize len;
    usize cap;

    void init() { buf = nullptr; len = 0; cap = 0; }
    void freeAll() {
        if (buf) free_bytes(buf);
        buf = nullptr; len = 0; cap = 0;
    }
    void clear() {
        len = 0;
        if (buf) buf[0] = '\0';
    }
    void reserve(usize needed) {
        if (needed + 1 <= cap) return;
        usize ncap = cap ? cap * 2 : 256;
        while (ncap < needed + 1) ncap *= 2;
        buf = (char*)realloc_bytes(buf, ncap);
        cap = ncap;
    }
    void appendChar(char c) {
        reserve(len + 1);
        buf[len++] = c;
        buf[len] = '\0';
    }
    void append(const char* s) {
        if (!s) return;
        usize n = cstr_len(s);
        reserve(len + n);
        memcpy(buf + len, s, n);
        len += n;
        buf[len] = '\0';
    }
    void appendInt(i32 v) {
        char tmp[16];
        int i = 0;
        bool neg = v < 0;
        u32 uv = neg ? (u32)(-(i64)v) : (u32)v;
        if (uv == 0) tmp[i++] = '0';
        while (uv > 0) {
            tmp[i++] = (char)('0' + (uv % 10));
            uv /= 10;
        }
        if (neg) tmp[i++] = '-';
        reserve(len + i);
        while (i > 0) buf[len++] = tmp[--i];
        buf[len] = '\0';
    }
    void appendFloat(f32 v, int decimals = 2) {
        if (v < 0.0f) {
            appendChar('-');
            v = -v;
        }
        i32 mult = 1;
        for (int i = 0; i < decimals; ++i) mult *= 10;
        i32 scaled = (i32)(v * (f32)mult + 0.5f);
        appendInt(scaled / mult);
        if (decimals > 0) {
            appendChar('.');
            i32 frac = scaled % mult;
            for (int d = mult / 10; d >= 1; d /= 10) {
                appendChar((char)('0' + (frac / d) % 10));
            }
        }
    }
    void appendBool(bool b) {
        append(b ? "true" : "false");
    }
    void appendJsonStr(const char* s) {
        appendChar('"');
        if (s) {
            for (usize i = 0; s[i]; ++i) {
                unsigned char c = (unsigned char)s[i];
                if (c == '"' || c == '\\') {
                    appendChar('\\');
                    appendChar((char)c);
                } else if (c == '\n') {
                    append("\\n");
                } else if (c == '\r') {
                    append("\\r");
                } else if (c == '\t') {
                    append("\\t");
                } else {
                    appendChar((char)c);
                }
            }
        }
        appendChar('"');
    }
    const char* cstr() const { return buf ? buf : ""; }
};
