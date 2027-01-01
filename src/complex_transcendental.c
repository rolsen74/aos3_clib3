/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_headers.h"
#include "math_headers.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>
#include <fenv.h>

/* Evaluate exp(x)*factor without overflowing before the multiplication. */
STATIC double
exp_product(double x,double factor)
{
	if(factor == 0.0)
		return(factor);
	if((x > 700.0 || x < -700.0) && isfinite(x))
	{
		double mantissa,remainder;
		int exponent,shift;

		if(x >= 1500.0)
			return(copysign(__builtin_huge_val(),factor));
		if(x <= -1500.0)
			return(copysign(0.0,factor));

		mantissa = frexp(factor,&exponent);
		shift = (int)(x * 1.4426950408889634074);
		remainder = (x - shift * 0.69314718036912381649) - shift * 1.9082149292705877000e-10;
		return(scalbn(mantissa * exp(remainder),exponent + shift));
	}
	return(factor * exp(x));
}

STATIC double
hyperbolic_product(double x,double factor,BOOL odd)
{
	double magnitude = fabs(x);

	if(magnitude > 22.0)
	{
		double value = exp_product(magnitude - 0.69314718055994530942,factor);

		return(odd && signbit(x) ? -value : value);
	}

	return(factor * (odd ? sinh(x) : cosh(x)));
}

double
cabs(double complex z)
{
	return(hypot(REAL(z),IMAG(z)));
}

double complex
cproj(double complex z)
{
	if(isinf(REAL(z)) || isinf(IMAG(z)))
		return(__complex_pack(__builtin_huge_val(),copysign(0.0,IMAG(z))));

	return(z);
}

double complex
cexp(double complex z)
{
	double x = REAL(z),y = IMAG(z);

	if(y == 0.0)
		return(__complex_pack(exp(x),y));
	if(isinf(x) && signbit(x) && !isfinite(y))
		return(__complex_pack(0.0,copysign(0.0,y)));
	if(!isfinite(y))
	{
		if(isinf(y))
			(void)feraiseexcept(FE_INVALID);
		if(isinf(x) && !signbit(x))
			return(__complex_pack(__builtin_huge_val(),__builtin_nan("")));
		return(__complex_pack(__builtin_nan(""),__builtin_nan("")));
	}

	return(__complex_pack(exp_product(x,cos(y)),exp_product(x,sin(y))));
}

double complex
clog(double complex z)
{
	double x = REAL(z),y = IMAG(z);
	double a = fabs(x),b = fabs(y);
	double larger = a > b ? a : b;
	double logarithm;

	if(isinf(a) || isinf(b))
		logarithm = __builtin_huge_val();
	else if(larger >= 0.75 && larger <= 1.25)
	{
		double smaller = a > b ? b : a;

		logarithm = 0.5 * log1p((larger - 1.0) * (larger + 1.0) + smaller * smaller);
	}
	else if(larger > DBL_MAX / 2.0)
		logarithm = log(hypot(x * 0.5,y * 0.5)) + 0.69314718055994530942;
	else if(larger != 0.0 && larger < DBL_MIN && isfinite(a) && isfinite(b))
		logarithm = log(hypot(scalbn(x,54),scalbn(y,54))) - 54.0 * 0.69314718055994530942;
	else
	{
		if(larger == 0.0)
			(void)feraiseexcept(FE_DIVBYZERO);
		logarithm = log(hypot(x,y));
	}

	return(__complex_pack(logarithm,atan2(y,x)));
}

double complex
cpow(double complex z,double complex w)
{
	double x = REAL(w),y = IMAG(w);
	double complex logarithm;
	double real_part,imag_part;

	if(x == 0.0 && y == 0.0)
		return(__complex_pack(1.0,0.0));

	if(IMAG(z) == 0.0 && isfinite(x) && isfinite(y))
	{
		if(REAL(z) == 1.0)
			return(__complex_pack(1.0,0.0));
		if(REAL(z) == -1.0 && y == 0.0 && trunc(x) == x)
			return(__complex_pack(fmod(fabs(x),2.0) == 0.0 ? 1.0 : -1.0,0.0));
	}

	logarithm = clog(z);
	if(y == 0.0)
	{
		real_part = x * REAL(logarithm);
		imag_part = x * IMAG(logarithm);
	}
	else
	{
		real_part = x * REAL(logarithm) - y * IMAG(logarithm);
		imag_part = y * REAL(logarithm) + x * IMAG(logarithm);
	}

	return(cexp(__complex_pack(real_part,imag_part)));
}

double complex
csqrt(double complex z)
{
	double x = REAL(z),y = IMAG(z);
	double magnitude,t,scale = 1.0;
	double a,b;

	if(isinf(y))
		return(__complex_pack(__builtin_huge_val(),y));
	if(isinf(x))
	{
		if(signbit(x))
			return(__complex_pack(isnan(y) ? y : 0.0,copysign(__builtin_huge_val(),y)));
		return(__complex_pack(__builtin_huge_val(),isnan(y) ? y : copysign(0.0,y)));
	}
	if(isnan(x) || isnan(y))
		return(__complex_pack(__builtin_nan(""),__builtin_nan("")));
	if(y == 0.0)
	{
		if(x < 0.0)
			return(__complex_pack(0.0,copysign(sqrt(-x),y)));
		return(__complex_pack(sqrt(fabs(x)),y));
	}

	magnitude = fmax(fabs(x),fabs(y));
	if(magnitude > DBL_MAX / 4.0)
	{
		x *= 0.25;
		y *= 0.25;
		scale = 2.0;
	}
	else if(magnitude < 0x1p-500)
	{
		x = scalbn(x,54);
		y = scalbn(y,54);
		scale = 0x1p-27;
	}

	t = sqrt(0.5 * (fabs(x) + hypot(x,y)));
	if(x >= 0.0)
	{
		a = t;
		b = y / (2.0 * t);
	}
	else
	{
		a = fabs(y) / (2.0 * t);
		b = copysign(t,y);
	}

	return(__complex_pack(a * scale,b * scale));
}

double complex
csin(double complex z)
{
	double x = REAL(z),y = IMAG(z);

	if(x == 0.0)
		return(__complex_pack(x,sinh(y)));
	if(y == 0.0 && !isfinite(x))
		return(__complex_pack(__builtin_nan(""),y));
	if(isinf(y) && !isfinite(x))
		return(__complex_pack(__builtin_nan(""),copysign(__builtin_huge_val(),y)));

	return(__complex_pack(hyperbolic_product(y,sin(x),FALSE),
		hyperbolic_product(y,cos(x),TRUE)));
}

double complex
ccos(double complex z)
{
	double x = REAL(z),y = IMAG(z);

	if(x == 0.0)
		return(__complex_pack(cosh(y),copysign(0.0,signbit(y) ? x : -x)));
	if(y == 0.0 && !isfinite(x))
		return(__complex_pack(__builtin_nan(""),y));
	if(isinf(y) && !isfinite(x))
		return(__complex_pack(__builtin_huge_val(),__builtin_nan("")));

	return(__complex_pack(hyperbolic_product(y,cos(x),FALSE),
		-hyperbolic_product(y,sin(x),TRUE)));
}

double complex
ctan(double complex z)
{
	double x = REAL(z),y = IMAG(z);
	double c,s,h,denominator;

	if(y == 0.0)
		return(__complex_pack(tan(x),y));
	if(x == 0.0)
		return(__complex_pack(x,tanh(y)));
	if(isinf(y) && !isfinite(x))
		return(__complex_pack(0.0,copysign(1.0,y)));
	if(!isfinite(x))
		return(__complex_pack(__builtin_nan(""),__builtin_nan("")));

	c = cos(x);
	s = sin(x);
	if(fabs(y) > 20.0)
	{
		double e = exp(-2.0 * fabs(y));

		denominator = 1.0 + 2.0 * (c * c - s * s) * e + e * e;
		return(__complex_pack(exp_product(-2.0 * fabs(y),4.0 * s * c) / denominator,
			copysign((1.0 - e * e) / denominator,y)));
	}

	h = sinh(y);
	denominator = c * c + h * h;
	return(__complex_pack(s * c / denominator,h * cosh(y) / denominator));
}

double complex
csinh(double complex z)
{
	double complex rotated = csin(__complex_pack(IMAG(z),REAL(z)));

	return(__complex_pack(IMAG(rotated),REAL(rotated)));
}

double complex
ccosh(double complex z)
{
	return(ccos(__complex_pack(IMAG(z),-REAL(z))));
}

double complex
ctanh(double complex z)
{
	double complex rotated = ctan(__complex_pack(IMAG(z),REAL(z)));

	return(__complex_pack(IMAG(rotated),REAL(rotated)));
}

#endif /* COMPLEX_SUPPORT */
