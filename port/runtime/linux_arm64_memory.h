#ifndef LINUX_ARM64_MEMORY_H
#define LINUX_ARM64_MEMORY_H

#include <errno.h>
#include <sys/mman.h>
#include "port.h"

/* Keep the host's null guard and ASLR. Reject relocation even on kernels
   which ignore MAP_FIXED_NOREPLACE and treat the address as a hint. */
static inline void *map_guest_arm64(uint32_t addr, size_t size, int fd, int prot)
{
    void *base = (void *)guest_addr(addr);
    int flags = fd < 0 ? MAP_PRIVATE | MAP_ANONYMOUS : MAP_SHARED;
    void *p = mmap(base, size, prot, flags | MAP_FIXED_NOREPLACE, fd, 0);
    if (p != MAP_FAILED && p != base) {
        munmap(p, size);
        errno = EEXIST;
        return MAP_FAILED;
    }
    return p;
}
#endif
