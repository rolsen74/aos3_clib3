/* SPDX-License-Identifier: BSD-3-Clause */

#include "wchar_headers.h"

int
vswscanf(const wchar_t *s,const wchar_t *format,va_list arg)
{
	return(__wide_vscanf(NULL,s,format,arg));
}
