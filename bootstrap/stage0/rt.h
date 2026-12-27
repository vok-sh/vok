/* SPDX-FileCopyrightText: 2026 Giz Inc. */
/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Minimal C99 runtime for Vok Stage-0 bootstrap output (stage1.c).
 * Zero external dependencies; standard C99 library only.
 */
#ifndef VOK_STAGE0_RT_H
#define VOK_STAGE0_RT_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

static inline void vok_trap(const char *msg) {
    fprintf(stderr, "vok-stage1 trap: %s\n", msg);
    exit(2);
}

static inline void *vok_xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) vok_trap("out of memory");
    return p;
}

static inline void *vok_xcalloc(size_t c, size_t n) {
    void *p = calloc(c ? c : 1, n ? n : 1);
    if (!p) vok_trap("out of memory");
    return p;
}

static inline void *vok_xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) vok_trap("out of memory");
    return q;
}

/* --- Wrapping arithmetic (no signed overflow UB) --- */
static inline int64_t vok_wrap_add_i64(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a + (uint64_t)b);
}
static inline int64_t vok_wrap_sub_i64(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a - (uint64_t)b);
}
static inline int64_t vok_wrap_mul_i64(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a * (uint64_t)b);
}
static inline uint64_t vok_wrap_add_u64(uint64_t a, uint64_t b) { return a + b; }
static inline uint64_t vok_wrap_sub_u64(uint64_t a, uint64_t b) { return a - b; }
static inline uint64_t vok_wrap_mul_u64(uint64_t a, uint64_t b) { return a * b; }

static inline int64_t vok_shr_i64(int64_t a, int64_t s) {
    if (s < 0 || s >= 64) return a < 0 ? -1 : 0;
    uint64_t u = (uint64_t)a;
    if (a < 0) return (int64_t)((u >> (uint64_t)s) | (~0ULL << (64 - (uint64_t)s)));
    return (int64_t)(u >> (uint64_t)s);
}
static inline uint64_t vok_shr_u64(uint64_t a, uint64_t s) {
    return s >= 64 ? 0ULL : (a >> s);
}
static inline uint64_t vok_shl_u64(uint64_t a, uint64_t s) {
    return s >= 64 ? 0ULL : (a << s);
}
static inline int64_t vok_ctz_u64(uint64_t x) {
    if (x == 0) return 64;
    int64_t n = 0;
    while ((x & 1ULL) == 0) { x >>= 1; n++; }
    return n;
}
static inline int64_t vok_clz_u64(uint64_t x) {
    if (x == 0) return 64;
    int64_t n = 0;
    while ((x & (1ULL << 63)) == 0) { x <<= 1; n++; }
    return n;
}
static inline int64_t vok_popcount_u64(uint64_t x) {
    int64_t n = 0;
    while (x) { x &= x - 1; n++; }
    return n;
}

/* --- Copy-on-write bytes --- */
typedef struct {
    uint8_t *data;
    int64_t len;
    int64_t cap;   /* -1 for static literal or borrowed external buffer */
    int64_t *rc;   /* NULL for static/borrowed */
} vok_bytes;

static inline vok_bytes vb_lit(const char *s, int64_t len) {
    vok_bytes b;
    b.data = (uint8_t *)s;
    b.len = len;
    b.cap = -1;
    b.rc = NULL;
    return b;
}

static inline vok_bytes vb_empty(void) {
    vok_bytes b = { NULL, 0, -1, NULL };
    return b;
}

static inline vok_bytes vb_copy_raw(const uint8_t *src, int64_t len) {
    vok_bytes b;
    if (len <= 0) return vb_empty();
    b.data = (uint8_t *)vok_xmalloc((size_t)len);
    memcpy(b.data, src, (size_t)len);
    b.len = len;
    b.cap = len;
    b.rc = (int64_t *)vok_xmalloc(sizeof(int64_t));
    *b.rc = 1;
    return b;
}

/* Unique backing store for mutation (COW). */
static inline void vb_make_unique(vok_bytes *b, int64_t min_cap) {
    if (b->cap >= 0 && b->rc != NULL && *b->rc == 1 && b->cap >= min_cap) return;
    int64_t new_cap = (b->cap > 0 ? b->cap * 2 : 16);
    if (new_cap < min_cap) new_cap = min_cap;
    if (new_cap < b->len) new_cap = b->len;
    uint8_t *nd = (uint8_t *)vok_xmalloc((size_t)new_cap);
    if (b->len > 0 && b->data) memcpy(nd, b->data, (size_t)b->len);
    if (b->rc && *b->rc == 1 && b->cap >= 0) {
        free(b->data);
        b->data = nd;
        b->cap = new_cap;
        return;
    }
    b->data = nd;
    b->cap = new_cap;
    b->rc = (int64_t *)vok_xmalloc(sizeof(int64_t));
    *b->rc = 1;
}

/* Shallow copy retains ownership (stage1 is single-shot, so we intentionally bump rc without freeing). */
static inline vok_bytes vb_dup(vok_bytes b) {
    if (b.rc) (*b.rc)++;
    return b;
}

static inline uint64_t vb_get(vok_bytes b, int64_t i) {
    if (i < 0 || i >= b.len) vok_trap("bytes index out of bounds");
    return (uint64_t)b.data[i];
}

static inline void vb_set(vok_bytes *b, int64_t i, uint64_t v) {
    if (i < 0 || i >= b->len) vok_trap("bytes set out of bounds");
    vb_make_unique(b, b->len);
    b->data[i] = (uint8_t)(v & 0xFFu);
}

static inline void vb_push(vok_bytes *b, uint64_t v) {
    vb_make_unique(b, b->len + 1);
    b->data[b->len++] = (uint8_t)(v & 0xFFu);
}

static inline vok_bytes vb_slice(vok_bytes b, int64_t start, int64_t end) {
    if (start < 0) start = 0;
    if (end > b.len) end = b.len;
    if (end <= start) return vb_empty();
    /* O(1) COW slice view: borrows backing buffer until mutated (vb_make_unique copies). */
    vok_bytes s;
    s.data = b.data + start;
    s.len = end - start;
    s.cap = -1;
    s.rc = NULL;
    return s;
}

static inline vok_bytes vb_cat(vok_bytes a, vok_bytes b) {
    if (a.len == 0) return b;
    if (b.len == 0) return a;
    int64_t total = a.len + b.len;
    vok_bytes out;
    out.data = (uint8_t *)vok_xmalloc((size_t)total);
    memcpy(out.data, a.data, (size_t)a.len);
    memcpy(out.data + a.len, b.data, (size_t)b.len);
    out.len = total;
    out.cap = total;
    out.rc = (int64_t *)vok_xmalloc(sizeof(int64_t));
    *out.rc = 1;
    return out;
}

static inline bool vb_eq(vok_bytes a, vok_bytes b) {
    if (a.len != b.len) return false;
    if (a.len == 0) return true;
    return memcmp(a.data, b.data, (size_t)a.len) == 0;
}

static inline int vb_cmp(vok_bytes a, vok_bytes b) {
    int64_t n = a.len < b.len ? a.len : b.len;
    if (n > 0) {
        int r = memcmp(a.data, b.data, (size_t)n);
        if (r != 0) return r;
    }
    return a.len < b.len ? -1 : (a.len > b.len ? 1 : 0);
}

static inline bool vb_starts_with(vok_bytes a, vok_bytes p) {
    if (p.len > a.len) return false;
    if (p.len == 0) return true;
    return memcmp(a.data, p.data, (size_t)p.len) == 0;
}

static inline bool vb_ends_with(vok_bytes a, vok_bytes s) {
    if (s.len > a.len) return false;
    if (s.len == 0) return true;
    return memcmp(a.data + (a.len - s.len), s.data, (size_t)s.len) == 0;
}

static inline int64_t vb_index_of(vok_bytes a, vok_bytes needle, int64_t from) {
    if (from < 0) from = 0;
    if (needle.len == 0) return from <= a.len ? from : -1;
    if (from + needle.len > a.len) return -1;
    for (int64_t i = from; i <= a.len - needle.len; i++) {
        if (memcmp(a.data + i, needle.data, (size_t)needle.len) == 0) return i;
    }
    return -1;
}

static inline vok_bytes vb_fill(int64_t n, uint64_t v) {
    if (n <= 0) return vb_empty();
    vok_bytes b;
    b.data = (uint8_t *)vok_xmalloc((size_t)n);
    memset(b.data, (int)(v & 0xFFu), (size_t)n);
    b.len = n; b.cap = n;
    b.rc = (int64_t *)vok_xmalloc(sizeof(int64_t));
    *b.rc = 1;
    return b;
}

static inline vok_bytes vb_from_i64(int64_t v) {
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "%lld", (long long)v);
    return vb_copy_raw((const uint8_t *)buf, n > 0 ? n : 0);
}

static inline vok_bytes vb_from_u64(uint64_t v) {
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
    return vb_copy_raw((const uint8_t *)buf, n > 0 ? n : 0);
}

static inline uint64_t vok_read_u64(vok_bytes b, int64_t off) {
    if (off < 0 || off + 8 > b.len) vok_trap("_read_u64 out of bounds");
    uint64_t v = 0;
    memcpy(&v, b.data + off, 8);
    return v;
}

/* --- Slice views --- */
typedef struct { const int64_t *data; int64_t len; } vok_view_i64;
typedef struct { int64_t *data; int64_t len; } vok_mview_i64;
typedef struct { const uint64_t *data; int64_t len; } vok_view_u64;
typedef struct { uint64_t *data; int64_t len; } vok_mview_u64;

static inline vok_view_i64 vok_as_view_i64(vok_mview_i64 m) {
    vok_view_i64 v = { m.data, m.len };
    return v;
}
static inline vok_view_u64 vok_as_view_u64(vok_mview_u64 m) {
    vok_view_u64 v = { m.data, m.len };
    return v;
}

/* --- Generic COW Vec macro --- */
#define VOK_VEC_DEFINE(NAME, T) \
typedef struct { T *data; int64_t len; int64_t cap; int64_t *rc; } NAME; \
static inline NAME NAME##_empty(void) { NAME v = { NULL, 0, 0, NULL }; return v; } \
static inline NAME NAME##_dup(NAME v) { if (v.rc) (*v.rc)++; return v; } \
static inline void NAME##_unique(NAME *v, int64_t min_cap) { \
    if (v->rc && *v->rc == 1 && v->cap >= min_cap) return; \
    int64_t nc = v->cap > 0 ? v->cap * 2 : 8; \
    if (nc < min_cap) nc = min_cap; \
    if (nc < v->len) nc = v->len; \
    T *nd = (T *)vok_xmalloc((size_t)nc * sizeof(T)); \
    if (v->len > 0 && v->data) memcpy(nd, v->data, (size_t)v->len * sizeof(T)); \
    if (v->rc && *v->rc == 1) { free(v->data); v->data = nd; v->cap = nc; return; } \
    v->data = nd; v->cap = nc; \
    v->rc = (int64_t *)vok_xmalloc(sizeof(int64_t)); *v->rc = 1; \
} \
static inline void NAME##_push(NAME *v, T x) { \
    NAME##_unique(v, v->len + 1); \
    v->data[v->len++] = x; \
} \
static inline T NAME##_get(NAME v, int64_t i) { \
    if (i < 0 || i >= v.len) vok_trap(#NAME " get out of bounds"); \
    return v.data[i]; \
} \
static inline void NAME##_set(NAME *v, int64_t i, T x) { \
    if (i < 0 || i >= v->len) vok_trap(#NAME " set out of bounds"); \
    NAME##_unique(v, v->len); \
    v->data[i] = x; \
} \
static inline NAME NAME##_slice(NAME v, int64_t a, int64_t b) { \
    if (a < 0) a = 0; \
    if (b > v.len) b = v.len; \
    if (b <= a) return NAME##_empty(); \
    NAME o = NAME##_empty(); \
    int64_t n = b - a; \
    NAME##_unique(&o, n); \
    memcpy(o.data, v.data + a, (size_t)n * sizeof(T)); \
    o.len = n; \
    return o; \
}

/* --- FIPS 180-4 SHA-256 block compression (portable C99) --- */
static inline uint32_t vok_rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static inline vok_bytes vok_sha256_blocks(vok_bytes state_in, vok_bytes data, int64_t from, int64_t blocks) {
    static const uint32_t K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    if (state_in.len != 32 || from < 0 || blocks < 0 || from + blocks * 64 > data.len) vok_trap("sha256 bounds");
    uint32_t h[8];
    for (int i = 0; i < 8; i++) {
        h[i] = ((uint32_t)state_in.data[i*4] << 24) | ((uint32_t)state_in.data[i*4+1] << 16)
             | ((uint32_t)state_in.data[i*4+2] << 8) | (uint32_t)state_in.data[i*4+3];
    }
    for (int64_t b = 0; b < blocks; b++) {
        const uint8_t *p = data.data + from + b * 64;
        uint32_t w[64];
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)p[i*4] << 24) | ((uint32_t)p[i*4+1] << 16)
                 | ((uint32_t)p[i*4+2] << 8) | (uint32_t)p[i*4+3];
        }
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = vok_rotr32(w[i-15], 7) ^ vok_rotr32(w[i-15], 18) ^ (w[i-15] >> 3);
            uint32_t s1 = vok_rotr32(w[i-2], 17) ^ vok_rotr32(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],bb=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = vok_rotr32(e, 6) ^ vok_rotr32(e, 11) ^ vok_rotr32(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = vok_rotr32(a, 2) ^ vok_rotr32(a, 13) ^ vok_rotr32(a, 22);
            uint32_t maj = (a & bb) ^ (a & c) ^ (bb & c);
            uint32_t t2 = S0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=bb; bb=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=bb; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    uint8_t out[32];
    for (int i = 0; i < 8; i++) {
        out[i*4]   = (uint8_t)(h[i] >> 24);
        out[i*4+1] = (uint8_t)(h[i] >> 16);
        out[i*4+2] = (uint8_t)(h[i] >> 8);
        out[i*4+3] = (uint8_t)(h[i]);
    }
    return vb_copy_raw(out, 32);
}

/* Native SDK module table hooks implemented by host.c */
extern int64_t vok_sdk_module_count(void);
extern vok_bytes vok_sdk_module_name(int64_t index);
extern int64_t vok_sdk_module_index(vok_bytes name, int64_t from, int64_t to);
extern vok_bytes vok_sdk_table(void);
extern vok_bytes vok_sdk_entry(vok_bytes key);
extern int64_t vok_sdk_is_namespace(vok_bytes text, int64_t from, int64_t to);
extern int64_t vok_sdk_role_matches(vok_bytes role, vok_bytes text, int64_t from, int64_t to);
extern vok_bytes vok_sdk_namespaces_text(void);
extern int64_t vok_sdk_namespaces_len(void);

#endif
