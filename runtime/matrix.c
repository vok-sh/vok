// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

/* vok/math integer products. Every ISA reads the same immutable 16-column panels:
 * 16 int32 column sums, then [ceil(k/64)*16, 16, 4] signed bytes in groups of four inputs. */
#include "runtime.h"
#if defined(__x86_64__) && !defined(VOK_BARE)
#include <immintrin.h>
#if defined(__linux__)
#include <unistd.h>
#include <sys/syscall.h>
#endif
#endif
#if defined(__aarch64__) && !defined(VOK_BARE)
#include <arm_neon.h>
#endif

static int shape(int64_t k, int64_t n, int64_t *kp, int64_t *stride, int64_t *size) {
    if (k < 0 || k > 131071 || n < 0 || n > INT64_MAX / (64 + (k + 63) / 64 * 1024) * 16 - 15) return 0;
    *kp = (k + 63) / 64 * 64;
    *stride = 64 + *kp * 16;
    *size = ((n + 15) / 16) * *stride;
    return (uint64_t)*size <= SIZE_MAX && (k == 0 || n <= INT64_MAX / k);
}
static int byte_value(float value, int8_t *out) {
    if (!(value >= -128 && value <= 127)) return 0;
    const int8_t v = (int8_t)value;
    if (value != (float)v) return 0;
    *out = v; return 1;
}
static void invalid(int32_t *status) {
    *status = vok_fault_because(VOK_FAULT_OVERFLOW, "integer product: invalid shape, panel size or signed-byte value");
}
void vok_math_i8_pack(int32_t *status, Vok_Context *ctx, int64_t address, int64_t length,
                          int64_t k, int64_t n, bool transposed, Vok_OwnedSlice *result) {
    *result = (Vok_OwnedSlice){0, 0};
    int64_t kp, stride, size;
    if (!shape(k, n, &kp, &stride, &size) || !vok_span_ok(address, length) || length != k * n ||
        (uint64_t)length > SIZE_MAX / sizeof(float)) { invalid(status); return; }
    if (!size) return;
    int8_t *packed = vok_buffer_allocate(ctx, (uint64_t)size);
    if (!packed) { *status = VOK_FAULT_MEMORY; return; }
    memset(packed, 0, (size_t)size);
    const float *values = (const float *)(uintptr_t)address;
    for (int64_t j = 0; j < n; j++) {
        int32_t sum = 0; int8_t *panel = packed + j / 16 * stride;
        for (int64_t p = 0; p < k; p++) {
            int8_t v;
            if (!byte_value(values[transposed ? j * k + p : p * n + j], &v)) {
                vok_buffer_free(ctx, packed); invalid(status); return;
            }
            panel[64 + p / 4 * 64 + (j % 16) * 4 + p % 4] = v;
            sum += v;
        }
        memcpy(panel + (j % 16) * 4, &sum, 4);
    }
    *result = (Vok_OwnedSlice){(uint64_t)(uintptr_t)packed, size};
}

enum { PORTABLE, AVX2, VNNI256, VNNI512, AMX, ARM_DOT };
#if defined(__x86_64__) && !defined(VOK_BARE)
static int amx_allowed(void) {
#if defined(__linux__)
    /* Tile-data permission is per thread; another worker's success must never authorize this one. */
    static VOK_TLS int permission;
    if (!permission) permission = syscall(SYS_arch_prctl, 0x1023, 18) == 0 ? 1 : -1;
    return permission > 0;
#else
    return 0;
#endif
}
__attribute__((target("avx512f,avx512vnni")))
static void vnni512(const int8_t *a, const int8_t *panel, int64_t k, int rows, int32_t *out) {
    /* VNNI multiplies unsigned by signed bytes. Biasing A by 128 requires the cached column correction. */
    __m512i sum[4]; const __m512i initial = _mm512_mullo_epi32(_mm512_loadu_si512(panel), _mm512_set1_epi32(-128));
    for (int r = 0; r < 4; r++) sum[r] = initial;
    for (int64_t p = 0; p < k; p += 4) {
        const __m512i b = _mm512_loadu_si512(panel + 64 + p * 16);
#pragma clang loop unroll(full)
        for (int r = 0; r < 4; r++) if (r < rows) {
            uint32_t v; memcpy(&v, a + r * k + p, 4);
            sum[r] = _mm512_dpbusd_epi32(sum[r], _mm512_set1_epi32((int)(v ^ 0x80808080u)), b);
        }
    }
#pragma clang loop unroll(full)
    for (int r = 0; r < 4; r++) if (r < rows) _mm512_storeu_si512(out + r * 16, sum[r]);
}
__attribute__((target("avx2,avxvnni")))
static void vnni256(const int8_t *a, const int8_t *panel, int64_t k, int rows, int32_t *out) {
    for (int j = 0; j < 16; j += 8) {
        __m256i sum[4]; const __m256i initial = _mm256_mullo_epi32(_mm256_loadu_si256((const __m256i *)(panel + j * 4)), _mm256_set1_epi32(-128));
        for (int r = 0; r < 4; r++) sum[r] = initial;
        for (int64_t p = 0; p < k; p += 4) {
            const __m256i b = _mm256_loadu_si256((const __m256i *)(panel + 64 + p * 16 + j * 4));
#pragma clang loop unroll(full)
            for (int r = 0; r < 4; r++) if (r < rows) {
                uint32_t v; memcpy(&v, a + r * k + p, 4);
                sum[r] = _mm256_dpbusd_avx_epi32(sum[r], _mm256_set1_epi32((int)(v ^ 0x80808080u)), b);
            }
        }
#pragma clang loop unroll(full)
        for (int r = 0; r < 4; r++) if (r < rows) _mm256_storeu_si256((__m256i *)(out + r * 16 + j), sum[r]);
    }
}
__attribute__((target("avx2")))
static void avx2(const int8_t *a, const int8_t *panel, int64_t k, int rows, int32_t *out) {
    /* Widen before multiplying: maddubs' signed 16-bit saturation corrupts full-range INT8 products. */
    for (int j = 0; j < 16; j += 4) {
        __m256i sum[4]; for (int r = 0; r < 4; r++) sum[r] = _mm256_setzero_si256();
        for (int64_t p = 0; p < k; p += 4) {
            const __m256i b = _mm256_cvtepi8_epi16(_mm_loadu_si128((const __m128i *)(panel + 64 + p * 16 + j * 4)));
#pragma clang loop unroll(full)
            for (int r = 0; r < 4; r++) if (r < rows) {
                int32_t v; memcpy(&v, a + r * k + p, 4);
                const __m256i x = _mm256_cvtepi8_epi16(_mm_set1_epi32(v));
                const __m256i pairs = _mm256_madd_epi16(x, b);
                sum[r] = _mm256_add_epi32(sum[r], _mm256_hadd_epi32(pairs, _mm256_setzero_si256()));
            }
        }
#pragma clang loop unroll(full)
        for (int r = 0; r < 4; r++) if (r < rows) {
            int32_t lanes[8]; _mm256_storeu_si256((__m256i *)lanes, sum[r]);
            out[r * 16 + j] = lanes[0]; out[r * 16 + j + 1] = lanes[1];
            out[r * 16 + j + 2] = lanes[4]; out[r * 16 + j + 3] = lanes[5];
        }
    }
}
__attribute__((target("amx-tile,amx-int8")))
static void amx(const int8_t *a, const int8_t *b, int64_t m, int64_t k, int64_t stride, int64_t first, int64_t last, float *out) {
    struct __attribute__((aligned(64))) {
        uint8_t palette, start, reserved0[14]; uint16_t cols[8]; uint8_t reserved1[16], rows[8], reserved2[8];
    } cfg = {0};
    cfg.palette = 1; cfg.cols[0] = cfg.cols[1] = cfg.cols[2] = 64; cfg.rows[2] = 16;
    for (int64_t r = 0; r < m; r += 16) {
        int count = m - r < 16 ? (int)(m - r) : 16;
        cfg.rows[0] = cfg.rows[1] = (uint8_t)count;
        _tile_loadconfig(&cfg);
        for (int64_t j = first; j < last; j += 16) {
            const int8_t *panel = b + j / 16 * stride + 64;
            _tile_zero(0);
            for (int64_t p = 0; p < k; p += 64) {
                _tile_loadd(1, a + r * k + p, k); _tile_loadd(2, panel + p * 16, 64);
                _tile_dpbssd(0, 1, 2);
            }
            int32_t tile[16][16]; _tile_stored(0, tile, 64);
            for (int i = 0; i < count; i++) for (int c = 0; c < 16 && j + c < last; c++)
                out[(r + i) * (last - first) + j - first + c] = (float)tile[i][c];
        }
    }
    _tile_release();
}
#endif
#if defined(__aarch64__) && !defined(VOK_BARE)
__attribute__((target("dotprod")))
static void arm_dot(const int8_t *a, const int8_t *panel, int64_t k, int rows, int32_t *out) {
    for (int j = 0; j < 16; j += 4) {
        int32x4_t sum[4]; for (int r = 0; r < 4; r++) sum[r] = vdupq_n_s32(0);
        for (int64_t p = 0; p < k; p += 4) {
            const int8x16_t b = vld1q_s8(panel + 64 + p * 16 + j * 4);
#pragma clang loop unroll(full)
            for (int r = 0; r < 4; r++) if (r < rows) {
                int32_t v; memcpy(&v, a + r * k + p, 4);
                sum[r] = vdotq_s32(sum[r], b, vreinterpretq_s8_s32(vdupq_n_s32(v)));
            }
        }
#pragma clang loop unroll(full)
        for (int r = 0; r < 4; r++) if (r < rows) vst1q_s32(out + r * 16 + j, sum[r]);
    }
}
#endif
static int backend(int64_t rows) {
#if !defined(VOK_BARE)
    const int64_t features = vok_machine_integer_features();
#if defined(__x86_64__)
    if (rows >= 16 && (features & 8) && amx_allowed()) return AMX;
    if (features & 4) return VNNI512;
    if (features & 2) return VNNI256;
    if (features & 1) return AVX2;
#elif defined(__aarch64__)
    if (features & 16) return ARM_DOT;
#endif
#endif
    return PORTABLE;
}
int64_t vok_math_i8_backend(int32_t *status, Vok_Context *ctx, int64_t rows) { return backend(rows); }
void vok_math_i8_product(int32_t *status, Vok_Context *ctx, int64_t xa, int64_t xn, int64_t ba, int64_t bn,
                             int64_t m, int64_t k, int64_t n, bool transposed, int64_t first, int64_t last,
                             int64_t row_first, int64_t row_last,
                             Vok_OwnedSlice *result) {
    *result = (Vok_OwnedSlice){0, 0}; int64_t kp, stride, size;
    if (!shape(k, n, &kp, &stride, &size) || m < 0 || (k && m > INT64_MAX / k) ||
        !vok_span_ok(xa, xn) || !vok_span_ok(ba, bn) || xn != m * k || bn != size ||
        first < 0 || last < first || last > n || first % 16 || (last != n && last % 16) ||
        row_first < 0 || row_last < row_first || row_last > m ||
        (m && (last - first) > INT64_MAX / 4 / m) || (kp && m > INT64_MAX / kp) ||
        (uint64_t)xn > SIZE_MAX / sizeof(float)) { invalid(status); return; }
    const int64_t rows = row_last - row_first;
    const int64_t count = rows * (last - first);
    if ((uint64_t)count > SIZE_MAX / sizeof(float) || (uint64_t)(rows * kp) > SIZE_MAX) { invalid(status); return; }
    if (!count) return;
    float *out = vok_buffer_allocate(ctx, (uint64_t)count * 4);
    if (!out) { *status = VOK_FAULT_MEMORY; return; }
    if (!k) { memset(out, 0, (size_t)count * 4); *result = (Vok_OwnedSlice){(uint64_t)(uintptr_t)out, count}; return; }
    int8_t *a = vok_buffer_allocate(ctx, (uint64_t)(rows * kp));
    if (!a) { vok_buffer_free(ctx, out); *status = VOK_FAULT_MEMORY; return; }
    memset(a, 0, (size_t)(rows * kp)); const float *x = (const float *)(uintptr_t)xa;
    for (int64_t r = 0; r < rows; r++) for (int64_t p = 0; p < k; p++) {
        if (!byte_value(x[transposed ? p * m + row_first + r : (row_first + r) * k + p], a + r * kp + p)) {
            vok_buffer_free(ctx, a); vok_buffer_free(ctx, out); invalid(status); return;
        }
    }
    const int8_t *b = (const int8_t *)(uintptr_t)ba; const int how = backend(rows);
#if defined(__x86_64__) && !defined(VOK_BARE)
    if (how == AMX) { amx(a, b, rows, kp, stride, first, last, out); goto done; }
#endif
    for (int64_t r = 0; r < rows; r += 4) for (int64_t j = first; j < last; j += 16) {
        const int count = rows - r < 4 ? (int)(rows - r) : 4;
        int32_t sums[64] = {0}; const int8_t *panel = b + j / 16 * stride;
#if defined(__x86_64__) && !defined(VOK_BARE)
        if (how == VNNI512) vnni512(a + r * kp, panel, kp, count, sums);
        else if (how == VNNI256) vnni256(a + r * kp, panel, kp, count, sums);
        else if (how == AVX2) avx2(a + r * kp, panel, kp, count, sums);
        else
#elif defined(__aarch64__) && !defined(VOK_BARE)
        if (how == ARM_DOT) arm_dot(a + r * kp, panel, kp, count, sums);
        else
#endif
        for (int64_t p = 0; p < kp; p++) for (int c = 0; c < 16; c++) for (int i = 0; i < count; i++)
            sums[i * 16 + c] += (int32_t)a[(r + i) * kp + p] * panel[64 + p / 4 * 64 + c * 4 + p % 4];
        for (int i = 0; i < count; i++) for (int c = 0; c < 16 && j + c < last; c++)
            out[(r + i) * (last - first) + j - first + c] = (float)sums[i * 16 + c];
    }
#if defined(__x86_64__) && !defined(VOK_BARE)
done:
#endif
    vok_buffer_free(ctx, a);
    *result = (Vok_OwnedSlice){(uint64_t)(uintptr_t)out, count};
}

/* ---- Zero-PCIe host CPU cold-expert MXFP4 MoE worker pool (AVX-512 / AVX2 / portable) ---- */
#if !defined(VOK_BARE) && (defined(__linux__) || defined(__APPLE__))
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct {
    uint64_t up_codes, up_scales, dn_codes, dn_scales;
    uint64_t up_c_per, up_s_per, dn_c_per, dn_s_per;
} Vok_Mx4Layer;

typedef struct {
    uint64_t up_codes, up_scales, up_book, dn_codes, dn_scales, dn_book;
    uint64_t up_c_per, up_s_per, up_b_per, dn_c_per, dn_s_per, dn_b_per;
} Vok_Nv4Layer;

typedef struct Vok_Mx4Pool Vok_Mx4Pool;
struct Vok_Mx4Pool {
    Vok_Mx4Pool *next_active;
    uint64_t id;
    void *owner_world;
    volatile int32_t *bell;
    const Vok_Mx4Layer *layers;
    const Vok_Nv4Layer *nv_layers;
    int mode; /* 0 = MX4 + ReLU^2, 1 = NV4 + SwiGLU */
    int64_t n_layers, e_dim, ffn;
    float clamp;
    int n_threads;
    int workers_started;
    int has_avx512, has_avx2;
    float ue8m0[256];
    float ue8m0_half[256];
    float e4m3[256];
    float e4m3_half[256];
    float *x_pack;
    float *mid_pack;
    float *worker_mid;
    Vok_Mx4Layer *layers_owned;
    Vok_Nv4Layer *nv_layers_owned;
    int64_t x_pack_cap, mid_pack_cap;
    int64_t max_rows, max_units, max_slots;

    pthread_t *workers;
    pthread_t watcher;
    int watcher_started;
    pthread_mutex_t mu;
    pthread_cond_t cv;
    volatile int stop;
    volatile int watcher_alive;
    volatile int failed; /* 0 = ok, 2 = invalid request / alloc failure, 3 = watcher dead, 4 = worker dead */
    volatile int workers_dead;
    volatile int sleeping;
    volatile uint32_t gen;
    volatile int phase; /* 0 = up, 1 = down, 2 = whole expert */
    volatile int cur_layer, cur_nrows, cur_ncold, cur_total_slots, cur_total_blocks;
    volatile int next_job;
    volatile int done_count;
};

static pthread_mutex_t vok_mx4_active_mu = PTHREAD_MUTEX_INITIALIZER;
static Vok_Mx4Pool *vok_mx4_active_head = NULL;
static uint64_t vok_mx4_next_id = 0;
static pthread_once_t vok_mx4_atexit_once = PTHREAD_ONCE_INIT;
static void mx4_register_atexit(void) { atexit(vok_math_mx4_moe_stop_all); }

static void mx4_pool_destroy(Vok_Mx4Pool *p) {
    __atomic_store_n(&p->stop, 1, __ATOMIC_RELEASE);
    pthread_mutex_lock(&p->mu);
    pthread_cond_broadcast(&p->cv);
    pthread_mutex_unlock(&p->mu);
    if (p->watcher_started) { pthread_join(p->watcher, NULL); }
    if (p->workers) {
        for (int t = 0; t < p->workers_started; t++) pthread_join(p->workers[t], NULL);
        free(p->workers);
    }
    pthread_cond_destroy(&p->cv);
    pthread_mutex_destroy(&p->mu);
    free(p->x_pack);
    free(p->mid_pack);
    free(p->worker_mid);
    free(p->layers_owned);
    free(p->nv_layers_owned);
    free(p);
}

void vok_math_mx4_moe_stop_world(struct Vok_WorldServices *world) {
    pthread_mutex_lock(&vok_mx4_active_mu);
    Vok_Mx4Pool *list = NULL;
    Vok_Mx4Pool **pp = &vok_mx4_active_head;
    while (*pp) {
        Vok_Mx4Pool *cur = *pp;
        if (!world || cur->owner_world == (void *)world) {
            *pp = cur->next_active;
            cur->next_active = list;
            list = cur;
        } else {
            pp = &cur->next_active;
        }
    }
    pthread_mutex_unlock(&vok_mx4_active_mu);
    while (list) {
        Vok_Mx4Pool *next = list->next_active;
        mx4_pool_destroy(list);
        list = next;
    }
}

void vok_math_mx4_moe_stop_all(void) {
    vok_math_mx4_moe_stop_world(NULL);
}

static void mx4_pack_x_row(const float *src, float *dst, int64_t k) {
    for (int64_t i = 0; i < k; i += 16) {
        dst[i + 0] = src[i + 0]; dst[i + 1] = src[i + 2]; dst[i + 2] = src[i + 4]; dst[i + 3] = src[i + 6];
        dst[i + 4] = src[i + 8]; dst[i + 5] = src[i + 10]; dst[i + 6] = src[i + 12]; dst[i + 7] = src[i + 14];
        dst[i + 8] = src[i + 1]; dst[i + 9] = src[i + 3]; dst[i + 10] = src[i + 5]; dst[i + 11] = src[i + 7];
        dst[i + 12] = src[i + 9]; dst[i + 13] = src[i + 11]; dst[i + 14] = src[i + 13]; dst[i + 15] = src[i + 15];
    }
}

static inline float mx4_exp_neg(float z) {
    /* Exact (< 1 ULP) exp(-z) for z >= 0 via Cody-Waite range reduction + degree-5 minimax polynomial. */
    if (!(z < 88.0f)) return (z == z) ? 0.0f : z;
    float kf = (float)(int)(z * 1.4426950408889634f + 0.5f);
    int k = (int)kf;
    float r = kf * 0.6931471805599453f - z;
    float p = 1.0f + r * (1.0f + r * (0.5f + r * (0.16666667f + r * (0.041666668f + r * 0.008333334f))));
    uint32_t sc_bits = (uint32_t)(127 - k) << 23;
    float sc; memcpy(&sc, &sc_bits, 4);
    return p * sc;
}

static inline float mx4_relu2_clamp(float v, float clamp) {
    if (v <= 0.0f) return 0.0f;
    float c = v;
    if (clamp > 0.0f) {
        float x = v / clamp;
        float th = x >= 9.0f ? 1.0f : (1.0f - mx4_exp_neg(2.0f * x)) / (1.0f + mx4_exp_neg(2.0f * x));
        c = clamp * th;
    }
    return c * c;
}

static inline float nv4_silu(float g) {
    if (g <= -88.0f) return 0.0f;
    if (g >= 0.0f) return g / (1.0f + mx4_exp_neg(g));
    float e = mx4_exp_neg(-g);
    return (g * e) / (1.0f + e);
}

static const float VOK_E2M1_LUT[16] = {
    0.0f, 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f,
    -0.0f, -0.5f, -1.0f, -1.5f, -2.0f, -3.0f, -4.0f, -6.0f
};

static const int8_t VOK_E2M1_X2_I8[16] = {
    0, 1, 2, 3, 4, 6, 8, 12,
    0, -1, -2, -3, -4, -6, -8, -12
};

static void nv4_block_portable(
    const uint8_t *codes, const uint8_t *scales, const float *e4m3,
    const float *const *xptrs, int m_rows, int64_t k, float out[8][16]
) {
    const int64_t chunks = k / 64;
    for (int g = 0; g < 8; g++) {
        float acc0[8] = {0}, acc1[8] = {0};
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cb = codes + c * 512 + 64 * g;
            const uint8_t *sb = scales + c * 64;
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                const uint8_t *raw = cb + 32 * pair;
                const float sA0 = e4m3[sb[4 * g + pair]],         sB0 = e4m3[sb[4 * g + 2 + pair]];
                const float sA1 = e4m3[sb[4 * (g + 8) + pair]],   sB1 = e4m3[sb[4 * (g + 8) + 2 + pair]];
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                float wA0[16], wA1[16], wB0[16], wB1[16];
                for (int i = 0; i < 4; i++) {
                    wA0[i] = VOK_E2M1_LUT[raw[i] & 15] * sA0;
                    wA0[4 + i] = VOK_E2M1_LUT[raw[16 + i] & 15] * sA0;
                    wA0[8 + i] = VOK_E2M1_LUT[raw[i] >> 4] * sA0;
                    wA0[12 + i] = VOK_E2M1_LUT[raw[16 + i] >> 4] * sA0;
                    wA1[i] = VOK_E2M1_LUT[raw[4 + i] & 15] * sA1;
                    wA1[4 + i] = VOK_E2M1_LUT[raw[20 + i] & 15] * sA1;
                    wA1[8 + i] = VOK_E2M1_LUT[raw[4 + i] >> 4] * sA1;
                    wA1[12 + i] = VOK_E2M1_LUT[raw[20 + i] >> 4] * sA1;
                    wB0[i] = VOK_E2M1_LUT[raw[8 + i] & 15] * sB0;
                    wB0[4 + i] = VOK_E2M1_LUT[raw[24 + i] & 15] * sB0;
                    wB0[8 + i] = VOK_E2M1_LUT[raw[8 + i] >> 4] * sB0;
                    wB0[12 + i] = VOK_E2M1_LUT[raw[24 + i] >> 4] * sB0;
                    wB1[i] = VOK_E2M1_LUT[raw[12 + i] & 15] * sB1;
                    wB1[4 + i] = VOK_E2M1_LUT[raw[28 + i] & 15] * sB1;
                    wB1[8 + i] = VOK_E2M1_LUT[raw[12 + i] >> 4] * sB1;
                    wB1[12 + i] = VOK_E2M1_LUT[raw[28 + i] >> 4] * sB1;
                }
                for (int r = 0; r < m_rows; r++) {
                    const float *xA = xptrs[r] + cA, *xB = xptrs[r] + cB;
                    float d0 = 0.0f, d1 = 0.0f;
                    for (int i = 0; i < 16; i++) {
                        d0 += wA0[i] * xA[i] + wB0[i] * xB[i];
                        d1 += wA1[i] * xA[i] + wB1[i] * xB[i];
                    }
                    acc0[r] += d0; acc1[r] += d1;
                }
            }
        }
        for (int r = 0; r < m_rows; r++) { out[r][g] = acc0[r]; out[r][g + 8] = acc1[r]; }
    }
}

static void mx4_block_portable(
    const uint8_t *codes, const uint8_t *scales, const float *ue8m0,
    const float *const *xptrs, int m_rows, int64_t k, float out[8][16]
) {
    const int64_t chunks = k / 64;
    for (int g = 0; g < 8; g++) {
        float acc0[8] = {0}, acc1[8] = {0};
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cb = codes + c * 512 + 64 * g;
            const uint8_t *sb = scales + c * 32;
            const float sA0 = ue8m0[sb[2 * g + 0]], sB0 = ue8m0[sb[2 * g + 1]];
            const float sA1 = ue8m0[sb[2 * (g + 8) + 0]], sB1 = ue8m0[sb[2 * (g + 8) + 1]];
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                const uint8_t *raw = cb + 32 * pair;
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                float wA0[16], wA1[16], wB0[16], wB1[16];
                for (int i = 0; i < 4; i++) {
                    wA0[i] = VOK_E2M1_LUT[raw[i] & 15] * sA0;
                    wA0[4 + i] = VOK_E2M1_LUT[raw[16 + i] & 15] * sA0;
                    wA0[8 + i] = VOK_E2M1_LUT[raw[i] >> 4] * sA0;
                    wA0[12 + i] = VOK_E2M1_LUT[raw[16 + i] >> 4] * sA0;
                    wA1[i] = VOK_E2M1_LUT[raw[4 + i] & 15] * sA1;
                    wA1[4 + i] = VOK_E2M1_LUT[raw[20 + i] & 15] * sA1;
                    wA1[8 + i] = VOK_E2M1_LUT[raw[4 + i] >> 4] * sA1;
                    wA1[12 + i] = VOK_E2M1_LUT[raw[20 + i] >> 4] * sA1;
                    wB0[i] = VOK_E2M1_LUT[raw[8 + i] & 15] * sB0;
                    wB0[4 + i] = VOK_E2M1_LUT[raw[24 + i] & 15] * sB0;
                    wB0[8 + i] = VOK_E2M1_LUT[raw[8 + i] >> 4] * sB0;
                    wB0[12 + i] = VOK_E2M1_LUT[raw[24 + i] >> 4] * sB0;
                    wB1[i] = VOK_E2M1_LUT[raw[12 + i] & 15] * sB1;
                    wB1[4 + i] = VOK_E2M1_LUT[raw[28 + i] & 15] * sB1;
                    wB1[8 + i] = VOK_E2M1_LUT[raw[12 + i] >> 4] * sB1;
                    wB1[12 + i] = VOK_E2M1_LUT[raw[28 + i] >> 4] * sB1;
                }
                for (int r = 0; r < m_rows; r++) {
                    const float *xA = xptrs[r] + cA, *xB = xptrs[r] + cB;
                    float d0 = 0.0f, d1 = 0.0f;
                    for (int i = 0; i < 16; i++) {
                        d0 += wA0[i] * xA[i] + wB0[i] * xB[i];
                        d1 += wA1[i] * xA[i] + wB1[i] * xB[i];
                    }
                    acc0[r] += d0; acc1[r] += d1;
                }
            }
        }
        for (int r = 0; r < m_rows; r++) { out[r][g] = acc0[r]; out[r][g + 8] = acc1[r]; }
    }
}

#if defined(__x86_64__)
__attribute__((target("avx512f")))
static inline __m512 mx4_decode16_avx512(uint32_t w0, uint32_t w1, __m512 lut) {
    const uint32_t m = 0x0F0F0F0Fu;
    __m128i b16 = _mm_set_epi32((int)((w1 >> 4) & m), (int)((w0 >> 4) & m), (int)(w1 & m), (int)(w0 & m));
    return _mm512_permutexvar_ps(_mm512_cvtepu8_epi32(b16), lut);
}

__attribute__((target("avx512f")))
static inline void mx4_hsum4_avx512(__m512 v0, __m512 v1, __m512 v2, __m512 v3, float *out4) {
    /* 4-way parallel AVX-512 horizontal sum: folds 4x16 lanes into 4 scalars without 4 serial reductions. */
    __m512 t0 = _mm512_add_ps(_mm512_unpacklo_ps(v0, v1), _mm512_unpackhi_ps(v0, v1));
    __m512 t1 = _mm512_add_ps(_mm512_unpacklo_ps(v2, v3), _mm512_unpackhi_ps(v2, v3));
    __m512 s = _mm512_add_ps(_mm512_shuffle_ps(t0, t1, 0x44), _mm512_shuffle_ps(t0, t1, 0xEE));
    __m128 sum128 = _mm_add_ps(
        _mm_add_ps(_mm512_castps512_ps128(s), _mm512_extractf32x4_ps(s, 1)),
        _mm_add_ps(_mm512_extractf32x4_ps(s, 2), _mm512_extractf32x4_ps(s, 3))
    );
    _mm_storeu_ps(out4, sum128);
}

__attribute__((target("avx512f")))
static void mx4_block_avx512_1(
    const uint8_t *codes, const uint8_t *scales, const float *ue8m0,
    const float *x0, int64_t k, float out[8][16]
) {
    /* c-outer, g-inner: streams 512 contiguous bytes/chunk sequentially from DRAM and loads x once per chunk. */
    const __m512 lut = _mm512_loadu_ps(VOK_E2M1_LUT);
    const int64_t chunks = k / 64;
    __m512 lo0 = _mm512_setzero_ps(), hi0 = _mm512_setzero_ps();
    __m512 lo1 = _mm512_setzero_ps(), hi1 = _mm512_setzero_ps();
    __m512 lo2 = _mm512_setzero_ps(), hi2 = _mm512_setzero_ps();
    __m512 lo3 = _mm512_setzero_ps(), hi3 = _mm512_setzero_ps();
    __m512 lo4 = _mm512_setzero_ps(), hi4 = _mm512_setzero_ps();
    __m512 lo5 = _mm512_setzero_ps(), hi5 = _mm512_setzero_ps();
    __m512 lo6 = _mm512_setzero_ps(), hi6 = _mm512_setzero_ps();
    __m512 lo7 = _mm512_setzero_ps(), hi7 = _mm512_setzero_ps();
    for (int64_t c = 0; c < chunks; c++) {
        const uint8_t *cbase = codes + c * 512;
        const uint8_t *sb = scales + c * 32;
        const float *xp = x0 + c * 64;
        if (c + 2 < chunks) {
            _mm_prefetch((const char *)(cbase + 1024), _MM_HINT_T0);
            _mm_prefetch((const char *)(cbase + 1280), _MM_HINT_T0);
        }
        const __m512 xA0 = _mm512_loadu_ps(xp + 0),  xA1 = _mm512_loadu_ps(xp + 16);
        const __m512 xB0 = _mm512_loadu_ps(xp + 32), xB1 = _mm512_loadu_ps(xp + 48);
#define MX4_G1(G, LO, HI) do { \
        const uint8_t *cb = cbase + 64 * (G); \
        uint32_t w0[8], w1[8]; memcpy(w0, cb, 32); memcpy(w1, cb + 32, 32); \
        const __m512 pA0 = _mm512_fmadd_ps(mx4_decode16_avx512(w0[0], w0[4], lut), xA0, _mm512_mul_ps(mx4_decode16_avx512(w1[0], w1[4], lut), xA1)); \
        const __m512 pB0 = _mm512_fmadd_ps(mx4_decode16_avx512(w0[2], w0[6], lut), xB0, _mm512_mul_ps(mx4_decode16_avx512(w1[2], w1[6], lut), xB1)); \
        const __m512 pA1 = _mm512_fmadd_ps(mx4_decode16_avx512(w0[1], w0[5], lut), xA0, _mm512_mul_ps(mx4_decode16_avx512(w1[1], w1[5], lut), xA1)); \
        const __m512 pB1 = _mm512_fmadd_ps(mx4_decode16_avx512(w0[3], w0[7], lut), xB0, _mm512_mul_ps(mx4_decode16_avx512(w1[3], w1[7], lut), xB1)); \
        (LO) = _mm512_fmadd_ps(pA0, _mm512_set1_ps(ue8m0[sb[2 * (G) + 0]]), _mm512_fmadd_ps(pB0, _mm512_set1_ps(ue8m0[sb[2 * (G) + 1]]), (LO))); \
        (HI) = _mm512_fmadd_ps(pA1, _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 0]]), _mm512_fmadd_ps(pB1, _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 1]]), (HI))); \
    } while (0)
        MX4_G1(0, lo0, hi0); MX4_G1(1, lo1, hi1); MX4_G1(2, lo2, hi2); MX4_G1(3, lo3, hi3);
        MX4_G1(4, lo4, hi4); MX4_G1(5, lo5, hi5); MX4_G1(6, lo6, hi6); MX4_G1(7, lo7, hi7);
#undef MX4_G1
    }
    mx4_hsum4_avx512(lo0, lo1, lo2, lo3, &out[0][0]);
    mx4_hsum4_avx512(lo4, lo5, lo6, lo7, &out[0][4]);
    mx4_hsum4_avx512(hi0, hi1, hi2, hi3, &out[0][8]);
    mx4_hsum4_avx512(hi4, hi5, hi6, hi7, &out[0][12]);
}

__attribute__((target("avx512f")))
static void mx4_block_avx512_4(
    const uint8_t *codes, const uint8_t *scales, const float *ue8m0,
    const float *x0, const float *x1, const float *x2, const float *x3,
    int64_t k, float out[8][16]
) {
    /* c-outer over pairs of g (4 output rows x 4 tokens = 16 ZMM accumulators in registers, zero stack spills). */
    const __m512 lut = _mm512_loadu_ps(VOK_E2M1_LUT);
    const int64_t chunks = k / 64;
    for (int g0 = 0; g0 < 8; g0 += 2) {
        __m512 l00 = _mm512_setzero_ps(), h00 = _mm512_setzero_ps();
        __m512 l01 = _mm512_setzero_ps(), h01 = _mm512_setzero_ps();
        __m512 l02 = _mm512_setzero_ps(), h02 = _mm512_setzero_ps();
        __m512 l03 = _mm512_setzero_ps(), h03 = _mm512_setzero_ps();
        __m512 l10 = _mm512_setzero_ps(), h10 = _mm512_setzero_ps();
        __m512 l11 = _mm512_setzero_ps(), h11 = _mm512_setzero_ps();
        __m512 l12 = _mm512_setzero_ps(), h12 = _mm512_setzero_ps();
        __m512 l13 = _mm512_setzero_ps(), h13 = _mm512_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cbase = codes + c * 512 + 64 * g0;
            const uint8_t *sb = scales + c * 32;
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                const __m512 xA0 = _mm512_loadu_ps(x0 + cA), xB0 = _mm512_loadu_ps(x0 + cB);
                const __m512 xA1 = _mm512_loadu_ps(x1 + cA), xB1 = _mm512_loadu_ps(x1 + cB);
                const __m512 xA2 = _mm512_loadu_ps(x2 + cA), xB2 = _mm512_loadu_ps(x2 + cB);
                const __m512 xA3 = _mm512_loadu_ps(x3 + cA), xB3 = _mm512_loadu_ps(x3 + cB);
#define MX4_G4(OFF, G, L0, H0, L1, H1, L2, H2, L3, H3) do { \
                uint32_t w[8]; memcpy(w, cbase + (OFF) + 32 * pair, 32); \
                const __m512 wA0 = _mm512_mul_ps(mx4_decode16_avx512(w[0], w[4], lut), _mm512_set1_ps(ue8m0[sb[2 * (G) + 0]])); \
                const __m512 wA1 = _mm512_mul_ps(mx4_decode16_avx512(w[1], w[5], lut), _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 0]])); \
                const __m512 wB0 = _mm512_mul_ps(mx4_decode16_avx512(w[2], w[6], lut), _mm512_set1_ps(ue8m0[sb[2 * (G) + 1]])); \
                const __m512 wB1 = _mm512_mul_ps(mx4_decode16_avx512(w[3], w[7], lut), _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 1]])); \
                (L0) = _mm512_fmadd_ps(wA0, xA0, _mm512_fmadd_ps(wB0, xB0, (L0))); (H0) = _mm512_fmadd_ps(wA1, xA0, _mm512_fmadd_ps(wB1, xB0, (H0))); \
                (L1) = _mm512_fmadd_ps(wA0, xA1, _mm512_fmadd_ps(wB0, xB1, (L1))); (H1) = _mm512_fmadd_ps(wA1, xA1, _mm512_fmadd_ps(wB1, xB1, (H1))); \
                (L2) = _mm512_fmadd_ps(wA0, xA2, _mm512_fmadd_ps(wB0, xB2, (L2))); (H2) = _mm512_fmadd_ps(wA1, xA2, _mm512_fmadd_ps(wB1, xB2, (H2))); \
                (L3) = _mm512_fmadd_ps(wA0, xA3, _mm512_fmadd_ps(wB0, xB3, (L3))); (H3) = _mm512_fmadd_ps(wA1, xA3, _mm512_fmadd_ps(wB1, xB3, (H3))); \
            } while (0)
                MX4_G4(0,  g0,     l00, h00, l01, h01, l02, h02, l03, h03);
                MX4_G4(64, g0 + 1, l10, h10, l11, h11, l12, h12, l13, h13);
#undef MX4_G4
            }
        }
        out[0][g0] = _mm512_reduce_add_ps(l00); out[0][g0 + 8] = _mm512_reduce_add_ps(h00);
        out[1][g0] = _mm512_reduce_add_ps(l01); out[1][g0 + 8] = _mm512_reduce_add_ps(h01);
        out[2][g0] = _mm512_reduce_add_ps(l02); out[2][g0 + 8] = _mm512_reduce_add_ps(h02);
        out[3][g0] = _mm512_reduce_add_ps(l03); out[3][g0 + 8] = _mm512_reduce_add_ps(h03);
        out[0][g0 + 1] = _mm512_reduce_add_ps(l10); out[0][g0 + 9] = _mm512_reduce_add_ps(h10);
        out[1][g0 + 1] = _mm512_reduce_add_ps(l11); out[1][g0 + 9] = _mm512_reduce_add_ps(h11);
        out[2][g0 + 1] = _mm512_reduce_add_ps(l12); out[2][g0 + 9] = _mm512_reduce_add_ps(h12);
        out[3][g0 + 1] = _mm512_reduce_add_ps(l13); out[3][g0 + 9] = _mm512_reduce_add_ps(h13);
    }
}

__attribute__((target("avx512f")))
static void mx4_block_avx512_2(
    const uint8_t *codes, const uint8_t *scales, const float *ue8m0,
    const float *x0, const float *x1, int64_t k, float out[8][16]
) {
    /* Single-pass sequential codes stream for 2 tokens (4 output rows x 2 tokens = 8 ZMM accumulators x 2 halves). */
    const __m512 lut = _mm512_loadu_ps(VOK_E2M1_LUT);
    const int64_t chunks = k / 64;
    for (int g0 = 0; g0 < 8; g0 += 4) {
        __m512 l00 = _mm512_setzero_ps(), h00 = _mm512_setzero_ps(), l01 = _mm512_setzero_ps(), h01 = _mm512_setzero_ps();
        __m512 l10 = _mm512_setzero_ps(), h10 = _mm512_setzero_ps(), l11 = _mm512_setzero_ps(), h11 = _mm512_setzero_ps();
        __m512 l20 = _mm512_setzero_ps(), h20 = _mm512_setzero_ps(), l21 = _mm512_setzero_ps(), h21 = _mm512_setzero_ps();
        __m512 l30 = _mm512_setzero_ps(), h30 = _mm512_setzero_ps(), l31 = _mm512_setzero_ps(), h31 = _mm512_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cbase = codes + c * 512 + 64 * g0;
            const uint8_t *sb = scales + c * 32;
            const int64_t xk = c * 64;
            if (c + 2 < chunks) { _mm_prefetch((const char *)(cbase + 1024), _MM_HINT_T0); }
            for (int pair = 0; pair < 2; pair++) {
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                const __m512 xA0 = _mm512_loadu_ps(x0 + cA), xB0 = _mm512_loadu_ps(x0 + cB);
                const __m512 xA1 = _mm512_loadu_ps(x1 + cA), xB1 = _mm512_loadu_ps(x1 + cB);
#define MX4_G2(OFF, G, L0, H0, L1, H1) do { \
                uint32_t w[8]; memcpy(w, cbase + (OFF) + 32 * pair, 32); \
                const __m512 wA0 = _mm512_mul_ps(mx4_decode16_avx512(w[0], w[4], lut), _mm512_set1_ps(ue8m0[sb[2 * (G) + 0]])); \
                const __m512 wA1 = _mm512_mul_ps(mx4_decode16_avx512(w[1], w[5], lut), _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 0]])); \
                const __m512 wB0 = _mm512_mul_ps(mx4_decode16_avx512(w[2], w[6], lut), _mm512_set1_ps(ue8m0[sb[2 * (G) + 1]])); \
                const __m512 wB1 = _mm512_mul_ps(mx4_decode16_avx512(w[3], w[7], lut), _mm512_set1_ps(ue8m0[sb[2 * ((G) + 8) + 1]])); \
                (L0) = _mm512_fmadd_ps(wA0, xA0, _mm512_fmadd_ps(wB0, xB0, (L0))); (H0) = _mm512_fmadd_ps(wA1, xA0, _mm512_fmadd_ps(wB1, xB0, (H0))); \
                (L1) = _mm512_fmadd_ps(wA0, xA1, _mm512_fmadd_ps(wB0, xB1, (L1))); (H1) = _mm512_fmadd_ps(wA1, xA1, _mm512_fmadd_ps(wB1, xB1, (H1))); \
            } while (0)
                MX4_G2(0,   g0 + 0, l00, h00, l01, h01);
                MX4_G2(64,  g0 + 1, l10, h10, l11, h11);
                MX4_G2(128, g0 + 2, l20, h20, l21, h21);
                MX4_G2(192, g0 + 3, l30, h30, l31, h31);
#undef MX4_G2
            }
        }
        out[0][g0 + 0] = _mm512_reduce_add_ps(l00); out[0][g0 + 8]  = _mm512_reduce_add_ps(h00);
        out[1][g0 + 0] = _mm512_reduce_add_ps(l01); out[1][g0 + 8]  = _mm512_reduce_add_ps(h01);
        out[0][g0 + 1] = _mm512_reduce_add_ps(l10); out[0][g0 + 9]  = _mm512_reduce_add_ps(h10);
        out[1][g0 + 1] = _mm512_reduce_add_ps(l11); out[1][g0 + 9]  = _mm512_reduce_add_ps(h11);
        out[0][g0 + 2] = _mm512_reduce_add_ps(l20); out[0][g0 + 10] = _mm512_reduce_add_ps(h20);
        out[1][g0 + 2] = _mm512_reduce_add_ps(l21); out[1][g0 + 10] = _mm512_reduce_add_ps(h21);
        out[0][g0 + 3] = _mm512_reduce_add_ps(l30); out[0][g0 + 11] = _mm512_reduce_add_ps(h30);
        out[1][g0 + 3] = _mm512_reduce_add_ps(l31); out[1][g0 + 11] = _mm512_reduce_add_ps(h31);
    }
}

__attribute__((target("avx512f")))
static void mx4_block_avx512(
    const uint8_t *codes, const uint8_t *scales, const float *ue8m0,
    const float *const *xptrs, int m_rows, int64_t k, float out[8][16]
) {
    if (m_rows == 1) { mx4_block_avx512_1(codes, scales, ue8m0, xptrs[0], k, out); return; }
    if (m_rows == 2) { mx4_block_avx512_2(codes, scales, ue8m0, xptrs[0], xptrs[1], k, out); return; }
    if (m_rows <= 4) {
        const float *x0 = xptrs[0];
        const float *x1 = m_rows > 1 ? xptrs[1] : x0;
        const float *x2 = m_rows > 2 ? xptrs[2] : x0;
        const float *x3 = m_rows > 3 ? xptrs[3] : x0;
        mx4_block_avx512_4(codes, scales, ue8m0, x0, x1, x2, x3, k, out);
        return;
    }
    mx4_block_avx512_4(codes, scales, ue8m0, xptrs[0], xptrs[1], xptrs[2], xptrs[3], k, out);
    const int rem = m_rows - 4;
    if (rem == 1) {
        mx4_block_avx512_1(codes, scales, ue8m0, xptrs[4], k, (float (*)[16])&out[4][0]);
    } else {
        const float *x4 = xptrs[4];
        const float *x5 = rem > 1 ? xptrs[5] : x4;
        const float *x6 = rem > 2 ? xptrs[6] : x4;
        const float *x7 = rem > 3 ? xptrs[7] : x4;
        mx4_block_avx512_4(codes, scales, ue8m0, x4, x5, x6, x7, k, (float (*)[16])&out[4][0]);
    }
}

__attribute__((target("avx512f")))
static void nv4_block_avx512_1(
    const uint8_t *codes, const uint8_t *scales, const float *e4m3,
    const float *x0, int64_t k, float out[8][16]
) {
    const __m512 lut = _mm512_loadu_ps(VOK_E2M1_LUT);
    const int64_t chunks = k / 64;
    __m512 lo0 = _mm512_setzero_ps(), hi0 = _mm512_setzero_ps();
    __m512 lo1 = _mm512_setzero_ps(), hi1 = _mm512_setzero_ps();
    __m512 lo2 = _mm512_setzero_ps(), hi2 = _mm512_setzero_ps();
    __m512 lo3 = _mm512_setzero_ps(), hi3 = _mm512_setzero_ps();
    __m512 lo4 = _mm512_setzero_ps(), hi4 = _mm512_setzero_ps();
    __m512 lo5 = _mm512_setzero_ps(), hi5 = _mm512_setzero_ps();
    __m512 lo6 = _mm512_setzero_ps(), hi6 = _mm512_setzero_ps();
    __m512 lo7 = _mm512_setzero_ps(), hi7 = _mm512_setzero_ps();
    for (int64_t c = 0; c < chunks; c++) {
        const uint8_t *cbase = codes + c * 512;
        const uint8_t *sb = scales + c * 64;
        const float *xp = x0 + c * 64;
        if (c + 2 < chunks) {
            _mm_prefetch((const char *)(cbase + 1024), _MM_HINT_T0);
            _mm_prefetch((const char *)(cbase + 1280), _MM_HINT_T0);
        }
        const __m512 xA0 = _mm512_loadu_ps(xp + 0),  xA1 = _mm512_loadu_ps(xp + 16);
        const __m512 xB0 = _mm512_loadu_ps(xp + 32), xB1 = _mm512_loadu_ps(xp + 48);
#define NV4_G1(G, LO, HI) do { \
        const uint8_t *cb = cbase + 64 * (G); \
        uint32_t w0[8], w1[8]; memcpy(w0, cb, 32); memcpy(w1, cb + 32, 32); \
        const __m512 a0 = _mm512_mul_ps(mx4_decode16_avx512(w0[0], w0[4], lut), xA0); \
        const __m512 a1 = _mm512_mul_ps(mx4_decode16_avx512(w1[0], w1[4], lut), xA1); \
        const __m512 b0 = _mm512_mul_ps(mx4_decode16_avx512(w0[2], w0[6], lut), xB0); \
        const __m512 b1 = _mm512_mul_ps(mx4_decode16_avx512(w1[2], w1[6], lut), xB1); \
        const __m512 c0 = _mm512_mul_ps(mx4_decode16_avx512(w0[1], w0[5], lut), xA0); \
        const __m512 c1 = _mm512_mul_ps(mx4_decode16_avx512(w1[1], w1[5], lut), xA1); \
        const __m512 d0 = _mm512_mul_ps(mx4_decode16_avx512(w0[3], w0[7], lut), xB0); \
        const __m512 d1 = _mm512_mul_ps(mx4_decode16_avx512(w1[3], w1[7], lut), xB1); \
        (LO) = _mm512_fmadd_ps(a0, _mm512_set1_ps(e4m3[sb[4 * (G) + 0]]), \
               _mm512_fmadd_ps(a1, _mm512_set1_ps(e4m3[sb[4 * (G) + 1]]), \
               _mm512_fmadd_ps(b0, _mm512_set1_ps(e4m3[sb[4 * (G) + 2]]), \
               _mm512_fmadd_ps(b1, _mm512_set1_ps(e4m3[sb[4 * (G) + 3]]), (LO))))); \
        (HI) = _mm512_fmadd_ps(c0, _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + 0]]), \
               _mm512_fmadd_ps(c1, _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + 1]]), \
               _mm512_fmadd_ps(d0, _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + 2]]), \
               _mm512_fmadd_ps(d1, _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + 3]]), (HI))))); \
    } while (0)
        NV4_G1(0, lo0, hi0); NV4_G1(1, lo1, hi1); NV4_G1(2, lo2, hi2); NV4_G1(3, lo3, hi3);
        NV4_G1(4, lo4, hi4); NV4_G1(5, lo5, hi5); NV4_G1(6, lo6, hi6); NV4_G1(7, lo7, hi7);
#undef NV4_G1
    }
    mx4_hsum4_avx512(lo0, lo1, lo2, lo3, &out[0][0]);
    mx4_hsum4_avx512(lo4, lo5, lo6, lo7, &out[0][4]);
    mx4_hsum4_avx512(hi0, hi1, hi2, hi3, &out[0][8]);
    mx4_hsum4_avx512(hi4, hi5, hi6, hi7, &out[0][12]);
}

__attribute__((target("avx512f")))
static void nv4_block_avx512_4(
    const uint8_t *codes, const uint8_t *scales, const float *e4m3,
    const float *x0, const float *x1, const float *x2, const float *x3,
    int64_t k, float out[8][16]
) {
    const __m512 lut = _mm512_loadu_ps(VOK_E2M1_LUT);
    const int64_t chunks = k / 64;
    for (int g0 = 0; g0 < 8; g0 += 2) {
        __m512 l00 = _mm512_setzero_ps(), h00 = _mm512_setzero_ps();
        __m512 l01 = _mm512_setzero_ps(), h01 = _mm512_setzero_ps();
        __m512 l02 = _mm512_setzero_ps(), h02 = _mm512_setzero_ps();
        __m512 l03 = _mm512_setzero_ps(), h03 = _mm512_setzero_ps();
        __m512 l10 = _mm512_setzero_ps(), h10 = _mm512_setzero_ps();
        __m512 l11 = _mm512_setzero_ps(), h11 = _mm512_setzero_ps();
        __m512 l12 = _mm512_setzero_ps(), h12 = _mm512_setzero_ps();
        __m512 l13 = _mm512_setzero_ps(), h13 = _mm512_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cbase = codes + c * 512 + 64 * g0;
            const uint8_t *sb = scales + c * 64;
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                const __m512 xA0 = _mm512_loadu_ps(x0 + cA), xB0 = _mm512_loadu_ps(x0 + cB);
                const __m512 xA1 = _mm512_loadu_ps(x1 + cA), xB1 = _mm512_loadu_ps(x1 + cB);
                const __m512 xA2 = _mm512_loadu_ps(x2 + cA), xB2 = _mm512_loadu_ps(x2 + cB);
                const __m512 xA3 = _mm512_loadu_ps(x3 + cA), xB3 = _mm512_loadu_ps(x3 + cB);
#define NV4_G4(OFF, G, L0, H0, L1, H1, L2, H2, L3, H3) do { \
                uint32_t w[8]; memcpy(w, cbase + (OFF) + 32 * pair, 32); \
                const __m512 wA0 = _mm512_mul_ps(mx4_decode16_avx512(w[0], w[4], lut), _mm512_set1_ps(e4m3[sb[4 * (G) + pair]])); \
                const __m512 wA1 = _mm512_mul_ps(mx4_decode16_avx512(w[1], w[5], lut), _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + pair]])); \
                const __m512 wB0 = _mm512_mul_ps(mx4_decode16_avx512(w[2], w[6], lut), _mm512_set1_ps(e4m3[sb[4 * (G) + 2 + pair]])); \
                const __m512 wB1 = _mm512_mul_ps(mx4_decode16_avx512(w[3], w[7], lut), _mm512_set1_ps(e4m3[sb[4 * ((G) + 8) + 2 + pair]])); \
                (L0) = _mm512_fmadd_ps(wA0, xA0, _mm512_fmadd_ps(wB0, xB0, (L0))); (H0) = _mm512_fmadd_ps(wA1, xA0, _mm512_fmadd_ps(wB1, xB0, (H0))); \
                (L1) = _mm512_fmadd_ps(wA0, xA1, _mm512_fmadd_ps(wB0, xB1, (L1))); (H1) = _mm512_fmadd_ps(wA1, xA1, _mm512_fmadd_ps(wB1, xB1, (H1))); \
                (L2) = _mm512_fmadd_ps(wA0, xA2, _mm512_fmadd_ps(wB0, xB2, (L2))); (H2) = _mm512_fmadd_ps(wA1, xA2, _mm512_fmadd_ps(wB1, xB2, (H2))); \
                (L3) = _mm512_fmadd_ps(wA0, xA3, _mm512_fmadd_ps(wB0, xB3, (L3))); (H3) = _mm512_fmadd_ps(wA1, xA3, _mm512_fmadd_ps(wB1, xB3, (H3))); \
            } while (0)
                NV4_G4(0,  g0,     l00, h00, l01, h01, l02, h02, l03, h03);
                NV4_G4(64, g0 + 1, l10, h10, l11, h11, l12, h12, l13, h13);
#undef NV4_G4
            }
        }
        out[0][g0] = _mm512_reduce_add_ps(l00); out[0][g0 + 8] = _mm512_reduce_add_ps(h00);
        out[1][g0] = _mm512_reduce_add_ps(l01); out[1][g0 + 8] = _mm512_reduce_add_ps(h01);
        out[2][g0] = _mm512_reduce_add_ps(l02); out[2][g0 + 8] = _mm512_reduce_add_ps(h02);
        out[3][g0] = _mm512_reduce_add_ps(l03); out[3][g0 + 8] = _mm512_reduce_add_ps(h03);
        out[0][g0 + 1] = _mm512_reduce_add_ps(l10); out[0][g0 + 9] = _mm512_reduce_add_ps(h10);
        out[1][g0 + 1] = _mm512_reduce_add_ps(l11); out[1][g0 + 9] = _mm512_reduce_add_ps(h11);
        out[2][g0 + 1] = _mm512_reduce_add_ps(l12); out[2][g0 + 9] = _mm512_reduce_add_ps(h12);
        out[3][g0 + 1] = _mm512_reduce_add_ps(l13); out[3][g0 + 9] = _mm512_reduce_add_ps(h13);
    }
}

__attribute__((target("avx512f")))
static void nv4_block_avx512(
    const uint8_t *codes, const uint8_t *scales, const float *e4m3,
    const float *const *xptrs, int m_rows, int64_t k, float out[8][16]
) {
    if (m_rows == 1) { nv4_block_avx512_1(codes, scales, e4m3, xptrs[0], k, out); return; }
    if (m_rows <= 4) {
        const float *x0 = xptrs[0];
        const float *x1 = m_rows > 1 ? xptrs[1] : x0;
        const float *x2 = m_rows > 2 ? xptrs[2] : x0;
        const float *x3 = m_rows > 3 ? xptrs[3] : x0;
        nv4_block_avx512_4(codes, scales, e4m3, x0, x1, x2, x3, k, out);
        return;
    }
    nv4_block_avx512_4(codes, scales, e4m3, xptrs[0], xptrs[1], xptrs[2], xptrs[3], k, out);
    const int rem = m_rows - 4;
    if (rem == 1) {
        nv4_block_avx512_1(codes, scales, e4m3, xptrs[4], k, (float (*)[16])&out[4][0]);
    } else {
        const float *x4 = xptrs[4];
        const float *x5 = rem > 1 ? xptrs[5] : x4;
        const float *x6 = rem > 2 ? xptrs[6] : x4;
        const float *x7 = rem > 3 ? xptrs[7] : x4;
        nv4_block_avx512_4(codes, scales, e4m3, x4, x5, x6, x7, k, (float (*)[16])&out[4][0]);
    }
}

__attribute__((target("avx2,fma")))
static inline void fp4_unpack32_avx2(
    const uint8_t *raw, __m128i m0f,
    __m128i *iA0, __m128i *iA1, __m128i *iB0, __m128i *iB1
) {
    /* Pure-SIMD nibble unpack of 32 code bytes -> 4x 16-lane index vectors (zero GPR<->XMM crossings). */
    const __m128i v0 = _mm_loadu_si128((const __m128i *)raw);
    const __m128i v1 = _mm_loadu_si128((const __m128i *)(raw + 16));
    const __m128i p01 = _mm_unpacklo_epi32(v0, v1);
    const __m128i p23 = _mm_unpackhi_epi32(v0, v1);
    const __m128i p01_lo = _mm_and_si128(p01, m0f);
    const __m128i p01_hi = _mm_and_si128(_mm_srli_epi16(p01, 4), m0f);
    const __m128i p23_lo = _mm_and_si128(p23, m0f);
    const __m128i p23_hi = _mm_and_si128(_mm_srli_epi16(p23, 4), m0f);
    *iA0 = _mm_unpacklo_epi64(p01_lo, p01_hi);
    *iA1 = _mm_unpackhi_epi64(p01_lo, p01_hi);
    *iB0 = _mm_unpacklo_epi64(p23_lo, p23_hi);
    *iB1 = _mm_unpackhi_epi64(p23_lo, p23_hi);
}

__attribute__((target("avx2,fma")))
static inline void fp4_lut16_avx2(__m128i idx, __m128i lut, __m256 *lo8, __m256 *hi8) {
    const __m128i s8 = _mm_shuffle_epi8(lut, idx);
    *lo8 = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(s8));
    *hi8 = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(_mm_srli_si128(s8, 8)));
}

__attribute__((target("avx2,fma")))
static inline float fp4_hsum_avx2(__m256 v) {
    __m128 lo = _mm256_castps256_ps128(v);
    __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 s = _mm_add_ps(lo, hi);
    __m128 shuf = _mm_movehdup_ps(s);
    s = _mm_add_ps(s, shuf);
    shuf = _mm_movehl_ps(shuf, s);
    s = _mm_add_ss(s, shuf);
    return _mm_cvtss_f32(s);
}

__attribute__((target("avx2,fma")))
static void fp4_block_avx2_1(
    const uint8_t *codes, const uint8_t *scales, const float *lut_half, int is_nv4,
    const float *x0, int64_t k, float out[8][16]
) {
    /* Two 4-group passes (8 YMM accumulators, zero spills) with pure-SIMD nibble unpack. */
    const __m128i lut = _mm_loadu_si128((const __m128i *)VOK_E2M1_X2_I8);
    const __m128i m0f = _mm_set1_epi8(0x0F);
    const int64_t chunks = k / 64;
    const int64_t s_chunk = is_nv4 ? 64 : 32;
    for (int g0 = 0; g0 < 8; g0 += 4) {
        __m256 l0 = _mm256_setzero_ps(), h0 = _mm256_setzero_ps();
        __m256 l1 = _mm256_setzero_ps(), h1 = _mm256_setzero_ps();
        __m256 l2 = _mm256_setzero_ps(), h2 = _mm256_setzero_ps();
        __m256 l3 = _mm256_setzero_ps(), h3 = _mm256_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cbase = codes + c * 512 + 64 * g0;
            const uint8_t *sb = scales + c * s_chunk;
            const float *xp = x0 + c * 64;
            if (g0 == 0 && c + 2 < chunks) {
                _mm_prefetch((const char *)(codes + (c + 2) * 512), _MM_HINT_T0);
                _mm_prefetch((const char *)(codes + (c + 2) * 512 + 256), _MM_HINT_T0);
            }
            for (int pair = 0; pair < 2; pair++) {
                const __m256 xAl = _mm256_loadu_ps(xp + 16 * pair),      xAh = _mm256_loadu_ps(xp + 16 * pair + 8);
                const __m256 xBl = _mm256_loadu_ps(xp + 32 + 16 * pair), xBh = _mm256_loadu_ps(xp + 32 + 16 * pair + 8);
#define AVX2_G1(OFF, G, LO, HI) do { \
                __m128i iA0, iA1, iB0, iB1; \
                fp4_unpack32_avx2(cbase + (OFF) + 32 * pair, m0f, &iA0, &iA1, &iB0, &iB1); \
                const float sA0 = is_nv4 ? lut_half[sb[4 * (G) + pair]] : lut_half[sb[2 * (G)]]; \
                const float sB0 = is_nv4 ? lut_half[sb[4 * (G) + 2 + pair]] : lut_half[sb[2 * (G) + 1]]; \
                const float sA1 = is_nv4 ? lut_half[sb[4 * ((G) + 8) + pair]] : lut_half[sb[2 * ((G) + 8)]]; \
                const float sB1 = is_nv4 ? lut_half[sb[4 * ((G) + 8) + 2 + pair]] : lut_half[sb[2 * ((G) + 8) + 1]]; \
                __m256 wl, wh, pA, pB; \
                fp4_lut16_avx2(iA0, lut, &wl, &wh); pA = _mm256_fmadd_ps(wl, xAl, _mm256_mul_ps(wh, xAh)); \
                fp4_lut16_avx2(iB0, lut, &wl, &wh); pB = _mm256_fmadd_ps(wl, xBl, _mm256_mul_ps(wh, xBh)); \
                (LO) = _mm256_fmadd_ps(pA, _mm256_set1_ps(sA0), _mm256_fmadd_ps(pB, _mm256_set1_ps(sB0), (LO))); \
                fp4_lut16_avx2(iA1, lut, &wl, &wh); pA = _mm256_fmadd_ps(wl, xAl, _mm256_mul_ps(wh, xAh)); \
                fp4_lut16_avx2(iB1, lut, &wl, &wh); pB = _mm256_fmadd_ps(wl, xBl, _mm256_mul_ps(wh, xBh)); \
                (HI) = _mm256_fmadd_ps(pA, _mm256_set1_ps(sA1), _mm256_fmadd_ps(pB, _mm256_set1_ps(sB1), (HI))); \
            } while (0)
                AVX2_G1(0,   g0 + 0, l0, h0);
                AVX2_G1(64,  g0 + 1, l1, h1);
                AVX2_G1(128, g0 + 2, l2, h2);
                AVX2_G1(192, g0 + 3, l3, h3);
#undef AVX2_G1
            }
        }
        out[0][g0 + 0] = fp4_hsum_avx2(l0); out[0][g0 + 8]  = fp4_hsum_avx2(h0);
        out[0][g0 + 1] = fp4_hsum_avx2(l1); out[0][g0 + 9]  = fp4_hsum_avx2(h1);
        out[0][g0 + 2] = fp4_hsum_avx2(l2); out[0][g0 + 10] = fp4_hsum_avx2(h2);
        out[0][g0 + 3] = fp4_hsum_avx2(l3); out[0][g0 + 11] = fp4_hsum_avx2(h3);
    }
}

__attribute__((target("avx2,fma")))
static void fp4_block_avx2_2(
    const uint8_t *codes, const uint8_t *scales, const float *lut_half, int is_nv4,
    const float *x0, const float *x1, int64_t k, float out[8][16]
) {
    /* Dedicated 2-row AVX2 kernel (2 groups x 2 rows = 8 YMM accumulators, zero wasted FLOPs). */
    const __m128i lut = _mm_loadu_si128((const __m128i *)VOK_E2M1_X2_I8);
    const __m128i m0f = _mm_set1_epi8(0x0F);
    const int64_t chunks = k / 64;
    const int64_t s_chunk = is_nv4 ? 64 : 32;
    for (int g0 = 0; g0 < 8; g0 += 2) {
        __m256 l00 = _mm256_setzero_ps(), h00 = _mm256_setzero_ps(), l01 = _mm256_setzero_ps(), h01 = _mm256_setzero_ps();
        __m256 l10 = _mm256_setzero_ps(), h10 = _mm256_setzero_ps(), l11 = _mm256_setzero_ps(), h11 = _mm256_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cbase = codes + c * 512 + 64 * g0;
            const uint8_t *sb = scales + c * s_chunk;
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                const __m256 xA0l = _mm256_loadu_ps(x0 + cA), xA0h = _mm256_loadu_ps(x0 + cA + 8);
                const __m256 xB0l = _mm256_loadu_ps(x0 + cB), xB0h = _mm256_loadu_ps(x0 + cB + 8);
                const __m256 xA1l = _mm256_loadu_ps(x1 + cA), xA1h = _mm256_loadu_ps(x1 + cA + 8);
                const __m256 xB1l = _mm256_loadu_ps(x1 + cB), xB1h = _mm256_loadu_ps(x1 + cB + 8);
#define AVX2_G2(OFF, G, L0, H0, L1, H1) do { \
                __m128i iA0, iA1, iB0, iB1; \
                fp4_unpack32_avx2(cbase + (OFF) + 32 * pair, m0f, &iA0, &iA1, &iB0, &iB1); \
                const __m256 sA0 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * (G) + pair]] : lut_half[sb[2 * (G)]]); \
                const __m256 sB0 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * (G) + 2 + pair]] : lut_half[sb[2 * (G) + 1]]); \
                const __m256 sA1 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * ((G) + 8) + pair]] : lut_half[sb[2 * ((G) + 8)]]); \
                const __m256 sB1 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * ((G) + 8) + 2 + pair]] : lut_half[sb[2 * ((G) + 8) + 1]]); \
                __m256 wl, wh; \
                fp4_lut16_avx2(iA0, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sA0); wh = _mm256_mul_ps(wh, sA0); \
                (L0) = _mm256_fmadd_ps(wl, xA0l, _mm256_fmadd_ps(wh, xA0h, (L0))); \
                (L1) = _mm256_fmadd_ps(wl, xA1l, _mm256_fmadd_ps(wh, xA1h, (L1))); \
                fp4_lut16_avx2(iB0, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sB0); wh = _mm256_mul_ps(wh, sB0); \
                (L0) = _mm256_fmadd_ps(wl, xB0l, _mm256_fmadd_ps(wh, xB0h, (L0))); \
                (L1) = _mm256_fmadd_ps(wl, xB1l, _mm256_fmadd_ps(wh, xB1h, (L1))); \
                fp4_lut16_avx2(iA1, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sA1); wh = _mm256_mul_ps(wh, sA1); \
                (H0) = _mm256_fmadd_ps(wl, xA0l, _mm256_fmadd_ps(wh, xA0h, (H0))); \
                (H1) = _mm256_fmadd_ps(wl, xA1l, _mm256_fmadd_ps(wh, xA1h, (H1))); \
                fp4_lut16_avx2(iB1, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sB1); wh = _mm256_mul_ps(wh, sB1); \
                (H0) = _mm256_fmadd_ps(wl, xB0l, _mm256_fmadd_ps(wh, xB0h, (H0))); \
                (H1) = _mm256_fmadd_ps(wl, xB1l, _mm256_fmadd_ps(wh, xB1h, (H1))); \
            } while (0)
                AVX2_G2(0,  g0,     l00, h00, l01, h01);
                AVX2_G2(64, g0 + 1, l10, h10, l11, h11);
#undef AVX2_G2
            }
        }
        out[0][g0]     = fp4_hsum_avx2(l00); out[0][g0 + 8] = fp4_hsum_avx2(h00);
        out[1][g0]     = fp4_hsum_avx2(l01); out[1][g0 + 8] = fp4_hsum_avx2(h01);
        out[0][g0 + 1] = fp4_hsum_avx2(l10); out[0][g0 + 9] = fp4_hsum_avx2(h10);
        out[1][g0 + 1] = fp4_hsum_avx2(l11); out[1][g0 + 9] = fp4_hsum_avx2(h11);
    }
}

__attribute__((target("avx2,fma")))
static void fp4_block_avx2_4(
    const uint8_t *codes, const uint8_t *scales, const float *lut_half, int is_nv4,
    const float *x0, const float *x1, const float *x2, const float *x3,
    int64_t k, float out[8][16]
) {
    const __m128i lut = _mm_loadu_si128((const __m128i *)VOK_E2M1_X2_I8);
    const __m128i m0f = _mm_set1_epi8(0x0F);
    const int64_t chunks = k / 64;
    const int64_t s_chunk = is_nv4 ? 64 : 32;
    for (int g = 0; g < 8; g++) {
        __m256 l0 = _mm256_setzero_ps(), h0 = _mm256_setzero_ps();
        __m256 l1 = _mm256_setzero_ps(), h1 = _mm256_setzero_ps();
        __m256 l2 = _mm256_setzero_ps(), h2 = _mm256_setzero_ps();
        __m256 l3 = _mm256_setzero_ps(), h3 = _mm256_setzero_ps();
        for (int64_t c = 0; c < chunks; c++) {
            const uint8_t *cb = codes + c * 512 + 64 * g;
            const uint8_t *sb = scales + c * s_chunk;
            const int64_t xk = c * 64;
            for (int pair = 0; pair < 2; pair++) {
                __m128i iA0, iA1, iB0, iB1;
                fp4_unpack32_avx2(cb + 32 * pair, m0f, &iA0, &iA1, &iB0, &iB1);
                const int64_t cA = xk + 16 * pair, cB = xk + 32 + 16 * pair;
                const __m256 sA0 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * g + pair]] : lut_half[sb[2 * g]]);
                const __m256 sB0 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * g + 2 + pair]] : lut_half[sb[2 * g + 1]]);
                const __m256 sA1 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * (g + 8) + pair]] : lut_half[sb[2 * (g + 8)]]);
                const __m256 sB1 = _mm256_set1_ps(is_nv4 ? lut_half[sb[4 * (g + 8) + 2 + pair]] : lut_half[sb[2 * (g + 8) + 1]]);
                __m256 wl, wh;
                fp4_lut16_avx2(iA0, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sA0); wh = _mm256_mul_ps(wh, sA0);
                l0 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x0 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x0 + cA + 8), l0));
                l1 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x1 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x1 + cA + 8), l1));
                l2 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x2 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x2 + cA + 8), l2));
                l3 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x3 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x3 + cA + 8), l3));
                fp4_lut16_avx2(iB0, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sB0); wh = _mm256_mul_ps(wh, sB0);
                l0 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x0 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x0 + cB + 8), l0));
                l1 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x1 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x1 + cB + 8), l1));
                l2 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x2 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x2 + cB + 8), l2));
                l3 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x3 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x3 + cB + 8), l3));
                fp4_lut16_avx2(iA1, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sA1); wh = _mm256_mul_ps(wh, sA1);
                h0 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x0 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x0 + cA + 8), h0));
                h1 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x1 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x1 + cA + 8), h1));
                h2 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x2 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x2 + cA + 8), h2));
                h3 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x3 + cA), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x3 + cA + 8), h3));
                fp4_lut16_avx2(iB1, lut, &wl, &wh); wl = _mm256_mul_ps(wl, sB1); wh = _mm256_mul_ps(wh, sB1);
                h0 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x0 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x0 + cB + 8), h0));
                h1 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x1 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x1 + cB + 8), h1));
                h2 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x2 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x2 + cB + 8), h2));
                h3 = _mm256_fmadd_ps(wl, _mm256_loadu_ps(x3 + cB), _mm256_fmadd_ps(wh, _mm256_loadu_ps(x3 + cB + 8), h3));
            }
        }
        out[0][g] = fp4_hsum_avx2(l0); out[0][g + 8] = fp4_hsum_avx2(h0);
        out[1][g] = fp4_hsum_avx2(l1); out[1][g + 8] = fp4_hsum_avx2(h1);
        out[2][g] = fp4_hsum_avx2(l2); out[2][g + 8] = fp4_hsum_avx2(h2);
        out[3][g] = fp4_hsum_avx2(l3); out[3][g + 8] = fp4_hsum_avx2(h3);
    }
}

__attribute__((target("avx2,fma")))
static void fp4_block_avx2(
    const uint8_t *codes, const uint8_t *scales, const float *lut_half, int is_nv4,
    const float *const *xptrs, int m_rows, int64_t k, float out[8][16]
) {
    if (m_rows == 1) { fp4_block_avx2_1(codes, scales, lut_half, is_nv4, xptrs[0], k, out); return; }
    if (m_rows == 2) { fp4_block_avx2_2(codes, scales, lut_half, is_nv4, xptrs[0], xptrs[1], k, out); return; }
    if (m_rows <= 4) {
        const float *x0 = xptrs[0];
        const float *x1 = xptrs[1];
        const float *x2 = xptrs[2];
        const float *x3 = m_rows > 3 ? xptrs[3] : x0;
        fp4_block_avx2_4(codes, scales, lut_half, is_nv4, x0, x1, x2, x3, k, out);
        return;
    }
    fp4_block_avx2_4(codes, scales, lut_half, is_nv4, xptrs[0], xptrs[1], xptrs[2], xptrs[3], k, out);
    const int rem = m_rows - 4;
    if (rem == 1) {
        fp4_block_avx2_1(codes, scales, lut_half, is_nv4, xptrs[4], k, (float (*)[16])&out[4][0]);
    } else if (rem == 2) {
        fp4_block_avx2_2(codes, scales, lut_half, is_nv4, xptrs[4], xptrs[5], k, (float (*)[16])&out[4][0]);
    } else {
        const float *x4 = xptrs[4];
        const float *x5 = xptrs[5];
        const float *x6 = xptrs[6];
        const float *x7 = rem > 3 ? xptrs[7] : x4;
        fp4_block_avx2_4(codes, scales, lut_half, is_nv4, x4, x5, x6, x7, k, (float (*)[16])&out[4][0]);
    }
}
#endif

static inline void mx4_eval_block(
    const Vok_Mx4Pool *p, const uint8_t *codes, const uint8_t *scales,
    const float *const *xptrs, int mr, int64_t k, float out[8][16]
) {
#if defined(__x86_64__)
    if (p->has_avx512) { mx4_block_avx512(codes, scales, p->ue8m0, xptrs, mr, k, out); return; }
    if (p->has_avx2) { fp4_block_avx2(codes, scales, p->ue8m0_half, 0, xptrs, mr, k, out); return; }
#endif
    mx4_block_portable(codes, scales, p->ue8m0, xptrs, mr, k, out);
}

static inline void nv4_eval_block(
    const Vok_Mx4Pool *p, const uint8_t *codes, const uint8_t *scales,
    const float *const *xptrs, int mr, int64_t k, float out[8][16]
) {
#if defined(__x86_64__)
    if (p->has_avx512) { nv4_block_avx512(codes, scales, p->e4m3, xptrs, mr, k, out); return; }
    if (p->has_avx2) { fp4_block_avx2(codes, scales, p->e4m3_half, 1, xptrs, mr, k, out); return; }
#endif
    nv4_block_portable(codes, scales, p->e4m3, xptrs, mr, k, out);
}

static void nv4_run_whole_experts(Vok_Mx4Pool *p, int tid) {
    /* Fused L1/L2-resident NV4 + SwiGLU expert-parallel path (phase == 2): zero mid_pack DRAM traffic, 1 barrier. */
    const volatile int32_t *bell = p->bell;
    const int ncold = p->cur_ncold;
    const int nrows = p->cur_nrows;
    const int total_slots = p->cur_total_slots;
    const Vok_Nv4Layer *ly = &p->nv_layers[p->cur_layer];
    if (!ly->up_codes || !ly->up_scales || !ly->up_book || !ly->dn_codes || !ly->dn_scales || !ly->dn_book) return;
    const int32_t *cold_ex = (const int32_t *)(bell + bell[10]);
    const int32_t *cold_cnt = (const int32_t *)(bell + bell[11]);
    const int32_t *cold_tok = (const int32_t *)(bell + bell[12]);
    const int32_t *cold_base = (const int32_t *)(bell + bell[14]);
    float *out_gd = (float *)(bell + bell[13]);
    const int64_t e_dim = p->e_dim, ffn = p->ffn;
    const int64_t half_blocks = ffn / 16, dn_blocks = e_dim / 16;
    const int64_t up_cs = (e_dim / 64) * 512, up_ss = (e_dim / 64) * 64;
    const int64_t dn_cs = (ffn / 64) * 512, dn_ss = (ffn / 64) * 64;
    float *mid_buf = p->worker_mid + (int64_t)tid * 8 * ffn;
    while (1) {
        const int j = __atomic_fetch_add(&p->next_job, 1, __ATOMIC_RELAXED);
        if (j >= ncold) break;
        const int ex = cold_ex[j];
        const int cnt = cold_cnt[j];
        const int base = cold_base[j];
        if (ex < 0 || cnt <= 0 || base < 0 || base + cnt > total_slots) continue;
        const uint8_t *up_c = (const uint8_t *)(uintptr_t)(ly->up_codes + (uint64_t)ex * ly->up_c_per);
        const uint8_t *up_s = (const uint8_t *)(uintptr_t)(ly->up_scales + (uint64_t)ex * ly->up_s_per);
        const float *up_b = (const float *)(uintptr_t)(ly->up_book + (uint64_t)ex * ly->up_b_per);
        const uint8_t *dn_c = (const uint8_t *)(uintptr_t)(ly->dn_codes + (uint64_t)ex * ly->dn_c_per);
        const uint8_t *dn_s = (const uint8_t *)(uintptr_t)(ly->dn_scales + (uint64_t)ex * ly->dn_s_per);
        const float *dn_b = (const float *)(uintptr_t)(ly->dn_book + (uint64_t)ex * ly->dn_b_per);
        for (int r0 = 0; r0 < cnt; r0 += 8) {
            const int mr = (cnt - r0 < 8) ? (cnt - r0) : 8;
            const float *xptrs[8];
            const float *mptrs[8];
            int bad = 0;
            for (int r = 0; r < mr; r++) {
                const int tok = cold_tok[base + r0 + r];
                if (tok < 0 || tok >= nrows) { bad = 1; break; }
                xptrs[r] = p->x_pack + (int64_t)tok * e_dim;
                mptrs[r] = mid_buf + (int64_t)r * ffn;
            }
            if (bad) continue;
            for (int64_t rb = 0; rb < half_blocks; rb++) {
                float gt[8][16], upv[8][16];
                nv4_eval_block(p, up_c + rb * up_cs, up_s + rb * up_ss, xptrs, mr, e_dim, gt);
                nv4_eval_block(p, up_c + (half_blocks + rb) * up_cs, up_s + (half_blocks + rb) * up_ss, xptrs, mr, e_dim, upv);
                const float *gb = up_b + rb * 16;
                const float *ub = up_b + ffn + rb * 16;
                for (int r = 0; r < mr; r++) {
                    float act[16];
                    for (int i = 0; i < 16; i++) act[i] = nv4_silu(gt[r][i] * gb[i]) * (upv[r][i] * ub[i]);
                    float *dst = mid_buf + (int64_t)r * ffn + rb * 16;
                    dst[0] = act[0]; dst[1] = act[2]; dst[2] = act[4]; dst[3] = act[6];
                    dst[4] = act[8]; dst[5] = act[10]; dst[6] = act[12]; dst[7] = act[14];
                    dst[8] = act[1]; dst[9] = act[3]; dst[10] = act[5]; dst[11] = act[7];
                    dst[12] = act[9]; dst[13] = act[11]; dst[14] = act[13]; dst[15] = act[15];
                }
            }
            for (int64_t rb = 0; rb < dn_blocks; rb++) {
                float tmp[8][16];
                nv4_eval_block(p, dn_c + rb * dn_cs, dn_s + rb * dn_ss, mptrs, mr, ffn, tmp);
                const float *db = dn_b + rb * 16;
                for (int r = 0; r < mr; r++) {
                    float *dst = out_gd + (int64_t)(base + r0 + r) * e_dim + rb * 16;
                    for (int i = 0; i < 16; i++) dst[i] = tmp[r][i] * db[i];
                }
            }
        }
    }
}

static void nv4_run_slice(Vok_Mx4Pool *p, int tid) {
    if (p->phase == 2) { nv4_run_whole_experts(p, tid); return; }
    const volatile int32_t *bell = p->bell;
    const int ncold = p->cur_ncold;
    const int nrows = p->cur_nrows;
    const int total_slots = p->cur_total_slots;
    const int total = p->cur_total_blocks;
    const int b0 = (int)((int64_t)total * tid / p->n_threads);
    const int b1 = (int)((int64_t)total * (tid + 1) / p->n_threads);
    if (b0 >= b1) return;
    const Vok_Nv4Layer *ly = &p->nv_layers[p->cur_layer];
    if (!ly->up_codes || !ly->up_scales || !ly->up_book || !ly->dn_codes || !ly->dn_scales || !ly->dn_book) return;
    const int32_t *cold_ex = (const int32_t *)(bell + bell[10]);
    const int32_t *cold_cnt = (const int32_t *)(bell + bell[11]);
    const int32_t *cold_tok = (const int32_t *)(bell + bell[12]);
    const int32_t *cold_base = (const int32_t *)(bell + bell[14]);
    float *out_gd = (float *)(bell + bell[13]);
    const int64_t e_dim = p->e_dim, ffn = p->ffn;
    const int is_up = (p->phase == 0);
    const int64_t half_blocks = ffn / 16;
    const int64_t n_blocks = is_up ? half_blocks : (e_dim / 16);
    const int64_t k = is_up ? e_dim : ffn;
    const int64_t c_stride = (k / 64) * 512;
    const int64_t s_stride = (k / 64) * 64;
    for (int bi = b0; bi < b1; bi++) {
        const int j = bi / (int)n_blocks;
        const int64_t rb = bi % n_blocks;
        if (j >= ncold) break;
        const int ex = cold_ex[j];
        const int cnt = cold_cnt[j];
        const int base = cold_base[j];
        if (ex < 0 || cnt <= 0 || base < 0 || base + cnt > total_slots) continue;
        for (int r0 = 0; r0 < cnt; r0 += 8) {
            const int mr = (cnt - r0 < 8) ? (cnt - r0) : 8;
            const float *xptrs[8];
            int bad = 0;
            for (int r = 0; r < mr; r++) {
                if (is_up) {
                    const int tok = cold_tok[base + r0 + r];
                    if (tok < 0 || tok >= nrows) { bad = 1; break; }
                    xptrs[r] = p->x_pack + (int64_t)tok * e_dim;
                } else {
                    xptrs[r] = p->mid_pack + (int64_t)(base + r0 + r) * ffn;
                }
            }
            if (bad) continue;
            if (is_up) {
                const uint8_t *up_c = (const uint8_t *)(uintptr_t)(ly->up_codes + (uint64_t)ex * ly->up_c_per);
                const uint8_t *up_s = (const uint8_t *)(uintptr_t)(ly->up_scales + (uint64_t)ex * ly->up_s_per);
                const float *up_b = (const float *)(uintptr_t)(ly->up_book + (uint64_t)ex * ly->up_b_per);
                float gt[8][16], upv[8][16];
                nv4_eval_block(p, up_c + rb * c_stride, up_s + rb * s_stride, xptrs, mr, k, gt);
                nv4_eval_block(p, up_c + (half_blocks + rb) * c_stride, up_s + (half_blocks + rb) * s_stride, xptrs, mr, k, upv);
                const float *gb = up_b + rb * 16;
                const float *ub = up_b + ffn + rb * 16;
                for (int r = 0; r < mr; r++) {
                    float act[16];
                    for (int i = 0; i < 16; i++) act[i] = nv4_silu(gt[r][i] * gb[i]) * (upv[r][i] * ub[i]);
                    float *dst = p->mid_pack + (int64_t)(base + r0 + r) * ffn + rb * 16;
                    dst[0] = act[0]; dst[1] = act[2]; dst[2] = act[4]; dst[3] = act[6];
                    dst[4] = act[8]; dst[5] = act[10]; dst[6] = act[12]; dst[7] = act[14];
                    dst[8] = act[1]; dst[9] = act[3]; dst[10] = act[5]; dst[11] = act[7];
                    dst[12] = act[9]; dst[13] = act[11]; dst[14] = act[13]; dst[15] = act[15];
                }
            } else {
                const uint8_t *dn_c = (const uint8_t *)(uintptr_t)(ly->dn_codes + (uint64_t)ex * ly->dn_c_per) + rb * c_stride;
                const uint8_t *dn_s = (const uint8_t *)(uintptr_t)(ly->dn_scales + (uint64_t)ex * ly->dn_s_per) + rb * s_stride;
                const float *db = (const float *)(uintptr_t)(ly->dn_book + (uint64_t)ex * ly->dn_b_per) + rb * 16;
                float tmp[8][16];
                nv4_eval_block(p, dn_c, dn_s, xptrs, mr, k, tmp);
                for (int r = 0; r < mr; r++) {
                    float *dst = out_gd + (int64_t)(base + r0 + r) * e_dim + rb * 16;
                    for (int i = 0; i < 16; i++) dst[i] = tmp[r][i] * db[i];
                }
            }
        }
    }
}

static void mx4_run_whole_experts(Vok_Mx4Pool *p, int tid) {
    /* Fused L1/L2-resident expert-parallel path (phase == 2): zero mid_pack DRAM traffic, 1 barrier per layer! */
    const volatile int32_t *bell = p->bell;
    const int ncold = p->cur_ncold;
    const int nrows = p->cur_nrows;
    const int total_slots = p->cur_total_slots;
    const Vok_Mx4Layer *ly = &p->layers[p->cur_layer];
    if (!ly->up_codes || !ly->up_scales || !ly->dn_codes || !ly->dn_scales) return;
    const int32_t *cold_ex = (const int32_t *)(bell + bell[10]);
    const int32_t *cold_cnt = (const int32_t *)(bell + bell[11]);
    const int32_t *cold_tok = (const int32_t *)(bell + bell[12]);
    const int32_t *cold_base = (const int32_t *)(bell + bell[14]);
    float *out_gd = (float *)(bell + bell[13]);
    const int64_t e_dim = p->e_dim, ffn = p->ffn;
    const int64_t up_blocks = ffn / 16, dn_blocks = e_dim / 16;
    const int64_t up_cs = (e_dim / 64) * 512, up_ss = (e_dim / 64) * 32;
    const int64_t dn_cs = (ffn / 64) * 512, dn_ss = (ffn / 64) * 32;
    float *mid_buf = p->worker_mid + (int64_t)tid * 8 * ffn;
    while (1) {
        const int j = __atomic_fetch_add(&p->next_job, 1, __ATOMIC_RELAXED);
        if (j >= ncold) break;
        const int ex = cold_ex[j];
        const int cnt = cold_cnt[j];
        const int base = cold_base[j];
        if (ex < 0 || cnt <= 0 || base < 0 || base + cnt > total_slots) continue;
        const uint8_t *up_c = (const uint8_t *)(uintptr_t)(ly->up_codes + (uint64_t)ex * ly->up_c_per);
        const uint8_t *up_s = (const uint8_t *)(uintptr_t)(ly->up_scales + (uint64_t)ex * ly->up_s_per);
        const uint8_t *dn_c = (const uint8_t *)(uintptr_t)(ly->dn_codes + (uint64_t)ex * ly->dn_c_per);
        const uint8_t *dn_s = (const uint8_t *)(uintptr_t)(ly->dn_scales + (uint64_t)ex * ly->dn_s_per);
        for (int r0 = 0; r0 < cnt; r0 += 8) {
            const int mr = (cnt - r0 < 8) ? (cnt - r0) : 8;
            const float *xptrs[8];
            const float *mptrs[8];
            int bad = 0;
            for (int r = 0; r < mr; r++) {
                const int tok = cold_tok[base + r0 + r];
                if (tok < 0 || tok >= nrows) { bad = 1; break; }
                xptrs[r] = p->x_pack + (int64_t)tok * e_dim;
                mptrs[r] = mid_buf + (int64_t)r * ffn;
            }
            if (bad) continue;
            for (int64_t rb = 0; rb < up_blocks; rb++) {
                float tmp[8][16];
                mx4_eval_block(p, up_c + rb * up_cs, up_s + rb * up_ss, xptrs, mr, e_dim, tmp);
                for (int r = 0; r < mr; r++) {
                    float act[16];
                    for (int i = 0; i < 16; i++) act[i] = mx4_relu2_clamp(tmp[r][i], p->clamp);
                    float *dst = mid_buf + (int64_t)r * ffn + rb * 16;
                    dst[0] = act[0]; dst[1] = act[2]; dst[2] = act[4]; dst[3] = act[6];
                    dst[4] = act[8]; dst[5] = act[10]; dst[6] = act[12]; dst[7] = act[14];
                    dst[8] = act[1]; dst[9] = act[3]; dst[10] = act[5]; dst[11] = act[7];
                    dst[12] = act[9]; dst[13] = act[11]; dst[14] = act[13]; dst[15] = act[15];
                }
            }
            for (int64_t rb = 0; rb < dn_blocks; rb++) {
                float tmp[8][16];
                mx4_eval_block(p, dn_c + rb * dn_cs, dn_s + rb * dn_ss, mptrs, mr, ffn, tmp);
                for (int r = 0; r < mr; r++) {
                    memcpy(out_gd + (int64_t)(base + r0 + r) * e_dim + rb * 16, tmp[r], 64);
                }
            }
        }
    }
}

static void mx4_run_slice(Vok_Mx4Pool *p, int tid) {
    if (p->mode == 1) { nv4_run_slice(p, tid); return; }
    if (p->phase == 2) { mx4_run_whole_experts(p, tid); return; }
    const volatile int32_t *bell = p->bell;
    const int ncold = p->cur_ncold;
    const int nrows = p->cur_nrows;
    const int total_slots = p->cur_total_slots;
    const int total = p->cur_total_blocks;
    const int b0 = (int)((int64_t)total * tid / p->n_threads);
    const int b1 = (int)((int64_t)total * (tid + 1) / p->n_threads);
    if (b0 >= b1) return;
    const Vok_Mx4Layer *ly = &p->layers[p->cur_layer];
    if (!ly->up_codes || !ly->up_scales || !ly->dn_codes || !ly->dn_scales) return;
    const int32_t *cold_ex = (const int32_t *)(bell + bell[10]);
    const int32_t *cold_cnt = (const int32_t *)(bell + bell[11]);
    const int32_t *cold_tok = (const int32_t *)(bell + bell[12]);
    const int32_t *cold_base = (const int32_t *)(bell + bell[14]);
    float *out_gd = (float *)(bell + bell[13]);
    const int64_t e_dim = p->e_dim, ffn = p->ffn;
    const int is_up = (p->phase == 0);
    const int64_t n_blocks = is_up ? (ffn / 16) : (e_dim / 16);
    const int64_t k = is_up ? e_dim : ffn;
    const int64_t c_stride = (k / 64) * 512;
    const int64_t s_stride = (k / 64) * 32;
    for (int bi = b0; bi < b1; bi++) {
        const int j = bi / (int)n_blocks;
        const int64_t rb = bi % n_blocks;
        if (j >= ncold) break;
        const int ex = cold_ex[j];
        const int cnt = cold_cnt[j];
        const int base = cold_base[j];
        if (ex < 0 || cnt <= 0 || base < 0 || base + cnt > total_slots) continue;
        const uint8_t *codes = (const uint8_t *)(uintptr_t)(is_up ? ly->up_codes + (uint64_t)ex * ly->up_c_per : ly->dn_codes + (uint64_t)ex * ly->dn_c_per) + rb * c_stride;
        const uint8_t *scales = (const uint8_t *)(uintptr_t)(is_up ? ly->up_scales + (uint64_t)ex * ly->up_s_per : ly->dn_scales + (uint64_t)ex * ly->dn_s_per) + rb * s_stride;
        for (int r0 = 0; r0 < cnt; r0 += 8) {
            const int mr = (cnt - r0 < 8) ? (cnt - r0) : 8;
            const float *xptrs[8];
            int bad = 0;
            for (int r = 0; r < mr; r++) {
                if (is_up) {
                    const int tok = cold_tok[base + r0 + r];
                    if (tok < 0 || tok >= nrows) { bad = 1; break; }
                    xptrs[r] = p->x_pack + (int64_t)tok * e_dim;
                } else {
                    xptrs[r] = p->mid_pack + (int64_t)(base + r0 + r) * ffn;
                }
            }
            if (bad) continue;
            float tmp[8][16];
            mx4_eval_block(p, codes, scales, xptrs, mr, k, tmp);
            if (is_up) {
                for (int r = 0; r < mr; r++) {
                    float act[16];
                    for (int i = 0; i < 16; i++) act[i] = mx4_relu2_clamp(tmp[r][i], p->clamp);
                    float *dst = p->mid_pack + (int64_t)(base + r0 + r) * ffn + rb * 16;
                    dst[0] = act[0]; dst[1] = act[2]; dst[2] = act[4]; dst[3] = act[6];
                    dst[4] = act[8]; dst[5] = act[10]; dst[6] = act[12]; dst[7] = act[14];
                    dst[8] = act[1]; dst[9] = act[3]; dst[10] = act[5]; dst[11] = act[7];
                    dst[12] = act[9]; dst[13] = act[11]; dst[14] = act[13]; dst[15] = act[15];
                }
            } else {
                for (int r = 0; r < mr; r++) {
                    memcpy(out_gd + (int64_t)(base + r0 + r) * e_dim + rb * 16, tmp[r], 64);
                }
            }
        }
    }
}

typedef struct { Vok_Mx4Pool *p; int tid; } Vok_Mx4Arg;

static void *mx4_worker_fn(void *arg) {
    Vok_Mx4Arg a = *(Vok_Mx4Arg *)arg;
    free(arg);
    Vok_Mx4Pool *p = a.p;
    uint32_t seen = 0;
    while (1) {
        int spin = 0;
        while (__atomic_load_n(&p->gen, __ATOMIC_ACQUIRE) == seen) {
            if (__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) return NULL;
            if (++spin < 400000) {
#if defined(__x86_64__)
                _mm_pause();
#endif
            } else {
                pthread_mutex_lock(&p->mu);
                __atomic_fetch_add(&p->sleeping, 1, __ATOMIC_SEQ_CST);
                while (__atomic_load_n(&p->gen, __ATOMIC_SEQ_CST) == seen && !__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) {
                    pthread_cond_wait(&p->cv, &p->mu);
                }
                __atomic_fetch_sub(&p->sleeping, 1, __ATOMIC_SEQ_CST);
                pthread_mutex_unlock(&p->mu);
                spin = 0;
            }
        }
        seen = __atomic_load_n(&p->gen, __ATOMIC_ACQUIRE);
        if (__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) return NULL;
        mx4_run_slice(p, a.tid);
        __atomic_fetch_add(&p->done_count, 1, __ATOMIC_RELEASE);
    }
    return NULL;
}

static int mx4_dispatch(Vok_Mx4Pool *p, int phase, int total_blocks) {
    if (__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE) || __atomic_load_n(&p->workers_dead, __ATOMIC_ACQUIRE)) {
        return 0;
    }
    p->phase = phase;
    p->cur_total_blocks = total_blocks;
    __atomic_store_n(&p->done_count, 0, __ATOMIC_RELAXED);
    uint32_t next = __atomic_load_n(&p->gen, __ATOMIC_RELAXED) + 1;
    __atomic_store_n(&p->gen, next, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&p->sleeping, __ATOMIC_SEQ_CST) > 0) {
        pthread_mutex_lock(&p->mu);
        pthread_cond_broadcast(&p->cv);
        pthread_mutex_unlock(&p->mu);
    }
    mx4_run_slice(p, 0);
    const int need = p->n_threads - 1;
    while (__atomic_load_n(&p->done_count, __ATOMIC_ACQUIRE) < need) {
        if (__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE) || __atomic_load_n(&p->workers_dead, __ATOMIC_ACQUIRE)) {
            return 0;
        }
#if defined(__x86_64__)
        _mm_pause();
#endif
    }
    return 1;
}

static void *mx4_watcher_fn(void *arg) {
    Vok_Mx4Pool *p = (Vok_Mx4Pool *)arg;
    int32_t last_seq = 0;
    int idle = 0;
    while (!__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) {
        int32_t seq = __atomic_load_n(&p->bell[0], __ATOMIC_ACQUIRE);
        if (seq == last_seq) {
            if (++idle < 400000) {
#if defined(__x86_64__)
                _mm_pause();
#endif
            } else {
                usleep(100);
            }
            continue;
        }
        idle = 0;
        const int layer = p->bell[3];
        const int n_rows = p->bell[4];
        const int n_cold = p->bell[5];
        const int total_slots = p->bell[15];
        if (n_cold < 0) {
            __atomic_store_n(&p->failed, 2, __ATOMIC_RELEASE);
            break;
        }
        if (n_cold > 0) {
            const int has_layer = (layer >= 0 && layer < p->n_layers) && (p->mode == 1
                ? (p->nv_layers[layer].up_codes && p->nv_layers[layer].dn_codes)
                : (p->layers[layer].up_codes && p->layers[layer].dn_codes));
            if (!has_layer || n_rows <= 0 || n_rows > p->max_rows || n_cold > p->max_units
                || total_slots <= 0 || total_slots > p->max_slots) {
                __atomic_store_n(&p->failed, 2, __ATOMIC_RELEASE);
                break;
            }
            const int64_t need_x = (int64_t)n_rows * p->e_dim;
            if (need_x > p->x_pack_cap) {
                float *nx = (float *)realloc(p->x_pack, (size_t)need_x * sizeof(float));
                if (!nx) {
                    __atomic_store_n(&p->failed, 2, __ATOMIC_RELEASE);
                    break;
                }
                p->x_pack = nx;
                p->x_pack_cap = need_x;
            }
            const float *x_in = (const float *)(p->bell + p->bell[8]);
            const int32_t *cold_tok = (const int32_t *)(p->bell + p->bell[12]);
            uint32_t used_mask = 0;
            for (int s = 0; s < total_slots; s++) {
                const int tok = cold_tok[s];
                if (tok >= 0 && tok < n_rows && tok < 32) used_mask |= (1u << tok);
            }
            for (int r = 0; r < n_rows; r++) {
                if (r < 32 && !(used_mask & (1u << r))) continue;
                mx4_pack_x_row(x_in + (int64_t)r * p->e_dim, p->x_pack + (int64_t)r * p->e_dim, p->e_dim);
            }
            p->cur_layer = layer;
            p->cur_nrows = n_rows;
            p->cur_ncold = n_cold;
            p->cur_total_slots = total_slots;
            if (p->worker_mid && n_cold >= p->n_threads && p->ffn <= 4096) {
                __atomic_store_n(&p->next_job, 0, __ATOMIC_RELAXED);
                if (!mx4_dispatch(p, 2, n_cold)) {
                    if (!__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) {
                        __atomic_store_n(&p->failed, 4, __ATOMIC_RELEASE);
                    }
                    break;
                }
            } else {
                const int64_t need_mid = (int64_t)total_slots * p->ffn;
                if (need_mid > p->mid_pack_cap) {
                    float *nm = (float *)realloc(p->mid_pack, (size_t)need_mid * sizeof(float));
                    if (!nm) {
                        __atomic_store_n(&p->failed, 2, __ATOMIC_RELEASE);
                        break;
                    }
                    p->mid_pack = nm;
                    p->mid_pack_cap = need_mid;
                }
                if (!mx4_dispatch(p, 0, n_cold * (int)(p->ffn / 16))
                    || !mx4_dispatch(p, 1, n_cold * (int)(p->e_dim / 16))) {
                    if (!__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) {
                        __atomic_store_n(&p->failed, 4, __ATOMIC_RELEASE);
                    }
                    break;
                }
            }
        }
        if (__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE)) break;
        last_seq = seq;
        __atomic_store_n(&p->bell[1], seq, __ATOMIC_RELEASE);
    }
    if (!__atomic_load_n(&p->stop, __ATOMIC_ACQUIRE) && !__atomic_load_n(&p->failed, __ATOMIC_ACQUIRE)) {
        __atomic_store_n(&p->failed, 3, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&p->watcher_alive, 0, __ATOMIC_RELEASE);
    /* A GPU step may still wait for an answer that no one will make: wake it so the card does not spin forever;
     * the host checks vok_math_mx4_moe_status and turns any stopped or failed helper into an error. */
    __atomic_store_n(&p->bell[1], INT32_MAX, __ATOMIC_RELEASE);
    return NULL;
}

int64_t vok_math_mx4_moe_start(
    int32_t *status, Vok_Context *ctx, int64_t bell_addr, int64_t layers_addr,
    int64_t n_layers, int64_t e_dim, int64_t ffn, double clamp, int64_t n_threads
) {
    (void)status; (void)ctx;
    if (!bell_addr || !layers_addr || n_layers <= 0 || e_dim <= 0 || (e_dim % 64) != 0 || ffn <= 0 || (ffn % 64) != 0) return 0;
    Vok_Mx4Pool *p = (Vok_Mx4Pool *)calloc(1, sizeof(Vok_Mx4Pool));
    if (!p) return 0;
    p->owner_world = ctx ? (void *)ctx->world_services : NULL;
    p->bell = (volatile int32_t *)(uintptr_t)bell_addr;
    /* bell[7] carries the init mode before any GPU ring runs: 0 = MX4 + ReLU^2, 1 = NV4 + SwiGLU. */
    p->mode = (p->bell[7] == 1) ? 1 : 0;
    if (p->mode == 1) {
        p->nv_layers_owned = (Vok_Nv4Layer *)malloc((size_t)n_layers * sizeof(Vok_Nv4Layer));
        if (!p->nv_layers_owned) { free(p); return 0; }
        memcpy(p->nv_layers_owned, (const void *)(uintptr_t)layers_addr, (size_t)n_layers * sizeof(Vok_Nv4Layer));
        p->nv_layers = p->nv_layers_owned;
    } else {
        p->layers_owned = (Vok_Mx4Layer *)malloc((size_t)n_layers * sizeof(Vok_Mx4Layer));
        if (!p->layers_owned) { free(p); return 0; }
        memcpy(p->layers_owned, (const void *)(uintptr_t)layers_addr, (size_t)n_layers * sizeof(Vok_Mx4Layer));
        p->layers = p->layers_owned;
    }
    p->n_layers = n_layers; p->e_dim = e_dim; p->ffn = ffn; p->clamp = (float)clamp;
    p->max_rows = (p->bell[9] > p->bell[8]) ? ((int64_t)(p->bell[9] - p->bell[8]) / e_dim) : 0;
    p->max_units = (p->bell[10] > p->bell[9]) ? (int64_t)(p->bell[10] - p->bell[9]) : 0;
    p->max_slots = (p->bell[14] > p->bell[13]) ? ((int64_t)(p->bell[14] - p->bell[13]) / e_dim) : 0;
    p->n_threads = (int)(n_threads < 1 ? 1 : n_threads > 64 ? 64 : n_threads);
    if (ffn <= 4096) {
        p->worker_mid = (float *)malloc((size_t)p->n_threads * 8 * (size_t)ffn * sizeof(float));
    }
#if defined(__x86_64__)
    const int isa_req = p->bell[6]; /* 0 = auto, 1 = portable, 2 = AVX2 (if supported), 3 = AVX-512 (if supported) */
    const int cpu_512 = vok_cpu_has(VOK_CPU_AVX512F) ? 1 : 0;
    const int cpu_2 = (vok_cpu_has(VOK_CPU_AVX2) && vok_cpu_has(VOK_CPU_FMA)) ? 1 : 0;
    p->has_avx512 = (isa_req == 0 || isa_req == 3) ? cpu_512 : 0;
    p->has_avx2 = (isa_req == 1) ? 0 : cpu_2;
#endif
    p->ue8m0[0] = 5.877471754e-39f; /* 2^-127 */
    for (int i = 1; i < 255; i++) {
        uint32_t bits = (uint32_t)i << 23;
        memcpy(&p->ue8m0[i], &bits, 4);
    }
    p->ue8m0[255] = 0.0f;
    for (int i = 0; i < 256; i++) {
        p->ue8m0_half[i] = 0.5f * p->ue8m0[i];
        uint32_t mag = (uint32_t)(i & 127);
        float v = 0.0f;
        if (mag == 127u) { v = 0.0f; }
        else if (mag < 8u) { v = (float)mag * 0.001953125f; }
        else { uint32_t bits = (mag << 20) + (120u << 23); memcpy(&v, &bits, 4); }
        if (i & 128) v = -v;
        p->e4m3[i] = v;
        p->e4m3_half[i] = 0.5f * v;
    }
    pthread_mutex_init(&p->mu, NULL);
    pthread_cond_init(&p->cv, NULL);
    if (p->n_threads > 1) {
        p->workers = (pthread_t *)calloc((size_t)(p->n_threads - 1), sizeof(pthread_t));
        if (!p->workers) { mx4_pool_destroy(p); return 0; }
        for (int t = 1; t < p->n_threads; t++) {
            Vok_Mx4Arg *a = (Vok_Mx4Arg *)malloc(sizeof(Vok_Mx4Arg));
            if (!a) { mx4_pool_destroy(p); return 0; }
            a->p = p; a->tid = t;
            if (pthread_create(&p->workers[t - 1], NULL, mx4_worker_fn, a) != 0) {
                free(a);
                mx4_pool_destroy(p);
                return 0;
            }
            p->workers_started = t;
        }
    }
    __atomic_store_n(&p->watcher_alive, 1, __ATOMIC_RELEASE);
    if (pthread_create(&p->watcher, NULL, mx4_watcher_fn, p) != 0) {
        __atomic_store_n(&p->watcher_alive, 0, __ATOMIC_RELEASE);
        mx4_pool_destroy(p);
        return 0;
    }
    p->watcher_started = 1;
    p->id = __atomic_add_fetch(&vok_mx4_next_id, 1, __ATOMIC_RELAXED);
    pthread_mutex_lock(&vok_mx4_active_mu);
    p->next_active = vok_mx4_active_head;
    vok_mx4_active_head = p;
    pthread_mutex_unlock(&vok_mx4_active_mu);
    pthread_once(&vok_mx4_atexit_once, mx4_register_atexit);
    vok_services_on_destroy(vok_math_mx4_moe_stop_world);
    return (int64_t)p->id;
}

int64_t vok_math_mx4_moe_status(int32_t *status, Vok_Context *ctx, int64_t handle) {
    (void)status; (void)ctx;
    if (handle <= 0) return 1;
    const uint64_t target = (uint64_t)handle;
    int64_t state = 1; /* stopped / unknown */
    pthread_mutex_lock(&vok_mx4_active_mu);
    Vok_Mx4Pool *cur = vok_mx4_active_head;
    while (cur) {
        if (cur->id == target) {
            const int failed = __atomic_load_n(&cur->failed, __ATOMIC_ACQUIRE);
            const int stop = __atomic_load_n(&cur->stop, __ATOMIC_ACQUIRE);
            const int alive = __atomic_load_n(&cur->watcher_alive, __ATOMIC_ACQUIRE);
            const int dead_w = __atomic_load_n(&cur->workers_dead, __ATOMIC_ACQUIRE);
            const int32_t ack = __atomic_load_n(&cur->bell[1], __ATOMIC_ACQUIRE);
            if (failed != 0) state = failed;
            else if (stop != 0) state = 1;
            else if (!alive) state = 3;
            else if (dead_w != 0) state = 4;
            else if (ack == INT32_MAX) state = 1;
            else state = 0;
            break;
        }
        cur = cur->next_active;
    }
    pthread_mutex_unlock(&vok_mx4_active_mu);
    return state;
}

void vok_math_mx4_moe_stop(int32_t *status, Vok_Context *ctx, int64_t handle) {
    (void)status; (void)ctx;
    if (handle <= 0) return;
    const uint64_t target = (uint64_t)handle;
    Vok_Mx4Pool *found = NULL;
    pthread_mutex_lock(&vok_mx4_active_mu);
    Vok_Mx4Pool **pp = &vok_mx4_active_head;
    while (*pp) {
        if ((*pp)->id == target) { found = *pp; *pp = found->next_active; break; }
        pp = &(*pp)->next_active;
    }
    pthread_mutex_unlock(&vok_mx4_active_mu);
    if (found) mx4_pool_destroy(found);
}
#else
void vok_math_mx4_moe_stop_world(struct Vok_WorldServices *world) { (void)world; }
void vok_math_mx4_moe_stop_all(void) {}
int64_t vok_math_mx4_moe_start(
    int32_t *status, Vok_Context *ctx, int64_t bell_addr, int64_t layers_addr,
    int64_t n_layers, int64_t e_dim, int64_t ffn, double clamp, int64_t n_threads
) {
    (void)status; (void)ctx; (void)bell_addr; (void)layers_addr;
    (void)n_layers; (void)e_dim; (void)ffn; (void)clamp; (void)n_threads;
    return 0;
}
int64_t vok_math_mx4_moe_status(int32_t *status, Vok_Context *ctx, int64_t handle) {
    (void)status; (void)ctx; (void)handle;
    return 1;
}
void vok_math_mx4_moe_stop(int32_t *status, Vok_Context *ctx, int64_t handle) {
    (void)status; (void)ctx; (void)handle;
}
#endif
