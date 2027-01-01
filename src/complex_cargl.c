/*
 * $Id: complex_cargl.c,v 1.2 2006-01-08 12:04:22 obarthel Exp $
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

#ifndef _COMPLEX_HEADERS_H
#include "complex_headers.h"
#endif /* _COMPLEX_HEADERS_H */

/****************************************************************************/

#if defined(COMPLEX_SUPPORT)

/****************************************************************************/

static const long double pi = 3.141592653589793238462643383279502884L;

static long double
atan_unit(long double x)
{
	long double offset = 0.0L;
	long double square, sum, denominator = 53.0L;
	int term;

	/* Reduce the series argument to magnitude at most tan(pi/8). */
	if(x > 0.414213562373095048801688724209698079L)
	{
		x = (x - 1.0L) / (x + 1.0L);
		offset = pi / 4.0L;
	}

	/* Horner evaluation of 28 terms of atan(x) / x. */
	square = x * x;
	sum = 1.0L / 55.0L;
	for(term = 0; term < 27; term++)
	{
		sum = 1.0L / denominator - square * sum;
		denominator -= 2.0L;
	}

	return(offset + x * sum);
}

long double
cargl(long double complex z)
{
	long double x = REAL(z);
	long double y = IMAG(z);
	long double angle;
	int negative_x = __builtin_signbit(x);
	int negative_y = __builtin_signbit(y);

	if(__builtin_isnan(x) || __builtin_isnan(y))
		return(x + y);

	if(y == 0.0L)
		angle = negative_x ? pi : 0.0L;
	else if(x == 0.0L)
		angle = pi / 2.0L;
	else
	{
		if(negative_x)
			x = -x;
		if(negative_y)
			y = -y;

		if(__builtin_isinf(x) && __builtin_isinf(y))
			angle = pi / 4.0L;
		else if(y > x)
			angle = pi / 2.0L - atan_unit(x / y);
		else
			angle = atan_unit(y / x);

		if(negative_x)
			angle = pi - angle;
	}

	return(negative_y ? -angle : angle);
}

/****************************************************************************/

#endif /* COMPLEX_SUPPORT */
