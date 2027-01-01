#ifndef CLIB3_SHARED_INTERFACE_H
#define CLIB3_SHARED_INTERFACE_H

#define CLIB3_LIBRARY_VERSION 1
#define CLIB3_RUN_VECTOR 30

struct WBStartup;
struct ExecBase;
struct DosLibrary;

typedef void (*Clib3Callback)(void);

struct Clib3Application {
    int (*main)(int, char **);
    Clib3Callback configure;
    const Clib3Callback *constructors;
    const Clib3Callback *destructors;
    struct WBStartup *workbench;
    void (*set_bases)(struct ExecBase *, struct DosLibrary *);
};

#endif
