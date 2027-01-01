/*
 * $Id: stdio_fseek.c,v 1.10 2006-01-08 12:04:24 obarthel Exp $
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

#ifndef _STDIO_HEADERS_H
#include "stdio_headers.h"
#endif /* _STDIO_HEADERS_H */

/****************************************************************************/

int
fseek(FILE *stream, long int offset, int wherefrom)
{
	struct iob * file = (struct iob *)stream;
	struct file_action_message fam;
	LONG position;
	int result = SEEK_ERROR;

	ENTER();

	SHOWPOINTER(stream);
	SHOWVALUE(offset);
	SHOWVALUE(wherefrom);

	assert(stream != NULL);

	if(__check_abort_enabled)
		__check_abort();

	flockfile(stream);

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(stream == NULL)
		{
			SHOWMSG("invalid stream parameter");

			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	assert( __is_valid_iob(file) );
	assert( FLAG_IS_SET(file->iob_Flags,IOBF_IN_USE) );
	assert( file->iob_BufferSize > 0 );

 	if(FLAG_IS_CLEAR(file->iob_Flags,IOBF_IN_USE))
 	{
 		SHOWMSG("this file is not even in use");

		SET_FLAG(file->iob_Flags,IOBF_ERROR);

		__set_errno(EBADF);
 
 		goto out;
 	}

	if(wherefrom < SEEK_SET || wherefrom > SEEK_END)
	{
		SHOWMSG("invalid wherefrom parameter");

		SET_FLAG(file->iob_Flags,IOBF_ERROR);

		__set_errno(EINVAL);

		goto out;
	}

	/* The underlying file position includes unread buffered bytes. */
	if(wherefrom == SEEK_CUR && __iob_read_buffer_is_valid(file))
	{
		LONG unread = __iob_num_seekback_bytes(file);

		if(offset < LONG_MIN + unread)
		{
			SET_FLAG(file->iob_Flags,IOBF_ERROR);
			__set_errno(EOVERFLOW);
			goto out;
		}

		offset -= unread;
	}

	if(__iob_write_buffer_is_valid(file) && __flush_iob_write_buffer(file) < 0)
		goto out;

	fam.fam_Action	= file_action_seek;
	fam.fam_Offset	= offset;
	fam.fam_Mode	= wherefrom;
	fam.fam_Error	= OK;

	assert( file->iob_Action != NULL );

	/* A position of -1 can also represent a valid offset above 2 GB. */
	position = (*file->iob_Action)(file,&fam);
	if(position == SEEK_ERROR && fam.fam_Error != OK)
	{
		SET_FLAG(file->iob_Flags,IOBF_ERROR);
		__set_errno(fam.fam_Error);
		goto out;
	}

	if(position < 0)
		__set_errno(OK);

	/* A successful seek discards both read-ahead and pushed-back bytes. */
	file->iob_BufferReadBytes = 0;
	file->iob_BufferPosition = 0;
	CLEAR_FLAG(file->iob_Flags,IOBF_EOF_REACHED | IOBF_PUSHBACK);

	result = OK;

 out:

	funlockfile(stream);

	RETURN(result);
	return(result);
}
