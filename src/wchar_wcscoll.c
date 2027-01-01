/*
 * $Id: wchar_wscoll.c,v 1.3 2006-01-08 12:04:27 obarthel Exp $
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

STATIC int
compare_in_locale(const wchar_t *ws1,const wchar_t *ws2,struct Locale *locale)
{
	DECLARE_LOCALEBASE();
	char buffer1[128],buffer2[128];
	char *narrow1,*narrow2;
	int result = 0;

	if(locale == NULL)
		return(wcscmp(ws1,ws2));

	if(LocaleBase == NULL)
	{
		__set_errno(ENOSYS);
		return(0);
	}

	narrow1 = __wchar_narrow(ws1,buffer1,sizeof(buffer1),1);
	if(narrow1 != NULL)
	{
		narrow2 = __wchar_narrow(ws2,buffer2,sizeof(buffer2),1);
		if(narrow2 != NULL)
		{
			result = StrnCmp(locale,(STRPTR)narrow1,(STRPTR)narrow2,-1,SC_COLLATE1);
			if(narrow2 != buffer2)
				free(narrow2);
		}
		if(narrow1 != buffer1)
			free(narrow1);
	}

	return(result);
}

int
wcscoll(const wchar_t *ws1,const wchar_t *ws2)
{
	int result;

	__locale_lock();
	result = compare_in_locale(ws1,ws2,__locale_table[LC_COLLATE]);
	__locale_unlock();

	return(result);
}

int
wcscoll_l(const wchar_t *ws1,const wchar_t *ws2,locale_t locale)
{
	int result;

	if(locale == NULL)
		return(wcscoll(ws1,ws2));

	__locale_lock();
	result = compare_in_locale(ws1,ws2,(struct Locale *)locale);
	__locale_unlock();

	return(result);
}
