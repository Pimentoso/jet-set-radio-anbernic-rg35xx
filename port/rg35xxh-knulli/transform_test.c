#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "float_env.h"
#include "play_math.h"

void __real_sa_ftrv(const float *, const float *, float *);
float __real_sa_fipr(const float *, const float *);
static uint32_t random_word(void)
{
    static uint32_t x = 777;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

int main(void)
{
    const uint32_t special[] = {0, 0x80000000, 1, 0x7fffff, 0x800000, 0x3f800000,
                                0xbf800000, 0x7f7fffff, 0x7f800000, 0xffc12345};
    for (int i = 0; i < 500000; i++) {
        float inputs[20], ref[4], result[4];
        for (int k = 0; k < 20; k++) {
            uint32_t x = random_word();
            if (i % 3 == 0) x = special[x % 10];
            if (i % 3 == 1) x = (x & 0x807fffff) | ((120 + x % 15) << 23);
            memcpy(inputs+k, &x, 4);
        }
        if (i % 7 == 0) inputs[17] = -inputs[16], memcpy(inputs+4, inputs, 16);
        unsigned mode = i & 1 ? FP_GAME : FP_HOST;
        fp_write(mode);
        float dot = __real_sa_fipr(inputs, inputs+16);
        float got = sa_fipr(inputs, inputs+16);
        if (fp_read() != mode || memcmp(&dot, &got, sizeof got)) {
            fprintf(stderr, "FIPR mismatch at %d\n", i);
            return 1;
        }
        __real_sa_ftrv(inputs, inputs+16, ref);
        sa_ftrv(inputs, inputs+16, result);
        if (fp_read() != mode || memcmp(ref, result, sizeof ref)) {
            fprintf(stderr, "FTRV mismatch at %d\n", i);
            return 1;
        }
    }
    puts("500000 FIPR, FTRV results and FPCR checks passed");
}
