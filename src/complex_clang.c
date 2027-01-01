/* SPDX-License-Identifier: BSD-3-Clause */

#include "complex_headers.h"

#if defined(COMPLEX_SUPPORT)

#include <float.h>
#include <stdint.h>
#include <string.h>

/* Classic GCC and LLVM use different explicit integer bits for binary80
   infinity. Leave finite values and NaN payloads untouched at the boundary. */
static void
convert_infinity(void *value,size_t size,int to_clang)
{
#if defined(__m68k__) && LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384
	uint32_t words[3];

	if(size != sizeof(words))
		return;

	memcpy(words,value,sizeof(words));
	if((words[0] & 0x7fff0000U) == 0x7fff0000U &&
	   (words[1] & 0x7fffffffU) == 0 && words[2] == 0)
	{
		words[1] = to_clang ? 0x80000000U : 0;
		memcpy(value,words,sizeof(words));
	}
#else
	(void)value;
	(void)size;
	(void)to_clang;
#endif
}

static void
convert_complex_infinity(void *value,size_t component_size,int to_clang)
{
	convert_infinity(value,component_size,to_clang);
	convert_infinity((unsigned char *)value + component_size,component_size,to_clang);
}

#define CLIB3_COMPLEX_UNARY(type,name) \
void __clib3_##name(type complex *result,const type complex *value); \
void __clib3_##name(type complex *result,const type complex *value) \
{ \
	type complex converted; \
	memcpy(&converted,value,sizeof(converted)); \
	convert_complex_infinity(&converted,sizeof(type),0); \
	*result = name(converted); \
	convert_complex_infinity(result,sizeof(type),1); \
}

#define CLIB3_COMPLEX_BINARY(type,name) \
void __clib3_##name(type complex *result,const type complex *left,const type complex *right); \
void __clib3_##name(type complex *result,const type complex *left,const type complex *right) \
{ \
	type complex a,b; \
	memcpy(&a,left,sizeof(a)); \
	memcpy(&b,right,sizeof(b)); \
	convert_complex_infinity(&a,sizeof(type),0); \
	convert_complex_infinity(&b,sizeof(type),0); \
	*result = name(a,b); \
	convert_complex_infinity(result,sizeof(type),1); \
}

#define CLIB3_COMPLEX_REAL(type,name) \
void __clib3_##name(type *result,const type complex *value); \
void __clib3_##name(type *result,const type complex *value) \
{ \
	type complex converted; \
	memcpy(&converted,value,sizeof(converted)); \
	convert_complex_infinity(&converted,sizeof(type),0); \
	*result = name(converted); \
	convert_infinity(result,sizeof(type),1); \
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
