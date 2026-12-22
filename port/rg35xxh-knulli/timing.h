#ifndef JSR_TIMING_H
#define JSR_TIMING_H
#include <stdint.h>
#include <time.h>

struct frame_timing {
    uint64_t prepare, draw, swap, sort, texture;
    unsigned draws, vertices, uploads;
};
extern struct frame_timing timing;
static inline uint64_t stamp(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
#endif
