/*
 * $Id: stdlib_atexit.c,v 1.6 2006-01-08 12:04:25 obarthel Exp $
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

#ifndef _STDLIB_MEMORY_H
#include "stdlib_memory.h"
#endif /* _STDLIB_MEMORY_H */

/****************************************************************************/

#if defined(__THREAD_SAFE)
#include "stdlib_constructor.h"
#endif /* __THREAD_SAFE */

/****************************************************************************/

struct ExitTrapNode
{
	struct MinNode	etn_MinNode;
	void			(*etn_Function)(void);
	BOOL			 etn_Allocated;
};

/****************************************************************************/

/* 32 functions are the minimum required by ISO 'C'. */
static struct ExitTrapNode	exit_node_table[32];
static struct MinList		exit_trap_list;
static size_t				num_exit_nodes_used;
static BOOL					atexit_blocked;

/****************************************************************************/

int
atexit(void (*function)(void))
{
	struct ExitTrapNode * etn;
	int result = ERROR;

	assert( function != NULL );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(function == NULL)
		{
			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	#if defined(__THREAD_SAFE)
	Forbid();
	#endif /* __THREAD_SAFE */

	if(atexit_blocked)
		goto blocked;

	/* We always have room for 32 exit trap functions. */
	if(num_exit_nodes_used < NUM_ENTRIES(exit_node_table))
	{
		etn = &exit_node_table[num_exit_nodes_used++];
	}
	else
	{
		/* More than 32 exit trap functions are called
		 * for. Let's make room for another one.
		 */
		#if defined(__THREAD_SAFE)
		Permit();
		#endif /* __THREAD_SAFE */

		etn = malloc(sizeof(*etn));
		if(etn == NULL)
		{
			__set_errno(ENOMEM);
			goto out;
		}
		etn->etn_Allocated = TRUE;

		#if defined(__THREAD_SAFE)
		{
			Forbid();
			if(atexit_blocked)
			{
				Permit();
				free(etn);
				goto denied;
			}
		}
		#endif /* __THREAD_SAFE */
	}

	etn->etn_Function = function;

	if(exit_trap_list.mlh_Head == NULL)
		NewList((struct List *)&exit_trap_list);

	AddHead((struct List *)&exit_trap_list,(struct Node *)etn);

	#if defined(__THREAD_SAFE)
	Permit();
	#endif /* __THREAD_SAFE */

	result = OK;
	goto out;

 blocked:
	#if defined(__THREAD_SAFE)
	Permit();
 denied:
	#endif /* __THREAD_SAFE */
	__set_errno(EACCES);

 out:

	return(result);
}

/****************************************************************************/

void
__exit_trap_trigger(void)
{
	/* Unlink before invoking so nested exit() calls can continue the list.
	 * Registrations made by a callback go ahead of those still pending.
	 */
	for(;;)
	{
		struct ExitTrapNode * etn = NULL;
		void (*function)(void);

		#if defined(__THREAD_SAFE)
		Forbid();
		#endif /* __THREAD_SAFE */

		if(exit_trap_list.mlh_Head != NULL)
			etn = (struct ExitTrapNode *)RemHead((struct List *)&exit_trap_list);

		if(etn == NULL)
			atexit_blocked = TRUE;

		#if defined(__THREAD_SAFE)
		Permit();
		#endif /* __THREAD_SAFE */

		if(etn == NULL)
			break;

		function = etn->etn_Function;
		if(etn->etn_Allocated)
			free(etn);

		(*function)();
	}
}

/****************************************************************************/

#if defined(__THREAD_SAFE)

/* Reset registrations on each open, ahead of the other initializers. */
CONSTRUCTOR(stdlib_atexit_init,10)
{
	atexit_blocked = FALSE;
	CONSTRUCTOR_SUCCEED();
}

/* Library close discards pending callbacks before the allocator closes. */
DESTRUCTOR(stdlib_atexit_exit,0)
{
	struct ExitTrapNode * etn;

	atexit_blocked = TRUE;
	if(exit_trap_list.mlh_Head != NULL)
	{
		while((etn = (struct ExitTrapNode *)RemHead((struct List *)&exit_trap_list)) != NULL)
		{
			if(etn->etn_Allocated)
				free(etn);
		}
	}
	num_exit_nodes_used = 0;
}

#endif /* __THREAD_SAFE */
