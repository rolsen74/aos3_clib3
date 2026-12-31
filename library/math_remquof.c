/*
 * $Id: math_remquof.c,v 1.3 2006-01-08 12:04:24 obarthel Exp $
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
 *
 *
 * Copyright (C) 2002 by  Red Hat, Incorporated. All rights reserved.
 *
 * Permission to use, copy, modify, and distribute this software
 * is freely granted, provided that this notice is preserved.
 */

#ifndef _MATH_HEADERS_H
#include "math_headers.h"
#endif /* _MATH_HEADERS_H */

/****************************************************************************/

#if defined(FLOATING_POINT_SUPPORT)

/****************************************************************************/

float
remquof(float x,float y,int * quo)
{
	float dividend,divisor,other_half;
	int bit,bits,x_negative;

	*quo = 0;
	if(!isfinite(x) || !isfinite(y) || y == 0.0f)
		return remainderf(x,y);

	x_negative = signbit(x);
	dividend = fabsf(x);
	divisor = fabsf(y);
	bits = 0;

	/* Removing multiples of 128 leaves the low seven quotient bits. */
	if(divisor <= FLT_MAX/128.0f)
		dividend = fmodf(dividend,128.0f*divisor);

	/* Subtract the largest fitting multiple first to keep each step exact. */
	for(bit = 1; bit < 64 && divisor <= dividend &&
	     divisor <= dividend-divisor; bit <<= 1)
		divisor += divisor;

	for(; bit != 0; bit >>= 1)
	{
		if(dividend >= divisor)
		{
			dividend -= divisor;
			bits |= bit;
		}
		if(bit > 1)
			divisor *= 0.5f;
	}

	/* Select the nearest quotient, choosing an even quotient on ties. */
	other_half = divisor-dividend;
	if(dividend > other_half || (dividend == other_half && (bits & 1)))
	{
		dividend -= divisor;
		bits = (bits+1) & 127;
	}

	*quo = (x_negative != signbit(y)) ? -bits : bits;
	if(dividend == 0.0f)
		return copysignf(0.0f,x);
	return x_negative ? -dividend : dividend;
}

/****************************************************************************/

#endif /* FLOATING_POINT_SUPPORT */
