#include <exec/types.h>

#include "interface.h"

extern int _main(void);
extern BOOL __is_resident;
const struct Clib3Application *__clib3_application;

int clib3_runtime_main(const struct Clib3Application *application)
{
    /* A detached process would outlive the caller's runtime data and code reference. */
    __is_resident = TRUE;
    __clib3_application = application;
    return _main();
}

int main(int argc, char **argv)
{
    return __clib3_application->main(argc, argv);
}
