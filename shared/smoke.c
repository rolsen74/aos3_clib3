#include <ctype.h>
#include <errno.h>
#include <dos.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "interface.h"

extern struct Library *Clib3Base;
extern const ULONG clib3_client_abi;
typedef LONG (*Run)(struct Library *base __asm("a6"), const struct Clib3Application *application __asm("a0"),
                    ULONG abi __asm("d0"), BOOL *started __asm("a1"));

static void *outer_allocation;
static int *outer_errno;
static FILE *outer_stdout;
static jmp_buf outer_jump;
static int cleanup_count;
static int constructor_ran;

static unsigned int requested_stack(void)
{
    return 0;
}

void clib3_configure(void)
{
    __get_default_stack_size = requested_stack;
}

__attribute__((constructor))
static void initialize(void)
{
    FILE *stream = stdout;
    constructor_ran = stream != NULL && __get_default_stack_size == requested_stack;
}

__attribute__((destructor))
static void finalize(void)
{
    puts("outer destructor OK");
}

static void cleanup(void)
{
    ++cleanup_count;
}

static int inner(int argc, char **argv)
{
    void *allocation = malloc(37);
    if (argc != 2 || strcmp(argv[1], "smoke") != 0 || !allocation ||
        allocation == outer_allocation || &errno == outer_errno ||
        errno == 77 || stdout == outer_stdout)
        return 5;
    errno = 38;
    free(allocation);
    if (atexit(cleanup) != 0)
        return 6;
    puts("inner context OK");
    return 0;
}

static int run_nested(void)
{
    static const Clib3Callback no_callbacks[] = { NULL, NULL };
    const struct Clib3Application application = { inner, NULL, no_callbacks, no_callbacks, NULL, NULL };
    BOOL started;
    int result;

    result = ((Run)((UBYTE *)Clib3Base - CLIB3_RUN_VECTOR))(Clib3Base, &application, clib3_client_abi, &started);
    return started ? result : 20;
}

static int compare(const void *left, const void *right)
{
    if (&errno != outer_errno)
        abort();
    return *(const int *)left - *(const int *)right;
}

int main(int argc, char **argv)
{
    char text[24];
    int values[] = { 2, 1, 3 };
    outer_allocation = malloc(53);
    outer_errno = &errno;
    outer_stdout = stdout;
    if (!SysBase || !DOSBase || !outer_allocation || !outer_stdout || argc != 2 || !constructor_ran || !isalpha(argv[1][0]))
        return 10;
    errno = 77;
    if (run_nested() || &errno != outer_errno || errno != 77 ||
        stdout != outer_stdout || cleanup_count != 1)
        return 15;
    free(outer_allocation);
    qsort(values, 3, sizeof(values[0]), compare);
    if (values[0] != 1 || values[1] != 2 || values[2] != 3)
        return 16;
    if (setjmp(outer_jump) == 0)
        longjmp(outer_jump, 1);
    if (snprintf(text, sizeof(text), "%d %.2f", 17, 1.25) != 7 || strcmp(text, "17 1.25") != 0)
        return 19;
    puts("outer context OK");
    return 0;
}
