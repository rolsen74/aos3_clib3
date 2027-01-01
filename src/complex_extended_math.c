/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_extended_math.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>

/* The sum is ln(2). The short high part scales exactly by an int exponent. */
#define LN2_HIGH 0x1.62e42fee00000p-1L
#define LN2_LOW 1.90821492927058781614426568075500134e-10L

static long double
split_exponent(long double value,int *exponent)
{
	int scale = 0;

	while(value >= 0x1p256L)
	{
		value *= 0x1p-256L;
		scale += 256;
	}
	while(value < 0x1p-256L)
	{
		value *= 0x1p256L;
		scale -= 256;
	}
	while(value >= 1.0L)
	{
		value *= 0.5L;
		scale++;
	}
	while(value < 0.5L)
	{
		value *= 2.0L;
		scale--;
	}

	*exponent = scale;
	return(value);
}

static long double
scale_exponent(long double value,int exponent)
{
	int final_shift = 0;
	long double factor = 1.0L;

	/* Cross into the subnormal range with one multiplication. */
	if(exponent < LDBL_MIN_EXP + 1)
	{
		final_shift = exponent - (LDBL_MIN_EXP + 1);
		if(final_shift < -LDBL_MANT_DIG - 4)
			final_shift = -LDBL_MANT_DIG - 4;
		exponent = LDBL_MIN_EXP + 1;
	}

	while(exponent >= 256)
	{
		value *= 0x1p256L;
		exponent -= 256;
	}
	while(exponent <= -256)
	{
		value *= 0x1p-256L;
		exponent += 256;
	}
	while(exponent > 0)
	{
		value *= 2.0L;
		exponent--;
	}
	while(exponent < 0)
	{
		value *= 0.5L;
		exponent++;
	}
	while(final_shift < 0)
	{
		factor *= 0.5L;
		final_shift++;
	}

	return(value * factor);
}

static long double
log_near_one(long double offset)
{
	long double t = offset / (2.0L + offset);
	long double square;
	long double power = t;
	long double sum = t;
	int k;

	if(__builtin_fabsl(offset) < LDBL_EPSILON)
		return(offset);

	square = t * t;
	for(k = 3;k <= 39;k += 2)
	{
		long double next;

		power *= square;
		next = sum + power / k;
		if(next == sum)
			break;
		sum = next;
	}

	return(2.0L * sum);
}

long double
__complex_logl(long double value)
{
	int exponent;
	long double mantissa;

	if(value == 0.0L)
		return(-__builtin_huge_vall());
	if(value < 0.0L)
		return(__builtin_nanl(""));
	if(!__builtin_isfinite(value))
		return(value);

	mantissa = split_exponent(value,&exponent);
	if(mantissa < 0.7071067811865475244008443621048490L)
	{
		mantissa *= 2.0L;
		exponent--;
	}
	return(exponent * LN2_HIGH + (exponent * LN2_LOW + log_near_one(mantissa - 1.0L)));
}

long double
__complex_log1pl(long double value)
{
	long double sum;

	if(__builtin_fabsl(value) < 0.25L)
		return(log_near_one(value));

	sum = 1.0L + value;
	if(sum <= 0.0L || !__builtin_isfinite(sum))
		return(__complex_logl(sum));

	return(__complex_logl(sum) - ((sum - 1.0L) - value) / sum);
}

static long double
atan_unit(long double value)
{
	int k;
	long double base = 0.0L;
	long double square,power,sum;

	if(value > 0.4142135623730950488016887242096981L)
	{
		base = COMPLEX_PI / 4.0L;
		value = (value - 1.0L) / (value + 1.0L);
	}

	if(__builtin_fabsl(value) < 0x1p-34L)
		return(base + value);

	square = -value * value;
	power = sum = value;
	for(k = 3;k <= 57;k += 2)
	{
		long double next;

		power *= square;
		next = sum + power / k;
		if(next == sum)
			break;
		sum = next;
	}

	return(base + sum);
}

long double
__complex_atan2l(long double y,long double x)
{
	long double a = __builtin_fabsl(x),b = __builtin_fabsl(y);
	long double angle;

	if(__builtin_isnan(x) || __builtin_isnan(y))
		return(x + y);
	if(b == 0.0L)
		angle = __builtin_signbit(x) ? COMPLEX_PI : 0.0L;
	else if(a == 0.0L || (__builtin_isinf(b) && !__builtin_isinf(a)))
		angle = COMPLEX_PI / 2.0L;
	else
	{
		if(__builtin_isinf(a) && __builtin_isinf(b))
			angle = COMPLEX_PI / 4.0L;
		else if(b <= a)
			angle = atan_unit(b / a);
		else
			angle = COMPLEX_PI / 2.0L - atan_unit(a / b);

		if(__builtin_signbit(x))
			angle = COMPLEX_PI - angle;
	}

	return(__builtin_copysignl(angle,y));
}

long double
__complex_exp_productl_shifted(long double x,long double factor,int binary_shift)
{
	long double mantissa,term,remainder,sum,scaled;
	int exponent,shift,k;

	if(factor == 0.0L || !__builtin_isfinite(factor))
		return(factor);
	if(__builtin_isnan(x))
		return(x);
	if(x > 24000.0L)
		return(__builtin_copysignl(__builtin_huge_vall(),factor));
	if(x < -24000.0L)
		return(__builtin_copysignl(0.0L,factor));

	mantissa = split_exponent(__builtin_fabsl(factor),&exponent);
	scaled = x * 1.44269504088896340735992468100189214L;
	shift = (int)(scaled + __builtin_copysignl(0.5L,scaled));
	remainder = (x - shift * LN2_HIGH) - shift * LN2_LOW;

	term = sum = 1.0L;
	for(k = 1;k <= 24;k++)
	{
		term *= remainder / k;
		sum += term;
	}

	return(__builtin_copysignl(scale_exponent(mantissa * sum,exponent + shift + binary_shift),factor));
}

long double
__complex_exp_productl(long double x,long double factor)
{
	return(__complex_exp_productl_shifted(x,factor,0));
}

void
__complex_sincosl(long double angle,long double *sine,long double *cosine)
{
	long double reduced = __builtin_fabsl(angle);
	long double square,s,c,s_term,c_term;
	int quadrant = 0,k;

	if(!__builtin_isfinite(angle))
	{
		*sine = *cosine = angle - angle;
		return;
	}

	if(reduced > COMPLEX_PI / 4.0L)
	{
		double input[3],output[3];
		int exponent,count = 3;

		reduced = split_exponent(reduced,&exponent) * 0x1p24L;
		for(k = 0;k < 2;k++)
		{
			input[k] = (unsigned long)reduced;
			reduced = (reduced - input[k]) * 0x1p24L;
		}
		input[2] = (double)reduced;
		while(count > 1 && input[count - 1] == 0.0)
			count--;

		quadrant = __complex_reduce_pi2(input,output,exponent - 24,count,3) & 3;
		reduced = (long double)output[0] + ((long double)output[1] + output[2]);
	}

	s = reduced;
	c = 1.0L;
	if(__builtin_fabsl(reduced) >= 0x1p-34L)
	{
		square = -reduced * reduced;
		s_term = s;
		c_term = c;
		for(k = 2;k <= 26;k += 2)
		{
			long double next_s,next_c;

			s_term *= square / (k * (k + 1));
			c_term *= square / (k * (k - 1));
			next_s = s + s_term;
			next_c = c + c_term;
			if(next_s == s && next_c == c)
				break;
			s = next_s;
			c = next_c;
		}
	}

	switch(quadrant)
	{
		case 1: *sine = c; *cosine = -s; break;
		case 2: *sine = -s; *cosine = -c; break;
		case 3: *sine = -c; *cosine = s; break;
		default: *sine = s; *cosine = c; break;
	}

	if(__builtin_signbit(angle))
		*sine = -*sine;
}

#endif /* COMPLEX_SUPPORT */
