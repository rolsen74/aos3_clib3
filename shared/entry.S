    .text
    .globl _entry
_entry:
    move.l #__start,%a0
    jmp (%a0)

    .section .list___CTOR_LISA__,"ax"
    .globl ___CTOR_LIST__
___CTOR_LIST__:
    .long 0
    .section .list___CTOR_LIST__.end,"ax"
    .long 0

    .section .list___DTOR_LISA__,"ax"
    .globl ___DTOR_LIST__
___DTOR_LIST__:
    .long 0
    .section .list___DTOR_LIST__.end,"ax"
    .long 0
