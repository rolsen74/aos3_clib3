
#include <stdint.h>

#if defined(INT64_MIN)

#if defined(__PPC__) && defined(__GNUC__)

asm("	.text\n\
	.align 2\n\
	.globl bswap64\n\
	.type	bswap64, @function\n\
bswap64:\n\
	rlwinm	%r5,%r3,8,8,31\n\
	rlwimi	%r5,%r3,24,0,7\n\
	rlwimi	%r5,%r3,24,16,23\n\
	rlwinm	%r3,%r4,8,8,31\n\
	rlwimi	%r3,%r4,24,0,7\n\
	rlwimi	%r3,%r4,24,16,23\n\
	or			%r4,%r5,%r5\n\
	blr\n\
");

#else

uint64_t bswap64(uint64_t u64)
{
	return(((u64 & UINT64_C(0x00000000000000ff)) << 56) |
	       ((u64 & UINT64_C(0x000000000000ff00)) << 40) |
	       ((u64 & UINT64_C(0x0000000000ff0000)) << 24) |
	       ((u64 & UINT64_C(0x00000000ff000000)) <<  8) |
	       ((u64 & UINT64_C(0x000000ff00000000)) >>  8) |
	       ((u64 & UINT64_C(0x0000ff0000000000)) >> 24) |
	       ((u64 & UINT64_C(0x00ff000000000000)) >> 40) |
	       ((u64 & UINT64_C(0xff00000000000000)) >> 56));
}

#endif

#endif


