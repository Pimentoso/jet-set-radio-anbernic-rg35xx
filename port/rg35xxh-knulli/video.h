#ifndef JSR_KNULLI_VIDEO_H
#define JSR_KNULLI_VIDEO_H
#include <stdint.h>
void video_wait(void);
void video_upload(unsigned *texture, uint32_t *pixels, int w, int h);
void video_target(uint32_t *pixels, int w, int h);
#endif
