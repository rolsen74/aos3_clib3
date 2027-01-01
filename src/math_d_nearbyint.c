/*
 * $Id: math_nearbyint.c,v 1.3 2006-01-08 12:04:24 obarthel Exp $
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

/****************************************************************************/

#if defined(FLOATING_POINT_SUPPORT)

/****************************************************************************/

double
nearbyint(double x)
{
#if defined(__GNUC__) && (defined(IEEE_FLOATING_POINT_SUPPORT) || defined(M68881_FLOATING_POINT_SUPPORT))
	unsigned long long bits, sign, magnitude, unit, fraction;
	int exponent, round_up = 0, nearest = 1;
	ULONG high, low;

	EXTRACT_WORDS(high,low,x);
	bits = ((unsigned long long)high << 32) | low;
	sign = bits & 0x8000000000000000ULL;
	magnitude = bits ^ sign;
	exponent = (int)(magnitude >> 52) - 1023;
	if(exponent >= 52 || magnitude == 0)
		return x;

#if defined(M68881_FLOATING_POINT_SUPPORT)
	{
		int mode;

		__asm __volatile ("fmove%.l fpcr,%0" : "=d" (mode));
		mode &= 0x30;
		nearest = mode == 0;
		round_up = mode == (sign != 0 ? 0x20 : 0x30);
	}
#endif

	/* Use integer operations so rounding does not raise inexact. */
	if(exponent < 0)
		magnitude = (round_up || (nearest && magnitude > 0x3fe0000000000000ULL)) ? 0x3ff0000000000000ULL : 0;
	else
	{
		unit = 1ULL << (52 - exponent);
		fraction = magnitude & (unit - 1);
		magnitude -= fraction;
		if(fraction != 0 && (round_up ||
		   (nearest && (fraction > (unit >> 1) ||
		    (fraction == (unit >> 1) && (magnitude & unit) != 0)))))
			magnitude += unit;
	}
	bits = sign | magnitude;
	INSERT_WORDS(x,(ULONG)(bits >> 32),(ULONG)bits);
	return x;
#else
	return rint(x);
#endif
}

/****************************************************************************/

#endif /* FLOATING_POINT_SUPPORT */
