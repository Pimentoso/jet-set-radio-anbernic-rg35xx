/* Linked only into the local validation executable via GNU ld --wrap. */
#include <stdio.h>
#include <stdlib.h>
#include "../runtime/port.h"

static FILE *capture(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    return f;
}

int __real_player_anim_update(int);
int __wrap_player_anim_update(int actor)
{
    const uint32_t *p = (void *)guest_addr(actor);
    if (p[1] == 0x6a && p[6]) {
        static FILE *trace;
        if (!trace) trace = capture("/capture/player.txt");
        const uint32_t *pad = (void *)guest_addr(p[6] + 0x6c);
        fprintf(trace, "%08x %u %08x %08x %08x %08x\n",
                pad[1], pad[3], p[27], p[46], p[47], p[48]);
        fflush(trace);
    }
    return __real_player_anim_update(actor);
}

void __real_port_mix(int16_t *, int);
void __wrap_port_mix(int16_t *samples, int frames)
{
    static FILE *pcm;
    __real_port_mix(samples, frames);
    if (!pcm) pcm = capture("/capture/music.s16le");
    if (fwrite(samples, 4, frames, pcm) != (size_t)frames || fflush(pcm)) {
        perror("music capture");
        exit(2);
    }
}

/* PAL New Game comic. Only the validation binary reads these guest fields.
   The action table is _jtActionGet's. See FUN_8c0515a4 and FUN_8c02ed40. */
static uint32_t guest_word(uint32_t address)
{
    return *(const uint32_t *)guest_addr(address);
}

extern unsigned long port_frames;
void __real_port_frame_end(void);
void __wrap_port_frame_end(void)
{
    uint32_t comic = guest_word(0x8c2e8e14 + 4 * 0x8be);
    uint32_t sound = guest_word(0x8c2e8e14 + 4 * 0x298);
    if (comic && sound && guest_word(comic + 8) == 0x8c0515a4 &&
        guest_word(comic + 0x70) == 29) {
        uint32_t player = guest_word(sound + 0x15c);
        uint32_t handle = player ? guest_word(player) : 0;
        if (handle) {
            static FILE *story;
            if (!story) story = capture("/capture/intro.txt");
            fprintf(story, "%lu %u %u %u\n", port_frames, guest_word(comic + 0x6c),
                    guest_word(sound + 0x90), (guest_word(handle) >> 8) & 255);
            fflush(story);
        }
    }
    __real_port_frame_end();
}
