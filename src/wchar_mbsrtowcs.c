/*
 * $Id: wchar_mbsrtowcs.c,v 1.3 2006-01-08 12:04:27 obarthel Exp $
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

/****************************************************************************/

size_t
mbsnrtowcs(wchar_t *dst,const char **src,size_t input_limit,size_t len,mbstate_t *ps)
{
	const unsigned char *s;
	size_t count = 0;

	if(src == NULL)
	{
		__set_errno(EFAULT);
		return((size_t)-1);
	}

	s = (const unsigned char *)*src;
	if(s == NULL)
		return(0);

	while(count < input_limit && (dst == NULL || count < len))
	{
		unsigned char c = s[count];

		if(dst != NULL)
			dst[count] = (wchar_t)c;

		if(c == 0)
		{
			if(dst != NULL)
			{
				*src = NULL;
				if(ps != NULL)
					*ps = 0;
			}
			return(count);
		}

		count++;
	}

	if(dst != NULL)
	{
		*src = (const char *)(s + count);
		if(count != 0 && ps != NULL)
			*ps = 0;
	}

	return(count);
}

size_t
mbsrtowcs(wchar_t *dst,const char **src,size_t len,mbstate_t *ps)
{
	return(mbsnrtowcs(dst,src,(size_t)-1,len,ps));
}
