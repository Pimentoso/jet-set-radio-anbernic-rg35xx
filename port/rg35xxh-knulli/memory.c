#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <unistd.h>
#include "../runtime/linux_arm64_memory.h"

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "failed: %s\n", #expr); exit(1); } } while (0)

static int ran;
static void check_stack(void)
{
    volatile uint32_t local = 42;
    uint32_t guest = (uint32_t)(uintptr_t)&local;
    CHECK(guest >= 0x20000000 && guest < 0x20800000);
    CHECK(guest_addr(guest) == (uintptr_t)&local);
#ifdef CHECK_GUEST_ABI
    extern void check_abi(void);
    check_abi();
#endif
    ran = 1;
}

int main(void)
{
    CHECK(guest_addr(0) == 0x100000000ULL);
    CHECK(guest_addr(0x8c000000) == 0x38c000000ULL);
    int fd = memfd_create("ram", 0);
    CHECK(fd >= 0 && ftruncate(fd, PORT_RAM_SIZE) == 0);
    uint32_t aliases[] = {PORT_RAM, 0x8c000000, 0xac000000};
    volatile uint32_t *ram[3];
    for (int i = 0; i < 3; ++i) {
        ram[i] = map_guest_arm64(aliases[i], PORT_RAM_SIZE, fd, PROT_READ | PROT_WRITE);
        CHECK(ram[i] != MAP_FAILED);
    }
    close(fd);
    *ram[1] = 123;
    CHECK(map_guest_arm64(PORT_RAM, PORT_RAM_SIZE, -1, PROT_READ) == MAP_FAILED && errno == EEXIST);
    CHECK(*ram[0] == 123 && *ram[2] == 123);
    volatile unsigned char *rom = map_guest_arm64(0, 0x220000, -1, PROT_READ);
    CHECK(rom != MAP_FAILED && rom[0] == 0 && rom[0x21ffff] == 0);

    ucontext_t host, game;
    CHECK(getcontext(&game) == 0);
    game.uc_stack.ss_size = 0x800000;
    game.uc_stack.ss_sp = map_guest_arm64(0x20000000, game.uc_stack.ss_size, -1, PROT_READ | PROT_WRITE);
    CHECK(game.uc_stack.ss_sp != MAP_FAILED);
    game.uc_stack.ss_flags = 0;
    game.uc_link = &host;
    makecontext(&game, check_stack, 0);
    CHECK(swapcontext(&host, &game) == 0 && ran);
    puts("RAM aliases, collision, ROM reads and stack PASS");
}
