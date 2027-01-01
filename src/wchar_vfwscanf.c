/* SPDX-License-Identifier: BSD-3-Clause */

#include "wchar_headers.h"

int
vfwscanf(FILE *stream,const wchar_t *format,va_list arg)
{
	if(stream == NULL)
	{
		__set_errno(EFAULT);
		return(EOF);
	}

	return(__wide_vscanf(stream,NULL,format,arg));
}
