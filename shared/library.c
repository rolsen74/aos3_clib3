#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/memory.h>
#include <proto/exec.h>

#include "interface.h"
#include "version.h"

struct Clib3Base
{
	struct Library	  library;
	struct ExecBase * exec;
	BPTR			  segments;
};

struct Clib3Context
{
	struct Task *		task;
	const void *const *	vectors;
	struct Clib3Context *	next;
};

static struct Clib3Context * active_contexts;

/* Image size, relocation count, entry offset, relocation offsets, then the image bytes. */
extern const ULONG clib3_image[];

static char		  name[]		= CLIB3_LIBRARY_NAME;
static const char version_tag[] = "$VER: " CLIB3_LIBRARY_ID;
#define LIBRARY_ID ( version_tag + sizeof ( "$VER: " ) - 1 )

LONG
_start ( void )
{
	return -1;
}

static struct Clib3Base *
init ( struct Clib3Base * base __asm ( "d0" ), BPTR segments __asm ( "a0" ), struct ExecBase * exec __asm ( "a6" ) )
{
	base->library.lib_Node.ln_Type = NT_LIBRARY;
	base->library.lib_Node.ln_Name = name;
	base->library.lib_Flags		   = LIBF_CHANGED | LIBF_SUMUSED;
	base->library.lib_Version	   = CLIB3_LIBRARY_VERSION;
	base->library.lib_Revision	   = CLIB3_LIBRARY_REVISION;
	base->library.lib_IdString	   = (APTR)LIBRARY_ID;
	base->exec					   = exec;
	base->segments				   = segments;
	return base;
}

struct Clib3Base *
clib3_open ( struct Clib3Base * base __asm ( "a6" ) )
{
	if ( base->library.lib_OpenCnt == 0xffffU )
		return NULL;

	++base->library.lib_OpenCnt;
	base->library.lib_Flags &= ~LIBF_DELEXP;
	return base;
}

BPTR
clib3_expunge ( struct Clib3Base * base __asm ( "a6" ) )
{
	struct ExecBase * SysBase  = base->exec;
	BPTR			  segments = base->segments;
	if ( base->library.lib_OpenCnt )
	{
		base->library.lib_Flags |= LIBF_DELEXP;
		return 0;
	}
	Remove ( &base->library.lib_Node );
	FreeMem ( (UBYTE *)base - base->library.lib_NegSize, base->library.lib_NegSize + base->library.lib_PosSize );
	return segments;
}

BPTR
clib3_close ( struct Clib3Base * base __asm ( "a6" ) )
{
	volatile UWORD * open_count = &base->library.lib_OpenCnt;

	/* Reload the count so LLVM's 68000 backend does not save the condition
	 * codes with a MOVE from SR, which is privileged on the 68010 and later. */
	--*open_count;
	if ( *open_count == 0 && ( base->library.lib_Flags & LIBF_DELEXP ) )
		return clib3_expunge ( base );
	return 0;
}

LONG
clib3_reserved ( void )
{
	return 0;
}

const void *
clib3_resolve_vector ( ULONG index )
{
	struct ExecBase * SysBase = *(struct ExecBase **)4;
	struct Task * task = FindTask ( NULL );
	const void * target = NULL;

	Forbid ();
	for ( struct Clib3Context * context = active_contexts; context; context = context->next )
	{
		if ( context->task == task )
		{
			target = context->vectors[index];
			break;
		}
	}
	Permit ();
	return target;
}

LONG
clib3_run ( struct Clib3Base * base __asm ( "a6" ), const struct Clib3Application * application __asm ( "a0" ),
			ULONG abi __asm ( "d0" ), BOOL * started __asm ( "a1" ) )
{
	struct ExecBase *	  SysBase = base->exec;
	ULONG				  size	  = clib3_image[0];
	ULONG				  count	  = clib3_image[1];
	const ULONG *		  fixups  = clib3_image + 3;
	struct Clib3Context   context;
	struct Clib3Context **link;
	UBYTE * image;
	struct RuntimeImage * runtime;
	LONG				  result;

	*started = FALSE;
	if ( abi != CLIB3_ABI || ! application || ! application->main )
		return 20;

	image = AllocMem ( size, MEMF_PUBLIC );
	if ( ! image )
		return 20;

	CopyMem ( (APTR)( fixups + count ), image, size );
	for ( ULONG i = 0; i < count; ++i )
		*(ULONG *)( image + fixups[i] ) += (ULONG)image;
	CacheClearU ();

	runtime = (struct RuntimeImage *)( image + clib3_image[2] );
	context.task = FindTask ( NULL );
	context.vectors = runtime->vectors;
	Forbid ();
	context.next = active_contexts;
	active_contexts = &context;
	Permit ();

	*started = TRUE;
	result = runtime->run ( application );

	Forbid ();
	link = &active_contexts;
	while ( *link != &context )
		link = &( *link )->next;
	*link = context.next;
	Permit ();

	FreeMem ( image, size );
	return result;
}

#define CLIB3_FUNCTION(name) extern void clib3_vector_##name ( void );
#define CLIB3_DATA(name) extern void clib3_vector_data_##name ( void );
#include "exports.def"
#undef CLIB3_FUNCTION
#undef CLIB3_DATA

/* Exec creates a six-byte jump vector for each entry before the terminator. */
_Static_assert ( CLIB3_FIRST_RUNTIME_LVO == 6 * ( CLIB3_VECTOR_FIRST_RUNTIME + 1 ),
	"client import offset must match the Exec table" );

static const APTR clib3_vectors[] = //
	{
		(APTR)clib3_open,	  //
		(APTR)clib3_close,	  //
		(APTR)clib3_expunge,  //
		(APTR)clib3_reserved, //
		(APTR)clib3_run,	  //

#define CLIB3_FUNCTION(name) (APTR)clib3_vector_##name,
#define CLIB3_DATA(name) (APTR)clib3_vector_data_##name,
#include "exports.def"
#undef CLIB3_FUNCTION
#undef CLIB3_DATA

		(APTR)-1 //
	};

static const struct
{
	ULONG		 size;
	const APTR * vectors;
	APTR		 data;
	APTR		 init;
} init_table = //
	{
		sizeof ( struct Clib3Base ), //
		clib3_vectors,				 //
		0,							 //
		init						 //
	};

const struct Resident lib_res = //
	{ /* rt_MatchWord	*/ RTC_MATCHWORD,
	  /* rt_MatchTag	*/ (APTR)( &lib_res + 0 ),
	  /* rt_EndSkip		*/ (APTR)( &lib_res + 1 ),
	  /* rt_Flags		*/ RTF_AUTOINIT,
	  /* rt_Version		*/ CLIB3_LIBRARY_VERSION,
	  /* rt_Type		*/ NT_LIBRARY,
	  /* rt_Pri			*/ 0,
	  /* rt_Name		*/ (APTR)name,
	  /* rt_IdString	*/ (APTR)LIBRARY_ID,
	  /* rt_Init		*/ (APTR)&init_table };
