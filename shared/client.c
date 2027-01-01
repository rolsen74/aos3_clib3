#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/exec.h>

#include "interface.h"

struct Library *Clib3Base;
extern const ULONG clib3_client_abi;
extern int main(int, char **);
extern const Clib3Callback __CTOR_LIST__[];
extern const Clib3Callback __DTOR_LIST__[];

typedef LONG (*Run)(struct Library *base __asm("a6"), const struct Clib3Application *application __asm("a0"),
                    ULONG abi __asm("d0"), BOOL *started __asm("a1"));

static int run_application(const struct Clib3Application *application, BOOL *started)
{
    return ((Run)((UBYTE *)Clib3Base - CLIB3_RUN_VECTOR))(Clib3Base, application, clib3_client_abi, started);
}

void __attribute__((weak)) clib3_configure(void)
{
}

int _start(void)
{
    struct ExecBase *SysBase = *(struct ExecBase **)4;
    struct Process *process = (struct Process *)FindTask(NULL);
    struct Clib3Application application = { main, clib3_configure, __CTOR_LIST__, __DTOR_LIST__, NULL };
    BOOL started;
    int result = 20;

    if (!process->pr_CLI) {
        struct MsgPort *port = &process->pr_MsgPort;
        WaitPort(port);
        application.workbench = (struct WBStartup *)GetMsg(port);
    }

    Clib3Base = OpenLibrary((CONST_STRPTR)"clib3.library", CLIB3_LIBRARY_VERSION);
    if (Clib3Base) {
        if (Clib3Base->lib_NegSize >= CLIB3_RUN_VECTOR)
            result = run_application(&application, &started);
        CloseLibrary(Clib3Base);
        Clib3Base = NULL;
    }

    if (application.workbench) {
        Forbid();
        ReplyMsg((struct Message *)application.workbench);
    }
    return result;
}
