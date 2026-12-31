/*
 * $Id: stdarg.h,v 1.7 2006-01-08 12:06:14 obarthel Exp $
 *
 * :ts=4
 *
 * Portable ISO 'C' (1994) runtime library for the Amiga computer
 * Copyright (c) 2002-2015 by Olaf Barthel <obarthel (at) gmx.net>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Neither the name of Olaf Barthel nor the names of contributors
 *     may be used to endorse or promote products derived from this
 *     software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 *****************************************************************************
 *
 * Documentation and source code for this library, and the most recent library
 * build are available from <http://sourceforge.net/projects/clib2>.
 *
 *****************************************************************************
 */

#ifndef _STDARG_H
#define _STDARG_H

/****************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/****************************************************************************/

#ifndef __amigaos4__

/****************************************************************************/

#if defined(__GNUC__) && (__GNUC__ >= 3)

typedef __builtin_va_list va_list;

#define va_start(ap, last)	__builtin_va_start(ap, last)
#if defined(__clang__) && defined(__m68k__)
/* Clang locates the first unnamed argument correctly but its m68k
   va_arg can align a double more strictly than the caller did. */
static __inline__ void *
__clib_va_advance(va_list *ap, unsigned int size)
{
	char *argument = (char *)*ap;

	*ap = argument + ((size + 1U) & ~1U);
	return(argument);
}

#define va_arg(ap, type) \
	(((struct __attribute__((__packed__, __may_alias__)) { __typeof__(type) value; } *) \
	  __clib_va_advance(&(ap), sizeof(type)))->value)
#else
#define va_arg(ap, type)	__builtin_va_arg(ap, type)
#endif
#define va_end(ap)		__builtin_va_end(ap)
#define va_copy(dst, src)	__builtin_va_copy(dst, src)

#else

typedef char * va_list;

#define va_start(ap, last)	((void)(ap = (va_list)&(last) + sizeof(last)))
#define va_arg(ap, type)	((type *)(ap += sizeof(type)))[-1]
#define va_end(ap)		((void)0)
#define va_copy(dst,src)		((void)((dst) = (src)))

#endif /* __GNUC__ */
/****************************************************************************/

#else

/****************************************************************************/

#if defined(__GNUC__)

/* Use the compiler supplied, machine specific <stdarg.h> file. */
#undef _STDARG_H
#include_next "stdarg.h"

#include <sys/amigaos-va.h>

#else

#error "Unknown compiler"

#endif /* __GNUC__ */

/****************************************************************************/

#endif /* __amigaos4__ */

/****************************************************************************/

#ifdef __cplusplus
}
#endif /* __cplusplus */

/****************************************************************************/

#endif /* _STDARG_H */
