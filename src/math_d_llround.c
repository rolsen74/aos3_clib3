/* SPDX-License-Identifier: BSD-3-Clause */

#include "math_headers.h"

#if defined(FLOATING_POINT_SUPPORT)

long long int
llround(double x)
{
	double rounded = round(x);

	/* The exclusive upper bound is exact even if LLONG_MAX rounds up. */
	if(!isfinite(rounded) || rounded < (double)LLONG_MIN || rounded >= -(double)LLONG_MIN)
	{
		__set_errno(EDOM);
		return(LLONG_MIN);
	}

	return((long long int)rounded);
}

#endif /* FLOATING_POINT_SUPPORT */
