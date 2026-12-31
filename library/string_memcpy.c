/*
 * $Id: string_memcpy.c,v 1.8 2006-09-22 09:02:51 obarthel Exp $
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

#include <stdint.h>

/****************************************************************************/

#if (defined(__GNUC__) && defined(__mc68020__) && defined(NDEBUG) && defined(undefined))

/****************************************************************************/

asm(
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t___bcopy\n"
	"\n"
	"___bcopy:\n"
	"\n"
	"\tmoveml\tsp@(4),a0-a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovew\ta0,d1\t\t\t| Make sure that A0 is long word aligned.\n"
	"\tandiw\t#3,d1\n"
	"\tbeq\t\talready_aligned\n"
	"\n"
	"\tnotw\td1\t\t\t\t| This may de-align A1, but that's life.\n"
	"\tandiw\t#3,d1\n"
	"\n"
	"align_loop:\n"
	"\n"
	"\tmoveb\ta0@+,a1@+\t\t| Move from one to four bytes to long\n"
	"\tsubql\t#1,d0\t\t\t| word align A0.\n"
	"\tdbeq\td1,align_loop\n"
	"\tbeq\t\tdone\n"
	"\n"
	"already_aligned:\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tandiw\t#511,d1\n"
	"\tmovew\td1,sp@-\n"
	"\tmoveq\t#9,d1\n"
	"\tlsrl\td1,d0\n"
	"\tbeq\t\tno_big_chunks_to_move\n"
	"\n"
	"\tmoveml\td2-d7/a2-a6,sp@-\n"
	"\tswap\td0\n"
	"\tmovew\td0,sp@-\n"
	"\tswap\td0\n"
	"\tbra\t\tmove_big_chunk_end\n"
	"\n"
	"move_big_chunk:\n"
	"\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(48)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(96)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(144)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(192)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(240)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(288)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(336)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(384)\n"
	"\tmoveml\ta0@+,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@(432)\n"
	"\tmoveml\ta0@+,d1-d7/a2\n"
	"\tmoveml\td1-d7/a2,a1@(480)\n"
	"\taddaw\t#512,a1\n"
	"\n"
	"move_big_chunk_end:\n"
	"\n"
	"\tdbf\t\td0,move_big_chunk\n"
	"\tsubqw\t#1,sp@\n"
	"\tbge\t\tmove_big_chunk\n"
	"\n"
	"\taddqw\t#2,sp\n"
	"\n"
	"\tmoveml\tsp@+,d2-d7/a2-a6\n"
	"\n"
	"no_big_chunks_to_move:\n"
	"\n"
	"\tmovew\tsp@+,d0\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#5,d1\t\t\t| D1 now holds numbytes / 32 and\n"
	"\tandiw\t#31,d0\t\t\t| D0 holds numbytes % 32.\n"
	"\n"
	"\tbra\tmove_eight_longs_end\n"
	"\n"
	"move_eight_longs:\n"
	"\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\tmovel\ta0@+,a1@+\n"
	"\n"
	"move_eight_longs_end:\n"
	"\n"
	"\tdbf\t\td1,move_eight_longs\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#2,d1\t\t\t| D1 now holds numbytes / 4 and\n"
	"\n"
	"\tbra\t\tmove_long_end\n"
	"\n"
	"move_long:\n"
	"\n"
	"\tmovel\ta0@+,a1@+\n"
	"\n"
	"move_long_end:\n"
	"\n"
	"\tdbf\t\td1,move_long\n"
	"\n"
	"\tandiw\t#3,d0\t\t\t| D0 holds numbytes % 4.\n"
	"\tbra\t\tmove_byte_end\n"
	"\n"
	"move_byte:\n"
	"\n"
	"\tmoveb\ta0@+,a1@+\n"
	"\n"
	"move_byte_end:\n"
	"\n"
	"\tdbf\t\td0,move_byte\n"
	"\n"
	"done:\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

extern void __bcopy(const void *src,void *dst,size_t len);

/****************************************************************************/

/* This is ugly: GCC 2.95.x assumes that 'unsigned long' is used in the built-in
   memcmp/memcpy/memset functions instead of 'size_t'. This can produce warnings
   where none are necessary. */
#if defined(__GNUC__) && (__GNUC__ < 3)
void *
memcpy(void *dst, const void *src, unsigned long len)
#else
void *
memcpy(void *dst, const void *src, size_t len)
#endif /* __GNUC__ && __GNUC__ < 3 */
{
	void * result = dst;

	assert( len == 0 || (dst != NULL && src != NULL) );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(dst == NULL || src == NULL)
		{
			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	if(len > 0 && dst != src)
	{
		/* The two memory regions may not overlap. */
		assert((uintptr_t)dst >= (uintptr_t)src ?
		       (uintptr_t)dst - (uintptr_t)src >= len :
		       (uintptr_t)src - (uintptr_t)dst >= len);

		__bcopy(src,dst,len);
	}

 out:

	return(result);
}

/****************************************************************************/

#else

/****************************************************************************/

/* Copy words without imposing an effective type on the caller's objects. */
#if defined(__GNUC__) && defined(M68020)
typedef unsigned long copy_word __attribute__((__may_alias__, __aligned__(1)));
#elif defined(__GNUC__)
typedef unsigned long copy_word __attribute__((__may_alias__));
#else
typedef unsigned long copy_word;
#endif

INLINE STATIC VOID
__memcpy(unsigned char * to,const unsigned char * from,size_t len)
{
	/* The setup below is intended to speed up copying larger
	 * memory blocks. This can be very elaborate and should not be
	 * done unless a payoff can be expected.
	 */
	if(len > 4 * sizeof(long))
	{
		/* Try to align both source and destination to an even address. */
		if(IS_UNALIGNED(to) && IS_UNALIGNED(from))
		{
			(*to++) = (*from++);
			len--;
		}

		/* Try to align both source and destination to addresses which are
		 * multiples of four.
		 */
		if(len >= sizeof(short) && IS_SHORT_ALIGNED(to) && IS_SHORT_ALIGNED(from))
		{
			(*to++) = (*from++);
			(*to++) = (*from++);

			len -= sizeof(short);
		}

		/* If both source and destination are aligned to addresses which are
		 * multiples of four and there is still enough data left to be copied,
		 * try to move it in larger chunks.
		 */
		if(len >= sizeof(long) && IS_LONG_ALIGNED(to) && IS_LONG_ALIGNED(from))
		{
			copy_word * _to		= (copy_word *)to;
			const copy_word * _from	= (const copy_word *)from;

			/* An unrolled transfer loop, which shifts 32 bytes per iteration. */
			while(len >= 8 * sizeof(long))
			{
				/* The following should translate into load/store
				   opcodes which encode the access offsets (0..7)
				   into the respective displacement values. This
				   should help the PowerPC by avoiding pipeline
				   stalls (removing the postincrement on the address
				   will do that) but has no noticeable impact on the
				   68k platform (I checked). */

				_to[0] = _from[0];
				_to[1] = _from[1];
				_to[2] = _from[2];
				_to[3] = _from[3];
				_to[4] = _from[4];
				_to[5] = _from[5];
				_to[6] = _from[6];
				_to[7] = _from[7];

				_to		+= 8;
				_from	+= 8;

				/*
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				(*_to++) = (*_from++);
				*/

				len -= 8 * sizeof(long);
			}

			/* Try to mop up any small amounts of data still in need of
			 * copying...
			 */
			while(len >= sizeof(long))
			{
				(*_to++) = (*_from++);

				len -= sizeof(long);
			}		

			to		= (unsigned char *)_to;
			from	= (const unsigned char *)_from;
		}
	}

	/* If there's anything left, copy the rest. */
	while(len-- > 0)
		(*to++) = (*from++);
}

/****************************************************************************/

/* This is ugly: GCC 2.95.x assumes that 'unsigned long' is used in the built-in
   memcmp/memcpy/memset functions instead of 'size_t'. This can produce warnings
   where none are necessary. */
#if defined(__GNUC__) && (__GNUC__ < 3)
void *
memcpy(void *dst, const void *src, unsigned long len)
#else
void *
memcpy(void *dst, const void *src, size_t len)
#endif /* __GNUC__ && __GNUC__ < 3 */
{
	void * result = dst;

	assert( len == 0 || (dst != NULL && src != NULL) );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(dst == NULL || src == NULL)
		{
			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	if(len > 0 && dst != src)
	{
		char * to = dst;
		const char * from = src;

		/* The two memory regions may not overlap. */
		assert((uintptr_t)to >= (uintptr_t)from ?
		       (uintptr_t)to - (uintptr_t)from >= len :
		       (uintptr_t)from - (uintptr_t)to >= len);

		#if 0
		{
			while(len-- > 0)
				(*to++) = (*from++);
		}
		#else
		{
			__memcpy((unsigned char *)to,(const unsigned char *)from,len);
		}
		#endif
	}

 out:

	return(result);
}

/****************************************************************************/

#endif /* __GNUC__ && __mc68020__ */
