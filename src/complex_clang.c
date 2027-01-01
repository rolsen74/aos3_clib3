/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_headers.h"

#if defined(COMPLEX_SUPPORT)

#define CLIB3_COMPLEX_UNARY(type,name) \
void __clib3_##name(type complex *result,const type complex *value); \
void __clib3_##name(type complex *result,const type complex *value) \
{ \
	*result = name(*value); \
}

#define CLIB3_COMPLEX_BINARY(type,name) \
void __clib3_##name(type complex *result,const type complex *left,const type complex *right); \
void __clib3_##name(type complex *result,const type complex *left,const type complex *right) \
{ \
	*result = name(*left,*right); \
}

#define CLIB3_COMPLEX_REAL(type,name) \
void __clib3_##name(type *result,const type complex *value); \
void __clib3_##name(type *result,const type complex *value) \
{ \
	*result = name(*value); \
}

#define CLIB3_COMPLEX_FAMILY(wrapper,name) \
	wrapper(double,name) wrapper(float,name##f) wrapper(long double,name##l)

CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_REAL,creal)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_REAL,cimag)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,conj)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_REAL,carg)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,cacos)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,casin)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,catan)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,ccos)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,csin)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,ctan)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,cacosh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,casinh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,catanh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,ccosh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,csinh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,ctanh)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,cexp)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,clog)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_REAL,cabs)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_BINARY,cpow)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,csqrt)
CLIB3_COMPLEX_FAMILY(CLIB3_COMPLEX_UNARY,cproj)

#endif /* COMPLEX_SUPPORT */
