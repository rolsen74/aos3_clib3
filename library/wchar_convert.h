/*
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

#ifndef _WCHAR_CONVERT_H
#define _WCHAR_CONVERT_H

/****************************************************************************/

#if defined(USE_64_BIT_INTS)
typedef unsigned long long wchar_uint_t;
#else
typedef unsigned long wchar_uint_t;
#endif

extern wchar_uint_t __wchar_parse_integer(const wchar_t *str, wchar_t **end,
	int base, wchar_uint_t positive_limit, wchar_uint_t negative_limit,
	int *negative, int *overflow);

/****************************************************************************/

/* A native byte represents one wide code unit. Return a narrow copy in
   buffer, or an allocated copy when it does not fit. */
STATIC INLINE char *
__wchar_narrow(const wchar_t *wide, char *buffer, size_t capacity, int require_all)
{
	size_t length = 0;
	size_t i;
	char *narrow = buffer;

	while(wide[length] != L'\0' && (unsigned long)wide[length] <= UCHAR_MAX)
		length++;

	if(require_all && wide[length] != L'\0')
	{
		__set_errno(EILSEQ);
		return(NULL);
	}

	if(length >= capacity)
	{
		narrow = malloc(length+1);
		if(narrow == NULL)
			return(NULL);
	}

	for(i = 0; i < length; i++)
		((unsigned char *)narrow)[i] = (unsigned char)wide[i];
	narrow[length] = '\0';

	return(narrow);
}

/****************************************************************************/

#endif /* _WCHAR_CONVERT_H */
