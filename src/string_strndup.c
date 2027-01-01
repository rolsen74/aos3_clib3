/* SPDX-License-Identifier: BSD-3-Clause */

#include "string_headers.h"

char *
strndup(const char *s,size_t limit)
{
	size_t length = strnlen(s,limit);
	char *copy;

	if(length == (size_t)-1)
	{
		__set_errno(ENOMEM);
		return(NULL);
	}

	copy = malloc(length + 1);
	if(copy != NULL)
	{
		memcpy(copy,s,length);
		copy[length] = '\0';
	}

	return(copy);
}
