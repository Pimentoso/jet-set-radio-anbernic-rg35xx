/* Default sa_numeric FTRV: four exactly representable products per row,
   summed in order with each double addition and the final float conversion
   rounded toward zero. Keep the game's usual FPCR outside this function. */
#include <arm_neon.h>
#include "float_env.h"

void __real_sa_ftrv(const float *, const float *, float *);

void __wrap_sa_ftrv(const float *m, const float *v, float *out)
{
    uint32x4_t largest = vreinterpretq_u32_f32(vabsq_f32(vld1q_f32(v)));
    for (int i = 0; i < 16; i += 4)
        largest = vmaxq_u32(largest, vreinterpretq_u32_f32(vabsq_f32(vld1q_f32(m+i))));
    if (vmaxvq_u32(largest) >= 0x7f800000) {
        __real_sa_ftrv(m, v, out);
        return;
    }
    unsigned saved = fp_read();
    fp_write(3u << 22);  /* truncate, accept subnormal inputs */
    float64x2_t low, high;
    for (int i = 0; i < 4; i++) {
        float32x4_t col = vld1q_f32(m + 4*i);
        double x = v[i];
        float64x2_t a = vmulq_n_f64(vcvt_f64_f32(vget_low_f32(col)), x);
        float64x2_t b = vmulq_n_f64(vcvt_high_f64_f32(col), x);
        low = i ? vaddq_f64(low, a) : a;
        high = i ? vaddq_f64(high, b) : b;
    }
    uint32x4_t bits = vreinterpretq_u32_f32(vcombine_f32(vcvt_f32_f64(low), vcvt_f32_f64(high)));
    /* Flush subnormal outputs only, preserving the sign of zero. */
    uint32x4_t tiny = vceqzq_u32(vandq_u32(bits, vdupq_n_u32(0x7f800000)));
    bits = vbicq_u32(bits, vandq_u32(tiny, vdupq_n_u32(0x007fffff)));
    vst1q_f32(out, vreinterpretq_f32_u32(bits));
    fp_write(saved);
}

float __real_sa_fipr(const float *, const float *);

float __wrap_sa_fipr(const float *a, const float *b)
{
    uint32x4_t largest = vmaxq_u32(vreinterpretq_u32_f32(vabsq_f32(vld1q_f32(a))),
                                   vreinterpretq_u32_f32(vabsq_f32(vld1q_f32(b))));
    if (vmaxvq_u32(largest) >= 0x7f800000) return __real_sa_fipr(a, b);
    unsigned saved = fp_read();
    fp_write(3u << 22);
    double sum = (double)a[0] * b[0];
    for (int i = 1; i < 4; i++) sum += (double)a[i] * b[i];
    float result = (float)sum;
    /* Complete the conversion before restoring the caller's FPCR. */
    __asm__ volatile("" : "+w"(result));
    fp_write(saved);
    uint32_t bits;
    __builtin_memcpy(&bits, &result, sizeof bits);
    if (!(bits & 0x7f800000)) bits &= 0x80000000;
    __builtin_memcpy(&result, &bits, sizeof result);
    return result;
}
