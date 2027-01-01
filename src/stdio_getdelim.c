/* SPDX-License-Identifier: BSD-3-Clause */

#include "stdio_headers.h"

ssize_t
getdelim(char **line,size_t *capacity,int delimiter,FILE *stream)
{
	const size_t max_length = (size_t)SSIZE_MAX;
	struct iob *file = (struct iob *)stream;
	size_t length = 0;
	ssize_t result = -1;
	int c;

	if(stream == NULL)
	{
		__set_errno(EINVAL);
		return(-1);
	}

	flockfile(stream);

	if(line == NULL || capacity == NULL)
	{
		__set_errno(EINVAL);
		goto error;
	}

	if(__fgetc_check(stream) < 0)
		goto error;

	while((c = __getc(stream)) != EOF)
	{
		if(length == max_length)
		{
			__set_errno(EOVERFLOW);
			goto unread;
		}

		if(*line == NULL || *capacity <= length + 1)
		{
			size_t size = *line == NULL ? 0 : *capacity;
			size_t grown = size == 0 ? 128 : size;
			char *buffer;

			if(grown <= length + 1)
				grown = grown > (max_length + 1) / 2 ? max_length + 1 : grown * 2;
			if(grown < length + 2)
				grown = length + 2;

			for(;;)
			{
				buffer = realloc(*line,grown);
				if(buffer != NULL || grown == length + 2)
					break;

				/* Keep spare capacity when a large growth request fails. */
				grown = length + 2 + (grown - (length + 2)) / 2;
			}
			if(buffer == NULL)
				goto unread;

			*line = buffer;
			*capacity = grown;
		}

		(*line)[length++] = (char)c;
		(*line)[length] = '\0';

		if(c == (unsigned char)delimiter)
			break;
	}

	if(c == EOF && FLAG_IS_CLEAR(file->iob_Flags,IOBF_EOF_REACHED))
		goto error;
	if(length != 0)
		result = (ssize_t)length;
	goto out;

 unread:
	{
		int saved_errno = errno;

		ungetc(c,stream);
		__set_errno(saved_errno);
	}
 error:
	SET_FLAG(file->iob_Flags,IOBF_ERROR);
 out:
	funlockfile(stream);
	return(result);
}
