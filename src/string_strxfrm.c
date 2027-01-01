/*
 * $Id: string_strxfrm.c,v 1.5 2006-01-08 12:04:27 obarthel Exp $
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

#ifndef _STRING_HEADERS_H
#include "string_headers.h"
#endif /* _STRING_HEADERS_H */

#ifndef _LOCALE_HEADERS_H
#include "locale_headers.h"
#endif /* _LOCALE_HEADERS_H */

/****************************************************************************/

/* StrConvert reports the bytes it placed in the buffer, excluding the
   terminator. Use spare capacity to distinguish a complete key from a
   truncated one or one that fits exactly. */
STATIC size_t
get_collation_key(struct Locale *locale,char *dest,const char *src,size_t len)
{
	DECLARE_LOCALEBASE();
	char local_buffer[64];
	char *allocated = NULL;
	char *key;
	size_t capacity;
	size_t result;

	assert( LocaleBase != NULL );

	if(len >= sizeof(local_buffer))
	{
		key = dest;
		capacity = len;
	}
	else
	{
		key = local_buffer;
		capacity = sizeof(local_buffer);
	}

	while(TRUE)
	{
		char *next;

		result = StrConvert(locale,(STRPTR)src,key,capacity,SC_COLLATE1);
		if(result < capacity-1)
		{
			if(key != dest && result < len)
				memcpy(dest,key,result+1);
			break;
		}

		if(capacity > (size_t)-1 / 2)
		{
			__set_errno(EOVERFLOW);
			result = (size_t)-1;
			break;
		}

		capacity *= 2;
		next = realloc(allocated,capacity);
		if(next == NULL)
		{
			__set_errno(ENOMEM);
			result = (size_t)-1;
			break;
		}

		allocated = next;
		key = allocated;
	}

	if(allocated != NULL)
		free(allocated);

	return(result);
}

/****************************************************************************/

size_t
strxfrm(char *dest, const char *src, size_t len)
{
	size_t result = 0;

	ENTER();

	SHOWPOINTER(dest);
	SHOWSTRING(src);
	SHOWVALUE(len);

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(src == NULL || (len != 0 && dest == NULL))
		{
			SHOWMSG("invalid parameters");

			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	assert( src != NULL && (len == 0 || dest != NULL) );

	__locale_lock();

	if(__locale_table[LC_COLLATE] != NULL)
	{
		result = get_collation_key(__locale_table[LC_COLLATE],dest,src,len);
	}
	else
	{
		result = strlcpy(dest,src,len);
	}

	__locale_unlock();

 out:

	RETURN(result);
	return(result);
}
