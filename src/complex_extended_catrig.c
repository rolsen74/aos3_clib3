/*-
 * Copyright (c) 2012 Stephen Montgomery-Smith <stephen@FreeBSD.ORG>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/* Extended-precision adaptation of the NetBSD and FreeBSD inverse algorithms. */
#include "complex_extended_math.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>
#include <fenv.h>

#define raise_inexact() do { volatile long double inexact = 1 + tiny; (void)inexact; } while(0)

static long double
extended_hypot(long double x,long double y)
{
	return(cabsl(__complex_packl(x,y)));
}

static long double
extended_asin(long double x)
{
	return(__complex_atan2l(x,__complex_sqrtl((1.0L - x) * (1.0L + x))));
}

static long double
extended_acos(long double x)
{
	return(__complex_atan2l(__complex_sqrtl((1.0L - x) * (1.0L + x)),x));
}

static long double
extended_atan(long double x)
{
	return(__complex_atan2l(x,1.0L));
}

static long double
extended_atanh(long double x)
{
	long double magnitude = __builtin_fabsl(x);

	if(magnitude == 1.0L)
	{
		(void)feraiseexcept(FE_DIVBYZERO);
		return(__builtin_copysignl(__builtin_huge_vall(),x));
	}
	if(magnitude > 1.0L)
	{
		(void)feraiseexcept(FE_INVALID);
		return(__builtin_nanl(""));
	}

	return(__builtin_copysignl(0.5L * __complex_log1pl(2.0L * magnitude / (1.0L - magnitude)),x));
}

/* We need that LDBL_EPSILON^2/128 is larger than FOUR_SQRT_MIN. */
static const long double
A_crossover =		10, /* Hull et al suggest 1.5L, but 10 works better */
B_crossover =		0.6417L,			/* suggested by Hull et al */
m_e =			2.7182818284590452353602874713526625L,	/*  0x15bf0a8b145769.0p-51 */
m_ln2 =			COMPLEX_LN2,	/*  0x162e42fefa39ef.0p-53 */
pio2_hi =		COMPLEX_PI / 2.0L,	/*  0x1921fb54442d18.0p-52 */
RECIP_EPSILON =		1 / LDBL_EPSILON,
#if LDBL_MAX_EXP == 16384
SQRT_3_EPSILON =		5.7031627343575891539e-10L,
SQRT_6_EPSILON =		8.0654900873493277160e-10L,
FOUR_SQRT_MIN =		0x1p-8188L,
QUARTER_SQRT_MAX =	0x1p8189L,
SQRT_MIN =		0x1p-8190L;

static const volatile long double pio2_lo = -2.5082788063341660117e-20L;
#else
SQRT_3_EPSILON =		2.5809568279517849e-8L,
SQRT_6_EPSILON =		3.6500241499888571e-8L,
FOUR_SQRT_MIN =		0x1p-509L,
QUARTER_SQRT_MAX =	0x1p509L,
SQRT_MIN =		0x1p-511L;

static const volatile long double pio2_lo = 6.1232339957367659e-17L;
#endif

static const volatile float
tiny =			0x1p-100;

static long double complex clog_for_large_values(long double complex z);

/*
 * The code for casinh, casin, cacos, and cacosh comes first.  The code is
 * rather complicated, and the four functions are highly interdependent.
 *
 * The code for catanh and catan comes at the end.  It is much simpler than
 * the other functions, and the code for these can be disconnected from the
 * rest of the code.
 */

/*
 *			================================
 *			| casinh, casin, cacos, cacosh |
 *			================================
 */

/*
 * The algorithm is very close to that in "Implementing the complex arcsine
 * and arccosine functions using exception handling" by T. E. Hull, Thomas F.
 * Fairgrieve, and Ping Tak Peter Tang, published in ACM Transactions on
 * Mathematical Software, Volume 23 Issue 3, 1997, Pages 299-335,
 * http://dl.acm.org/citation.cfm?id=275324.
 *
 * Throughout we use the convention z = x + I*y.
 *
 * casinhl(z) = sign(x)*__complex_logl(A+__complex_sqrtl(A*A-1)) + I*extended_asin(B)
 * where
 * A = (|z+I| + |z-I|) / 2
 * B = (|z+I| - |z-I|) / 2 = y/A
 *
 * These formulas become numerically unstable:
 *   (a) for Re(casinhl(z)) when z is close to the line segment [-I, I] (that
 *       is, Re(casinhl(z)) is close to 0);
 *   (b) for Im(casinhl(z)) when z is close to either of the intervals
 *       [I, I*infinity) or (-I*infinity, -I] (that is, |Im(casinhl(z))| is
 *       close to PI/2).
 *
 * These numerical problems are overcome by defining
 * f(a, b) = (extended_hypot(a, b) - b) / 2 = a*a / (extended_hypot(a, b) + b) / 2
 * Then if A < A_crossover, we use
 *   __complex_logl(A + __complex_sqrtl(A*A-1)) = __complex_log1pl((A-1) + __complex_sqrtl((A-1)*(A+1)))
 *   A-1 = f(x, 1+y) + f(x, 1-y)
 * and if B > B_crossover, we use
 *   extended_asin(B) = __complex_atan2l(y, __complex_sqrtl(A*A - y*y)) = __complex_atan2l(y, __complex_sqrtl((A+y)*(A-y)))
 *   A-y = f(x, y+1) + f(x, y-1)
 * where without loss of generality we have assumed that x and y are
 * non-negative.
 *
 * Much of the difficulty comes because the intermediate computations may
 * produce overflows or underflows.  This is dealt with in the paper by Hull
 * et al by using exception handling.  We do this by detecting when
 * computations risk underflow or overflow.  The hardest part is handling the
 * underflows when computing f(a, b).
 *
 * Note that the function f(a, b) does not appear explicitly in the paper by
 * Hull et al, but the idea may be found on pages 308 and 309.  Introducing the
 * function f(a, b) allows us to concentrate many of the clever tricks in this
 * paper into one function.
 */

/*
 * Function f(a, b, hypot_a_b) = (extended_hypot(a, b) - b) / 2.
 * Pass extended_hypot(a, b) as the third argument.
 */
static inline long double
f(long double a, long double b, long double hypot_a_b)
{
	if (b < 0)
		return ((hypot_a_b - b) / 2);
	if (b == 0)
		return (a / 2);
	return (a * a / (hypot_a_b + b) / 2);
}

/*
 * All the hard work is contained in this function.
 * x and y are assumed positive or zero, and less than RECIP_EPSILON.
 * Upon return:
 * rx = Re(casinhl(z)) = -Im(cacosl(y + I*x)).
 * B_is_usable is set to 1 if the value of B is usable.
 * If B_is_usable is set to 0, sqrt_A2my2 = __complex_sqrtl(A*A - y*y), and new_y = y.
 * If returning sqrt_A2my2 has potential to result in an underflow, it is
 * rescaled, and new_y is similarly rescaled.
 */
static inline void
do_hard_work(long double x, long double y, long double *rx, int *B_is_usable, long double *B,
    long double *sqrt_A2my2, long double *new_y)
{
	long double R, S, A; /* A, B, R, and S are as in Hull et al. */
	long double Am1, Amy; /* A-1, A-y. */

	R = extended_hypot(x, y + 1);		/* |z+I| */
	S = extended_hypot(x, y - 1);		/* |z-I| */

	/* A = (|z+I| + |z-I|) / 2 */
	A = (R + S) / 2;
	/*
	 * Mathematically A >= 1.  There is a small chance that this will not
	 * be so because of rounding errors.  So we will make certain it is
	 * so.
	 */
	if (A < 1)
		A = 1;

	if (A < A_crossover) {
		/*
		 * Am1 = fp + fm, where fp = f(x, 1+y), and fm = f(x, 1-y).
		 * rx = __complex_log1pl(Am1 + __complex_sqrtl(Am1*(A+1)))
		 */
		if (y == 1 && x < LDBL_EPSILON * LDBL_EPSILON / 128) {
			/*
			 * fp is of order x^2, and fm = x/2.
			 * A = 1 (inexactly).
			 */
			*rx = __complex_sqrtl(x);
		} else if (x >= LDBL_EPSILON * __builtin_fabsl(y - 1)) {
			/*
			 * Underflow will not occur because
			 * x >= LDBL_EPSILON^2/128 >= FOUR_SQRT_MIN
			 */
			Am1 = f(x, 1 + y, R) + f(x, 1 - y, S);
			*rx = __complex_log1pl(Am1 + __complex_sqrtl(Am1 * (A + 1)));
		} else if (y < 1) {
			/*
			 * fp = x*x/(1+y)/4, fm = x*x/(1-y)/4, and
			 * A = 1 (inexactly).
			 */
			*rx = x / __complex_sqrtl((1 - y) * (1 + y));
		} else {		/* if (y > 1) */
			/*
			 * A-1 = y-1 (inexactly).
			 */
			*rx = __complex_log1pl((y - 1) + __complex_sqrtl((y - 1) * (y + 1)));
		}
	} else {
		*rx = __complex_logl(A + __complex_sqrtl(A * A - 1));
	}

	*new_y = y;

	if (y < FOUR_SQRT_MIN) {
		/*
		 * Avoid a possible underflow caused by y/A.  For casinh this
		 * would be legitimate, but will be picked up by invoking atan2
		 * later on.  For cacos this would not be legitimate.
		 */
		*B_is_usable = 0;
		*sqrt_A2my2 = A * (2 / LDBL_EPSILON);
		*new_y = y * (2 / LDBL_EPSILON);
		return;
	}

	/* B = (|z+I| - |z-I|) / 2 = y/A */
	*B = y / A;
	*B_is_usable = 1;

	if (*B > B_crossover) {
		*B_is_usable = 0;
		/*
		 * Amy = fp + fm, where fp = f(x, y+1), and fm = f(x, y-1).
		 * sqrt_A2my2 = __complex_sqrtl(Amy*(A+y))
		 */
		if (y == 1 && x < LDBL_EPSILON / 128) {
			/*
			 * fp is of order x^2, and fm = x/2.
			 * A = 1 (inexactly).
			 */
			*sqrt_A2my2 = __complex_sqrtl(x) * __complex_sqrtl((A + y) / 2);
		} else if (x >= LDBL_EPSILON * __builtin_fabsl(y - 1)) {
			/*
			 * Underflow will not occur because
			 * x >= LDBL_EPSILON/128 >= FOUR_SQRT_MIN
			 * and
			 * x >= LDBL_EPSILON^2 >= FOUR_SQRT_MIN
			 */
			Amy = f(x, y + 1, R) + f(x, y - 1, S);
			*sqrt_A2my2 = __complex_sqrtl(Amy * (A + y));
		} else if (y > 1) {
			/*
			 * fp = x*x/(y+1)/4, fm = x*x/(y-1)/4, and
			 * A = y (inexactly).
			 *
			 * y < RECIP_EPSILON.  So the following
			 * scaling should avoid any underflow problems.
			 */
			*sqrt_A2my2 = x * (4 / LDBL_EPSILON / LDBL_EPSILON) * y /
			    __complex_sqrtl((y + 1) * (y - 1));
			*new_y = y * (4 / LDBL_EPSILON / LDBL_EPSILON);
		} else {		/* if (y < 1) */
			/*
			 * fm = 1-y >= LDBL_EPSILON, fp is of order x^2, and
			 * A = 1 (inexactly).
			 */
			*sqrt_A2my2 = __complex_sqrtl((1 - y) * (1 + y));
		}
	}
}

/*
 * casinhl(z) = z + O(z^3)   as z -> 0
 *
 * casinhl(z) = sign(x)*clogl(sign(x)*z) + O(1/z^2)   as z -> infinity
 * The above formula works for the imaginary part as well, because
 * Im(casinhl(z)) = sign(x)*__complex_atan2l(sign(x)*y, __builtin_fabsl(x)) + O(y/z^3)
 *    as z -> infinity, uniformly in y
 */
long double complex
casinhl(long double complex z)
{
	long double x, y, ax, ay, rx, ry, B, sqrt_A2my2, new_y;
	int B_is_usable;
	long double complex w;

	x = creall(z);
	y = cimagl(z);
	ax = __builtin_fabsl(x);
	ay = __builtin_fabsl(y);

	if (__builtin_isnan(x) || __builtin_isnan(y)) {
		/* casinhl(+-Inf + I*NaN) = +-Inf + I*NaN */
		if (__builtin_isinf(x))
			return (__complex_packl(x, y + y));
		/* casinhl(NaN + I*+-Inf) = opt(+-)Inf + I*NaN */
		if (__builtin_isinf(y))
			return (__complex_packl(y, x + x));
		/* casinhl(NaN + I*0) = NaN + I*0 */
		if (y == 0)
			return (__complex_packl(x + x, y));
		/*
		 * All other cases involving NaN return NaN + I*NaN.
		 * C99 leaves it optional whether to raise invalid if one of
		 * the arguments is not NaN, so we opt not to raise it.
		 */
		return (__complex_packl(x + 0.0L + (y + 0), x + 0.0L + (y + 0)));
	}

	if (ax > RECIP_EPSILON || ay > RECIP_EPSILON) {
		/* clog...() will raise inexact unless x or y is infinite. */
		if (__builtin_signbit(x) == 0)
			w = clog_for_large_values(z) + m_ln2;
		else
			w = clog_for_large_values(-z) + m_ln2;
		return (__complex_packl(__builtin_copysignl(creall(w), x), __builtin_copysignl(cimagl(w), y)));
	}

	/* Avoid spuriously raising inexact for z = 0. */
	if (x == 0 && y == 0)
		return (z);

	/* All remaining cases are inexact. */
	raise_inexact();

	if (ax < SQRT_6_EPSILON / 4 && ay < SQRT_6_EPSILON / 4)
		return (z);

	do_hard_work(ax, ay, &rx, &B_is_usable, &B, &sqrt_A2my2, &new_y);
	if (B_is_usable)
		ry = extended_asin(B);
	else
		ry = __complex_atan2l(new_y, sqrt_A2my2);
	return (__complex_packl(__builtin_copysignl(rx, x), __builtin_copysignl(ry, y)));
}

/*
 * casinl(z) = reverse(casinhl(reverse(z)))
 * where reverse(x + I*y) = y + I*x = I*conjl(z).
 */
long double complex
casinl(long double complex z)
{
	long double complex w = casinhl(__complex_packl(cimagl(z), creall(z)));

	return (__complex_packl(cimagl(w), creall(w)));
}

/*
 * cacosl(z) = PI/2 - casinl(z)
 * but do the computation carefully so cacosl(z) is accurate when z is
 * close to 1.
 *
 * cacosl(z) = PI/2 - z + O(z^3)   as z -> 0
 *
 * cacosl(z) = -sign(y)*I*clogl(z) + O(1/z^2)   as z -> infinity
 * The above formula works for the real part as well, because
 * Re(cacosl(z)) = __complex_atan2l(__builtin_fabsl(y), x) + O(y/z^3)
 *    as z -> infinity, uniformly in y
 */
long double complex
cacosl(long double complex z)
{
	long double x, y, ax, ay, rx, ry, B, sqrt_A2mx2, new_x;
	int sx, sy;
	int B_is_usable;
	long double complex w;

	x = creall(z);
	y = cimagl(z);
	sx = __builtin_signbit(x);
	sy = __builtin_signbit(y);
	ax = __builtin_fabsl(x);
	ay = __builtin_fabsl(y);

	if (__builtin_isnan(x) || __builtin_isnan(y)) {
		/* cacosl(+-Inf + I*NaN) = NaN + I*opt(-)Inf */
		if (__builtin_isinf(x))
			return (__complex_packl(y + y, -__builtin_huge_vall()));
		/* cacosl(NaN + I*+-Inf) = NaN + I*-+Inf */
		if (__builtin_isinf(y))
			return (__complex_packl(x + x, -y));
		/* cacosl(0 + I*NaN) = PI/2 + I*NaN with inexact */
		if (x == 0)
			return (__complex_packl(pio2_hi + pio2_lo, y + y));
		/*
		 * All other cases involving NaN return NaN + I*NaN.
		 * C99 leaves it optional whether to raise invalid if one of
		 * the arguments is not NaN, so we opt not to raise it.
		 */
		return (__complex_packl(x + 0.0L + (y + 0), x + 0.0L + (y + 0)));
	}

	if (ax > RECIP_EPSILON || ay > RECIP_EPSILON) {
		/* clog...() will raise inexact unless x or y is infinite. */
		w = clog_for_large_values(z);
		rx = __builtin_fabsl(cimagl(w));
		ry = creall(w) + m_ln2;
		if (sy == 0)
			ry = -ry;
		return (__complex_packl(rx, ry));
	}

	/* Avoid spuriously raising inexact for z = 1. */
	if (x == 1 && y == 0)
		return (__complex_packl(0, -y));

	/* All remaining cases are inexact. */
	raise_inexact();

	if (ax < SQRT_6_EPSILON / 4 && ay < SQRT_6_EPSILON / 4)
		return (__complex_packl(pio2_hi - (x - pio2_lo), -y));

	do_hard_work(ay, ax, &ry, &B_is_usable, &B, &sqrt_A2mx2, &new_x);
	if (B_is_usable) {
		if (sx == 0)
			rx = extended_acos(B);
		else
			rx = extended_acos(-B);
	} else {
		if (sx == 0)
			rx = __complex_atan2l(sqrt_A2mx2, new_x);
		else
			rx = __complex_atan2l(sqrt_A2mx2, -new_x);
	}
	if (sy == 0)
		ry = -ry;
	return (__complex_packl(rx, ry));
}

/*
 * cacoshl(z) = I*cacosl(z) or -I*cacosl(z)
 * where the sign is chosen so Re(cacoshl(z)) >= 0.
 */
long double complex
cacoshl(long double complex z)
{
	long double complex w;
	long double rx, ry;

	w = cacosl(z);
	rx = creall(w);
	ry = cimagl(w);
	/* cacoshl(NaN + I*NaN) = NaN + I*NaN */
	if (__builtin_isnan(rx) && __builtin_isnan(ry))
		return (__complex_packl(ry, rx));
	/* cacoshl(NaN + I*+-Inf) = +Inf + I*NaN */
	/* cacoshl(+-Inf + I*NaN) = +Inf + I*NaN */
	if (__builtin_isnan(rx))
		return (__complex_packl(__builtin_fabsl(ry), rx));
	/* cacoshl(0 + I*NaN) = NaN + I*NaN */
	if (__builtin_isnan(ry))
		return (__complex_packl(ry, ry));
	return (__complex_packl(__builtin_fabsl(ry), __builtin_copysignl(rx, cimagl(z))));
}

/*
 * Optimized version of clogl() for |z| finite and larger than ~RECIP_EPSILON.
 */
static long double complex
clog_for_large_values(long double complex z)
{
	long double x, y;
	long double ax, ay, t;

	x = creall(z);
	y = cimagl(z);
	ax = __builtin_fabsl(x);
	ay = __builtin_fabsl(y);
	if (ax < ay) {
		t = ax;
		ax = ay;
		ay = t;
	}

	/*
	 * Avoid overflow in extended_hypot() when x and y are both very large.
	 * Divide x and y by E, and then add 1 to the logarithm.  This depends
	 * on E being larger than __complex_sqrtl(2).
	 * Dividing by E causes an insignificant loss of accuracy; however
	 * this method is still poor since it is unnecessarily slow.
	 */
	if (ax > LDBL_MAX / 2)
		return (__complex_packl(__complex_logl(extended_hypot(x / m_e, y / m_e)) + 1, __complex_atan2l(y, x)));

	/*
	 * Avoid overflow when x or y is large.  Avoid underflow when x or
	 * y is small.
	 */
	if (ax > QUARTER_SQRT_MAX || ay < SQRT_MIN)
		return (__complex_packl(__complex_logl(extended_hypot(x, y)), __complex_atan2l(y, x)));

	return (__complex_packl(__complex_logl(ax * ax + ay * ay) / 2, __complex_atan2l(y, x)));
}

/*
 *				=================
 *				| catanh, catan |
 *				=================
 */

/*
 * sum_squares(x,y) = x*x + y*y (or just x*x if y*y would underflow).
 * Assumes x*x and y*y will not overflow.
 * Assumes x and y are finite.
 * Assumes y is non-negative.
 * Assumes __builtin_fabsl(x) >= LDBL_EPSILON.
 */
static inline long double
sum_squares(long double x, long double y)
{

	/* Avoid underflow when y is small. */
	if (y < SQRT_MIN)
		return (x * x);

	return (x * x + y * y);
}

/*
 * real_part_reciprocal(x, y) = Re(1/(x+I*y)) = x/(x*x + y*y).
 * Assumes x and y are not NaN, and one of x and y is larger than
 * RECIP_EPSILON.  We avoid unwarranted underflow.  It is important to not use
 * the code creall(1/z), because the imaginary part may produce an unwanted
 * underflow.
 * This is only called in a context where inexact is always raised before
 * the call, so no effort is made to avoid or force inexact.
 */
static inline long double
real_part_reciprocal(long double x,long double y)
{
	long double ax = __builtin_fabsl(x),ay = __builtin_fabsl(y);
	long double ratio;

	if(__builtin_isinf(x) || __builtin_isinf(y))
		return(__builtin_copysignl(0.0L,x));
	if(ax >= ay)
	{
		ratio = y / x;
		return((1.0L / x) / (1.0L + ratio * ratio));
	}

	ratio = x / y;
	return((ratio / y) / (1.0L + ratio * ratio));
}

/*
 * catanhl(z) = __complex_logl((1+z)/(1-z)) / 2
 *           = __complex_log1pl(4*x / |z-1|^2) / 4
 *             + I * __complex_atan2l(2*y, (1-x)*(1+x)-y*y) / 2
 *
 * catanhl(z) = z + O(z^3)   as z -> 0
 *
 * catanhl(z) = 1/z + sign(y)*I*PI/2 + O(1/z^3)   as z -> infinity
 * The above formula works for the real part as well, because
 * Re(catanhl(z)) = x/|z|^2 + O(x/z^4)
 *    as z -> infinity, uniformly in x
 */
long double complex
catanhl(long double complex z)
{
	long double x, y, ax, ay, rx, ry;

	x = creall(z);
	y = cimagl(z);
	ax = __builtin_fabsl(x);
	ay = __builtin_fabsl(y);

	/* This helps handle many cases. */
	if (y == 0 && ax <= 1)
		return (__complex_packl(extended_atanh(x), y));

	/* To ensure the same accuracy as extended_atan(), and to filter out z = 0. */
	if (x == 0)
		return (__complex_packl(x, extended_atan(y)));

	if (__builtin_isnan(x) || __builtin_isnan(y)) {
		/* catanhl(+-Inf + I*NaN) = +-0 + I*NaN */
		if (__builtin_isinf(x))
			return (__complex_packl(__builtin_copysignl(0, x), y + y));
		/* catanhl(NaN + I*+-Inf) = sign(NaN)0 + I*+-PI/2 */
		if (__builtin_isinf(y))
			return (__complex_packl(__builtin_copysignl(0, x),
			    __builtin_copysignl(pio2_hi + pio2_lo, y)));
		/*
		 * All other cases involving NaN return NaN + I*NaN.
		 * C99 leaves it optional whether to raise invalid if one of
		 * the arguments is not NaN, so we opt not to raise it.
		 */
		return (__complex_packl(x + 0.0L + (y + 0), x + 0.0L + (y + 0)));
	}

	if (ax > RECIP_EPSILON || ay > RECIP_EPSILON)
		return (__complex_packl(real_part_reciprocal(x, y),
		    __builtin_copysignl(pio2_hi + pio2_lo, y)));

	if (ax < SQRT_3_EPSILON / 2 && ay < SQRT_3_EPSILON / 2) {
		/*
		 * z = 0 was filtered out above.  All other cases must raise
		 * inexact, but this is the only only that needs to do it
		 * explicitly.
		 */
		raise_inexact();
		return (z);
	}

	if (ax == 1 && ay < LDBL_EPSILON)
		rx = (m_ln2 - __complex_logl(ay)) / 2;
	else
		rx = __complex_log1pl(4 * ax / sum_squares(ax - 1, ay)) / 4;

	if (ax == 1)
		ry = __complex_atan2l(2, -ay) / 2;
	else if (ay < LDBL_EPSILON)
		ry = __complex_atan2l(2 * ay, (1 - ax) * (1 + ax)) / 2;
	else
		ry = __complex_atan2l(2 * ay, (1 - ax) * (1 + ax) - ay * ay) / 2;

	return (__complex_packl(__builtin_copysignl(rx, x), __builtin_copysignl(ry, y)));
}

/*
 * catanl(z) = reverse(catanhl(reverse(z)))
 * where reverse(x + I*y) = y + I*x = I*conjl(z).
 */
long double complex
catanl(long double complex z)
{
	long double complex w = catanhl(__complex_packl(cimagl(z), creall(z)));

	return (__complex_packl(cimagl(w), creall(w)));
}

#endif /* COMPLEX_SUPPORT */
