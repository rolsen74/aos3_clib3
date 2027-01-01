/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef _FENV_M68K_H
#define _FENV_M68K_H

#if defined(M68881_FLOATING_POINT_SUPPORT)

/* Keep the public exception and rounding constants independent of the FPU. */
#define FPCR_ROUND_MASK 0x0030U
#define FPCR_ENABLE_MASK 0xff00U
#define FPSR_ACCRUED_MASK 0xf8U
#define FPSR_CURRENT_MASK 0xff00U

static __inline__ unsigned int
read_fpcr(void)
{
	unsigned int value;

	__asm __volatile("fmove%.l fpcr,%0" : "=d" (value));
	return(value);
}

static __inline__ void
write_fpcr(unsigned int value)
{
	__asm __volatile("fmove%.l %0,fpcr" : : "d" (value) : "memory");
}

static __inline__ unsigned int
read_fpsr(void)
{
	unsigned int value;

	__asm __volatile("fmove%.l fpsr,%0" : "=d" (value));
	return(value);
}

static __inline__ void
write_fpsr(unsigned int value)
{
	__asm __volatile("fmove%.l %0,fpsr" : : "d" (value) : "memory");
}

static __inline__ unsigned int
native_exceptions(int flags)
{
	return(((flags & FE_INVALID) ? 0x80U : 0) |
	       ((flags & FE_OVERFLOW) ? 0x40U : 0) |
	       ((flags & FE_UNDERFLOW) ? 0x20U : 0) |
	       ((flags & FE_DIVBYZERO) ? 0x10U : 0) |
	       ((flags & FE_INEXACT) ? 0x08U : 0));
}

static __inline__ int
public_exceptions(unsigned int status)
{
	return(((status & 0x80U) ? FE_INVALID : 0) |
	       ((status & 0x40U) ? FE_OVERFLOW : 0) |
	       ((status & 0x20U) ? FE_UNDERFLOW : 0) |
	       ((status & 0x10U) ? FE_DIVBYZERO : 0) |
	       ((status & 0x08U) ? FE_INEXACT : 0));
}

#endif /* M68881_FLOATING_POINT_SUPPORT */

#endif /* _FENV_M68K_H */
