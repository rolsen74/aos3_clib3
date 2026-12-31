/*
 * $Id: inttypes_strtoumax.c,v 1.4 2006-01-08 12:04:22 obarthel Exp $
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
 */

#ifndef _STDLIB_NULL_POINTER_CHECK_H
#include "stdlib_null_pointer_check.h"
#endif /* _STDLIB_NULL_POINTER_CHECK_H */

/****************************************************************************/

#ifndef _INTTYPES_HEADERS_H
#include "inttypes_headers.h"
#endif /* _INTTYPES_HEADERS_H */

/****************************************************************************/

static int
digit_value(unsigned char c)
{
	if(c >= '0' && c <= '9')
		return c - '0';
	if(c >= 'A' && c <= 'Z')
		return c - 'A' + 10;
	if(c >= 'a' && c <= 'z')
		return c - 'a' + 10;

	return 36;
}

/*
 * Parse the magnitude and record the sign. Use the supplied magnitude limit,
 * adding one for a negative signed result so INTMAX_MIN is representable.
 */
uintmax_t
__strto_uintmax(const char *str, char **endptr, int base, BOOL *negative,
	uintmax_t limit, BOOL *overflow)
{
	const char *first_digit;
	uintmax_t value = 0;
	uintmax_t cutoff;
	unsigned int cutlim;
	unsigned int digit;

	*negative = FALSE;
	*overflow = FALSE;
	if(endptr != NULL)
		*endptr = (char *)str;

#if defined(CHECK_FOR_NULL_POINTERS)
	if(str == NULL)
	{
		__set_errno(EFAULT);
		return 0;
	}
#endif
	assert(str != NULL);

	if(base != 0 && (base < 2 || base > 36))
	{
		__set_errno(EINVAL);
		return 0;
	}

	while((isspace)((unsigned char)*str))
		str++;

	if(*str == '-' || *str == '+')
	{
		*negative = (*str == '-');
		str++;
	}
	if(limit == (uintmax_t)INTMAX_MAX && *negative)
		limit++;

	if((base == 0 || base == 16) && str[0] == '0' &&
	   (str[1] == 'x' || str[1] == 'X') && digit_value(str[2]) < 16)
	{
		str += 2;
		base = 16;
	}
	if(base == 0)
		base = (*str == '0') ? 8 : 10;

	first_digit = str;
	cutoff = limit / (unsigned int)base;
	cutlim = limit % (unsigned int)base;
	while((digit = digit_value(*str)) < (unsigned int)base)
	{
		if(value > cutoff || (value == cutoff && digit > cutlim))
			*overflow = TRUE;
		if(!*overflow)
			value = value * (unsigned int)base + digit;

		str++;
	}

	if(str != first_digit && endptr != NULL)
		*endptr = (char *)str;

	if(*overflow)
	{
		__set_errno(ERANGE);
		return limit;
	}

	return value;
}

uintmax_t
strtoumax(const char *str, char **ptr, int base)
{
	BOOL negative, overflow;
	uintmax_t value = __strto_uintmax(str,ptr,base,&negative,UINTMAX_MAX,&overflow);

	if(negative && !overflow)
		return -value;

	return value;
}
