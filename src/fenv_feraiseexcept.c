/*
 * $Id: fenv_feraiseexcept.c,v 1.2 2006-01-08 12:04:22 obarthel Exp $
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

#ifndef _MATH_HEADERS_H
#include "math_headers.h"
#endif /* _MATH_HEADERS_H */

#include "fenv_m68k.h"

/****************************************************************************/

#if defined(FLOATING_POINT_SUPPORT)

/****************************************************************************/

int
feraiseexcept(int excepts)
{
#if defined(M68881_FLOATING_POINT_SUPPORT)
	unsigned int enabled = read_fpcr() & FPCR_ENABLE_MASK;
	volatile double result;
	double operand;

	/* Execute an FPU operation when the caller has enabled a trap. */
	if((excepts & FE_INVALID) && (enabled & 0x2000U))
	{
		operand = 0.0;
		__asm __volatile("fdiv%.x %0,%0\n\tfnop" : "+f" (operand));
	}
	if((excepts & FE_DIVBYZERO) && (enabled & 0x0400U))
	{
		operand = 1.0;
		__asm __volatile("fdiv%.x %1,%0\n\tfnop" : "+f" (operand) : "f" (0.0));
	}
	if((excepts & FE_OVERFLOW) && (enabled & 0x1000U))
	{
		operand = DBL_MAX;
		__asm __volatile("fmul%.x %0,%0\n\tfmove%.d %0,%1\n\tfnop" : "+f" (operand), "=m" (result));
	}
	if((excepts & FE_UNDERFLOW) && (enabled & 0x0800U))
	{
		operand = DBL_MIN;
		__asm __volatile("fmul%.x %0,%0\n\tfmove%.d %0,%1\n\tfnop" : "+f" (operand), "=m" (result));
	}
	if((excepts & FE_INEXACT) && (enabled & 0x0200U))
	{
		operand = 1.0;
		__asm __volatile("fdiv%.x %1,%0\n\tfnop" : "+f" (operand) : "f" (3.0));
	}

	write_fpsr(read_fpsr() | native_exceptions(excepts));
	return(0);
#else
	return((excepts & FE_ALL_EXCEPT) == 0 ? 0 : -1);
#endif
}

/****************************************************************************/

#endif /* FLOATING_POINT_SUPPORT */
