/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_extended_math.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>
#include <fenv.h>

static void
hyperbolic_pair(long double x,long double *sine,long double *cosine)
{
	long double magnitude = __builtin_fabsl(x);
	long double positive,negative;

	if(magnitude < 0x1p-34L)
	{
		*sine = x;
		*cosine = 1.0L;
		return;
	}

	if(magnitude < 0.5L)
	{
		long double square = x * x;
		long double s_term,c_term;
		int k;

		s_term = *sine = x;
		c_term = *cosine = 1.0L;
		for(k = 2;k <= 24;k += 2)
		{
			s_term *= square / (k * (k + 1));
			c_term *= square / (k * (k - 1));
			*sine += s_term;
			*cosine += c_term;
		}
		return;
	}

	positive = __complex_exp_productl(magnitude,0.5L);
	negative = __complex_exp_productl(-magnitude,0.5L);
	*sine = __builtin_copysignl(positive - negative,x);
	*cosine = positive + negative;
}

static long double
hyperbolic_component(long double x,long double factor,int odd)
{
	long double magnitude = __builtin_fabsl(x);
	long double s,c;

	if(magnitude > 24.0L)
	{
		long double result = __complex_exp_productl_shifted(magnitude,factor,-1);

		return(odd && __builtin_signbit(x) ? -result : result);
	}

	hyperbolic_pair(x,&s,&c);
	return(factor * (odd ? s : c));
}

long double complex
cexpl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double s,c;

	if(y == 0.0L)
		return(__complex_packl(__complex_exp_productl(x,1.0L),y));
	if(__builtin_isinf(x) && __builtin_signbit(x) && !__builtin_isfinite(y))
		return(__complex_packl(0.0L,__builtin_copysignl(0.0L,y)));
	if(!__builtin_isfinite(y))
	{
		if(__builtin_isinf(y))
			(void)feraiseexcept(FE_INVALID);
		if(__builtin_isinf(x) && !__builtin_signbit(x))
			return(__complex_packl(__builtin_huge_vall(),__builtin_nanl("")));
		return(__complex_packl(__builtin_nanl(""),__builtin_nanl("")));
	}

	__complex_sincosl(y,&s,&c);
	return(__complex_packl(__complex_exp_productl(x,c),__complex_exp_productl(x,s)));
}

static long double
square_residual(long double value,long double product)
{
	/* Dekker splitting at half the significand width. */
#if LDBL_MANT_DIG == 64
	long double split = value * 0x1.00000001p32L;
#else
	long double split = value * 0x1.0000002p27L;
#endif
	long double high = split - (split - value);
	long double low = value - high;

	return(((high * high - product) + 2.0L * high * low) + low * low);
}

static long double
unit_radius_log(long double larger,long double smaller)
{
	long double high_square = larger * larger;
	long double low_square = smaller * smaller;
	long double delta = high_square - 1.0L;
	long double sum = delta + low_square;
	long double middle = sum - delta;
	long double error = (delta - (sum - middle)) + (low_square - middle);

	error += square_residual(larger,high_square);
	error += square_residual(smaller,low_square);
	return(0.5L * __complex_log1pl(sum + error));
}

long double complex
clogl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double a = __builtin_fabsl(x),b = __builtin_fabsl(y);
	long double larger = a > b ? a : b;
	long double logarithm;

	if(__builtin_isinf(a) || __builtin_isinf(b))
		logarithm = __builtin_huge_vall();
	else if(__builtin_isnan(a) || __builtin_isnan(b))
		logarithm = a + b;
	else if(larger >= 0.75L && larger <= 1.25L)
	{
		long double smaller = a > b ? b : a;

		logarithm = unit_radius_log(larger,smaller);
	}
	else if(larger > LDBL_MAX / 2.0L)
		logarithm = __complex_logl(cabsl(__complex_packl(x * 0.5L,y * 0.5L))) + COMPLEX_LN2;
	else if(larger != 0.0L && larger < LDBL_MIN)
		logarithm = __complex_logl(cabsl(__complex_packl(x * 0x1p64L,y * 0x1p64L))) - 64.0L * COMPLEX_LN2;
	else
	{
		if(larger == 0.0L)
			(void)feraiseexcept(FE_DIVBYZERO);
		logarithm = __complex_logl(cabsl(z));
	}

	return(__complex_packl(logarithm,__complex_atan2l(y,x)));
}

long double complex
cpowl(long double complex z,long double complex w)
{
	long double x = REAL(w),y = IMAG(w);
	long double complex logarithm;
	long double a,b;

	if(x == 0.0L && y == 0.0L)
		return(__complex_packl(1.0L,0.0L));
	if(__builtin_isfinite(x) && y == 0.0L)
	{
		long double magnitude = __builtin_fabsl(x);
		long double reduced = magnitude;
		unsigned int turns;
		int integral = 1;

		if(magnitude >= 0x1p65L)
			turns = 0;
		else
		{
			if(magnitude >= 0x1p64L)
				reduced = magnitude - 0x1p64L;
			integral = (long double)(unsigned long long)reduced == reduced;
			turns = (unsigned int)(unsigned long long)reduced & 3;
		}

		if(IMAG(z) == 0.0L && REAL(z) == 1.0L)
			return(__complex_packl(1.0L,0.0L));
		if(integral && IMAG(z) == 0.0L && REAL(z) == -1.0L)
			return(__complex_packl((turns & 1) != 0 ? -1.0L : 1.0L,0.0L));
		if(integral && REAL(z) == 0.0L && __builtin_fabsl(IMAG(z)) == 1.0L)
		{
			if(__builtin_signbit(IMAG(z)) != __builtin_signbit(x))
				turns = (4 - turns) & 3;
			switch(turns)
			{
				case 1: return(__complex_packl(0.0L,1.0L));
				case 2: return(__complex_packl(-1.0L,0.0L));
				case 3: return(__complex_packl(0.0L,-1.0L));
				default: return(__complex_packl(1.0L,0.0L));
			}
		}
	}

	logarithm = clogl(z);
	if(y == 0.0L)
	{
		a = x * REAL(logarithm);
		b = x * IMAG(logarithm);
	}
	else
	{
		a = x * REAL(logarithm) - y * IMAG(logarithm);
		b = y * REAL(logarithm) + x * IMAG(logarithm);
	}

	return(cexpl(__complex_packl(a,b)));
}

long double complex
csinl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double s,c;

	if(x == 0.0L)
		return(__complex_packl(x,hyperbolic_component(y,1.0L,1)));
	if(__builtin_isinf(y) && !__builtin_isfinite(x))
		return(__complex_packl(__builtin_nanl(""),__builtin_copysignl(__builtin_huge_vall(),y)));

	__complex_sincosl(x,&s,&c);
	if(y == 0.0L && !__builtin_isfinite(x))
		return(__complex_packl(s,y));

	return(__complex_packl(hyperbolic_component(y,s,0),hyperbolic_component(y,c,1)));
}

long double complex
ccosl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double s,c;

	if(x == 0.0L)
		return(__complex_packl(hyperbolic_component(y,1.0L,0),
		       __builtin_copysignl(0.0L,__builtin_signbit(y) ? x : -x)));
	if(__builtin_isinf(y) && !__builtin_isfinite(x))
		return(__complex_packl(__builtin_huge_vall(),__builtin_nanl("")));

	__complex_sincosl(x,&s,&c);
	if(y == 0.0L && !__builtin_isfinite(x))
		return(__complex_packl(c,y));

	return(__complex_packl(hyperbolic_component(y,c,0),-hyperbolic_component(y,s,1)));
}

long double complex
ctanl(long double complex z)
{
	long double x = REAL(z),y = IMAG(z);
	long double s,c,h,g,denominator;

	if(x == 0.0L)
	{
		if(__builtin_isnan(y))
			return(__complex_packl(x,y));
		if(__builtin_fabsl(y) > 24.0L)
			return(__complex_packl(x,__builtin_copysignl(1.0L,y)));
		hyperbolic_pair(y,&h,&g);
		return(__complex_packl(x,h / g));
	}
	if(__builtin_isinf(y) && !__builtin_isfinite(x))
		return(__complex_packl(0.0L,__builtin_copysignl(1.0L,y)));
	if(!__builtin_isfinite(x))
		return(__complex_packl(__builtin_nanl(""),y == 0.0L ? y : __builtin_nanl("")));

	__complex_sincosl(x,&s,&c);
	if(y == 0.0L)
		return(__complex_packl(s / c,y));

	if(__builtin_fabsl(y) > 12000.0L)
		return(__complex_packl(__builtin_copysignl(0.0L,s * c),__builtin_copysignl(1.0L,y)));

	if(__builtin_fabsl(y) > 24.0L)
	{
		long double magnitude = -2.0L * __builtin_fabsl(y);
		long double e = __complex_exp_productl(magnitude,1.0L);

		denominator = 1.0L + 2.0L * (c * c - s * s) * e + e * e;
		return(__complex_packl(__complex_exp_productl(magnitude,4.0L * s * c) / denominator,
			__builtin_copysignl((1.0L - e * e) / denominator,y)));
	}

	hyperbolic_pair(y,&h,&g);
	denominator = c * c + h * h;
	return(__complex_packl(s * c / denominator,h * g / denominator));
}

long double complex
csinhl(long double complex z)
{
	long double complex rotated = csinl(__complex_packl(IMAG(z),REAL(z)));

	return(__complex_packl(IMAG(rotated),REAL(rotated)));
}

long double complex
ccoshl(long double complex z)
{
	return(ccosl(__complex_packl(IMAG(z),-REAL(z))));
}

long double complex
ctanhl(long double complex z)
{
	long double complex rotated = ctanl(__complex_packl(IMAG(z),REAL(z)));

	return(__complex_packl(IMAG(rotated),REAL(rotated)));
}

#endif /* COMPLEX_SUPPORT */
