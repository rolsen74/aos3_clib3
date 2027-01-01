/* SPDX-License-Identifier: BSD-3-Clause */

#include "wchar_headers.h"

int
vwscanf(const wchar_t *format,va_list arg)
{
	return(vfwscanf(stdin,format,arg));
}
