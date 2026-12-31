/*
 * $Id: wchar_wcstoul.c,v 1.3 2006-01-08 12:04:27 obarthel Exp $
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

#ifndef _WCHAR_HEADERS_H
#include "wchar_headers.h"
#endif /* _WCHAR_HEADERS_H */

#include "wchar_convert.h"

/****************************************************************************/

unsigned long
wcstoul(const wchar_t *str, wchar_t **ptr, int base)
{
	wchar_uint_t value;
	int negative;
	int overflow;

	value = __wchar_parse_integer(str,ptr,base,ULONG_MAX,ULONG_MAX,&negative,&overflow);

	if(overflow)
	{
		__set_errno(ERANGE);
		return(ULONG_MAX);
	}

	return(negative ? -(unsigned long)value : (unsigned long)value);
}

/****************************************************************************/

STATIC int
digit_value(wchar_t c)
{
	if(c >= L'0' && c <= L'9')
		return(c - L'0');

	if(c >= L'a' && c <= L'z')
		return(c - L'a' + 10);

	if(c >= L'A' && c <= L'Z')
		return(c - L'A' + 10);

	return(36);
}

wchar_uint_t
__wchar_parse_integer(const wchar_t *str, wchar_t **end, int base,
	wchar_uint_t positive_limit, wchar_uint_t negative_limit,
	int *negative, int *overflow)
{
	const wchar_t *digits;
	wchar_uint_t value = 0;
	wchar_uint_t limit, cutoff, cutlim;
	int digit;

	if(end != NULL)
		*end = (wchar_t *)str;
	*negative = 0;
	*overflow = 0;

	if(base != 0 && (base < 2 || base > 36))
	{
		__set_errno(EINVAL);
		return(0);
	}

	while((unsigned long)*str <= UCHAR_MAX && (isspace)((unsigned char)*str))
		str++;

	*negative = (*str == L'-');
	if(*negative || *str == L'+')
		str++;

	if((base == 0 || base == 16) && str[0] == L'0' &&
	   (str[1] == L'x' || str[1] == L'X') && digit_value(str[2]) < 16)
	{
		base = 16;
		str += 2;
	}

	if(base == 0)
		base = (*str == L'0') ? 8 : 10;

	limit = *negative ? negative_limit : positive_limit;
	cutoff = limit / (unsigned int)base;
	cutlim = limit % (unsigned int)base;

	digits = str;
	while((digit = digit_value(*str)) < base)
	{
		if(value > cutoff || (value == cutoff && (unsigned int)digit > cutlim))
			*overflow = 1;
		else if(!*overflow)
			value = value * (unsigned int)base + (unsigned int)digit;
		str++;
	}

	if(end != NULL && str != digits)
		*end = (wchar_t *)str;

	return(value);
}
