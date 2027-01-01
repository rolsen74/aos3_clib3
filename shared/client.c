#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <intuition/intuition.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#include "interface.h"

#define STRINGIFY_VERSION_(version) #version
#define STRINGIFY_VERSION(version) STRINGIFY_VERSION_(version)
#define REQUIRED_VERSION "version " STRINGIFY_VERSION(CLIB3_LIBRARY_VERSION) " or newer"

struct Library *Clib3Base;
struct ExecBase *SysBase __attribute__((weak));
struct DosLibrary *DOSBase __attribute__((weak));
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

static void set_bases(struct ExecBase *exec, struct DosLibrary *dos)
{
    SysBase = exec;
    DOSBase = dos;
}

static void show_startup_error(struct ExecBase *SysBase, const struct Process *process, const char *message, LONG length)
{
    if (process->pr_CLI) {
        struct DosLibrary *DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 0);
        if (DOSBase) {
            BPTR output = process->pr_CES;
            if (!output)
                output = Output();
            if (output) {
                Write(output, (APTR)message, length);
                Write(output, (APTR)"\n", 1);
            }
            CloseLibrary((struct Library *)DOSBase);
        }
    } else {
        struct Library *IntuitionBase = OpenLibrary((CONST_STRPTR)"intuition.library", 37);
        if (IntuitionBase) {
            struct EasyStruct requester = {
                sizeof(requester), 0, (STRPTR)"Startup error", (STRPTR)message, (STRPTR)"OK"
            };
            EasyRequestArgs(NULL, &requester, NULL, NULL);
            CloseLibrary(IntuitionBase);
        }
    }
}

int _start(void)
{
    static const char missing[] = "Cannot open clib3.library (" REQUIRED_VERSION " required).\n"
                                  "Copy clib3.library from the SDK to LIBS:";
    static const char incompatible[] = "Cannot start with the installed clib3.library.\n"
                                       "Use the library from the same SDK build (" REQUIRED_VERSION ").";
    struct Process *process;
    struct Clib3Application application = { main, clib3_configure, __CTOR_LIST__, __DTOR_LIST__, NULL, set_bases };
    BOOL started = FALSE;
    int result = 20;

    SysBase = *(struct ExecBase **)4;
    process = (struct Process *)FindTask(NULL);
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
        if (!started)
            show_startup_error(SysBase, process, incompatible, sizeof(incompatible) - 1);
    } else {
        show_startup_error(SysBase, process, missing, sizeof(missing) - 1);
    }

    if (application.workbench) {
        Forbid();
        ReplyMsg((struct Message *)application.workbench);
    }
    return result;
}
