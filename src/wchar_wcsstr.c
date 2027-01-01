/* SPDX-License-Identifier: BSD-3-Clause */

#include "wchar_headers.h"

wchar_t *
wcsstr(const wchar_t *s,const wchar_t *needle)
{
	size_t length = wcslen(needle);

	if(length == 0)
		return((wchar_t *)s);

	while(*s != L'\0')
	{
		if(*s == *needle && wcsncmp(s,needle,length) == 0)
			return((wchar_t *)s);
		s++;
	}

	return(NULL);
}
