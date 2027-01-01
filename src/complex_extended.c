/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_extended_math.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>

/* Scale by exact powers of four before taking a square root. */
long double
__complex_sqrtl(long double value)
{
	long double scale = 1.0L;
	long double estimate;
	int i;

	if(value == 0.0L || !__builtin_isfinite(value))
		return(value);

	while(value >= 0x1p256L)
	{
		value *= 0x1p-256L;
		scale *= 0x1p128L;
	}
	while(value < 0x1p-256L)
	{
		value *= 0x1p256L;
		scale *= 0x1p-128L;
	}
	while(value >= 4.0L)
	{
		value *= 0.25L;
		scale *= 2.0L;
	}
	while(value < 1.0L)
	{
		value *= 4.0L;
		scale *= 0.5L;
	}

	estimate = 2.0L;
	for(i = 0;i < 8;i++)
		estimate = 0.5L * (estimate + value / estimate);

	return(scale * estimate);
}

long double
cabsl(long double complex z)
{
	long double a = __builtin_fabsl(REAL(z));
	long double b = __builtin_fabsl(IMAG(z));
	long double ratio;

	if(__builtin_isinf(a) || __builtin_isinf(b))
		return(__builtin_huge_vall());
	if(__builtin_isnan(a) || __builtin_isnan(b))
		return(a + b);

	if(a < b)
	{
		long double tmp = a;

		a = b;
		b = tmp;
	}

	/* Below this ratio the correction cannot affect a nearest-rounded result. */
	if(b == 0.0L || (a > LDBL_MIN * 0x1p34L && b <= a * 0x1p-34L))
		return(a);

	ratio = b / a;
	return(a * __complex_sqrtl(1.0L + ratio * ratio));
}

long double complex
cprojl(long double complex z)
{
	if(__builtin_isinf(REAL(z)) || __builtin_isinf(IMAG(z)))
		return(__complex_packl(__builtin_huge_vall(),__builtin_copysignl(0.0L,IMAG(z))));

	return(z);
}

long double complex
csqrtl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double a,b,magnitude,t,scale = 1.0L;

	if(__builtin_isinf(y))
		return(__complex_packl(__builtin_huge_vall(),y));
	if(__builtin_isinf(x))
	{
		if(__builtin_signbit(x))
			return(__complex_packl(__builtin_isnan(y) ? y : 0.0L,__builtin_copysignl(__builtin_huge_vall(),y)));
		return(__complex_packl(x,__builtin_isnan(y) ? y : __builtin_copysignl(0.0L,y)));
	}
	if(__builtin_isnan(x) || __builtin_isnan(y))
		return(__complex_packl(__builtin_nanl(""),__builtin_nanl("")));
	if(y == 0.0L)
	{
		if(x < 0.0L)
			return(__complex_packl(0.0L,__builtin_copysignl(__complex_sqrtl(-x),y)));
		return(__complex_packl(__complex_sqrtl(__builtin_fabsl(x)),y));
	}

	a = __builtin_fabsl(x);
	b = __builtin_fabsl(y);
	magnitude = a > b ? a : b;
	if(magnitude > LDBL_MAX / 4.0L)
	{
		x *= 0.25L;
		y *= 0.25L;
		scale = 2.0L;
	}
	else if(magnitude < 0x1p-500L)
	{
		x *= 0x1p64L;
		y *= 0x1p64L;
		scale = 0x1p-32L;
	}

	t = __complex_sqrtl(0.5L * (__builtin_fabsl(x) + cabsl(__complex_packl(x,y))));
	if(x >= 0.0L)
	{
		a = t;
		b = y / (2.0L * t);
	}
	else
	{
		a = __builtin_fabsl(y) / (2.0L * t);
		b = __builtin_copysignl(t,y);
	}

	return(__complex_packl(a * scale,b * scale));
}

#endif /* COMPLEX_SUPPORT */
