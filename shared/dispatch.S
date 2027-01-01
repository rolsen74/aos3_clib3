    .text
    .p2align 1
    .set vector_index,0

    .macro clib3_function symbol
    .globl \symbol
\symbol:
    move.l #vector_index,-(%sp)
    bra .Ldispatch
    .set vector_index,vector_index+1
    .endm

    .macro clib3_data symbol
    .globl \symbol
\symbol:
    move.l #vector_index,-(%sp)
    jsr _clib3_resolve_vector
    lea (4,%sp),%sp
    move.l %d0,%a0
    rts
    .set vector_index,vector_index+1
    .endm

    /* Resolve the entry, then tail-call with the original arguments. */
.Ldispatch:
    movem.l %d0-%d1/%a0-%a1,-(%sp)
    move.l 16(%sp),-(%sp)
    jsr _clib3_resolve_vector
    lea (4,%sp),%sp
    move.l %d0,16(%sp)
    /* Set the condition codes before restoring the caller's data registers. */
    move.l %d0,%d0
    movem.l (%sp)+,%d0-%d1/%a0-%a1
    beq .Lunattached
    rts
.Lunattached:
    lea (4,%sp),%sp
    moveq #0,%d0
    moveq #0,%d1
    suba.l %a0,%a0
    rts

#define CLIB3_FUNCTION(name) clib3_function _clib3_vector_##name
#define CLIB3_DATA(name) clib3_data _clib3_vector_data_##name
#include "exports.def"
