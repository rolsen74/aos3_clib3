/*
 * $Id: string_memmove.c,v 1.7 2006-09-22 09:02:51 obarthel Exp $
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

/****************************************************************************/

#if (defined(__GNUC__) && defined(__mc68020__) && defined(NDEBUG) && defined(undefined))

/****************************************************************************/

asm(
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t___ovbcopy\n"
	"\n"
	"___ovbcopy:\n"
	"\n"
	"\tmoveml\tsp@(4),a0-a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovel\ta2,sp@-\n"
	"\tcmpal\ta0,a1\n"
	"\tbcs\t\tforwards\n"
	"\n"
	"| If A0 is less than A1 then we _may_ have to do the memory move\n"
	"| backwards. However, since doing the memory move backwards is less\n"
	"| efficient if we have to do any byte moves, I'll first check to see\n"
	"| whether there is actually any overlap.\n"
	"\n"
	"\tlea\t\ta0@(0,d0:l),a2\n"
	"\tcmpal\ta2,a1\t\t\t| If A2 is greater than A1 then there is overlap,\n"
	"\tbcs\t\tbackwards\t\t| and we'd better do the move backwards.\n"
	"\n"
	"forwards:\n"
	"\n"
	"\tmovew\ta0,d1\t\t\t| Make sure that A0 is long word aligned.\n"
	"\tnotw\td1\t\t\t\t| This may de-align A1, but that's life.\n"
	"\tandiw\t#3,d1\n"
	"\n"
	"align_loop1:\n"
	"\n"
	"\tmoveb\ta0@+,a1@+\t\t| Move from one to four bytes to long\n"
	"\tsubql\t#1,d0\t\t\t| word align A0.\n"
	"\tdbeq\td1,align_loop1\n"
	"\tbeq\t\tdone\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tandiw\t#511,d1\n"
	"\tmovew\td1,sp@-\n"
	"\tmoveq\t#9,d1\n"
	"\tlsrl\td1,d0\n"
	"\tbeq\t\tno_big_chunks_to_move1\n"
	"\n"
	"\tmoveml\td2-d7/a3-a6,sp@-\n"
	"\tswap\td0\n"
	"\tmovew\td0,sp@-\n"
	"\tswap\td0\n"
	"\n"
	"\tbras\tmove_big_chunk_end1\n"
	"\n"
	"move_big_chunk1:\n"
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
	"move_big_chunk_end1:\n"
	"\n"
	"\tdbf\t\td0,move_big_chunk1\n"
	"\n"
	"\tsubqw\t#1,sp@\n"
	"\tbge\t\tmove_big_chunk1\n"
	"\n"
	"\taddqw\t#2,sp\n"
	"\n"
	"\tmoveml\tsp@+,d2-d7/a3-a6\n"
	"\n"
	"no_big_chunks_to_move1:\n"
	"\n"
	"\tmovew\tsp@+,d0\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#5,d1\t\t\t| D1 now holds numbytes / 32 and\n"
	"\tandiw\t#31,d0\t\t\t| D0 holds numbytes % 32.\n"
	"\n"
	"\tbras\tmove_eight_longs_end1\n"
	"\n"
	"move_eight_longs1:\n"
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
	"move_eight_longs_end1:\n"
	"\n"
	"\tdbf\t\td1,move_eight_longs1\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#2,d1\t\t\t| D1 now holds numbytes / 4\n"
	"\n"
	"\tbras\tmove_long_end1\n"
	"\n"
	"move_long1:\n"
	"\n"
	"\tmovel\ta0@+,a1@+\n"
	"\n"
	"move_long_end1:\n"
	"\n"
	"\tdbf\t\td1,move_long1\n"
	"\n"
	"\tandiw\t#3,d0\t\t\t| D0 now holds numbytes % 4.\n"
	"\n"
	"\tbra\t\tmove_byte_end1\n"
	"\n"
	"move_byte1:\n"
	"\n"
	"\tmoveb\ta0@+,a1@+\n"
	"\n"
	"move_byte_end1:\n"
	"\n"
	"\tdbf\t\td0,move_byte1\n"
	"\n"
	"done:\n"
	"\n"
	"\tmovel\tsp@+,a2\n"
	"\trts\n"
	"\n"
	"backwards:\n"
	"\n"
	"\taddal\td0,a0\n"
	"\taddal\td0,a1\n"
	"\n"
	"\tmovew\ta0,d1\t\t\t| Make sure that A0 is long word aligned.\n"
	"\tsubqw\t#1,d1\t\t\t| This may de-align A1, but that's life.\n"
	"\tandiw\t#3,d1\n"
	"\n"
	"align_loop2:\n"
	"\n"
	"\tmoveb\ta0@-,a1@-\n"
	"\tsubql\t#1,d0\n"
	"\tdbeq\td1,align_loop2\n"
	"\tbeq\t\tdone\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tandiw\t#511,d1\n"
	"\tmovew\td1,sp@-\n"
	"\tmoveq\t#9,d1\n"
	"\tlsrl\td1,d0\n"
	"\tbeq\t\tno_big_chunks_to_move2\n"
	"\n"
	"\tmoveml\td2-d7/a3-a6,sp@-\n"
	"\tswap\td0\n"
	"\tmovew\td0,sp@-\n"
	"\tswap\td0\n"
	"\n"
	"\tsubaw\t#48,a0\n"
	"\tbras\tmove_big_chunk_end2\n"
	"\n"
	"move_big_chunk2:\n"
	"\n"
	"\tmoveml\ta0@,d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-48),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-96),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-144),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-192),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-240),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-288),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-336),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-384),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-432),d1-d7/a2-a6\n"
	"\tmoveml\td1-d7/a2-a6,a1@-\n"
	"\tmoveml\ta0@(-464),d1-d7/a2\n"
	"\tmoveml\td1-d7/a2,a1@-\n"
	"\tsubaw\t#512,a0\n"
	"\n"
	"move_big_chunk_end2:\n"
	"\n"
	"\tdbf\t\td0,move_big_chunk2\n"
	"\n"
	"\tsubqw\t#1,sp@\n"
	"\tbge\t\tmove_big_chunk2\n"
	"\n"
	"\taddaw\t#48,a0\n"
	"\n"
	"\taddqw\t#2,sp\n"
	"\n"
	"\tmoveml\tsp@+,d2-d7/a3-a6\n"
	"\n"
	"no_big_chunks_to_move2:\n"
	"\n"
	"\tmovew\tsp@+,d0\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#5,d1\t\t\t| D1 now holds numbytes / 32 and\n"
	"\tandiw\t#31,d0\t\t\t| D0 holds numbytes % 32.\n"
	"\n"
	"\tbras\tmove_eight_longs_end2\n"
	"\n"
	"move_eight_longs2:\n"
	"\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\tmovel\ta0@-,a1@-\n"
	"\n"
	"move_eight_longs_end2:\n"
	"\n"
	"\tdbf\t\td1,move_eight_longs2\n"
	"\n"
	"\tmovew\td0,d1\n"
	"\tlsrw\t#2,d1\t\t\t| D1 now holds numbytes / 4\n"
	"\n"
	"\tbra\t\tmove_long_end2\n"
	"\n"
	"move_long2:\n"
	"\n"
	"\tmovel\ta0@-,a1@-\n"
	"\n"
	"move_long_end2:\n"
	"\n"
	"\tdbf\t\td1,move_long2\n"
	"\n"
	"\tandiw\t#3,d0\t\t\t| D0 now holds numbytes % 4.\n"
	"\tbra\t\tmove_byte_end2\n"
	"\n"
	"move_byte2:\n"
	"\n"
	"\tmoveb\ta0@-,a1@-\n"
	"\n"
	"move_byte_end2:\n"
	"\n"
	"\tdbf\t\td0,move_byte2\n"
	"\n"
	"\tmovel\tsp@+,a2\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

extern void __ovbcopy(const void * src,void * dest,size_t len);

/****************************************************************************/

void *
memmove(void *dest, const void * src, size_t len)
{
	void * result = dest;

	assert( len == 0 || (dest != NULL && src != NULL) );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(dest == NULL || src == NULL)
		{
			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	if(len > 0 && dest != src)
		__ovbcopy(src,dest,len);

 out:

	return(result);
}

/****************************************************************************/

#else

/****************************************************************************/

#include <stdint.h>

/* Copy words without imposing an effective type on the caller's objects. */
#if defined(__GNUC__) && defined(M68020)
typedef unsigned long copy_word __attribute__((__may_alias__, __aligned__(1)));
#elif defined(__GNUC__)
typedef unsigned long copy_word __attribute__((__may_alias__));
#else
typedef unsigned long copy_word;
#endif

INLINE STATIC VOID
__memmove(unsigned char * to,const unsigned char * from,size_t len)
{
	uintptr_t to_addr = (uintptr_t)to;
	uintptr_t from_addr = (uintptr_t)from;
	uintptr_t distance = to_addr >= from_addr ? to_addr - from_addr : from_addr - to_addr;

	if(to_addr > from_addr && distance < len)
	{
		to		+= len;
		from	+= len;

		/* The setup below is intended to speed up copying larger
		 * memory blocks. This can be very elaborate and should not be
		 * done unless a payoff can be expected.
		 */
		if(len > 4 * sizeof(long))
		{
			/* Try to align both source and destination to an even address. */
			if(IS_UNALIGNED(to) && IS_UNALIGNED(from))
			{
				(*--to) = (*--from);
				len--;
			}

			/* Try to align both source and destination to addresses which are
			 * multiples of four.
			 */
			if(len >= sizeof(short) && IS_SHORT_ALIGNED(to) && IS_SHORT_ALIGNED(from))
			{
				(*--to) = (*--from);
				(*--to) = (*--from);

				len -= sizeof(short);
			}

			/* Check the distance between source and destination. If it's shorter
			 * than a long word, don't dive into the copying routine below since
			 * the overlapping copying may clobber data.
			 */
			/* If both source and destination are aligned to addresses which are
			 * multiples of four and there is still enough data left to be copied,
			 * try to move it in larger chunks.
			 */
			if(distance >= sizeof(long) && len >= sizeof(long) && IS_LONG_ALIGNED(to) && IS_LONG_ALIGNED(from))
			{
				copy_word * _to		= (copy_word *)to;
				const copy_word * _from	= (const copy_word *)from;

				/* An unrolled transfer loop, which shifts 32 bytes per iteration. */
				while(len >= 8 * sizeof(long))
				{
					/* The following should translate into load/store
					   opcodes which encode the access offsets (-1..-8)
					   into the respective displacement values. This
					   should help the PowerPC by avoiding pipeline
					   stalls (removing the predecrement on the address
					   will do that) but has no noticeable impact on the
					   68k platform (I checked). */

					_to[-1] = _from[-1];
					_to[-2] = _from[-2];
					_to[-3] = _from[-3];
					_to[-4] = _from[-4];
					_to[-5] = _from[-5];
					_to[-6] = _from[-6];
					_to[-7] = _from[-7];
					_to[-8] = _from[-8];

					_to		-= 8;
					_from	-= 8;

					/*
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					(*--_to) = (*--_from);
					*/

					len -= 8 * sizeof(long);
				}

				/* Try to mop up any small amounts of data still in need of
				 * copying...
				 */
				while(len >= sizeof(long))
				{
					(*--_to) = (*--_from);

					len -= sizeof(long);
				}		

				to		= (unsigned char *)_to;
				from	= (const unsigned char *)_from;
			}
		}

		/* If there's anything left, copy the rest. */
		while(len-- > 0)
			(*--to) = (*--from);
	}
	else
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

			/* Check the distance between source and destination. If it's shorter
			 * than a long word, don't dive into the copying routine below since
			 * the overlapping copying may clobber data.
			 */
			/* If both source and destination are aligned to addresses which are
			 * multiples of four and there is still enough data left to be copied,
			 * try to move it in larger chunks.
			 */
			if(distance >= sizeof(long) && len >= sizeof(long) && IS_LONG_ALIGNED(to) && IS_LONG_ALIGNED(from))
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
}

/****************************************************************************/

void *
memmove(void *dest, const void * src, size_t len)
{
	void * result = dest;

	assert( len == 0 || (dest != NULL && src != NULL) );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(dest == NULL || src == NULL)
		{
			__set_errno(EFAULT);
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	if(len > 0 && dest != src)
	{
		char * to = dest;
		const char * from = src;

		#if 0
		{
			if(from < to && to < from + len)
			{
				to		+= len;
				from	+= len;

				while(len-- > 0)
					(*--to) = (*--from);
			}
			else
			{
				while(len-- > 0)
					(*to++) = (*from++);
			}
		}
		#else
		{
			__memmove((unsigned char *)to,(const unsigned char *)from,len);
		}
		#endif
	}

 out:

	return(result);
}

/****************************************************************************/

#endif /* __GNUC__ && __mc68020__ */
