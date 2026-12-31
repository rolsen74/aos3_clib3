/*
 * $Id: amiga_callhooka.c,v 1.3 2006-01-08 12:04:22 obarthel Exp $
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

#if (defined(__GNUC__) && !defined(__PPC__))

/****************************************************************************/

/*
 * Call the hook entry with the hook in A0, the message in A1, and
 * the object in A2. Save A2 and A6 across the call.
 * The entry pointer is at offset 8. BSR puts the register restore
 * sequence on the stack as the hook's return address.
 */
asm(
	"\t.text\n"
	"\t.p2align 1\n"
	"\t.globl _CallHookA\n"
	"_CallHookA:\n"
	"\tmovem.l %a2/%a6,-(%sp)\n"
	"\tmove.l (12,%sp),%a0\n"
	"\tmove.l (16,%sp),%a2\n"
	"\tmove.l (20,%sp),%a1\n"
	"\tbsr.w .Lcallhooka_dispatch\n"
	"\tmovem.l (%sp)+,%a2/%a6\n"
	"\trts\n"
	".Lcallhooka_dispatch:\n"
	"\tmove.l (8,%a0),-(%sp)\n"
	"\trts\n"
);

/****************************************************************************/

#endif /* __GNUC__ && !__PPC__ */
