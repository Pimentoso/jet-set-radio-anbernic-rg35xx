/* Compile with the same ILP32 frontend and lowering pass as the game. */
struct record {
    int *value;
    int (*sum)(int, int, int, int, int, int, int, int, int, int);
    float (*scale)(float);
    int *saved;
};
typedef char check_size[sizeof(struct record) == 16 ? 1 : -1];

extern int abi_variadic(int count, ...);
extern int LanguageID;

int abi_guest(struct record *records, int index)
{
    struct record *r = records + index;
    volatile int local = *r->value;
    r->saved = (int *)&local;
    LanguageID = r->sum(1,2,3,4,5,6,7,8,9,local);
    *r->value = abi_variadic(3, local, 2.5, 9);
    return LanguageID;
}

float abi_float(struct record *r, float input)
{
    return r->scale(input) + 0.25f;
}

extern void *FUN_8c013c10(void *, int);
int abi_table(void *(**slot)(void *, int), unsigned index)
{
    static const int values[] = {7, 11, 23, 42};
    *slot = FUN_8c013c10;
    return values[index];
}

/* The studio renderer selects one of two callbacks before storing it. */
extern int FUN_8c23a36e(int, int, int, int);
extern int FUN_8c23a674(int, int, int, int);
void abi_select(int (**slot)(int, int, int, int), int alternate)
{
    *slot = alternate ? FUN_8c23a674 : FUN_8c23a36e;
}
