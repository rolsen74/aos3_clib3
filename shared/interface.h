#ifndef CLIB3_SHARED_INTERFACE_H
#define CLIB3_SHARED_INTERFACE_H

#define CLIB3_FIRST_RUNTIME_LVO 36

#ifndef __ASSEMBLER__
enum Clib3VectorIndex {
    CLIB3_VECTOR_OPEN,
    CLIB3_VECTOR_CLOSE,
    CLIB3_VECTOR_EXPUNGE,
    CLIB3_VECTOR_RESERVED,
    CLIB3_VECTOR_RUN,
    CLIB3_VECTOR_FIRST_RUNTIME
};

#define CLIB3_RUN_VECTOR (6 * (CLIB3_VECTOR_RUN + 1))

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

struct RuntimeImage {
    int (*run)(const struct Clib3Application *);
    const void *const *vectors;
};

#endif
#endif
