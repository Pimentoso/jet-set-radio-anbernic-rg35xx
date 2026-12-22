/* Included by bios.c for KNULLI only. The PAL V1.002 dump is a three-track
   raw GDI. Reuse the same open tracks for the boot image and GD-ROM I/O. */
#include <SDL2/SDL_stdinc.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

static int gd_open(const char *gdi)
{
    static const int lba[] = {0, 6835, 45000};
    static const int sectors[] = {6835, 6100, 504150};
    char line[1200], path[1600];
    const char *slash = strrchr(gdi, '/');
    size_t prefix = slash ? (size_t)(slash + 1 - gdi) : 0;
    if (gd_ntracks) return gd_ntracks; /* port_bios_install after boot */
    FILE *g = fopen(gdi, "r");
    if (!g) {
        perror(gdi);
        return 0;
    }
    int count;
    char extra;
    if (!fgets(line, sizeof line, g) || sscanf(line, "%d %c", &count, &extra) != 1 || count != 3)
        goto invalid;
    for (int i = 0; i < 3; i++) {
        struct gd_track *t = &gd_track[i];
        int pos = 0, offset;
        if (!fgets(line, sizeof line, g) ||
            sscanf(line, "%d %d %d %d %n", &t->number, &t->lba, &t->type, &t->size, &pos) != 4 ||
            t->number != i + 1 || t->lba != lba[i] || t->type != (i == 1 ? 0 : 4) || t->size != 2352)
            goto invalid;
        char *name = line + pos;
        char *end = *name == '"' ? strchr(++name, '"') : strpbrk(name, " \t");
        if (!end || end == name || sscanf(end + 1, "%d %c", &offset, &extra) != 1 || offset)
            goto invalid;
        *end = 0;
        if (strpbrk(name, "/\\") || prefix + strlen(name) >= sizeof path)
            goto invalid;
        memcpy(path, gdi, prefix);
        strcpy(path + prefix, name);
        int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
        struct stat st;
        if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode) ||
            st.st_size != (long)sectors[i] * t->size || !(t->f = fdopen(fd, "rb"))) {
            if (fd >= 0) close(fd);
            fprintf(stderr, "Missing or incorrect size for track %d: %s\n", i + 1, name);
            goto invalid;
        }
        t->sectors = sectors[i];
        gd_ntracks++;
    }
    fclose(g);
    return gd_ntracks;

invalid:
    fclose(g);
    while (gd_ntracks) fclose(gd_track[--gd_ntracks].f);
    fprintf(stderr, "Expected Jet Set Radio Europe PAL V1.002, three raw tracks beside %s\n", gdi);
    return 0;
}

static int gd_read(uint32_t fad, uint32_t count, void *dst);

int knulli_boot_disc(const char *gdi, void *out, size_t capacity)
{
    /* tools/1-2-baseline/gdi_read.py lists this extent in the PAL root.
       Check the revision before handing its data to the compiled code. */
    enum { LBA = 547327, SIZE = 3082976, FULL = SIZE / 2048 };
    unsigned char tail[2048];
    if (capacity < SIZE || !gd_open(gdi)) return 0;
    if (!gd_read(LBA + 150, FULL, out) || !gd_read(LBA + 150 + FULL, 1, tail)) {
        fprintf(stderr, "Could not read JET_PAL.BIN from track 3\n");
        return 0;
    }
    memcpy((unsigned char *)out + FULL * 2048, tail, SIZE % 2048);
    if (SDL_crc32(0, out, SIZE) != 0x2b16c5efu) {
        fprintf(stderr, "Wrong or damaged JET_PAL.BIN. Use the Europe PAL V1.002 disc.\n");
        return 0;
    }
#ifndef PORT_KNULLI_RELEASE
    fprintf(stderr, "Loaded JET_PAL.BIN from %s (PAL V1.002)\n", gdi);
#endif
    return 1;
}
