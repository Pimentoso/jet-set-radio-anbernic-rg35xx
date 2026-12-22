#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "../runtime/port.h"

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "failed: %s\n", #expr); exit(1); } } while (0)
extern void abi_select(void *, int);
extern int abi_table(void *, unsigned);
extern int abi_guest(void *, int);
extern float abi_float(void *, float);
extern void *FUN_8c013c10(void *, int);
static int calls;

static void destroy(void *element, int flag)
{
    CHECK((uintptr_t)element == 0xac001008u - 4 * calls && flag == -1);
    calls++;
}

static int sum(int a,int b,int c,int d,int e,int f,int g,int h,int i,int j)
{
    CHECK(a==1 && b==2 && c==3 && d==4 && e==5 && f==6 && g==7 && h==8 && i==9 && j==42);
    return i + j;
}

static float scale(float x) { return x * 2; }

int abi_variadic(int count, ...)
{
    va_list ap;
    va_start(ap, count);
    CHECK(count == 3 && va_arg(ap, int) == 42 && va_arg(ap, double) == 2.5 && va_arg(ap, int) == 9);
    va_end(ap);
    return 73;
}

const struct port_entry port_table[] = {
    {0x8c002000, destroy, "destroy", 0},
    {0x8c003000, sum, "sum", 0},
    {0x8c004000, scale, "scale", 0},
};
const unsigned port_table_size = sizeof port_table / sizeof *port_table;

/* The fixture must never free the array or fall back to interpretation. */
int FUN_8c0139d4(int a) { abort(); }
float interp_f0;
int interp_call(uint32_t addr, int a,int b,int c,int d,int e,int f,int g,int h,
                float i,float j,float k,float l,float m,float n,float o,float p) { abort(); }

void check_abi(void)
{
    volatile uint32_t *ram = (void *)guest_addr(PORT_RAM);
    CHECK(abi_table((void *)0x8c000000, 2) == 23);
    CHECK(ram[0] == 0x8c013c10);
    ram[1] = 0xdeadbeef;
    abi_select((void *)0x8c000000, 0);
    CHECK(ram[0] == 0x8c23a36e && ram[1] == 0xdeadbeef);
    abi_select((void *)0x8c000000, 1);
    CHECK(ram[0] == 0x8c23a674 && ram[1] == 0xdeadbeef);
    ram[0] = 0xac001000;
    ram[1] = 4;
    ram[2] = 4;
    ram[3] = 0x0c002000;
    ram[4] = 3;
    CHECK(FUN_8c013c10((void *)0x8c000000, 0) == (void *)0x8c000000);
    CHECK(calls == 3 && ram[4] == 0 && ram[3] == 0x0c002000);

    ram[4] = 0xac001000;
    ram[5] = 0x8c003000;
    ram[6] = 0xac004000;
    ram[8] = 0xdeadbeef;
    ram[0x1000/4] = 42;
    CHECK(abi_guest((void *)0x0c000000, 1) == 51);
    CHECK(*(volatile int *)guest_addr(0x8c2eb97c) == 51);
    CHECK(ram[7] >= 0x20000000 && ram[7] < 0x20800000 && ram[8] == 0xdeadbeef);
    CHECK(ram[0x1000/4] == 73);
    CHECK(abi_float((void *)0x8c000010, 1.5f) == 3.25f);
    puts("guest layout, game callback, stack arguments, variadic and float calls PASS");
}
