/*
 * $Id: stdlib_getenv.c,v 1.5 2006-01-08 12:04:25 obarthel Exp $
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

#ifndef _STDLIB_NULL_POINTER_CHECK_H
#include "stdlib_null_pointer_check.h"
#endif /* _STDLIB_NULL_POINTER_CHECK_H */

/****************************************************************************/

#ifndef _STDLIB_HEADERS_H
#include "stdlib_headers.h"
#endif /* _STDLIB_HEADERS_H */

/****************************************************************************/

char *
getenv(const char * name)
{
	static char env_var_buffer[FILENAME_MAX];
	static char * saved_buffer;
	char small_buffer[FILENAME_MAX];
	char * larger_buffer = NULL;
	char * buffer = small_buffer;
	size_t buffer_size = sizeof(small_buffer);
	char * result = NULL;

	ENTER();

	SHOWSTRING(name);

	assert( name != NULL );

	if(__check_abort_enabled)
		__check_abort();

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(name == NULL)
		{
			SHOWMSG("invalid name parameter");

			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	while(TRUE)
	{
		LONG length = GetVar((STRPTR)name,buffer,(LONG)buffer_size,0);
		LONG variable_size = IoErr();

		if(length < 0)
		{
			SHOWMSG("couldn't get the variable");

			__set_errno(__translate_io_error_to_errno(variable_size));
			goto out;
		}

		/* GetVar() reports the full size separately if it filled the buffer. */
		if(length < (LONG)buffer_size - 1 || variable_size < (LONG)buffer_size)
			break;

		if(variable_size == LONG_MAX)
		{
			__set_errno(EOVERFLOW);
			goto out;
		}

		buffer_size = (size_t)variable_size + 1;
		buffer = realloc(larger_buffer,buffer_size);
		if(buffer == NULL)
			goto out;

		larger_buffer = buffer;
	}

	/* The lookup name may point into the previous result. */
	free(saved_buffer);
	saved_buffer = larger_buffer;
	larger_buffer = NULL;

	if(saved_buffer == NULL)
	{
		strcpy(env_var_buffer,small_buffer);
		result = env_var_buffer;
	}
	else
	{
		result = saved_buffer;
	}

	SHOWSTRING(result);

 out:

	free(larger_buffer);

	RETURN(result);
	return(result);
}
