#include "interface.h"

    .text
    .p2align 1
    .set vector_offset,CLIB3_FIRST_RUNTIME_LVO

    /* Enter Exec's jump slot without changing the caller's registers or stack. */
    .macro clib3_import symbol
    .globl \symbol
\symbol:
    move.l _Clib3Base,-(%sp)
    sub.l #vector_offset,(%sp)
    rts
    .set vector_offset,vector_offset+6
    .endm

#define CLIB3_FUNCTION(name) clib3_import _##name
#define CLIB3_DATA(name) clib3_import ___clib3_addr_##name
#include "exports.def"
