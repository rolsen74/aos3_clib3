/* SPDX-License-Identifier: BSD-3-Clause */

#include "wchar_headers.h"

wchar_t *
wcsrchr(const wchar_t *s,wchar_t c)
{
	const wchar_t *last = NULL;

	do
	{
		if(*s == c)
			last = s;
	}
	while(*s++ != L'\0');

	return((wchar_t *)last);
}
