/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef _COMPLEX_EXTENDED_MATH_H
#define _COMPLEX_EXTENDED_MATH_H

#include "complex_headers.h"

#if defined(COMPLEX_SUPPORT)

#define COMPLEX_PI 3.14159265358979323846264338327950288L
#define COMPLEX_LN2 0.69314718055994530941723212145817657L

static __inline__ long double complex
__complex_packl(long double real_part,long double imaginary_part)
{
	long double complex result;

	REAL(result) = real_part;
	IMAG(result) = imaginary_part;
	return(result);
}

extern long double __complex_sqrtl(long double value);
extern long double __complex_logl(long double value);
extern long double __complex_log1pl(long double value);
extern long double __complex_atan2l(long double y,long double x);
extern long double __complex_exp_productl(long double x,long double factor);
extern long double __complex_exp_productl_shifted(long double x,long double factor,int binary_shift);
extern void __complex_sincosl(long double angle,long double *sine,long double *cosine);
/* The input uses up to three 24-bit words. Mode 3 returns three parts of the remainder. */
extern int __complex_reduce_pi2(double *input,double *output,int exponent,int count,int precision);

#endif /* COMPLEX_SUPPORT */

#endif /* _COMPLEX_EXTENDED_MATH_H */
