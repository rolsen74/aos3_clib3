/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_headers.h"

#if defined(COMPLEX_SUPPORT)

/* Evaluate binary32 operations with binary64 intermediate precision. */
#define COMPLEX_FLOAT(name) \
float complex name##f(float complex z) \
{ \
	double complex result = name(__complex_pack(REAL(z),IMAG(z))); \
	return(__complex_packf((float)REAL(result),(float)IMAG(result))); \
}

COMPLEX_FLOAT(cacos)
COMPLEX_FLOAT(cacosh)
COMPLEX_FLOAT(casin)
COMPLEX_FLOAT(casinh)
COMPLEX_FLOAT(catan)
COMPLEX_FLOAT(catanh)
COMPLEX_FLOAT(ccos)
COMPLEX_FLOAT(ccosh)
COMPLEX_FLOAT(csin)
COMPLEX_FLOAT(csinh)
COMPLEX_FLOAT(ctan)
COMPLEX_FLOAT(ctanh)
COMPLEX_FLOAT(cexp)
COMPLEX_FLOAT(clog)
COMPLEX_FLOAT(csqrt)
COMPLEX_FLOAT(cproj)

#undef COMPLEX_FLOAT

float
cabsf(float complex z)
{
	return(hypotf(REAL(z),IMAG(z)));
}

float complex
cpowf(float complex z,float complex w)
{
	double complex result = cpow(__complex_pack(REAL(z),IMAG(z)),__complex_pack(REAL(w),IMAG(w)));

	return(__complex_packf((float)REAL(result),(float)IMAG(result)));
}

#endif /* COMPLEX_SUPPORT */
