    .text
    .globl _run_context
_run_context:
    move.l %a4,-(%sp)
    move.l 8(%sp),%a4
    lea 0x7ffe(%a4),%a4
    move.l 12(%sp),-(%sp)
    jsr _clib3_runtime_main
    addq.l #4,%sp
    move.l (%sp)+,%a4
    rts
    .globl ___get_a4
___get_a4:
    move.l %a4,%d0
    rts
    .globl ___set_a4
___set_a4:
    move.l 4(%sp),%a4
    rts
