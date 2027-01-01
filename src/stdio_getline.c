/* SPDX-License-Identifier: BSD-3-Clause */

#include "stdio_headers.h"

ssize_t
getline(char **line,size_t *capacity,FILE *stream)
{
	return(getdelim(line,capacity,'\n',stream));
}
