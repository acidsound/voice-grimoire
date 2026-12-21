// Korean TTS v2.4 + BigVGAN-lite GTA — Pure C++17 Inference Core (Native + WASM SIMD128)
// Zero external dependencies, zero WASI imports, single-threaded SIMD128.
// Implements:
//   - v2.4 gated residuals on post-tanh FiLM and embedding, independent pitch control
//   - Voiced-run ma3 F0 smoothing
//   - Runtime sinusoidal Positional Encoding (4096 x 256)
//   - Stateful BigVGAN-lite GTA ring-buffer vocoder (342.14 KB state, C=4 first chunk)
//   - Short acoustic tail, guarded half-cosine release, then silent PCM padding

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __wasm_simd128__
#include <wasm_simd128.h>
#endif

#ifndef __wasm__
#include <stdlib.h>
#include <string.h>
#endif

#include "weights_layout.h"

#ifdef __wasm__
#define KTTS_EXPORT __attribute__((visibility("default")))
#else
#define KTTS_EXPORT
#endif

// ---------------------------------------------------------------------------
// Minimal zero-dependency memory & memcpy/memset for bare-metal wasm32
// ---------------------------------------------------------------------------
#ifdef __wasm__
extern "C" {
extern unsigned char __heap_base;
}
static uint8_t* g_heap_ptr = nullptr;
static uint8_t* g_heap_end = nullptr;

static void ensure_heap_init() {
    if (!g_heap_ptr) {
        uintptr_t base = (reinterpret_cast<uintptr_t>(&__heap_base) + 15u) & ~uintptr_t(15u);
        g_heap_ptr = reinterpret_cast<uint8_t*>(base);
        g_heap_end = reinterpret_cast<uint8_t*>(__builtin_wasm_memory_size(0) * 65536u);
    }
}

static void* k_alloc_perm(size_t bytes) {
    ensure_heap_init();
    bytes = (bytes + 15u) & ~size_t(15u);
    if (g_heap_ptr + bytes > g_heap_end) {
        size_t need = static_cast<size_t>((g_heap_ptr + bytes) - g_heap_end);
        size_t pages = (need + 65535u) / 65536u;
        if (__builtin_wasm_memory_grow(0, pages) == size_t(-1)) return nullptr;
        g_heap_end = reinterpret_cast<uint8_t*>(__builtin_wasm_memory_size(0) * 65536u);
    }
    void* p = g_heap_ptr;
    g_heap_ptr += bytes;
    return p;
}

static void k_memset(void* dst, int v, size_t n) {
    uint8_t* d = static_cast<uint8_t*>(dst);
    for (size_t i = 0; i < n; ++i) d[i] = static_cast<uint8_t>(v);
}

static void k_memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = static_cast<uint8_t*>(dst);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    for (size_t i = 0; i < n; ++i) d[i] = s[i];
}
#else
static void* k_alloc_perm(size_t bytes) {
    bytes = (bytes + 15u) & ~size_t(15u);
#if defined(_WIN32)
    return _aligned_malloc(bytes, 16);
#else
    void* p = nullptr;
    if (posix_memalign(&p, 16, bytes) != 0) return nullptr;
    return p;
#endif
}
static inline void k_memset(void* dst, int v, size_t n) { memset(dst, v, n); }
static inline void k_memcpy(void* dst, const void* src, size_t n) { memcpy(dst, src, n); }
#endif

// Reusable scratch arena for per-utterance inference (zero fragmentation!)
struct ScratchArena {
    uint8_t* base = nullptr;
    size_t cap = 0;
    size_t used = 0;

    void init(size_t bytes) {
        if (base) return;
        base = static_cast<uint8_t*>(k_alloc_perm(bytes));
        cap = bytes;
        used = 0;
    }
    size_t mark() const { return used; }
    void restore(size_t m) { used = m; }
    void reset() { used = 0; }

    template <typename T>
    T* alloc(size_t count) {
        size_t bytes = (count * sizeof(T) + 15u) & ~size_t(15u);
        if (used + bytes > cap) return nullptr;
        T* p = reinterpret_cast<T*>(base + used);
        used += bytes;
        return p;
    }
};

// ---------------------------------------------------------------------------
// Constants & math helpers
// ---------------------------------------------------------------------------
static constexpr float PI_F = 3.14159265358979323846f;
static constexpr float INV_SQRT2 = 0.70710678118654752440f;
static constexpr int HOP = 256;
static constexpr int SR = 24000;
static constexpr int D_MODEL = 256;
static constexpr int N_MELS = 80;
static constexpr int PE_MAX = 4096;
static constexpr int PITCH_WIDTH = 48;
static constexpr int PITCH_BINS = 72;
static constexpr float BASE_HZ = 45.0f;
static constexpr float STEPS_PER_OCTAVE = 18.0f;
static constexpr int MAX_MEL_FRAMES = 4096;
// Match aligned.npz's bimodal training alignments:
// - Long final 'yo' (>=20) or 'a' (>=16 with short predicted sil <=4) absorb release inside the vowel
//   (training sil median 2-3 frames): use tail=5 + monotonic trailing uv.
// - Short final 'yo' (<20): use tail=12 + monotonic trailing uv.
// - All other endings (eo, ae, i, e, ya, short/exclamatory a, codas, commas) were trained with
//   sil = 16-22 frames where the decoder emits the final syllable into <sil>: use tail=[16, 20].
static constexpr int LONG_VOWEL_TAIL = 5;
static constexpr int SHORT_YO_TAIL = 12;
static constexpr int FULL_TAIL_MIN = 16;
static constexpr int FULL_TAIL_MAX = 20;
static constexpr int COMMA_ID = 1;
static constexpr int COMMA_TAIL_MAX = 8;
static constexpr int QUESTION_ID = 5;
static constexpr int A_ID = 25;   // g2p.PHONEME_TO_ID["a"]
static constexpr int YO_ID = 37;  // g2p.PHONEME_TO_ID["yo"]
static constexpr int QUESTION_YO_MAX = 28;

// Calibrated per-voice streaming fixed gains for v2.3+ma3 (target RMS 0.07)
static float g_stream_gains[4] = {0.595046f, 0.552125f, 0.619087f, 1.057536f};

static inline float clampf(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline int clampi(int x, int lo, int hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float gelu_exact(float x) {
    return 0.5f * x * (1.0f + erff(x * INV_SQRT2));
}

static inline float silu_f(float x) {
    return x / (1.0f + expf(-x));
}

static inline float sigmoid_f(float x) {
    return 1.0f / (1.0f + expf(-x));
}

// Fast accurate 4-wide sin(x) for BigVGAN Snake activation (max err < 2e-7)
#ifdef __wasm_simd128__
static inline v128_t sin_f32x4(v128_t x) {
    const v128_t inv_pio2 = wasm_f32x4_splat(0.63661977236758134308f);
    const v128_t pio2_hi = wasm_f32x4_splat(1.5707962512969970703125f);
    const v128_t pio2_lo = wasm_f32x4_splat(7.54978941586159635335e-8f);

    v128_t kf = wasm_f32x4_nearest(wasm_f32x4_mul(x, inv_pio2));
    v128_t k = wasm_i32x4_trunc_sat_f32x4(kf);
    v128_t r = wasm_f32x4_sub(wasm_f32x4_sub(x, wasm_f32x4_mul(kf, pio2_hi)),
                              wasm_f32x4_mul(kf, pio2_lo));
    v128_t r2 = wasm_f32x4_mul(r, r);

    // sin(r) ~ r + r^3*(s1 + r^2*(s2 + r^2*s3))
    v128_t s = wasm_f32x4_add(wasm_f32x4_splat(8.3321608736e-3f),
                              wasm_f32x4_mul(r2, wasm_f32x4_splat(-1.9515295891e-4f)));
    s = wasm_f32x4_add(wasm_f32x4_splat(-1.6666654611e-1f), wasm_f32x4_mul(r2, s));
    v128_t sin_r = wasm_f32x4_add(r, wasm_f32x4_mul(wasm_f32x4_mul(r, r2), s));

    // cos(r) ~ 1 - 0.5*r^2 + r^4*(c1 + r^2*(c2 + r^2*c3))
    v128_t c = wasm_f32x4_add(wasm_f32x4_splat(-1.388731625493765e-3f),
                              wasm_f32x4_mul(r2, wasm_f32x4_splat(2.443315711809948e-5f)));
    c = wasm_f32x4_add(wasm_f32x4_splat(4.166664568298827e-2f), wasm_f32x4_mul(r2, c));
    v128_t r4 = wasm_f32x4_mul(r2, r2);
    v128_t cos_r = wasm_f32x4_add(
        wasm_f32x4_sub(wasm_f32x4_splat(1.0f), wasm_f32x4_mul(wasm_f32x4_splat(0.5f), r2)),
        wasm_f32x4_mul(r4, c));

    // If (k & 1) use cos_r else sin_r
    v128_t odd = wasm_i32x4_ne(wasm_v128_and(k, wasm_i32x4_splat(1)), wasm_i32x4_splat(0));
    v128_t res = wasm_v128_bitselect(cos_r, sin_r, odd);
    // Flip sign if (k & 2) != 0
    v128_t neg = wasm_i32x4_shl(wasm_v128_and(k, wasm_i32x4_splat(2)), 30);
    return wasm_v128_xor(res, neg);
}
#endif

// ---------------------------------------------------------------------------
// SIMD128 / Scalar dot-product kernels (row-major [Cout, K, Cin_pad])
// ---------------------------------------------------------------------------
static inline float dot_f32(const float* a, const float* b, int n) {
#ifdef __wasm_simd128__
    v128_t acc0 = wasm_f32x4_splat(0.0f);
    v128_t acc1 = wasm_f32x4_splat(0.0f);
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        acc0 = wasm_f32x4_add(acc0, wasm_f32x4_mul(wasm_v128_load(a + i), wasm_v128_load(b + i)));
        acc1 = wasm_f32x4_add(acc1, wasm_f32x4_mul(wasm_v128_load(a + i + 4), wasm_v128_load(b + i + 4)));
    }
    acc0 = wasm_f32x4_add(acc0, acc1);
    for (; i + 4 <= n; i += 4) {
        acc0 = wasm_f32x4_add(acc0, wasm_f32x4_mul(wasm_v128_load(a + i), wasm_v128_load(b + i)));
    }
    float sum = wasm_f32x4_extract_lane(acc0, 0) + wasm_f32x4_extract_lane(acc0, 1) +
                wasm_f32x4_extract_lane(acc0, 2) + wasm_f32x4_extract_lane(acc0, 3);
    for (; i < n; ++i) sum += a[i] * b[i];
    return sum;
#else
    float sum = 0.0f;
    for (int i = 0; i < n; ++i) sum += a[i] * b[i];
    return sum;
#endif
}

// 4-output-channel x 2-frame register-blocked SIMD128 Conv1d kernel
// W is packed as [Cout, K, Cin_pad], where Cin_pad is a multiple of 4.
// Outer loop over oc keeps W[oc..oc+3, 0..K-1, 0..Cin_pad-1] hot in L1 cache across all frames!
static void conv1d_frame_block(
    const float* __restrict x_base,    // [T_in, Cin_pad]
    int t_in_len,
    int cin_pad,
    const float* __restrict w_packed,  // [Cout, K, Cin_pad]
    const float* __restrict bias,      // [Cout] or nullptr
    int cout,
    int cout_pad,
    int k_size,
    int dilation,
    float* __restrict out,             // [T_out, Cout_pad]
    int t_out_len
) {
    (void)t_in_len;
    const int w_stride_oc = k_size * cin_pad;
#ifdef __wasm_simd128__
    int oc = 0;
    for (; oc + 4 <= cout; oc += 4) {
        const float* w0 = w_packed + static_cast<size_t>(oc + 0) * w_stride_oc;
        const float* w1 = w_packed + static_cast<size_t>(oc + 1) * w_stride_oc;
        const float* w2 = w_packed + static_cast<size_t>(oc + 2) * w_stride_oc;
        const float* w3 = w_packed + static_cast<size_t>(oc + 3) * w_stride_oc;
        const v128_t bv = bias ? wasm_v128_load(bias + oc) : wasm_f32x4_splat(0.0f);

        int t = 0;
        for (; t + 2 <= t_out_len; t += 2) {
            v128_t a0 = wasm_f32x4_splat(0.0f);
            v128_t a1 = wasm_f32x4_splat(0.0f);
            v128_t a2 = wasm_f32x4_splat(0.0f);
            v128_t a3 = wasm_f32x4_splat(0.0f);
            v128_t b0 = wasm_f32x4_splat(0.0f);
            v128_t b1 = wasm_f32x4_splat(0.0f);
            v128_t b2 = wasm_f32x4_splat(0.0f);
            v128_t b3 = wasm_f32x4_splat(0.0f);
            for (int k = 0; k < k_size; ++k) {
                const float* xa = x_base + static_cast<size_t>(t + k * dilation) * cin_pad;
                const float* xb = xa + cin_pad;
                const float* wk0 = w0 + k * cin_pad;
                const float* wk1 = w1 + k * cin_pad;
                const float* wk2 = w2 + k * cin_pad;
                const float* wk3 = w3 + k * cin_pad;
                for (int ic = 0; ic < cin_pad; ic += 4) {
                    v128_t xva = wasm_v128_load(xa + ic);
                    v128_t xvb = wasm_v128_load(xb + ic);
                    v128_t wv0 = wasm_v128_load(wk0 + ic);
                    v128_t wv1 = wasm_v128_load(wk1 + ic);
                    v128_t wv2 = wasm_v128_load(wk2 + ic);
                    v128_t wv3 = wasm_v128_load(wk3 + ic);
                    a0 = wasm_f32x4_add(a0, wasm_f32x4_mul(xva, wv0));
                    b0 = wasm_f32x4_add(b0, wasm_f32x4_mul(xvb, wv0));
                    a1 = wasm_f32x4_add(a1, wasm_f32x4_mul(xva, wv1));
                    b1 = wasm_f32x4_add(b1, wasm_f32x4_mul(xvb, wv1));
                    a2 = wasm_f32x4_add(a2, wasm_f32x4_mul(xva, wv2));
                    b2 = wasm_f32x4_add(b2, wasm_f32x4_mul(xvb, wv2));
                    a3 = wasm_f32x4_add(a3, wasm_f32x4_mul(xva, wv3));
                    b3 = wasm_f32x4_add(b3, wasm_f32x4_mul(xvb, wv3));
                }
            }
            v128_t ta0 = wasm_f32x4_add(wasm_i32x4_shuffle(a0, a1, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(a0, a1, 1, 3, 5, 7));
            v128_t ta1 = wasm_f32x4_add(wasm_i32x4_shuffle(a2, a3, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(a2, a3, 1, 3, 5, 7));
            v128_t sum_a = wasm_f32x4_add(wasm_f32x4_add(wasm_i32x4_shuffle(ta0, ta1, 0, 2, 4, 6),
                                                         wasm_i32x4_shuffle(ta0, ta1, 1, 3, 5, 7)), bv);
            wasm_v128_store(out + static_cast<size_t>(t) * cout_pad + oc, sum_a);

            v128_t tb0 = wasm_f32x4_add(wasm_i32x4_shuffle(b0, b1, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(b0, b1, 1, 3, 5, 7));
            v128_t tb1 = wasm_f32x4_add(wasm_i32x4_shuffle(b2, b3, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(b2, b3, 1, 3, 5, 7));
            v128_t sum_b = wasm_f32x4_add(wasm_f32x4_add(wasm_i32x4_shuffle(tb0, tb1, 0, 2, 4, 6),
                                                         wasm_i32x4_shuffle(tb0, tb1, 1, 3, 5, 7)), bv);
            wasm_v128_store(out + static_cast<size_t>(t + 1) * cout_pad + oc, sum_b);
        }
        for (; t < t_out_len; ++t) {
            v128_t a0 = wasm_f32x4_splat(0.0f);
            v128_t a1 = wasm_f32x4_splat(0.0f);
            v128_t a2 = wasm_f32x4_splat(0.0f);
            v128_t a3 = wasm_f32x4_splat(0.0f);
            for (int k = 0; k < k_size; ++k) {
                const float* xa = x_base + static_cast<size_t>(t + k * dilation) * cin_pad;
                const float* wk0 = w0 + k * cin_pad;
                const float* wk1 = w1 + k * cin_pad;
                const float* wk2 = w2 + k * cin_pad;
                const float* wk3 = w3 + k * cin_pad;
                for (int ic = 0; ic < cin_pad; ic += 4) {
                    v128_t xv = wasm_v128_load(xa + ic);
                    a0 = wasm_f32x4_add(a0, wasm_f32x4_mul(xv, wasm_v128_load(wk0 + ic)));
                    a1 = wasm_f32x4_add(a1, wasm_f32x4_mul(xv, wasm_v128_load(wk1 + ic)));
                    a2 = wasm_f32x4_add(a2, wasm_f32x4_mul(xv, wasm_v128_load(wk2 + ic)));
                    a3 = wasm_f32x4_add(a3, wasm_f32x4_mul(xv, wasm_v128_load(wk3 + ic)));
                }
            }
            v128_t ta0 = wasm_f32x4_add(wasm_i32x4_shuffle(a0, a1, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(a0, a1, 1, 3, 5, 7));
            v128_t ta1 = wasm_f32x4_add(wasm_i32x4_shuffle(a2, a3, 0, 2, 4, 6),
                                        wasm_i32x4_shuffle(a2, a3, 1, 3, 5, 7));
            v128_t sum_a = wasm_f32x4_add(wasm_f32x4_add(wasm_i32x4_shuffle(ta0, ta1, 0, 2, 4, 6),
                                                         wasm_i32x4_shuffle(ta0, ta1, 1, 3, 5, 7)), bv);
            wasm_v128_store(out + static_cast<size_t>(t) * cout_pad + oc, sum_a);
        }
    }
    for (; oc < cout; ++oc) {
        const float* w0 = w_packed + static_cast<size_t>(oc) * w_stride_oc;
        const float bval = bias ? bias[oc] : 0.0f;
        for (int t = 0; t < t_out_len; ++t) {
            v128_t a0 = wasm_f32x4_splat(0.0f);
            for (int k = 0; k < k_size; ++k) {
                const float* xa = x_base + static_cast<size_t>(t + k * dilation) * cin_pad;
                const float* wk0 = w0 + k * cin_pad;
                for (int ic = 0; ic < cin_pad; ic += 4) {
                    a0 = wasm_f32x4_add(a0, wasm_f32x4_mul(wasm_v128_load(xa + ic), wasm_v128_load(wk0 + ic)));
                }
            }
            float s = wasm_f32x4_extract_lane(a0, 0) + wasm_f32x4_extract_lane(a0, 1) +
                      wasm_f32x4_extract_lane(a0, 2) + wasm_f32x4_extract_lane(a0, 3) + bval;
            out[static_cast<size_t>(t) * cout_pad + oc] = s;
        }
    }
    if (cout_pad > cout) {
        for (int t = 0; t < t_out_len; ++t) {
            float* y = out + static_cast<size_t>(t) * cout_pad;
            for (int oc2 = cout; oc2 < cout_pad; ++oc2) y[oc2] = 0.0f;
        }
    }
#else
    for (int oc = 0; oc < cout; ++oc) {
        const float* w0 = w_packed + static_cast<size_t>(oc) * w_stride_oc;
        const float bval = bias ? bias[oc] : 0.0f;
        for (int t = 0; t < t_out_len; ++t) {
            float s = bval;
            for (int k = 0; k < k_size; ++k) {
                const float* xk = x_base + static_cast<size_t>(t + k * dilation) * cin_pad;
                const float* wk0 = w0 + k * cin_pad;
                for (int ic = 0; ic < cin_pad; ++ic) {
                    s += xk[ic] * wk0[ic];
                }
            }
            out[static_cast<size_t>(t) * cout_pad + oc] = s;
        }
    }
    if (cout_pad > cout) {
        for (int t = 0; t < t_out_len; ++t) {
            float* y = out + static_cast<size_t>(t) * cout_pad;
            for (int oc2 = cout; oc2 < cout_pad; ++oc2) y[oc2] = 0.0f;
        }
    }
#endif
}

// Same-length Conv1d (zero-padded on both sides by pad = dilation*(K-1)/2)
static void conv1d_same(
    const float* x, int T, int cin, int cin_pad,
    const float* w_packed, const float* bias,
    int cout, int cout_pad, int k_size, int dilation,
    float* out, ScratchArena& scratch
) {
    const int pad = dilation * (k_size - 1) / 2;
    const size_t mark = scratch.mark();
    const int t_pad = T + 2 * pad;
    float* buf = scratch.alloc<float>(static_cast<size_t>(t_pad) * cin_pad);
    k_memset(buf, 0, static_cast<size_t>(pad) * cin_pad * sizeof(float));
    if (cin == cin_pad) {
        k_memcpy(buf + static_cast<size_t>(pad) * cin_pad, x, static_cast<size_t>(T) * cin * sizeof(float));
    } else {
        for (int t = 0; t < T; ++t) {
            float* dst = buf + static_cast<size_t>(pad + t) * cin_pad;
            k_memcpy(dst, x + static_cast<size_t>(t) * cin, static_cast<size_t>(cin) * sizeof(float));
            for (int c = cin; c < cin_pad; ++c) dst[c] = 0.0f;
        }
    }
    k_memset(buf + static_cast<size_t>(pad + T) * cin_pad, 0, static_cast<size_t>(pad) * cin_pad * sizeof(float));
    conv1d_frame_block(buf, t_pad, cin_pad, w_packed, bias, cout, cout_pad, k_size, dilation, out, T);
    scratch.restore(mark);
}

static void linear_layer(
    const float* x, int T, int cin,
    const float* w, const float* bias,
    int cout, float* out
) {
    for (int t = 0; t < T; ++t) {
        const float* xt = x + static_cast<size_t>(t) * cin;
        float* yt = out + static_cast<size_t>(t) * cout;
        for (int oc = 0; oc < cout; ++oc) {
            float s = dot_f32(xt, w + static_cast<size_t>(oc) * cin, cin);
            if (bias) s += bias[oc];
            yt[oc] = s;
        }
    }
}

static void layer_norm_inplace(float* x, int T, int d, const float* gamma, const float* beta) {
    for (int t = 0; t < T; ++t) {
        float* xt = x + static_cast<size_t>(t) * d;
        float mean = 0.0f;
        for (int c = 0; c < d; ++c) mean += xt[c];
        mean /= static_cast<float>(d);
        float var = 0.0f;
        for (int c = 0; c < d; ++c) {
            float diff = xt[c] - mean;
            var += diff * diff;
        }
        var /= static_cast<float>(d);
        float inv_std = 1.0f / sqrtf(var + 1e-5f);
        if (gamma && beta) {
            for (int c = 0; c < d; ++c) xt[c] = (xt[c] - mean) * inv_std * gamma[c] + beta[c];
        } else {
            for (int c = 0; c < d; ++c) xt[c] = (xt[c] - mean) * inv_std;
        }
    }
}

// ---------------------------------------------------------------------------
// Weight unpacking helpers
// ---------------------------------------------------------------------------
static const uint8_t* g_bin = nullptr;

static inline const float* fp32_ptr(uint32_t tid) {
    return reinterpret_cast<const float*>(g_bin + KTTS_TENSORS[tid].data_offset);
}

// Dequantize (if int8) and pack [Cout, Cin, K] -> [Cout, K, Cin_pad]
static float* unpack_conv1d(uint32_t tid, int& out_cin_pad) {
    const TensorDesc& td = KTTS_TENSORS[tid];
    const int cout = td.d0, cin = td.d1, k = td.d2;
    const int cin_pad = (cin + 3) & ~3;
    out_cin_pad = cin_pad;
    float* dst = static_cast<float*>(k_alloc_perm(static_cast<size_t>(cout) * k * cin_pad * sizeof(float)));
    k_memset(dst, 0, static_cast<size_t>(cout) * k * cin_pad * sizeof(float));
    if (td.is_int8) {
        const int8_t* q = reinterpret_cast<const int8_t*>(g_bin + td.data_offset);
        const float* sc = reinterpret_cast<const float*>(g_bin + td.scale_offset);
        for (int oc = 0; oc < cout; ++oc) {
            const float s = sc[oc];
            for (int ic = 0; ic < cin; ++ic) {
                for (int ki = 0; ki < k; ++ki) {
                    size_t src_i = (static_cast<size_t>(oc) * cin + ic) * k + ki;
                    size_t dst_i = (static_cast<size_t>(oc) * k + ki) * cin_pad + ic;
                    dst[dst_i] = static_cast<float>(q[src_i]) * s;
                }
            }
        }
    } else {
        const float* w = reinterpret_cast<const float*>(g_bin + td.data_offset);
        for (int oc = 0; oc < cout; ++oc) {
            for (int ic = 0; ic < cin; ++ic) {
                for (int ki = 0; ki < k; ++ki) {
                    size_t src_i = (static_cast<size_t>(oc) * cin + ic) * k + ki;
                    size_t dst_i = (static_cast<size_t>(oc) * k + ki) * cin_pad + ic;
                    dst[dst_i] = w[src_i];
                }
            }
        }
    }
    return dst;
}

// Dequantize [Cout, Cin] -> [Cout, Cin] FP32
static float* unpack_linear(uint32_t tid) {
    const TensorDesc& td = KTTS_TENSORS[tid];
    const int cout = td.d0, cin = td.d1;
    float* dst = static_cast<float*>(k_alloc_perm(static_cast<size_t>(cout) * cin * sizeof(float)));
    if (td.is_int8) {
        const int8_t* q = reinterpret_cast<const int8_t*>(g_bin + td.data_offset);
        const float* sc = reinterpret_cast<const float*>(g_bin + td.scale_offset);
        for (int oc = 0; oc < cout; ++oc) {
            const float s = sc[oc];
            for (int ic = 0; ic < cin; ++ic) {
                dst[static_cast<size_t>(oc) * cin + ic] = static_cast<float>(q[static_cast<size_t>(oc) * cin + ic]) * s;
            }
        }
    } else {
        k_memcpy(dst, g_bin + td.data_offset, static_cast<size_t>(cout) * cin * sizeof(float));
    }
    return dst;
}

// Dequantize ConvTranspose1d [Cin, Cout, K] (axis-0 scale over Cin!) -> [K, Cout, Cin_pad]
static float* unpack_conv_transpose(uint32_t tid, int& out_cin_pad) {
    const TensorDesc& td = KTTS_TENSORS[tid];
    const int cin = td.d0, cout = td.d1, k = td.d2;
    const int cin_pad = (cin + 3) & ~3;
    out_cin_pad = cin_pad;
    float* dst = static_cast<float*>(k_alloc_perm(static_cast<size_t>(k) * cout * cin_pad * sizeof(float)));
    k_memset(dst, 0, static_cast<size_t>(k) * cout * cin_pad * sizeof(float));
    const int8_t* q = reinterpret_cast<const int8_t*>(g_bin + td.data_offset);
    const float* sc = reinterpret_cast<const float*>(g_bin + td.scale_offset);
    for (int ic = 0; ic < cin; ++ic) {
        const float s = sc[ic];
        for (int oc = 0; oc < cout; ++oc) {
            for (int ki = 0; ki < k; ++ki) {
                size_t src_i = (static_cast<size_t>(ic) * cout + oc) * k + ki;
                size_t dst_i = (static_cast<size_t>(ki) * cout + oc) * cin_pad + ic;
                dst[dst_i] = static_cast<float>(q[src_i]) * s;
            }
        }
    }
    return dst;
}

// Precompute Snake alpha & inv_alpha (padded to multiple of 4)
struct SnakeParams {
    int c;
    int c_pad;
    float* alpha;
    float* inv_alpha;
};

static SnakeParams unpack_snake(uint32_t tid) {
    const TensorDesc& td = KTTS_TENSORS[tid];
    const int c = td.d1;
    const int c_pad = (c + 3) & ~3;
    const float* la = fp32_ptr(tid);
    SnakeParams sp;
    sp.c = c;
    sp.c_pad = c_pad;
    sp.alpha = static_cast<float*>(k_alloc_perm(static_cast<size_t>(c_pad) * sizeof(float)));
    sp.inv_alpha = static_cast<float*>(k_alloc_perm(static_cast<size_t>(c_pad) * sizeof(float)));
    for (int i = 0; i < c; ++i) {
        float a = expf(clampf(la[i], -5.0f, 5.0f));
        sp.alpha[i] = a;
        sp.inv_alpha[i] = 1.0f / a;
    }
    for (int i = c; i < c_pad; ++i) {
        sp.alpha[i] = 1.0f;
        sp.inv_alpha[i] = 0.0f;
    }
    return sp;
}

static void apply_snake(const float* x, float* y, int T, const SnakeParams& sp) {
    const int c_pad = sp.c_pad;
#ifdef __wasm_simd128__
    for (int t = 0; t < T; ++t) {
        const float* xt = x + static_cast<size_t>(t) * c_pad;
        float* yt = y + static_cast<size_t>(t) * c_pad;
        for (int i = 0; i < c_pad; i += 4) {
            v128_t xv = wasm_v128_load(xt + i);
            v128_t av = wasm_v128_load(sp.alpha + i);
            v128_t iav = wasm_v128_load(sp.inv_alpha + i);
            v128_t sv = sin_f32x4(wasm_f32x4_mul(av, xv));
            v128_t outv = wasm_f32x4_add(xv, wasm_f32x4_mul(wasm_f32x4_mul(sv, sv), iav));
            wasm_v128_store(yt + i, outv);
        }
        for (int i = sp.c; i < c_pad; ++i) yt[i] = 0.0f;
    }
#else
    for (int t = 0; t < T; ++t) {
        const float* xt = x + static_cast<size_t>(t) * c_pad;
        float* yt = y + static_cast<size_t>(t) * c_pad;
        for (int i = 0; i < sp.c; ++i) {
            float s = sinf(sp.alpha[i] * xt[i]);
            yt[i] = xt[i] + (s * s) * sp.inv_alpha[i];
        }
        for (int i = sp.c; i < c_pad; ++i) yt[i] = 0.0f;
    }
#endif
}

// ---------------------------------------------------------------------------
// Unpacked Student v2.3 Model
// ---------------------------------------------------------------------------
struct ConvBlockW {
    float* conv_w;
    const float* conv_b;
    const float* norm_w;
    const float* norm_b;
    int dilation;
};

struct StudentV23Model {
    const float* voice_vectors;    // [4, 224]
    const float* means;            // [4]
    const float* stds;             // [4]
    const float* embedding;        // [53, 256]
    float* pe_cache;               // [4096, 256] runtime generated
    ConvBlockW encoder[4];
    float* dur_trunk_w;            // [256, 256]
    const float* dur_trunk_b;
    const float* dur_norm_w;
    const float* dur_norm_b;
    const float* dur_head_w;       // [1, 256]
    const float* dur_head_b;       // [1]
    const float* voice_enc_w;      // [64, 224]
    const float* voice_enc_b;      // [64]
    const float* spk_emb;          // [4, 256]
    const float* film_w[4];        // [512, 64]
    const float* film_b[4];        // [512]
    ConvBlockW decoder[4];
    float* mel_head_w;             // [80, 256]
    const float* mel_head_b;       // [80]
    float* post_w[5];              // BN-folded unmerged 5-layer Conv1d
    const float* post_b[5];
    int post_cin[5];
    int post_cout[5];
    int post_cin_pad[5];
    // PitchHead (FP32)
    const float* ph_text_w;        // [48, 256]
    const float* ph_text_b;        // [48]
    const float* ph_ctx_w;         // [48, 24]
    const float* ph_ctx_b;         // [48]
    ConvBlockW ph_blocks[4];       // d = 1, 3, 9, 27
    const float* ph_norm_w;        // [48]
    const float* ph_norm_b;        // [48]
    const float* ph_read_w;        // [2, 48]
    const float* ph_read_b;        // [2]
    // PitchCondition (FP32)
    const float* cond_emb;         // [72, 80]
    const float* cond_hidden_w;    // [256, 9]
};

// ---------------------------------------------------------------------------
// Unpacked BigVGAN-lite GTA Model + Stateful Ring Buffer Vocoder
// ---------------------------------------------------------------------------
struct VocConvW {
    float* w;
    const float* b;
    int cin, cout, cin_pad, cout_pad, k, dilation;
};

struct VocTransW {
    float* w; // [K, Cout, Cin_pad]
    const float* b;
    int cin, cout, cin_pad, cout_pad, stride, k, pad;
};

struct VocResPathW {
    SnakeParams s1;
    VocConvW c1;
    SnakeParams s2;
    VocConvW c2;
};

struct VocBranchW {
    VocResPathW paths[3]; // dilations 1, 3, 5
};

struct VocStageW {
    SnakeParams up_snake;
    VocTransW up_conv;
    VocBranchW branches[3]; // kernels 3, 7, 11
};

struct VocoderModel {
    VocConvW pre;
    VocStageW stages[4];
    SnakeParams head_snake;
    VocConvW head_conv;
};

// Ring buffer state matching stream_vocoder_ring.py 1-to-1 (time-major [cap, c_pad])
struct RingBuf {
    float* data = nullptr;
    int c_pad = 0;
    int cap = 0;
    int pos = 0;
    int used = 0;
    int init_zeros = 0;

    void alloc(int channels_pad, int capacity, int zeros = 0) {
        c_pad = channels_pad;
        cap = capacity;
        init_zeros = zeros;
        if (cap > 0) {
            data = static_cast<float*>(k_alloc_perm(static_cast<size_t>(cap) * c_pad * sizeof(float)));
        }
        reset();
    }

    void reset() {
        pos = 0;
        used = init_zeros;
        if (data && cap > 0) {
            k_memset(data, 0, static_cast<size_t>(cap) * c_pad * sizeof(float));
        }
    }

    // Copy [old(used), x(n_in)] into dst and return total frames = used + n_in
    int prefix_into(const float* x, int n_in, float* dst) const {
        if (used > 0) {
            int end = pos + used;
            if (end <= cap) {
                k_memcpy(dst, data + static_cast<size_t>(pos) * c_pad,
                         static_cast<size_t>(used) * c_pad * sizeof(float));
            } else {
                int first = cap - pos;
                k_memcpy(dst, data + static_cast<size_t>(pos) * c_pad,
                         static_cast<size_t>(first) * c_pad * sizeof(float));
                k_memcpy(dst + static_cast<size_t>(first) * c_pad, data,
                         static_cast<size_t>(used - first) * c_pad * sizeof(float));
            }
        }
        if (n_in > 0) {
            k_memcpy(dst + static_cast<size_t>(used) * c_pad, x,
                     static_cast<size_t>(n_in) * c_pad * sizeof(float));
        }
        return used + n_in;
    }

    void advance(const float* x, int n_in, int count) {
        int new_used = used + n_in - count;
        if (cap == 0) {
            used = 0;
            return;
        }
        pos = (pos + count) % cap;
        used = new_used;
        int k = new_used < n_in ? new_used : n_in;
        if (k > 0) {
            int dest = (pos + new_used - k) % cap;
            int first = k < (cap - dest) ? k : (cap - dest);
            const float* src = x + static_cast<size_t>(n_in - k) * c_pad;
            k_memcpy(data + static_cast<size_t>(dest) * c_pad, src,
                     static_cast<size_t>(first) * c_pad * sizeof(float));
            if (first < k) {
                k_memcpy(data, src + static_cast<size_t>(first) * c_pad,
                         static_cast<size_t>(k - first) * c_pad * sizeof(float));
            }
        }
    }

    // Pop `count` frames from [old, x] into `out` and advance ring by `count`
    void pop_into(const float* x, int n_in, int count, float* out) {
        int from_ring = count < used ? count : used;
        if (from_ring > 0) {
            int end = pos + from_ring;
            if (end <= cap) {
                k_memcpy(out, data + static_cast<size_t>(pos) * c_pad,
                         static_cast<size_t>(from_ring) * c_pad * sizeof(float));
            } else {
                int first = cap - pos;
                k_memcpy(out, data + static_cast<size_t>(pos) * c_pad,
                         static_cast<size_t>(first) * c_pad * sizeof(float));
                k_memcpy(out + static_cast<size_t>(first) * c_pad, data,
                         static_cast<size_t>(from_ring - first) * c_pad * sizeof(float));
            }
        }
        int from_x = count - from_ring;
        if (from_x > 0) {
            k_memcpy(out + static_cast<size_t>(from_ring) * c_pad, x,
                     static_cast<size_t>(from_x) * c_pad * sizeof(float));
        }
        advance(x, n_in, count);
    }
};

struct CenteredConvState {
    const VocConvW* w = nullptr;
    int r = 0;
    RingBuf ring;

    void init(const VocConvW* weight) {
        w = weight;
        r = weight->dilation * (weight->k - 1) / 2;
        ring.alloc(weight->cin_pad, 2 * r, r);
    }
    void reset() { ring.reset(); }

    int run(const float* x, int n_in, bool final_call, float* out, ScratchArena& scratch) {
        const size_t mark = scratch.mark();
        int n_in_pad = n_in + (final_call ? r : 0);
        int total_a = ring.used + n_in_pad;
        float* a = scratch.alloc<float>(static_cast<size_t>(total_a) * w->cin_pad);
        ring.prefix_into(x, n_in, a);
        if (final_call && r > 0) {
            k_memset(a + static_cast<size_t>(ring.used + n_in) * w->cin_pad, 0,
                     static_cast<size_t>(r) * w->cin_pad * sizeof(float));
        }
        int n_out = total_a - 2 * r;
        if (n_out < 0) n_out = 0;
        // Advance ring with padded input
        if (final_call) {
            ring.reset();
            ring.used = 0;
        } else {
            ring.advance(x, n_in, n_out);
        }
        if (n_out > 0) {
            conv1d_frame_block(a, total_a, w->cin_pad, w->w, w->b, w->cout, w->cout_pad,
                               w->k, w->dilation, out, n_out);
        }
        scratch.restore(mark);
        return n_out;
    }
};

struct TransposedState {
    const VocTransW* w = nullptr;
    RingBuf ring;
    int frames = 0;

    void init(const VocTransW* weight) {
        w = weight;
        ring.alloc(weight->cout_pad, weight->stride, 0);
        frames = 0;
    }
    void reset() {
        ring.reset();
        frames = 0;
    }

    int run(const float* x, int n_in, bool final_call, float* out, ScratchArena& scratch) {
        const int S = w->stride;
        const int K = w->k; // == 2 * S
        const int pad = w->pad; // == S / 2
        const int cin_pad = w->cin_pad;
        const int cout = w->cout;
        const int cout_pad = w->cout_pad;
        const bool prev = frames > 0;

        if (n_in > 0) {
            const size_t mark = scratch.mark();
            const int z_len = (n_in + 1) * S;
            float* z = scratch.alloc<float>(static_cast<size_t>(z_len) * cout_pad);
            k_memset(z, 0, static_cast<size_t>(z_len) * cout_pad * sizeof(float));

            // For each input frame t and kernel tap ki=0..K-1, accumulate into z[t*S + ki]
            // Weight layout: [K, Cout, Cin_pad]
            for (int t = 0; t < n_in; ++t) {
                const float* xt = x + static_cast<size_t>(t) * cin_pad;
                for (int ki = 0; ki < K; ++ki) {
                    float* zt = z + static_cast<size_t>(t * S + ki) * cout_pad;
                    const float* wk = w->w + static_cast<size_t>(ki) * cout * cin_pad;
#ifdef __wasm_simd128__
                    int oc = 0;
                    for (; oc + 4 <= cout; oc += 4) {
                        v128_t a0 = wasm_f32x4_splat(0.0f);
                        v128_t a1 = wasm_f32x4_splat(0.0f);
                        v128_t a2 = wasm_f32x4_splat(0.0f);
                        v128_t a3 = wasm_f32x4_splat(0.0f);
                        const float* w0 = wk + static_cast<size_t>(oc + 0) * cin_pad;
                        const float* w1 = wk + static_cast<size_t>(oc + 1) * cin_pad;
                        const float* w2 = wk + static_cast<size_t>(oc + 2) * cin_pad;
                        const float* w3 = wk + static_cast<size_t>(oc + 3) * cin_pad;
                        for (int ic = 0; ic < cin_pad; ic += 4) {
                            v128_t xv = wasm_v128_load(xt + ic);
                            a0 = wasm_f32x4_add(a0, wasm_f32x4_mul(xv, wasm_v128_load(w0 + ic)));
                            a1 = wasm_f32x4_add(a1, wasm_f32x4_mul(xv, wasm_v128_load(w1 + ic)));
                            a2 = wasm_f32x4_add(a2, wasm_f32x4_mul(xv, wasm_v128_load(w2 + ic)));
                            a3 = wasm_f32x4_add(a3, wasm_f32x4_mul(xv, wasm_v128_load(w3 + ic)));
                        }
                        v128_t t0 = wasm_f32x4_add(wasm_i32x4_shuffle(a0, a1, 0, 2, 4, 6),
                                                   wasm_i32x4_shuffle(a0, a1, 1, 3, 5, 7));
                        v128_t t1 = wasm_f32x4_add(wasm_i32x4_shuffle(a2, a3, 0, 2, 4, 6),
                                                   wasm_i32x4_shuffle(a2, a3, 1, 3, 5, 7));
                        v128_t sums = wasm_f32x4_add(wasm_i32x4_shuffle(t0, t1, 0, 2, 4, 6),
                                                     wasm_i32x4_shuffle(t0, t1, 1, 3, 5, 7));
                        wasm_v128_store(zt + oc, wasm_f32x4_add(wasm_v128_load(zt + oc), sums));
                    }
                    for (; oc < cout; ++oc) {
                        zt[oc] += dot_f32(xt, wk + static_cast<size_t>(oc) * cin_pad, cin_pad);
                    }
#else
                    for (int oc = 0; oc < cout; ++oc) {
                        zt[oc] += dot_f32(xt, wk + static_cast<size_t>(oc) * cin_pad, cin_pad);
                    }
#endif
                }
            }
            if (prev) {
                for (int i = 0; i < S * cout_pad; ++i) z[i] += ring.data[i];
            }
            frames += n_in;
            if (!final_call) {
                k_memcpy(ring.data, z + static_cast<size_t>(z_len - S) * cout_pad,
                         static_cast<size_t>(S) * cout_pad * sizeof(float));
                ring.used = S;
            } else {
                ring.used = 0;
            }
            int start = prev ? 0 : pad;
            int end = z_len - (final_call ? pad : S);
            int n_out = end - start;
            if (n_out > 0) {
                for (int t = 0; t < n_out; ++t) {
                    const float* src = z + static_cast<size_t>(start + t) * cout_pad;
                    float* dst = out + static_cast<size_t>(t) * cout_pad;
                    for (int c = 0; c < cout; ++c) dst[c] = src[c] + w->b[c];
                    for (int c = cout; c < cout_pad; ++c) dst[c] = 0.0f;
                }
            }
            scratch.restore(mark);
            return n_out > 0 ? n_out : 0;
        } else if (final_call && prev) {
            int n_out = S - pad;
            for (int t = 0; t < n_out; ++t) {
                const float* src = ring.data + static_cast<size_t>(t) * cout_pad;
                float* dst = out + static_cast<size_t>(t) * cout_pad;
                for (int c = 0; c < cout; ++c) dst[c] = src[c] + w->b[c];
                for (int c = cout; c < cout_pad; ++c) dst[c] = 0.0f;
            }
            ring.used = 0;
            return n_out;
        }
        return 0;
    }
};

struct ResidualState {
    const VocBranchW* bw = nullptr;
    CenteredConvState c1[3];
    CenteredConvState c2[3];
    RingBuf skip[3];
    int delay = 0;

    void init(const VocBranchW* w) {
        bw = w;
        delay = 0;
        for (int i = 0; i < 3; ++i) {
            c1[i].init(&w->paths[i].c1);
            c2[i].init(&w->paths[i].c2);
            int wait = c1[i].r + c2[i].r;
            skip[i].alloc(w->paths[i].c1.cin_pad, wait, 0);
            delay += wait;
        }
    }
    void reset() {
        for (int i = 0; i < 3; ++i) {
            c1[i].reset();
            c2[i].reset();
            skip[i].reset();
        }
    }

    int run(const float* x_in, int n_in, bool final_call, float* out, ScratchArena& scratch) {
        const int c_pad = bw->paths[0].c1.cin_pad;
        const size_t mark = scratch.mark();
        // Work buffer holds current residual stream (starts as copy of x_in, size <= n_in + delay)
        int max_n = n_in + delay + 16;
        float* cur = scratch.alloc<float>(static_cast<size_t>(max_n) * c_pad);
        float* tmp1 = scratch.alloc<float>(static_cast<size_t>(max_n) * c_pad);
        float* tmp2 = scratch.alloc<float>(static_cast<size_t>(max_n) * c_pad);
        if (n_in > 0) k_memcpy(cur, x_in, static_cast<size_t>(n_in) * c_pad * sizeof(float));
        int cur_n = n_in;

        for (int i = 0; i < 3; ++i) {
            apply_snake(cur, tmp1, cur_n, bw->paths[i].s1);
            int n1 = c1[i].run(tmp1, cur_n, final_call, tmp2, scratch);
            apply_snake(tmp2, tmp1, n1, bw->paths[i].s2);
            int n2 = c2[i].run(tmp1, n1, final_call, tmp2, scratch);
            // Pop n2 frames from skip[i] into tmp1, add tmp2 -> cur
            skip[i].pop_into(cur, cur_n, n2, tmp1);
            const int total_f = n2 * c_pad;
#ifdef __wasm_simd128__
            for (int j = 0; j < total_f; j += 4) {
                wasm_v128_store(cur + j, wasm_f32x4_add(wasm_v128_load(tmp1 + j), wasm_v128_load(tmp2 + j)));
            }
#else
            for (int j = 0; j < total_f; ++j) cur[j] = tmp1[j] + tmp2[j];
#endif
            cur_n = n2;
        }
        if (cur_n > 0) k_memcpy(out, cur, static_cast<size_t>(cur_n) * c_pad * sizeof(float));
        scratch.restore(mark);
        return cur_n;
    }
};

struct ScaleState {
    const VocStageW* sw = nullptr;
    TransposedState up;
    ResidualState branches[3];
    RingBuf align[3];
    int max_delay = 0;

    void init(const VocStageW* w) {
        sw = w;
        up.init(&w->up_conv);
        max_delay = 0;
        for (int b = 0; b < 3; ++b) {
            branches[b].init(&w->branches[b]);
            if (branches[b].delay > max_delay) max_delay = branches[b].delay;
        }
        for (int b = 0; b < 3; ++b) {
            align[b].alloc(w->up_conv.cout_pad, max_delay - branches[b].delay, 0);
        }
    }
    void reset() {
        up.reset();
        for (int b = 0; b < 3; ++b) {
            branches[b].reset();
            align[b].reset();
        }
    }

    int run(const float* x, int n_in, bool final_call, float* out, ScratchArena& scratch) {
        const size_t mark = scratch.mark();
        const int in_pad = sw->up_conv.cin_pad;
        const int out_pad = sw->up_conv.cout_pad;
        float* xs = scratch.alloc<float>(static_cast<size_t>(n_in + 1) * in_pad);
        apply_snake(x, xs, n_in, sw->up_snake);

        int max_up = (n_in + 2) * sw->up_conv.stride;
        float* xu = scratch.alloc<float>(static_cast<size_t>(max_up) * out_pad);
        int n_up = up.run(xs, n_in, final_call, xu, scratch);

        int max_b = n_up + max_delay + 16;
        float* bo[3];
        int bn[3];
        int n_min = 1 << 30;
        for (int b = 0; b < 3; ++b) {
            bo[b] = scratch.alloc<float>(static_cast<size_t>(max_b) * out_pad);
            bn[b] = branches[b].run(xu, n_up, final_call, bo[b], scratch);
            int avail = align[b].used + bn[b];
            if (avail < n_min) n_min = avail;
        }

        if (n_min > 0) {
            k_memset(out, 0, static_cast<size_t>(n_min) * out_pad * sizeof(float));
            float* popbuf = scratch.alloc<float>(static_cast<size_t>(n_min) * out_pad);
            for (int b = 0; b < 3; ++b) {
                align[b].pop_into(bo[b], bn[b], n_min, popbuf);
                const int tot = n_min * out_pad;
                for (int i = 0; i < tot; ++i) out[i] += popbuf[i];
            }
            const float inv3 = 1.0f / 3.0f;
            const int tot = n_min * out_pad;
            for (int i = 0; i < tot; ++i) out[i] *= inv3;
        } else {
            for (int b = 0; b < 3; ++b) align[b].advance(bo[b], bn[b], 0);
        }
        scratch.restore(mark);
        return n_min;
    }
};

struct StreamRingVocoder {
    const VocoderModel* vm = nullptr;
    CenteredConvState pre;
    ScaleState stages[4];
    CenteredConvState head;
    RingBuf pcm_queue;
    int drop = HOP / 2;
    int inputs = 0;
    int outputs = 0;
    bool closed = false;

    void init(const VocoderModel* m) {
        vm = m;
        pre.init(&m->pre);
        for (int s = 0; s < 4; ++s) stages[s].init(&m->stages[s]);
        head.init(&m->head_conv);
        pcm_queue.alloc(1, HOP + HOP / 2 - 1, 0);
        reset();
    }

    void reset() {
        pre.reset();
        for (int s = 0; s < 4; ++s) stages[s].reset();
        head.reset();
        pcm_queue.reset();
        drop = HOP / 2;
        inputs = 0;
        outputs = 0;
        closed = false;
    }

    int push(const float* mel_t80, int n_frames, bool final_call, float* out_pcm, ScratchArena& scratch) {
        if (closed || (n_frames == 0 && !final_call)) return 0;
        inputs += n_frames;
        const size_t mark = scratch.mark();

        int max0 = n_frames + 16;
        float* b0 = scratch.alloc<float>(static_cast<size_t>(max0) * 224);
        int n0 = pre.run(mel_t80, n_frames, final_call, b0, scratch);

        int max1 = (n0 + 16) * 8 + 256;
        float* b1 = scratch.alloc<float>(static_cast<size_t>(max1) * 112);
        int n1 = stages[0].run(b0, n0, final_call, b1, scratch);

        int max2 = (n1 + 16) * 8 + 512;
        float* b2 = scratch.alloc<float>(static_cast<size_t>(max2) * 56);
        int n2 = stages[1].run(b1, n1, final_call, b2, scratch);

        int max3 = (n2 + 16) * 2 + 512;
        float* b3 = scratch.alloc<float>(static_cast<size_t>(max3) * 28);
        int n3 = stages[2].run(b2, n2, final_call, b3, scratch);

        int max4 = (n3 + 16) * 2 + 512;
        float* b4 = scratch.alloc<float>(static_cast<size_t>(max4) * 16);
        int n4 = stages[3].run(b3, n3, final_call, b4, scratch);

        float* b4s = scratch.alloc<float>(static_cast<size_t>(n4 + 1) * 16);
        apply_snake(b4, b4s, n4, vm->head_snake);

        float* h_out = scratch.alloc<float>(static_cast<size_t>(n4 + 16));
        int nh = head.run(b4s, n4, final_call, h_out, scratch);

        int start = nh < drop ? nh : drop;
        drop -= start;
        const float* x = h_out + start;
        int nx = nh - start;

        int avail = pcm_queue.used + nx;
        int valid = avail - HOP / 2;
        int n_emit = final_call ? valid : (valid > 0 ? (valid / HOP) * HOP : 0);
        if (n_emit < 0) n_emit = 0;

        int pop_count = final_call ? avail : n_emit;
        if (pop_count > 0) {
            float* raw = scratch.alloc<float>(static_cast<size_t>(pop_count));
            pcm_queue.pop_into(x, nx, pop_count, raw);
            for (int i = 0; i < n_emit; ++i) out_pcm[i] = tanhf(raw[i]);
        } else {
            pcm_queue.advance(x, nx, 0);
        }

        outputs += n_emit;
        if (final_call) closed = true;
        scratch.restore(mark);
        return n_emit;
    }
};

// ---------------------------------------------------------------------------
// Global engine state
// ---------------------------------------------------------------------------
static StudentV23Model g_student;
static VocoderModel g_vocoder;
static StreamRingVocoder g_ring;
static ScratchArena g_scratch;
static bool g_initialized = false;

// Active streaming utterance state
struct ActiveUtterance {
    float* mel = nullptr;         // [MAX_MEL_FRAMES * 80]
    int total_frames = 0;
    int cursor = 0;
    int silence_sample = 0;
    int total_samples = 0;       // Includes zero PCM emitted after closing the ring.
    int emitted_samples = 0;
    float stream_gain = 0.6f;
    float running_peak = 0.0f;
    bool active = false;
};
static ActiveUtterance g_utt;
#include "mix24.h"

// ---------------------------------------------------------------------------
// Student v2.3 forward -> mel [T, 80]
// ---------------------------------------------------------------------------
static int student_predict_mel(
    const int32_t* ids, int L,
    const float w_in[4],
    float duration_scale,
    bool use_ma3,
    float* out_mel,      // [T, 80]
    int* out_ac_tail = nullptr
) {
    if (L < 3 || L > 1024 || ids[L - 1] != 4) return -1;
    // Normalize 4-speaker weights w = [w0, w1, w2, w3]
    float w[4];
    float wsum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        w[i] = (isfinite(w_in[i]) && w_in[i] > 0.0f) ? w_in[i] : 0.0f;
        wsum += w[i];
    }
    if (wsum <= 1e-8f) {
        w[0] = 0.0f; w[1] = 1.0f; w[2] = 0.0f; w[3] = 0.0f;
    } else {
        for (int i = 0; i < 4; ++i) w[i] /= wsum;
    }

    const size_t mark = g_scratch.mark();

    const float* pw = g_pitch_override ? g_pitch_mix : w;
    // 1. Encoder: embedding(ids) + PE + 4 dilated ConvBlocks (1, 2, 4, 1)
    float* enc = g_scratch.alloc<float>(static_cast<size_t>(L) * D_MODEL);
    float* h = g_scratch.alloc<float>(static_cast<size_t>(L) * D_MODEL);
    for (int t = 0; t < L; ++t) {
        int id = clampi(ids[t], 0, 52);
        const float* emb = g_student.embedding + static_cast<size_t>(id) * D_MODEL;
        const float* pe = g_student.pe_cache + static_cast<size_t>(t) * D_MODEL;
        float* dst = enc + static_cast<size_t>(t) * D_MODEL;
        for (int c = 0; c < D_MODEL; ++c) dst[c] = emb[c] + pe[c];
    }
    for (int l = 0; l < 4; ++l) {
        const ConvBlockW& blk = g_student.encoder[l];
        conv1d_same(enc, L, D_MODEL, D_MODEL, blk.conv_w, blk.conv_b, D_MODEL, D_MODEL, 3, blk.dilation, h, g_scratch);
        layer_norm_inplace(h, L, D_MODEL, blk.norm_w, blk.norm_b);
        for (int i = 0; i < L * D_MODEL; ++i) enc[i] += gelu_exact(h[i]);
    }

    // 2. Duration predictor
    linear_layer(enc, L, D_MODEL, g_student.dur_trunk_w, g_student.dur_trunk_b, D_MODEL, h);
    for (int i = 0; i < L * D_MODEL; ++i) h[i] = gelu_exact(h[i]);
    layer_norm_inplace(h, L, D_MODEL, g_student.dur_norm_w, g_student.dur_norm_b);

    int32_t* dur = g_scratch.alloc<int32_t>(static_cast<size_t>(L));
    int32_t* stops = g_scratch.alloc<int32_t>(static_cast<size_t>(L));
    int T = 0;
    for (int t = 0; t < L; ++t) {
        float logd = dot_f32(h + static_cast<size_t>(t) * D_MODEL, g_student.dur_head_w, D_MODEL) + g_student.dur_head_b[0];
        // rintf uses IEEE-754 round-half-to-even, matching PyTorch torch.round()
        int d = static_cast<int>(rintf(expf(logd) * duration_scale));
        dur[t] = clampi(d, 1, 50);
    }
    if (dur[0] < 5) dur[0] = 5;
    const int raw_sil = dur[L - 1];
    int last_id = ids[L - 2];
    bool is_terminal_mark = (last_id == 2 || last_id == QUESTION_ID || last_id == 6);
    bool has_mark = (last_id == COMMA_ID || is_terminal_mark);
    if (is_terminal_mark) {
        dur[L - 2] = 0;
    } else if (last_id == COMMA_ID && dur[L - 2] > COMMA_TAIL_MAX) {
        dur[L - 2] = COMMA_TAIL_MAX;
    }
    if (last_id == QUESTION_ID && ids[L - 3] == YO_ID && dur[L - 3] > QUESTION_YO_MAX) {
        dur[L - 3] = QUESTION_YO_MAX;
    }
    const int last_phone_idx = L - 2 - (has_mark ? 1 : 0);
    const int lp_id = ids[last_phone_idx];
    const int lp_dur = dur[last_phone_idx];
    bool mono_uv = false;
    if ((lp_id == YO_ID && lp_dur >= 20) || (lp_id == A_ID && lp_dur >= 16 && raw_sil <= 4)) {
        dur[L - 1] = LONG_VOWEL_TAIL;
        mono_uv = true;
    } else if (lp_id == YO_ID) {
        dur[L - 1] = SHORT_YO_TAIL;
        mono_uv = true;
    } else {
        dur[L - 1] = clampi(raw_sil, FULL_TAIL_MIN, FULL_TAIL_MAX);
        mono_uv = false;
    }
    if (out_ac_tail) *out_ac_tail = dur[L - 1];

    for (int t = 0; t < L; ++t) {
        T += dur[t];
        stops[t] = T;
    }
    if (T < 2 || T > MAX_MEL_FRAMES) {
        g_scratch.restore(mark);
        return -2;
    }

    // 3. Expand encoder + build 24-dim context for PitchHead
    int32_t* index = g_scratch.alloc<int32_t>(static_cast<size_t>(T));
    float* expanded = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    float* exp_ln = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    float* ctx = g_scratch.alloc<float>(static_cast<size_t>(T) * 24);

    int pos = 0;
    for (int i = 0; i < L; ++i) {
        for (int k = 0; k < dur[i]; ++k) {
            index[pos] = i;
            k_memcpy(expanded + static_cast<size_t>(pos) * D_MODEL,
                     enc + static_cast<size_t>(i) * D_MODEL,
                     D_MODEL * sizeof(float));
            pos++;
        }
    }
    k_memcpy(exp_ln, expanded, static_cast<size_t>(T) * D_MODEL * sizeof(float));
    layer_norm_inplace(exp_ln, T, D_MODEL, nullptr, nullptr);

    int last_phone = L - 2 - (has_mark ? 1 : 0);
    int speech_end = stops[last_phone];
    float speech_span = static_cast<float>(speech_end - dur[0]);
    if (speech_span < 1.0f) speech_span = 1.0f;
    static constexpr int MARKS[4] = {1, 2, 5, 6};

    for (int t = 0; t < T; ++t) {
        int idx = index[t];
        float to_end = static_cast<float>(speech_end - t);
        int phone_end = stops[idx];
        float phone_len = static_cast<float>(dur[idx] > 1 ? dur[idx] : 1);
        int phone = ids[idx];
        float progress = 1.0f - (static_cast<float>(phone_end - t) - 0.5f) / phone_len;
        float rel = static_cast<float>(t - dur[0]) / speech_span;
        float end_v = clampf(1.0f - to_end / 64.0f, 0.0f, 1.0f);
        float* c = ctx + static_cast<size_t>(t) * 24;
        c[0] = clampf(2.0f * progress - 1.0f, -1.0f, 1.0f);
        c[1] = sinf(PI_F * progress);
        c[2] = (logf(phone_len) - 1.7f) / 1.2f;
        c[3] = clampf(static_cast<float>(phone_end - t) / 12.0f, 0.0f, 1.0f);
        c[4] = clampf(rel, 0.0f, 1.0f);
        c[5] = end_v;
        c[6] = clampf(1.0f - to_end / 24.0f, 0.0f, 1.0f);
        c[7] = clampf(1.0f - to_end / 12.0f, 0.0f, 1.0f);
        c[8] = clampf(to_end / 100.0f, -1.0f, 1.0f);
        c[9] = clampf(1.0f - static_cast<float>(t) / 32.0f, 0.0f, 1.0f);
        c[10] = (idx == last_phone) ? 1.0f : 0.0f;
        c[11] = (idx >= last_phone - 2) ? 1.0f : 0.0f;
        c[12] = (phone == 4) ? 1.0f : 0.0f;
        c[13] = (phone <= 6) ? 1.0f : 0.0f;
        c[14] = (phone >= 26 && phone <= 45) ? 1.0f : 0.0f;
        c[15] = (phone >= 46) ? 1.0f : 0.0f;
        for (int s = 0; s < 4; ++s) c[16 + s] = pw[s] * 2.0f;
        float p_scale = 0.25f + end_v * 1.75f;
        for (int m = 0; m < 4; ++m) c[20 + m] = (last_id == MARKS[m]) ? p_scale : 0.0f;
    }

    // 4. PitchHead: text(exp_ln) + context(ctx) -> 4 blocks (d=1,3,9,27) -> norm -> readout
    float* px = g_scratch.alloc<float>(static_cast<size_t>(T) * PITCH_WIDTH);
    float* py = g_scratch.alloc<float>(static_cast<size_t>(T) * PITCH_WIDTH);
    linear_layer(exp_ln, T, D_MODEL, g_student.ph_text_w, g_student.ph_text_b, PITCH_WIDTH, px);
    linear_layer(ctx, T, 24, g_student.ph_ctx_w, g_student.ph_ctx_b, PITCH_WIDTH, py);
    for (int i = 0; i < T * PITCH_WIDTH; ++i) px[i] += py[i];

    for (int l = 0; l < 4; ++l) {
        const ConvBlockW& blk = g_student.ph_blocks[l];
        conv1d_same(px, T, PITCH_WIDTH, PITCH_WIDTH, blk.conv_w, blk.conv_b, PITCH_WIDTH, PITCH_WIDTH, 3, blk.dilation, py, g_scratch);
        layer_norm_inplace(py, T, PITCH_WIDTH, blk.norm_w, blk.norm_b);
        for (int i = 0; i < T * PITCH_WIDTH; ++i) px[i] += silu_f(py[i]);
    }
    layer_norm_inplace(px, T, PITCH_WIDTH, g_student.ph_norm_w, g_student.ph_norm_b);

    float* z = g_scratch.alloc<float>(static_cast<size_t>(T));
    float* uv = g_scratch.alloc<float>(static_cast<size_t>(T));
    for (int t = 0; t < T; ++t) {
        const float* xt = px + static_cast<size_t>(t) * PITCH_WIDTH;
        z[t] = dot_f32(xt, g_student.ph_read_w, PITCH_WIDTH) + g_student.ph_read_b[0];
        float logit = dot_f32(xt, g_student.ph_read_w + PITCH_WIDTH, PITCH_WIDTH) + g_student.ph_read_b[1];
        uv[t] = sigmoid_f(1.4f * logit);
    }
    // Enforce monotonic non-increasing voicing inside trailing silence only for short-sil 'yo'/'a' endings.
    if (mono_uv) {
        for (int t = speech_end; t < T; ++t) {
            if (t > 0 && uv[t] > uv[t - 1]) uv[t] = uv[t - 1];
        }
    }

    // 5. Voiced-run ma3 F0 smoothing (exact match to filters.py)
    if (use_ma3) {
        float* z_sm = g_scratch.alloc<float>(static_cast<size_t>(T));
        k_memcpy(z_sm, z, static_cast<size_t>(T) * sizeof(float));
        int t = 0;
        while (t < T) {
            if (!(uv[t] > 0.5f)) { t++; continue; }
            int i = t;
            while (t < T && uv[t] > 0.5f) t++;
            int j = t;
            for (int k = i; k < j; ++k) {
                int lo = k - 1 > i ? k - 1 : i;
                int hi = k + 2 < j ? k + 2 : j;
                double acc = 0.0;
                for (int q = lo; q < hi; ++q) acc += static_cast<double>(z[q]);
                z_sm[k] = static_cast<float>(acc / static_cast<double>(hi - lo));
            }
        }
        k_memcpy(z, z_sm, static_cast<size_t>(T) * sizeof(float));
    }

    // 6. Voice embedding and pitch controls. Retain legacy FiLM for exact single-speaker parity.
    float mu = 0.0f, sd = 0.0f;
    for (int s = 0; s < 4; ++s) {
        mu += pw[s] * g_student.means[s];
        sd += pw[s] * g_student.stds[s];
    }

    float spk_vec[D_MODEL];
    k_memset(spk_vec, 0, sizeof(spk_vec));
    for (int s = 0; s < 4; ++s) {
        const float* se = g_student.spk_emb + static_cast<size_t>(s) * D_MODEL;
        for (int c = 0; c < D_MODEL; ++c) spk_vec[c] += w[s] * se[c];
    }

    float v_mix[224];
    k_memset(v_mix, 0, sizeof(v_mix));
    for (int s = 0; s < 4; ++s) {
        const float* vv = g_student.voice_vectors + static_cast<size_t>(s) * 224;
        for (int c = 0; c < 224; ++c) v_mix[c] += w[s] * vv[c];
    }
    float cond[64];
    for (int c = 0; c < 64; ++c) {
        cond[c] = tanhf(dot_f32(v_mix, g_student.voice_enc_w + static_cast<size_t>(c) * 224, 224) + g_student.voice_enc_b[c]);
    }

    bool mixed = w[0]<1.f && w[1]<1.f && w[2]<1.f && w[3]<1.f;
    float film_mix[2048], detail[80];
    if (mixed) adapt_mix24(w,spk_vec,film_mix,detail);
    // 7. PitchCondition + Decoder input
    float* dec = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    float* dec_h = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    float* pitch_bias = g_scratch.alloc<float>(static_cast<size_t>(T) * N_MELS);
    const float log_base_hz = logf(BASE_HZ);
    const float scale_oct = STEPS_PER_OCTAVE / logf(2.0f);

    for (int t = 0; t < T; ++t) {
        float loghz = mu + z[t] * sd + g_pitch_offset;
        float loc = clampf((loghz - log_base_hz) * scale_oct, 0.0f, static_cast<float>(PITCH_BINS) - 1.001f);
        int idx = static_cast<int>(loc);
        float alpha = loc - static_cast<float>(idx);
        const float* e0 = g_student.cond_emb + static_cast<size_t>(idx) * N_MELS;
        const float* e1 = g_student.cond_emb + static_cast<size_t>(idx + 1) * N_MELS;
        float* pb = pitch_bias + static_cast<size_t>(t) * N_MELS;
        float v = uv[t];
        for (int m = 0; m < N_MELS; ++m) pb[m] = (e0[m] + alpha * (e1[m] - e0[m])) * v;

        if (mixed) for(int c=0;c<80;++c) pb[c]*=detail[c];
        float u = clampf(z[t], -3.0f, 3.0f);
        float basis[9] = {
            v,
            u * v,
            (u * u * 0.5f) * v,
            sinf(u * 1.4f) * v,
            cosf(u * 1.4f) * v,
            sinf(u * 2.8f) * v,
            cosf(u * 2.8f) * v,
            sinf(u * 5.6f) * v,
            cosf(u * 5.6f) * v,
        };
        const float* ex = expanded + static_cast<size_t>(t) * D_MODEL;
        const float* pe = g_student.pe_cache + static_cast<size_t>(t) * D_MODEL;
        float* dt = dec + static_cast<size_t>(t) * D_MODEL;
        for (int c = 0; c < D_MODEL; ++c) {
            const float* hw = g_student.cond_hidden_w + static_cast<size_t>(c) * 9;
            float hid = 0.0f;
            for (int b = 0; b < 9; ++b) hid += basis[b] * hw[b];
            dt[c] = ex[c] + pe[c] + spk_vec[c] + hid;
        }
    }

    // 8. 4 Decoder ConvBlocks with FiLM
    float film_out[512];
    for (int l = 0; l < 4; ++l) {
        const ConvBlockW& blk = g_student.decoder[l];
        for (int c = 0; c < 512; ++c) {
            film_out[c] = mixed ? film_mix[l*512+c] : dot_f32(cond, g_student.film_w[l] + static_cast<size_t>(c) * 64, 64) + g_student.film_b[l][c];
        }
        const float* gain = film_out;
        const float* shift = film_out + D_MODEL;
        conv1d_same(dec, T, D_MODEL, D_MODEL, blk.conv_w, blk.conv_b, D_MODEL, D_MODEL, 3, blk.dilation, dec_h, g_scratch);
        layer_norm_inplace(dec_h, T, D_MODEL, blk.norm_w, blk.norm_b);
        for (int t = 0; t < T; ++t) {
            float* ht = dec_h + static_cast<size_t>(t) * D_MODEL;
            float* dt = dec + static_cast<size_t>(t) * D_MODEL;
            for (int c = 0; c < D_MODEL; ++c) {
                dt[c] += gelu_exact(ht[c] * (1.0f + gain[c]) + shift[c]);
            }
        }
    }

    // 9. mel_head + 5-layer BN-folded unmerged Postnet + pitch_bias
    float* base_mel = g_scratch.alloc<float>(static_cast<size_t>(T) * N_MELS);
    linear_layer(dec, T, D_MODEL, g_student.mel_head_w, g_student.mel_head_b, N_MELS, base_mel);

    float* p_cur = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    float* p_nxt = g_scratch.alloc<float>(static_cast<size_t>(T) * D_MODEL);
    k_memcpy(p_cur, base_mel, static_cast<size_t>(T) * N_MELS * sizeof(float));
    for (int l = 0; l < 5; ++l) {
        conv1d_same(p_cur, T, g_student.post_cin[l], g_student.post_cin_pad[l],
                    g_student.post_w[l], g_student.post_b[l],
                    g_student.post_cout[l], g_student.post_cout[l], 5, 1, p_nxt, g_scratch);
        float* swap_p = p_cur; p_cur = p_nxt; p_nxt = swap_p;
    }

    for (int i = 0; i < T * N_MELS; ++i) {
        out_mel[i] = base_mel[i] + p_cur[i] + pitch_bias[i];
    }

    g_scratch.restore(mark);
    return T;
}

// ---------------------------------------------------------------------------
// Normalize and fade only rendered audio. Appended PCM silence cannot change the gain.
// ---------------------------------------------------------------------------
static void normalize_rms_inplace(float* y, int n, float target_rms = 0.07f) {
    if (n <= 0 || target_rms <= 0.0f) return;
    double sum_sq = 0.0;
    float peak = 0.0f;
    for (int i = 0; i < n; ++i) {
        float v = y[i];
        sum_sq += static_cast<double>(v) * static_cast<double>(v);
        float av = fabsf(v);
        if (av > peak) peak = av;
    }
    double rms = sqrt(sum_sq / static_cast<double>(n));
    if (rms < 1e-5) rms = 1e-5;
    float g1 = static_cast<float>(target_rms / rms);
    float g2 = 0.985f / (peak > 1e-7f ? peak : 1e-7f);
    float g = g1 < g2 ? g1 : g2;
    for (int i = 0; i < n; ++i) y[i] *= g;
}

static inline float soft_limit(float x, float gain) {
    float v = x * gain;
    float av = fabsf(v);
    if (av > 0.90f) {
        float s = v >= 0.0f ? 1.0f : -1.0f;
        return s * (0.90f + 0.085f * tanhf((av - 0.90f) / 0.085f));
    }
    return v;
}

static void apply_tail_fade(float* y, int n, int silence_sample, float fade_ms = 40.0f, float override_peak = 0.0f) {
    if (n <= 0) return;
    const int step = SR / 200; // 120 samples = 5 ms
    const int pad = (step - (n % step)) % step;
    const int n_blocks = (n + pad) / step;
    float peak = override_peak;
    for (int i = 0; i < n; ++i) {
        float av = fabsf(y[i]);
        if (av > peak) peak = av;
    }
    const double thresh = static_cast<double>(peak) * pow(10.0, -30.0 / 20.0);
    int last_active = 0;
    for (int b = n_blocks - 1; b >= 0; --b) {
        double sq = 0.0;
        int base = b * step - pad;
        for (int j = 0; j < step; ++j) {
            int idx = base + j;
            if (idx >= 0 && idx < n) {
                double v = static_cast<double>(y[idx]);
                sq += v * v;
            }
        }
        if (sqrt(sq / static_cast<double>(step)) > thresh) {
            last_active = (b + 1) * step - pad;
            break;
        }
    }
    int entry = silence_sample > last_active ? silence_sample : last_active;
    int dur = static_cast<int>(rintf(fade_ms * SR / 1000.0f));
    if (dur > n - entry) dur = n - entry;
    if (dur < 2) return;
    for (int i = 0; i < dur; ++i) {
        float alpha = static_cast<float>(i) / static_cast<float>(dur - 1);
        y[entry + i] *= 0.5f + 0.5f * cosf(PI_F * alpha);
    }
    for (int i = entry + dur; i < n; ++i) y[i] = 0.0f;
}

// ---------------------------------------------------------------------------
// Exported C API
// ---------------------------------------------------------------------------
extern "C" {

KTTS_EXPORT uint8_t* ktts_alloc(uint32_t bytes) {
    return static_cast<uint8_t*>(k_alloc_perm(bytes));
}

KTTS_EXPORT int32_t ktts_init(const uint8_t* bin, uint32_t bin_size) {
    if (g_initialized) return 0;
    if (!bin || bin_size != KTTS_BIN_SIZE + MIX_BYTES) return -1;
    // Verify magic "KTTSV23W"
    static const char MAGIC[8] = {'K', 'T', 'T', 'S', 'V', '2', '3', 'W'};
    for (int i = 0; i < 8; ++i) {
        if (static_cast<char>(bin[i]) != MAGIC[i]) return -2;
    }
    uint32_t ver = *reinterpret_cast<const uint32_t*>(bin + 8);
    uint32_t cnt = *reinterpret_cast<const uint32_t*>(bin + 12);
    if (ver != 1u || cnt != KTTS_NUM_TENSORS) return -3;

    g_bin = bin;

    // 1. Runtime Positional Encoding [4096, 256]
    g_student.pe_cache = static_cast<float*>(k_alloc_perm(static_cast<size_t>(PE_MAX) * D_MODEL * sizeof(float)));
    float div_term[D_MODEL / 2];
    const float log_10000 = logf(10000.0f);
    for (int i = 0; i < D_MODEL / 2; ++i) {
        div_term[i] = expf(static_cast<float>(2 * i) * (-log_10000 / static_cast<float>(D_MODEL)));
    }
    for (int pos = 0; pos < PE_MAX; ++pos) {
        float* row = g_student.pe_cache + static_cast<size_t>(pos) * D_MODEL;
        for (int i = 0; i < D_MODEL / 2; ++i) {
            float ang = static_cast<float>(pos) * div_term[i];
            row[2 * i] = sinf(ang);
            row[2 * i + 1] = cosf(ang);
        }
    }

    // 2. Unpack Student v2.3 tensors
    g_student.voice_vectors = fp32_ptr(T_SPEAKERS_VOICE_VECTOR);
    g_student.means = fp32_ptr(T_STUDENT_MEANS);
    g_student.stds = fp32_ptr(T_STUDENT_STDS);
    g_student.embedding = fp32_ptr(T_STUDENT_BASE_EMBEDDING_WEIGHT);

    int dummy_pad = 0;
    const int dils[4] = {1, 2, 4, 1};
    const uint32_t enc_base[4] = {
        T_STUDENT_BASE_ENCODER_0_CONV_WEIGHT, T_STUDENT_BASE_ENCODER_1_CONV_WEIGHT,
        T_STUDENT_BASE_ENCODER_2_CONV_WEIGHT, T_STUDENT_BASE_ENCODER_3_CONV_WEIGHT
    };
    for (int i = 0; i < 4; ++i) {
        g_student.encoder[i].conv_w = unpack_conv1d(enc_base[i], dummy_pad);
        g_student.encoder[i].conv_b = fp32_ptr(enc_base[i] + 1);
        g_student.encoder[i].norm_w = fp32_ptr(enc_base[i] + 2);
        g_student.encoder[i].norm_b = fp32_ptr(enc_base[i] + 3);
        g_student.encoder[i].dilation = dils[i];
    }

    g_student.dur_trunk_w = unpack_linear(T_STUDENT_BASE_DURATION_TRUNK_0_WEIGHT);
    g_student.dur_trunk_b = fp32_ptr(T_STUDENT_BASE_DURATION_TRUNK_0_BIAS);
    g_student.dur_norm_w = fp32_ptr(T_STUDENT_BASE_DURATION_TRUNK_2_WEIGHT);
    g_student.dur_norm_b = fp32_ptr(T_STUDENT_BASE_DURATION_TRUNK_2_BIAS);
    g_student.dur_head_w = fp32_ptr(T_STUDENT_BASE_DURATION_HEAD_WEIGHT);
    g_student.dur_head_b = fp32_ptr(T_STUDENT_BASE_DURATION_HEAD_BIAS);

    g_student.voice_enc_w = fp32_ptr(T_STUDENT_BASE_VOICE_ENCODER_WEIGHT);
    g_student.voice_enc_b = fp32_ptr(T_STUDENT_BASE_VOICE_ENCODER_BIAS);
    g_student.spk_emb = fp32_ptr(T_STUDENT_BASE_SPEAKER_EMBEDDING_WEIGHT);
    for (int i = 0; i < 4; ++i) {
        g_student.film_w[i] = fp32_ptr(T_STUDENT_BASE_FILM_0_WEIGHT + i * 2);
        g_student.film_b[i] = fp32_ptr(T_STUDENT_BASE_FILM_0_BIAS + i * 2);
    }

    const uint32_t dec_base[4] = {
        T_STUDENT_BASE_DECODER_0_CONV_WEIGHT, T_STUDENT_BASE_DECODER_1_CONV_WEIGHT,
        T_STUDENT_BASE_DECODER_2_CONV_WEIGHT, T_STUDENT_BASE_DECODER_3_CONV_WEIGHT
    };
    for (int i = 0; i < 4; ++i) {
        g_student.decoder[i].conv_w = unpack_conv1d(dec_base[i], dummy_pad);
        g_student.decoder[i].conv_b = fp32_ptr(dec_base[i] + 1);
        g_student.decoder[i].norm_w = fp32_ptr(dec_base[i] + 2);
        g_student.decoder[i].norm_b = fp32_ptr(dec_base[i] + 3);
        g_student.decoder[i].dilation = dils[i];
    }

    g_student.mel_head_w = unpack_linear(T_STUDENT_BASE_MEL_HEAD_WEIGHT);
    g_student.mel_head_b = fp32_ptr(T_STUDENT_BASE_MEL_HEAD_BIAS);

    for (int i = 0; i < 5; ++i) {
        uint32_t wid = T_STUDENT_BASE_POSTNET_0_WEIGHT + i * 2;
        g_student.post_w[i] = unpack_conv1d(wid, g_student.post_cin_pad[i]);
        g_student.post_b[i] = fp32_ptr(wid + 1);
        g_student.post_cout[i] = KTTS_TENSORS[wid].d0;
        g_student.post_cin[i] = KTTS_TENSORS[wid].d1;
    }

    g_student.ph_text_w = fp32_ptr(T_STUDENT_HEAD_TEXT_WEIGHT);
    g_student.ph_text_b = fp32_ptr(T_STUDENT_HEAD_TEXT_BIAS);
    g_student.ph_ctx_w = fp32_ptr(T_STUDENT_HEAD_CONTEXT_WEIGHT);
    g_student.ph_ctx_b = fp32_ptr(T_STUDENT_HEAD_CONTEXT_BIAS);
    const int ph_dils[4] = {1, 3, 9, 27};
    for (int i = 0; i < 4; ++i) {
        uint32_t wid = T_STUDENT_HEAD_BLOCKS_0_CONV_WEIGHT + i * 4;
        g_student.ph_blocks[i].conv_w = unpack_conv1d(wid, dummy_pad);
        g_student.ph_blocks[i].conv_b = fp32_ptr(wid + 1);
        g_student.ph_blocks[i].norm_w = fp32_ptr(wid + 2);
        g_student.ph_blocks[i].norm_b = fp32_ptr(wid + 3);
        g_student.ph_blocks[i].dilation = ph_dils[i];
    }
    g_student.ph_norm_w = fp32_ptr(T_STUDENT_HEAD_NORM_WEIGHT);
    g_student.ph_norm_b = fp32_ptr(T_STUDENT_HEAD_NORM_BIAS);
    g_student.ph_read_w = fp32_ptr(T_STUDENT_HEAD_READOUT_WEIGHT);
    g_student.ph_read_b = fp32_ptr(T_STUDENT_HEAD_READOUT_BIAS);
    g_student.cond_emb = fp32_ptr(T_STUDENT_COND_EMB);
    g_student.cond_hidden_w = fp32_ptr(T_STUDENT_COND_HIDDEN_WEIGHT);

    // 3. Unpack BigVGAN-lite GTA tensors (exact manifest order starting at T_VOCODER_PRE_BIAS = 91)
    auto init_vconv = [](VocConvW& vc, uint32_t bias_id, uint32_t weight_id, int dilation) {
        const TensorDesc& td = KTTS_TENSORS[weight_id];
        vc.w = unpack_conv1d(weight_id, vc.cin_pad);
        vc.b = fp32_ptr(bias_id);
        vc.cout = td.d0;
        vc.cin = td.d1;
        vc.cout_pad = (vc.cout == 1) ? 1 : ((vc.cout + 3) & ~3);
        vc.k = td.d2;
        vc.dilation = dilation;
    };

    init_vconv(g_vocoder.pre, T_VOCODER_PRE_BIAS, T_VOCODER_PRE_WEIGHT, 1);

    const int rates[4] = {8, 8, 2, 2};
    const int res_dils[3] = {1, 3, 5};
    uint32_t cur = T_VOCODER_BLOCKS_0_UP_0_LOG_ALPHA; // 93
    for (int s = 0; s < 4; ++s) {
        VocStageW& st = g_vocoder.stages[s];
        st.up_snake = unpack_snake(cur++);
        uint32_t up_b = cur++;
        uint32_t up_w = cur++;
        const TensorDesc& utd = KTTS_TENSORS[up_w];
        st.up_conv.w = unpack_conv_transpose(up_w, st.up_conv.cin_pad);
        st.up_conv.b = fp32_ptr(up_b);
        st.up_conv.cin = utd.d0;
        st.up_conv.cout = utd.d1;
        st.up_conv.cout_pad = (st.up_conv.cout + 3) & ~3;
        st.up_conv.stride = rates[s];
        st.up_conv.k = rates[s] * 2;
        st.up_conv.pad = rates[s] / 2;

        for (int b = 0; b < 3; ++b) {
            for (int l = 0; l < 3; ++l) {
                VocResPathW& rp = st.branches[b].paths[l];
                rp.s1 = unpack_snake(cur++);
                uint32_t b1 = cur++;
                uint32_t w1 = cur++;
                init_vconv(rp.c1, b1, w1, res_dils[l]);
                rp.s2 = unpack_snake(cur++);
                uint32_t b2 = cur++;
                uint32_t w2 = cur++;
                init_vconv(rp.c2, b2, w2, 1);
            }
        }
    }
    // Head: cur == T_VOCODER_HEAD_0_LOG_ALPHA (321)
    if (cur != T_VOCODER_HEAD_0_LOG_ALPHA) return -4;
    g_vocoder.head_snake = unpack_snake(cur++);
    uint32_t hb = cur++;
    uint32_t hw = cur++;
    init_vconv(g_vocoder.head_conv, hb, hw, 1);

    // 4. Allocate ring buffers, scratch arena (24 MB), and utterance mel buffer
    g_ring.init(&g_vocoder);
    g_scratch.init(24u * 1024u * 1024u);
    g_utt.mel = static_cast<float*>(k_alloc_perm(static_cast<size_t>(MAX_MEL_FRAMES) * N_MELS * sizeof(float)));
    if (!init_mix24(bin+KTTS_BIN_SIZE)) return -24;
    g_initialized = true;
    return 0;
}

KTTS_EXPORT void ktts_set_stream_gains(float g0, float g1, float g2, float g3) {
    g_stream_gains[0] = g0;
    g_stream_gains[1] = g1;
    g_stream_gains[2] = g2;
    g_stream_gains[3] = g3;
}

// tail_frames is the playback tail budget in hops, including the acoustic tail.
// Returns the full sample count, including PCM padding, or <0 on error.
KTTS_EXPORT int32_t ktts_start_utterance(
    const int32_t* ids, int32_t n_ids,
    const float* w4,
    float duration_scale,
    int32_t tail_frames,
    int32_t use_ma3
) {
    g_utt.active = false;
    if (!g_initialized || !ids || !w4 || tail_frames > MAX_MEL_FRAMES) return -1;
    int ac_tail = FULL_TAIL_MIN;
    int T = student_predict_mel(ids, n_ids, w4, duration_scale, use_ma3 != 0, g_utt.mel, &ac_tail);
    if (T < 2) return T;
    const int pad = tail_frames > ac_tail ? tail_frames - ac_tail : 0;
    if (T + pad > MAX_MEL_FRAMES) return -2;

    float wsum = 0.0f;
    float w[4];
    for (int i = 0; i < 4; ++i) {
        w[i] = (isfinite(w4[i]) && w4[i] > 0.0f) ? w4[i] : 0.0f;
        wsum += w[i];
    }
    if (wsum <= 1e-8f) { w[0] = 0; w[1] = 1; w[2] = 0; w[3] = 0; }
    else { for (int i = 0; i < 4; ++i) w[i] /= wsum; }

    g_utt.total_frames = T;
    g_utt.cursor = 0;
    g_utt.silence_sample = (T - ac_tail) * HOP;
    g_utt.total_samples = (T - 1 + pad) * HOP;
    g_utt.emitted_samples = 0;
    g_utt.stream_gain = w[0] * g_stream_gains[0] + w[1] * g_stream_gains[1] +
                        w[2] * g_stream_gains[2] + w[3] * g_stream_gains[3];
    g_utt.running_peak = 0.0f;
    g_utt.active = true;
    g_ring.reset();
    return g_utt.total_samples;
}

// Step streaming ring vocoder by `chunk_frames` mel frames (use 18 for first C=4 chunk, then 12).
// Returns number of PCM samples written to `out_pcm`, or 0 when utterance is complete.
KTTS_EXPORT int32_t ktts_step_chunk(int32_t chunk_frames, float* out_pcm, int32_t apply_stream_gain) {
    if (!g_utt.active || !out_pcm || chunk_frames <= 0) return 0;
    if (g_ring.closed) {
        // Keep the flush chunk within its original bounds, even for a large tail budget.
        const int remaining = g_utt.total_samples - g_utt.emitted_samples;
        const int limit = (chunk_frames < 12 ? chunk_frames : 12) * HOP;
        const int n = remaining < limit ? remaining : limit;
        k_memset(out_pcm, 0, static_cast<size_t>(n) * sizeof(float));
        g_utt.emitted_samples += n;
        g_utt.active = g_utt.emitted_samples < g_utt.total_samples;
        return n;
    }
    int rem = g_utt.total_frames - g_utt.cursor;
    int take = chunk_frames < rem ? chunk_frames : rem;
    bool is_final = (g_utt.cursor + take >= g_utt.total_frames);
    int n_out = g_ring.push(g_utt.mel + static_cast<size_t>(g_utt.cursor) * N_MELS,
                            take, is_final, out_pcm, g_scratch);
    g_utt.cursor += take;

    if (apply_stream_gain) {
        float g = g_utt.stream_gain;
        for (int i = 0; i < n_out; ++i) {
            float v = soft_limit(out_pcm[i], g);
            out_pcm[i] = v;
            float av = fabsf(v);
            if (av > g_utt.running_peak) g_utt.running_peak = av;
        }
        if (is_final && n_out > 0) {
            int local_sil = g_utt.silence_sample - g_utt.emitted_samples;
            if (local_sil < 0) local_sil = 0;
            if (local_sil < n_out) {
                apply_tail_fade(out_pcm, n_out, local_sil, 40.0f, g_utt.running_peak);
            }
        }
    }
    g_utt.emitted_samples += n_out;
    g_utt.active = g_utt.emitted_samples < g_utt.total_samples;
    return n_out;
}

// Offline/parity synthesis (exact StreamVocoderRing C=4/step=12 + optional RMS norm + tail_fade)
KTTS_EXPORT int32_t ktts_synthesize_offline(
    const int32_t* ids, int32_t n_ids,
    const float* w4,
    float duration_scale,
    int32_t tail_frames,
    int32_t use_ma3,
    int32_t do_norm,
    int32_t do_tail_fade,
    float* out_pcm,
    int32_t max_samples
) {
    int32_t total = ktts_start_utterance(ids, n_ids, w4, duration_scale, tail_frames, use_ma3);
    if (!out_pcm || total < 0 || total > max_samples) {
        g_utt.active = false;
        return -10;
    }
    int offset = 0;
    int first = 18; // C=4 + 14 lookahead
    while (g_utt.active) {
        int step = (offset == 0) ? first : 12;
        int n = ktts_step_chunk(step, out_pcm + offset, 0);
        offset += n;
        if (n == 0 && !g_utt.active) break;
    }
    const int rendered = (g_utt.total_frames - 1) * HOP;
    if (do_norm) normalize_rms_inplace(out_pcm, rendered, 0.07f);
    if (do_tail_fade) apply_tail_fade(out_pcm, rendered, g_utt.silence_sample, 40.0f);
    return offset;
}

} // extern "C"
