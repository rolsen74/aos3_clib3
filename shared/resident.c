#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/memory.h>
#include <proto/exec.h>

#include "interface.h"
#include "version.h"

struct Clib3Base {
    struct Library library;
    struct ExecBase *exec;
    BPTR segments;
};

extern unsigned char data_template[] __asm("__sdata");
extern unsigned char data_size[] __asm("___data_size");
extern const ULONG data_fixups[] __asm("___datadata_relocs");
extern LONG run_context(APTR data, const struct Clib3Application *application);
extern const ULONG clib3_abi;
extern const APTR clib3_vectors[];

static char name[] = CLIB3_LIBRARY_NAME;
static const char version_tag[] = "$VER: " CLIB3_LIBRARY_ID;
#define LIBRARY_ID (version_tag + sizeof("$VER: ") - 1)

LONG _start(void) { return -1; }

static struct Clib3Base *init(struct Clib3Base *base __asm("d0"), BPTR segments __asm("a0"), struct ExecBase *exec __asm("a6"))
{
    base->library.lib_Node.ln_Type = NT_LIBRARY;
    base->library.lib_Node.ln_Name = (STRPTR)name;
    base->library.lib_Flags = LIBF_CHANGED | LIBF_SUMUSED;
    base->library.lib_Version = CLIB3_LIBRARY_VERSION;
    base->library.lib_Revision = CLIB3_LIBRARY_REVISION;
    base->library.lib_IdString = (APTR)LIBRARY_ID;
    base->exec = exec;
    base->segments = segments;
    return base;
}

struct Clib3Base *clib3_open(struct Clib3Base *base __asm("a6"))
{
    if (base->library.lib_OpenCnt == 0xffffU)
        return NULL;

    ++base->library.lib_OpenCnt;
    base->library.lib_Flags &= ~LIBF_DELEXP;
    return base;
}

BPTR clib3_expunge(struct Clib3Base *base __asm("a6"))
{
    struct ExecBase *SysBase = base->exec;
    BPTR segments = base->segments;
    if (base->library.lib_OpenCnt) {
        base->library.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    Remove(&base->library.lib_Node);
    FreeMem((UBYTE *)base - base->library.lib_NegSize, base->library.lib_NegSize + base->library.lib_PosSize);
    return segments;
}

BPTR clib3_close(struct Clib3Base *base __asm("a6"))
{
    if (--base->library.lib_OpenCnt == 0 && (base->library.lib_Flags & LIBF_DELEXP))
        return clib3_expunge(base);
    return 0;
}

LONG clib3_reserved(void) { return 0; }

LONG clib3_run(struct Clib3Base *base __asm("a6"), const struct Clib3Application *application __asm("a0"),
               ULONG abi __asm("d0"), BOOL *started __asm("a1"))
{
    struct ExecBase *SysBase = base->exec;
    ULONG size = (ULONG)data_size;
    ULONG i;
    LONG result;
    UBYTE *data;

    *started = FALSE;
    if (abi != clib3_abi || !application || !application->main || size < sizeof(ULONG))
        return 20;

    data = AllocMem(size, MEMF_PUBLIC);
    if (!data)
        return 20;
    /* amiga_bss stores initialized data and zero fill in one data Hunk. */
    CopyMem(data_template, data, size);
    for (i = 1; i <= data_fixups[0]; ++i) {
        ULONG offset = data_fixups[i];
        if (offset > size - sizeof(ULONG) || (offset & 1)) {
            FreeMem(data, size);
            return 20;
        }
        *(ULONG *)(data + offset) += (ULONG)data - (ULONG)data_template;
    }
    *started = TRUE;
    result = run_context(data, application);
    FreeMem(data, size);
    return result;
}

static const struct {
    ULONG size;
    const APTR *vectors;
    APTR data;
    APTR init;
} init_table = { sizeof(struct Clib3Base), clib3_vectors, 0, init };

const struct Resident resident = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1), RTF_AUTOINIT, CLIB3_LIBRARY_VERSION, NT_LIBRARY, 0,
    (STRPTR)name, (STRPTR)LIBRARY_ID, (APTR)&init_table
};
