/* Preloaded only in the disposable Xvfb package test. Exercise the stripped
   game through SDL without adding a test or capture interface to it. */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

const Uint8 *SDL_GetKeyboardState(int *count)
{
    static Uint8 keys[SDL_NUM_SCANCODES];
    static unsigned frame;
    ++frame;
    if (count) *count = SDL_NUM_SCANCODES;
    keys[SDL_SCANCODE_RETURN] = frame - 60 < 10 || frame - 280 < 10 ||
                                frame - 340 < 10 || frame - 400 < 10;

    /* FUN_8c015b5c shuffles the title skaters. Skater 1 leaves the
       fragmented texture layout that requires Kamui to move the page. */
    if (frame == 3) {
        uint32_t *order = (void *)guest_addr(0x8c1063c4);
        for (int i = 0; i < 10; ++i) order[i] = 1;
    }
    if (frame == 600) {
        /* PAL V1.002, second 512x1024 RGB565 comic texture. Compare the
           resident source to the VRAM address encoded by its control word. */
        const uint32_t *record = (void *)guest_addr(0x8c2bc358);
        unsigned offset = (record[14] & 0xfffff) << 3;
        if (*(uint32_t *)guest_addr(0x8c1dd290) != 29 ||
            record[16] != 0x8c900040 || offset > 0x700000 ||
            memcmp((void *)guest_addr(record[16]),
                   (void *)guest_addr(0xa4000000 + offset), 0x100000)) {
            fprintf(stderr, "New Game comic texture mismatch at frame %u\n", frame);
            exit(3);
        }
        FILE *passed = fopen("/tmp/comic-ok", "w");
        if (!passed) exit(3);
        fclose(passed);
    }
    return keys;
}
