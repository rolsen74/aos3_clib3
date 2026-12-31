/*
 * $Id: socket_select_signal.c,v 1.5 2006-11-16 14:39:23 obarthel Exp $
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

#if defined(SOCKET_SUPPORT)

/****************************************************************************/

#ifndef _SOCKET_HEADERS_H
#include "socket_headers.h"
#endif /* _SOCKET_HEADERS_H */

/****************************************************************************/

#ifndef _STDLIB_MEMORY_H
#include "stdlib_memory.h"
#endif /* _STDLIB_MEMORY_H */

/****************************************************************************/

STATIC VOID
copy_fd_set(fd_set * to,fd_set * from,int num_fds)
{
	ENTER();

	SHOWPOINTER(to);
	SHOWPOINTER(from);
	SHOWVALUE(num_fds);

	if(to != NULL && from != NULL && num_fds > 0)
	{
		size_t num_bytes;

		num_bytes = sizeof(unsigned long) * (((size_t)num_fds + 31) / 32);

		SHOWVALUE(num_bytes);

		memmove(to,from,num_bytes);
	}

	LEAVE();
}

/****************************************************************************/

STATIC VOID
zero_fd_set(fd_set * set,int num_fds)
{
	ENTER();

	SHOWPOINTER(set);
	SHOWVALUE(num_fds);

	if(set != NULL && num_fds > 0)
	{
		size_t num_bytes;

		num_bytes = sizeof(unsigned long) * (((size_t)num_fds + 31) / 32);

		SHOWVALUE(num_bytes);

		memset(set,0,num_bytes);
	}

	LEAVE();
}

/****************************************************************************/

STATIC fd_set *
allocate_fd_set(int num_fds,fd_set * duplicate_this_set)
{
	fd_set * result = NULL;
	size_t num_bytes;
	fd_set * set;

	ENTER();

	assert( num_fds > 0 );

	SHOWVALUE(num_fds);

	num_bytes = sizeof(unsigned long) * (((size_t)num_fds + 31) / 32);

	SHOWVALUE(num_bytes);

	set = (fd_set *)malloc(num_bytes);
	if(set != NULL)
	{
		if(duplicate_this_set != NULL)
			copy_fd_set(set,duplicate_this_set,num_fds);
		else
			zero_fd_set(set,num_fds);

		result = set;
	}

	RETURN(result);
	return(result);
}

/****************************************************************************/

STATIC VOID
free_fd_set(fd_set * set)
{
	if(set != NULL)
		free(set);
}

/****************************************************************************/

STATIC VOID
fix_datestamp(struct DateStamp * ds)
{
	const LONG ticks_per_minute	= 60 * TICKS_PER_SECOND;
	const LONG minutes_per_day	= 24 * 60;

	assert( ds != NULL );

	while(ds->ds_Minute	>= minutes_per_day ||
	      ds->ds_Tick	>= ticks_per_minute)
	{
		if(ds->ds_Minute >= minutes_per_day)
		{
			ds->ds_Days++;

			ds->ds_Minute -= minutes_per_day;
		}

		if(ds->ds_Tick >= ticks_per_minute)
		{
			ds->ds_Minute++;

			ds->ds_Tick -= ticks_per_minute;
		}
	}
}

/****************************************************************************/

STATIC struct DateStamp *
timeval_to_datestamp(struct DateStamp * ds,const struct timeval * tv)
{
	assert( ds != NULL && tv != NULL );

	ds->ds_Days		= (tv->tv_secs / (24 * 60 * 60));
	ds->ds_Minute	= (tv->tv_secs % (24 * 60 * 60)) / 60;
	ds->ds_Tick		= (tv->tv_secs % 60) * TICKS_PER_SECOND + (TICKS_PER_SECOND * tv->tv_micro) / 1000000;

	fix_datestamp(ds);

	return(ds);
}

/****************************************************************************/

STATIC VOID
add_dates(struct DateStamp * to,const struct DateStamp * from)
{
	assert( to != NULL && from != NULL );

	to->ds_Tick		+= from->ds_Tick;
	to->ds_Minute	+= from->ds_Minute;
	to->ds_Days		+= from->ds_Days;

	fix_datestamp(to);
}

/****************************************************************************/

STATIC BOOL
map_descriptor_sets(
	const fd_set *	input_fds,
	int				num_input_fds,

	fd_set *		socket_fds,
	int				num_socket_fds,
	int *			total_socket_fd_ptr,

	fd_set *		file_fds,
	int				num_file_fds,
	int *			total_file_fd_ptr)
{
	ENTER();

	SHOWPOINTER(input_fds);
	SHOWVALUE(num_input_fds);

	SHOWPOINTER(socket_fds);
	SHOWVALUE(num_socket_fds);

	SHOWPOINTER(file_fds);
	SHOWVALUE(num_file_fds);

	/* This routine maps file descriptor sets
	 * from one format to another. We map
	 * socket descriptors and regular file
	 * descriptor sets.
	 */
	if(input_fds != NULL && num_input_fds > 0)
	{
		int total_socket_fd;
		int total_file_fd;
		struct fd * fd;
		int file_fd;

		total_socket_fd	= (*total_socket_fd_ptr);
		total_file_fd	= (*total_file_fd_ptr);

		SHOWVALUE(total_socket_fd);
		SHOWVALUE(total_file_fd);

		for(file_fd = 0 ; file_fd < num_input_fds ; file_fd++)
		{
			if(NOT FD_ISSET(file_fd,input_fds))
				continue;

			D(("descriptor %ld is set",file_fd));

			fd = __get_file_descriptor(file_fd);
			if(fd == NULL)
			{
				__set_errno(EBADF);
				RETURN(FALSE);
				return(FALSE);
			}

			/* Is this a socket descriptor? */
			if(FLAG_IS_SET(fd->fd_Flags,FDF_IS_SOCKET))
			{
				int socket_fd = fd->fd_Socket;

				D(("corresponds to socket #%ld",socket_fd));

				if(socket_fds != NULL && (unsigned int)socket_fd < (unsigned int)num_socket_fds)
				{
					SHOWMSG("setting it");

					((unsigned long *)socket_fds)[socket_fd >> 5] |= 1UL << (socket_fd & 31);

					if(total_socket_fd < socket_fd+1)
						total_socket_fd = socket_fd+1;
				}
				else
				{
					SHOWMSG("can't set it, though");
				}
			}
			else
			{
				/* We watch files bound to console streams and disk
				   files which may have data stored in them. */
				if(FLAG_IS_SET(fd->fd_Flags,FDF_STDIO))
				{
					SHOWMSG("this is a file, or otherwise unsuitable");
					continue;
				}

				if(FLAG_IS_SET(fd->fd_Flags,FDF_IS_INTERACTIVE))
				{
					SHOWMSG("this is an interactive stream");
				}
				else
				{
					D_S(struct FileInfoBlock,fib);

					/* Let's see if we can examine the file. Some file systems
					   may not support this. */
					if(CANNOT __safe_examine_file_handle(fd->fd_File,fib))
					{
						SHOWMSG("file is unusable; we cannot examine the file.");
						continue;
					}

					/* If we can't make assumptions about the file position, then
					   this better be a pipe. */
					if(FLAG_IS_CLEAR(fd->fd_Flags,FDF_CACHE_POSITION) && fib->fib_DirEntryType != ST_PIPEFILE)
					{
						SHOWMSG("file is unusable; it is not a file system and not a pipe.");
						continue;
					}
				}

				if(file_fds != NULL && file_fd < num_file_fds)
				{
					SHOWMSG("setting it");

					FD_SET(file_fd,file_fds);

					if(total_file_fd < file_fd+1)
						total_file_fd = file_fd+1;
				}
				else
				{
					SHOWMSG("can't set it, though");
				}
			}
		}

		(*total_socket_fd_ptr)	= total_socket_fd;
		(*total_file_fd_ptr)	= total_file_fd;

		SHOWVALUE(total_socket_fd);
		SHOWVALUE(total_file_fd);
	}

	RETURN(TRUE);
	return(TRUE);
}

/****************************************************************************/

STATIC int
remap_descriptor_sets(
	const fd_set *	socket_fds,
	int				num_socket_fds,

	const fd_set *	file_fds,
	int				num_file_fds,

	fd_set *		output_fds,
	int				num_output_fds)
{
	int output_fd;
	int ready = 0;

	if(output_fds == NULL)
		return(0);

	/* Each set still contains its original request. A socket alias must
	   only be reported when its own descriptor was requested. */
	for(output_fd = 0 ; output_fd < num_output_fds ; output_fd++)
	{
		struct fd * fd;
		BOOL is_ready = FALSE;

		if(NOT FD_ISSET(output_fd,output_fds))
			continue;

		fd = __get_file_descriptor(output_fd);
		if(fd != NULL && FLAG_IS_SET(fd->fd_Flags,FDF_IS_SOCKET))
		{
			int socket_fd = fd->fd_Socket;

			if(socket_fds != NULL && (unsigned int)socket_fd < (unsigned int)num_socket_fds)
				is_ready = (((const unsigned long *)socket_fds)[socket_fd >> 5] & (1UL << (socket_fd & 31))) != 0;
		}
		else if(fd != NULL && file_fds != NULL && output_fd < num_file_fds)
		{
			is_ready = FD_ISSET(output_fd,file_fds);
		}

		if(is_ready)
			ready++;
		else
			FD_CLR(output_fd,output_fds);
	}

	return(ready);
}

/****************************************************************************/

STATIC VOID
get_num_descriptors_used(int num_fds,int * num_socket_used_ptr,int * num_file_used_ptr)
{
	int num_socket_used = 0;
	int num_file_used = 0;
	int which_file_fd;
	struct fd * fd;

	assert( num_socket_used_ptr != NULL );
	assert( num_file_used_ptr != NULL );

	SHOWMSG("figuring out which file descriptors are in use");

	for(which_file_fd = 0 ; which_file_fd < num_fds ; which_file_fd++)
	{
		fd = __get_file_descriptor(which_file_fd);
		if(fd != NULL)
		{
			if(FLAG_IS_SET(fd->fd_Flags,FDF_IS_SOCKET))
			{
				int which_socket_fd = fd->fd_Socket;

				if(num_socket_used < which_socket_fd+1)
					num_socket_used = which_socket_fd+1;
			}
			else
			{
				if(num_file_used < which_file_fd+1)
					num_file_used = which_file_fd+1;
			}
		}
	}

	(*num_socket_used_ptr)	= num_socket_used;
	(*num_file_used_ptr)	= num_file_used;
}

/****************************************************************************/

STATIC int
poll_files(fd_set * read_fds,fd_set * write_fds,int num_fds)
{
	int ready = 0;
	int i;

	__stdio_lock();

	for(i = 0 ; i < num_fds ; i++)
	{
		BOOL want_read = (read_fds != NULL && FD_ISSET(i,read_fds));
		BOOL want_write = (write_fds != NULL && FD_ISSET(i,write_fds));
		BOOL got_input = FALSE;
		BOOL got_output = FALSE;
		struct fd * fd;

		if(NOT want_read && NOT want_write)
			continue;

		fd = __get_file_descriptor(i);
		if(fd != NULL && FLAG_IS_CLEAR(fd->fd_Flags,FDF_IS_SOCKET | FDF_STDIO))
		{
			if(want_read && FLAG_IS_SET(fd->fd_Flags,FDF_READ))
			{
				PROFILE_OFF();
				if(FLAG_IS_SET(fd->fd_Flags,FDF_IS_INTERACTIVE))
				{
					got_input = WaitForChar(fd->fd_File,1);
				}
				else
				{
					D_S(struct FileInfoBlock,fib);

					if(__safe_examine_file_handle(fd->fd_File,fib))
					{
						if(FLAG_IS_SET(fd->fd_Flags,FDF_CACHE_POSITION))
							got_input = ((ULONG)fib->fib_Size > fd->fd_Position);
						else
							got_input = (fib->fib_Size != 0);
					}
				}
				PROFILE_ON();
			}

			/* DOS has no equivalent of polling whether a write can block. */
			got_output = want_write && FLAG_IS_SET(fd->fd_Flags,FDF_WRITE);
		}

		if(got_input)
			ready++;
		else if(want_read)
			FD_CLR(i,read_fds);

		if(got_output)
			ready++;
		else if(want_write)
			FD_CLR(i,write_fds);
	}

	__stdio_unlock();

	return(ready);
}

/****************************************************************************/

int
__select(int num_fds,fd_set *read_fds,fd_set *write_fds,fd_set *except_fds,struct timeval *timeout,unsigned long *signal_mask_ptr)
{
	fd_set * backup_socket_read_fds = NULL;
	fd_set * backup_socket_write_fds = NULL;
	fd_set * backup_socket_except_fds = NULL;

	fd_set * backup_file_read_fds = NULL;
	fd_set * backup_file_write_fds = NULL;

	fd_set * socket_read_fds = NULL;
	fd_set * socket_write_fds = NULL;
	fd_set * socket_except_fds = NULL;
	int total_socket_fd;

	fd_set * file_read_fds = NULL;
	fd_set * file_write_fds = NULL;
	int total_file_fd;

	ULONG signal_mask;

	BOOL mapped;
	int result = ERROR;

	int num_socket_used;
	int num_file_used;

	ENTER();

	SHOWVALUE(num_fds);
	SHOWPOINTER(read_fds);
	SHOWPOINTER(write_fds);
	SHOWPOINTER(except_fds);
	SHOWPOINTER(timeout);

	if(timeout != NULL)
	{
		SHOWVALUE(timeout->tv_secs);
		SHOWVALUE(timeout->tv_micro);
	}

	assert(__SocketBase != NULL);

	if(num_fds < 0 || (timeout != NULL && (timeout->tv_secs > 0x7FFFFFFFUL || timeout->tv_micro >= 1000000)))
	{
		__set_errno(EINVAL);
		goto out;
	}

	/* The public FD_* macros can address at most this many descriptors. */
	if(num_fds > FD_SETSIZE)
		num_fds = FD_SETSIZE;

	if(signal_mask_ptr != NULL)
	{
		signal_mask = (*signal_mask_ptr);
		(*signal_mask_ptr) = 0;
	}
	else
	{
		signal_mask = 0;
	}

	if(__check_abort_enabled)
		__check_abort();

	/* Figure out the number of file and socket descriptors in use. */
	get_num_descriptors_used(num_fds,&num_socket_used,&num_file_used);

	SHOWVALUE(num_socket_used);
	SHOWVALUE(num_file_used);

	/* Dynamically allocate the tables to keep track of which descriptor
	 * is ready for I/O.
	 */
	if(read_fds != NULL)
	{
		if(num_socket_used > 0)
		{
			SHOWMSG("allocating read socket fd_set");

			socket_read_fds = allocate_fd_set(num_socket_used,NULL);
			if(socket_read_fds == NULL)
				goto out;
		}

		if(num_file_used > 0)
		{
			SHOWMSG("allocating read file fd_set");

			file_read_fds = allocate_fd_set(num_file_used,NULL);
			if(file_read_fds == NULL)
				goto out;
		}
	}

	if(write_fds != NULL)
	{
		if(num_socket_used > 0)
		{
			SHOWMSG("allocating write socket fd_set");

			socket_write_fds = allocate_fd_set(num_socket_used,NULL);
			if(socket_write_fds == NULL)
				goto out;
		}

		if(num_file_used > 0)
		{
			SHOWMSG("allocating write file fd_set");

			file_write_fds = allocate_fd_set(num_file_used,NULL);
			if(file_write_fds == NULL)
				goto out;
		}
	}

	if(except_fds != NULL)
	{
		if(num_socket_used > 0)
		{
			SHOWMSG("allocating except socket fd_set");

			socket_except_fds = allocate_fd_set(num_socket_used,NULL);
			if(socket_except_fds == NULL)
				goto out;
		}
	}

	total_socket_fd	= 0;
	total_file_fd	= 0;

	SHOWMSG("mapping the fd_sets");

	/* Translate from the tables the caller provided to us
	 * to the local copies, which take the files and sockets
	 * into account.
	 */
	__stdio_lock();

	mapped =
		map_descriptor_sets(read_fds,	num_fds,	socket_read_fds,	num_socket_used,	&total_socket_fd,	file_read_fds,		num_file_used,	&total_file_fd) &&
		map_descriptor_sets(write_fds,	num_fds,	socket_write_fds,	num_socket_used,	&total_socket_fd,	file_write_fds,		num_file_used,	&total_file_fd) &&
		map_descriptor_sets(except_fds,	num_fds,	socket_except_fds,	num_socket_used,	&total_socket_fd,	NULL,				0,				&total_file_fd);

	__stdio_unlock();

	if(NOT mapped)
		goto out;

	if(total_file_fd == 0)
	{
		ULONG break_mask = signal_mask;
		ULONG abort_signals;

		if(__check_abort_enabled)
			break_mask |= __break_signal_mask;

		PROFILE_OFF();
		result = __WaitSelect(total_socket_fd,socket_read_fds,socket_write_fds,socket_except_fds,timeout,&break_mask);
		PROFILE_ON();

		abort_signals = break_mask & __break_signal_mask;
		if(__check_abort_enabled && abort_signals != 0)
		{
			SetSignal(abort_signals,abort_signals);
			__check_abort();
		}

		if(signal_mask_ptr != NULL)
			(*signal_mask_ptr) = break_mask & signal_mask;

		if(result == 0)
		{
			zero_fd_set(socket_read_fds,num_socket_used);
			zero_fd_set(socket_write_fds,num_socket_used);
			zero_fd_set(socket_except_fds,num_socket_used);
		}
	}
	else
	{
		struct DateStamp stop_when;
		struct timeval zero;
		BOOL poll_only = (timeout != NULL && timeout->tv_secs == 0 && timeout->tv_micro == 0);

		if(NOT poll_only)
		{
			/* The polling calls replace each mask with its ready subset. */
			if(socket_read_fds != NULL)
			{
				backup_socket_read_fds = allocate_fd_set(num_socket_used,socket_read_fds);
				if(backup_socket_read_fds == NULL)
					goto out;
			}
			if(socket_write_fds != NULL)
			{
				backup_socket_write_fds = allocate_fd_set(num_socket_used,socket_write_fds);
				if(backup_socket_write_fds == NULL)
					goto out;
			}
			if(socket_except_fds != NULL)
			{
				backup_socket_except_fds = allocate_fd_set(num_socket_used,socket_except_fds);
				if(backup_socket_except_fds == NULL)
					goto out;
			}
			if(file_read_fds != NULL)
			{
				backup_file_read_fds = allocate_fd_set(num_file_used,file_read_fds);
				if(backup_file_read_fds == NULL)
					goto out;
			}
			if(file_write_fds != NULL)
			{
				backup_file_write_fds = allocate_fd_set(num_file_used,file_write_fds);
				if(backup_file_write_fds == NULL)
					goto out;
			}
		}

		if(timeout != NULL && NOT poll_only)
		{
			struct DateStamp datestamp_timeout;

			PROFILE_OFF();
			DateStamp(&stop_when);
			PROFILE_ON();
			add_dates(&stop_when,timeval_to_datestamp(&datestamp_timeout,timeout));
		}

		while(TRUE)
		{
			result = 0;
			if(total_socket_fd > 0)
			{
				/* Poll the stack without waiting before examining DOS files. */
				zero.tv_secs = 0;
				zero.tv_micro = 0;

				PROFILE_OFF();
				result = __WaitSelect(total_socket_fd,socket_read_fds,socket_write_fds,socket_except_fds,&zero,NULL);
				PROFILE_ON();

				if(result < 0)
					break;

				if(result == 0)
				{
					zero_fd_set(socket_read_fds,num_socket_used);
					zero_fd_set(socket_write_fds,num_socket_used);
					zero_fd_set(socket_except_fds,num_socket_used);
				}
			}

			result += poll_files(file_read_fds,file_write_fds,total_file_fd);

			if(__check_abort_enabled)
				__check_abort();

			if(signal_mask != 0)
			{
				/* Leave the break signal pending for the abort check. */
				(*signal_mask_ptr) = signal_mask & SetSignal(0,signal_mask & ~__break_signal_mask);
				if((*signal_mask_ptr) != 0)
					break;
			}

			if(result > 0 || poll_only)
				break;

			if(timeout != NULL)
			{
				struct DateStamp now;

				PROFILE_OFF();
				DateStamp(&now);
				PROFILE_ON();

				if(CompareDates(&now,&stop_when) <= 0)
					break;
			}

			copy_fd_set(socket_read_fds,backup_socket_read_fds,num_socket_used);
			copy_fd_set(socket_write_fds,backup_socket_write_fds,num_socket_used);
			copy_fd_set(socket_except_fds,backup_socket_except_fds,num_socket_used);
			copy_fd_set(file_read_fds,backup_file_read_fds,num_file_used);
			copy_fd_set(file_write_fds,backup_file_write_fds,num_file_used);

			PROFILE_OFF();
			Delay(1);
			PROFILE_ON();
		}
	}

	/* The descriptor sets remain unchanged in
	 * case of error.
	 */
	if(result >= 0)
	{
		SHOWMSG("remapping fd_sets");

		__stdio_lock();

		result = remap_descriptor_sets(socket_read_fds,		total_socket_fd,	file_read_fds,		total_file_fd,	read_fds,	num_fds);
		result += remap_descriptor_sets(socket_write_fds,		total_socket_fd,	file_write_fds,		total_file_fd,	write_fds,	num_fds);
		result += remap_descriptor_sets(socket_except_fds,	total_socket_fd,	NULL,				0,				except_fds,	num_fds);

		__stdio_unlock();
	}

	if(__check_abort_enabled)
		__check_abort();

 out:

	free_fd_set(socket_read_fds);
	free_fd_set(socket_write_fds);
	free_fd_set(socket_except_fds);

	free_fd_set(file_read_fds);
	free_fd_set(file_write_fds);

	free_fd_set(backup_socket_read_fds);
	free_fd_set(backup_socket_write_fds);
	free_fd_set(backup_socket_except_fds);

	free_fd_set(backup_file_read_fds);
	free_fd_set(backup_file_write_fds);

	RETURN(result);
	return(result);
}

/****************************************************************************/

#endif /* SOCKET_SUPPORT */
