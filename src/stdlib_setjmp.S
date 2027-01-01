/*
 * $Id: stdlib_setjmp.c,v 1.6 2010-10-20 13:50:17 obarthel Exp $
 *
 * :ts=4
 *
 * Portable ISO 'C' (1994) runtime library for the Amiga computer
 * Copyright (c) 2002-2015 by Olaf Barthel <obarthel (at) gmx.net>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Neither the name of Olaf Barthel nor the names of contributors
 *     may be used to endorse or promote products derived from this
 *     software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/* The jmp_buf starts with the return address and integer registers.
   The optional FP register image starts at byte 64. Read the FPU flags
   from ExecBase.AttnFlags before executing any FPU instructions. */

#define EXEC_BASE_ADDRESS 4
#define EXEC_ATTN_FLAGS_LOW 297
#define ATTN_68881_BIT 4
#define ATTN_FPU40_BIT 6

	.text
	.p2align 1
	.globl _setjmp
_setjmp:
	move.l %a0,-(%sp)
	move.l (8,%sp),%a0
	move.l (4,%sp),(%a0)
	movem.l %d1-%d7/%a0-%a6,(4,%a0)
	move.l (%sp)+,(32,%a0)
	move.l %sp,(60,%a0)
	move.l EXEC_BASE_ADDRESS,%a1
	btst #ATTN_68881_BIT,(EXEC_ATTN_FLAGS_LOW,%a1)
	bne .Lsetjmp_save_fp
	btst #ATTN_FPU40_BIT,(EXEC_ATTN_FLAGS_LOW,%a1)
	beq .Lsetjmp_saved
.Lsetjmp_save_fp:
	/* fmovem.x %fp0-%fp7,(64,%a0), for assemblers without 68881 support. */
	.short 0xf228,0xf0ff,64
.Lsetjmp_saved:
	moveq #0,%d0
	rts

	.text
	.p2align 1
	.globl _longjmp
_longjmp:
	move.l (4,%sp),%a0
	move.l (8,%sp),%d0
	bne .Llongjmp_status
	moveq #1,%d0
.Llongjmp_status:
	move.l EXEC_BASE_ADDRESS,%a1
	btst #ATTN_68881_BIT,(EXEC_ATTN_FLAGS_LOW,%a1)
	bne .Llongjmp_restore_fp
	btst #ATTN_FPU40_BIT,(EXEC_ATTN_FLAGS_LOW,%a1)
	beq .Llongjmp_restored
.Llongjmp_restore_fp:
	/* fmovem.x (64,%a0),%fp0-%fp7. */
	.short 0xf228,0xd0ff,64
.Llongjmp_restored:
	movem.l (4,%a0),%d1-%d7
	movem.l (36,%a0),%a1-%a7
	move.l (%a0),(%sp)
	move.l (32,%a0),%a0
	rts
