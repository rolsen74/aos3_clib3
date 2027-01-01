#include "interface.h"

extern int clib3_runtime_main(const struct Clib3Application *);
static const void *const runtime_vectors[];

/* The image packer finds this entry table by name. */
const struct RuntimeImage clib3_runtime_image = {
    clib3_runtime_main,
    runtime_vectors
};

/* Use assembler aliases so compiler builtins retain their proper declarations. */
#define CLIB3_FUNCTION(name) extern void export_##name(void) __asm__("_" #name);
#define CLIB3_DATA(name) extern unsigned char data_##name __asm__("_" #name);
#include "exports.def"
#undef CLIB3_FUNCTION
#undef CLIB3_DATA

static const void *const runtime_vectors[] __attribute__((section(".rodata.clib3_vectors"))) = {
#define CLIB3_FUNCTION(name) export_##name,
#define CLIB3_DATA(name) &data_##name,
#include "exports.def"
#undef CLIB3_FUNCTION
#undef CLIB3_DATA
};
