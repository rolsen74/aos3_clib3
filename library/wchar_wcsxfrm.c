/*
 * $Id: wchar_wcsxfrm.c,v 1.3 2006-01-08 12:04:27 obarthel Exp $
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

#include "locale_headers.h"
#include "wchar_convert.h"

/****************************************************************************/

size_t
wcsxfrm(wchar_t *dest, const wchar_t *src, size_t len)
{
	char buffer[128];
	char *narrow;
	size_t result = (size_t)-1;
	size_t i;

	__locale_lock();

	if(__locale_table[LC_COLLATE] == NULL)
	{
		result = wcslen(src);
		if(result < len)
			wmemcpy(dest,src,result+1);
	}
	else
	{
		narrow = __wchar_narrow(src,buffer,sizeof(buffer),1);
		if(narrow != NULL)
		{
			/* The key contains native bytes. Widen backwards in place. */
			result = strxfrm((char *)dest,narrow,len);
			if(result < len)
			{
				for(i = result; i != 0; i--)
					dest[i-1] = ((unsigned char *)dest)[i-1];
				dest[result] = L'\0';
			}
			if(narrow != buffer)
				free(narrow);
		}
	}

	__locale_unlock();
	return(result);
}
