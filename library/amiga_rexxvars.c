/*
 * $Id: amiga_rexxvars.c,v 1.19 2008-04-18 10:11:59 obarthel Exp $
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

/* We don't want to pull in <clib/alib_protos.h> */
#define CLIB_ALIB_PROTOS_H

/****************************************************************************/

#ifndef _STDLIB_HEADERS_H
#include "stdlib_headers.h"
#endif /* _STDLIB_HEADERS_H */

/****************************************************************************/

#ifndef _STDLIB_CONSTRUCTOR_H
#include "stdlib_constructor.h"
#endif /* _STDLIB_CONSTRUCTOR_H */

/****************************************************************************/

#include <rexx/rxslib.h>
#include <rexx/errors.h>

/****************************************************************************/

/* This is used by the stub function prototypes. The ARexx header files
   do not define it, though. */
struct Environment;

/****************************************************************************/

#define __NOLIBBASE__
#include <proto/rexxsyslib.h>

/****************************************************************************/

static struct Library * RexxSysBase;

/****************************************************************************/

#if defined(__amigaos4__)
static struct RexxSysIFace * IRexxSys;
#endif /* __amigaos4__ */

/****************************************************************************/

BOOL CheckRexxMsg(struct RexxMsg *message);
LONG GetRexxVar(struct RexxMsg *message,STRPTR variable_name,STRPTR *buffer_pointer);
LONG SetRexxVar(struct RexxMsg *message,STRPTR variable_name,STRPTR value,LONG length);

/****************************************************************************/

CLIB_CONSTRUCTOR(rexxvars_init)
{
	ENTER();

	RexxSysBase = OpenLibrary(RXSNAME,0);

	#if defined(__amigaos4__)
	{
		if(RexxSysBase != NULL)
		{
			IRexxSys = (struct RexxSysIFace *)GetInterface(RexxSysBase, "main", 1, 0);
			if(IRexxSys == NULL)
			{
				CloseLibrary(RexxSysBase);
				RexxSysBase = NULL;
			}
		}
	}
	#endif /* __amigaos4__ */

	LEAVE();

	CONSTRUCTOR_SUCCEED();
}

/****************************************************************************/

CLIB_DESTRUCTOR(rexxvars_exit)
{
	ENTER();

	#if defined(__amigaos4__)
	{
		if(IRexxSys != NULL)
			DropInterface((struct Interface *)IRexxSys);

		IRexxSys = NULL;
	}
	#endif /* __amigaos4__ */

	if(RexxSysBase != NULL)
	{
		CloseLibrary(RexxSysBase);
		RexxSysBase = NULL;
	}

	LEAVE();
}

/****************************************************************************/

/* This is modeled after the original assembly language code. Except for the
   fact that we compare the library base against a local, static variable
   rather then opening the library for each check. */
BOOL
CheckRexxMsg(struct RexxMsg *message)
{
	BOOL result = FALSE;

	if(message == NULL || RexxSysBase == NULL)
		goto out;

	if(message->rm_LibBase != RexxSysBase)
		goto out;

	if(message->rm_TaskBlock == NULL)
		goto out;

	if(NOT IsRexxMsg(message))
		goto out;

	result = TRUE;

 out:

	return(result);
}

/****************************************************************************/

#if defined(__amigaos4__)

/****************************************************************************/

#include <exec/emulation.h>

/****************************************************************************/

STATIC VOID
_FreeSpace(struct Environment * env,APTR mem,LONG size)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFF88,0x4E75 }; /* jsr -120(a6) ; rts */

	EmulateTags(code,
		ET_RegisterA0,env,
		ET_RegisterA1,mem,
		ET_RegisterD0,size,
		ET_RegisterA6,RexxSysBase,
	TAG_END);
}

STATIC APTR
_GetSpace(struct Environment * env,LONG size)
{
	/* A0 holds the allocation when the returned Z flag is clear. */
	STATIC CONST UWORD code[] = { 0x4EAE,0xFF8E,0x6602,0x91C8,0x2008,0x4E75 };

	return((APTR)EmulateTags(code,
		ET_RegisterA0,env,
		ET_RegisterD0,size,
		ET_RegisterA6,RexxSysBase,
		TAG_END));
}

STATIC LONG
_IsSymbol(STRPTR name)
{
	/* The symbol length is the low word of D1. */
	STATIC CONST UWORD code[] = { 0x4EAE,0xFF9A,0x7000,0x3001,0x4E75 };

	return((LONG)EmulateTags(code,
		ET_RegisterA0,name,
		ET_RegisterA6,RexxSysBase,
		TAG_END));
}

STATIC struct Environment *
_CurrentEnv(struct RexxTask * task)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFF94,0x4E75 }; /* jsr -108(a6) ; rts */

	return((struct Environment *)EmulateTags(code,
		ET_RegisterA0,task,
		ET_RegisterA6,RexxSysBase,
		TAG_END));
}

STATIC struct NexxStr *
_FetchValue(struct Environment * env,struct NexxStr * stem,struct NexxStr * compound)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFFB8,0x2009,0x4E75 }; /* jsr -72(a6) ; move.l a1,d0 ; rts */

	return((struct NexxStr *)EmulateTags(code,
		ET_RegisterA0,env,
		ET_RegisterA1,stem,
		ET_RegisterD0,compound,
		ET_RegisterD1,0,
		ET_RegisterA6,RexxSysBase,
		TAG_END));
}

STATIC struct Node *
_EnterSymbol(struct Environment * env,struct NexxStr * stem,struct NexxStr * compound)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFFBE,0x4E75 }; /* jsr -66(a6) ; rts */
	struct Node * result;

	result = (struct Node *)EmulateTags(code,
		ET_RegisterA0,env,
		ET_RegisterA1,stem,
		ET_RegisterD0,compound,
		ET_RegisterA6,RexxSysBase,
	TAG_END);

	return(result);
}

STATIC VOID
_SetValue(struct Environment * env,struct NexxStr * value,struct Node * symbol_table_node)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFFAC,0x4E75 }; /* jsr -84(a6) ; rts */

	EmulateTags(code,
		ET_RegisterA0,env,
		ET_RegisterA1,value,
		ET_RegisterD0,symbol_table_node,
		ET_RegisterA6,RexxSysBase,
	TAG_END);
}

STATIC ULONG
_StrcpyN(STRPTR destination,STRPTR source,LONG length)
{
	STATIC CONST UWORD code[] = { 0x4EAE,0xFEF2,0x4E75 }; /* jsr -270(a6) ; rts */
	ULONG result;

	result = (ULONG)EmulateTags(code,
		ET_RegisterA0,destination,
		ET_RegisterA1,source,
		ET_RegisterD0,length,
		ET_RegisterA6,RexxSysBase,
	TAG_END);

	return(result);
}

/****************************************************************************/

#elif defined(__GNUC__) && !defined(__amigaos4__)

/****************************************************************************/

/* A selection of lovingly hand-crafted 68k stub functions which call
   into rexxsyslib.library LVOs that still used to be documented back
   in 1987. */

/****************************************************************************/

#if defined(SMALL_DATA)
#define A4(x) "a4@(" #x ":W)"
#elif defined(SMALL_DATA32)
#define A4(x) "a4@(" #x ":L)"
#else
#define A4(x) #x
#endif /* SMALL_DATA */

/****************************************************************************/

/* struct Environment * a0,APTR block a1,LONG d0 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__FreeSpace\n"
	"\n"
	"__FreeSpace:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmoveal\tsp@(8),a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-120)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* struct Environment * a0,LONG d0 : APTR a0 if Z is clear */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__GetSpace\n"
	"\n"
	"__GetSpace:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmovel\tsp@(8),d0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-114)\n"
	"\tmoveal\tsp@+,a6\n"
	"\tbne.s\t.Lgetspace_success\n"
	"\tsubal\ta0,a0\n"
	".Lgetspace_success:\n"
	"\tmovel\ta0,d0\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* STRPTR a0 : symbol length in the low word of d1 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__IsSymbol\n"
	"\n"
	"__IsSymbol:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-102)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\tmoveq\t#0,d0\n"
	"\tmovew\td1,d0\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* struct RexxTask * a0 : struct Environment * d0 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__CurrentEnv\n"
	"\n"
	"__CurrentEnv:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-108)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* Environment a0, stem a1, compound d0, node d1 : value a1 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__FetchValue\n"
	"\n"
	"__FetchValue:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmoveal\tsp@(8),a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\tmoveq\t#0,d1\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-72)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\tmovel\ta1,d0\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* struct Environment a0, struct NexxStr *a1, struct NexxStr * d0 : struct Node * d0 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__EnterSymbol\n"
	"\n"
	"__EnterSymbol:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmoveal\tsp@(8),a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-66)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* struct Environment *a0, struct NexxStr *a1, struct Node * d0 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__SetValue\n"
	"\n"
	"__SetValue:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmoveal\tsp@(8),a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-84)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* STRPTR a0,STRPTR a1,LONG d0 : ULONG d0 */
asm(
	"\n"
	"\t.text\n"
	"\t.even\n"
	"\n"
	"\t.globl\t__StrcpyN\n"
	"\n"
	"__StrcpyN:\n"
	"\n"
	"\tmoveal\tsp@(4),a0\n"
	"\tmoveal\tsp@(8),a1\n"
	"\tmovel\tsp@(12),d0\n"
	"\n"
	"\tmovel\ta6,sp@-\n"
	"\tmoveal\t" A4(_RexxSysBase) ",a6\n"
	"\tjsr\t\ta6@(-270)\n"
	"\tmoveal\tsp@+,a6\n"
	"\n"
	"\trts\n"
	"\n"
);

/****************************************************************************/

/* Function prototypes for the 68k stubs. */
extern VOID _FreeSpace(struct Environment * env,APTR mem,LONG size);
extern APTR _GetSpace(struct Environment * env,LONG size);
extern LONG _IsSymbol(STRPTR name);
extern struct Environment * _CurrentEnv(struct RexxTask *task);
extern struct NexxStr * _FetchValue(struct Environment * env,struct NexxStr * stem,struct NexxStr * compound);
extern struct Node * _EnterSymbol(struct Environment * env,struct NexxStr * stem,struct NexxStr * compound);
extern VOID _SetValue(struct Environment * env,struct NexxStr * value,struct Node * symbol_table_node);
extern ULONG _StrcpyN(STRPTR destination,STRPTR source,LONG length);

/****************************************************************************/

#endif /* __GNUC__ && !__amigaos4__ */

/****************************************************************************/

/* Releases a string structure, if it's not owned at the time. */
STATIC VOID
FreeString(struct Environment * environment,struct NexxStr * ns)
{
	/* Not currently owned? */
	if(!(ns->ns_Flags & NSF_KEEP))
		_FreeSpace(environment,ns,NXADDLEN + ns->ns_Length);
}

/****************************************************************************/

/* Allocates and initializes a string structure. */
STATIC struct NexxStr *
MakeString(struct Environment * environment,STRPTR value,LONG length)
{
	struct NexxStr * result = NULL;
	struct NexxStr * ns;

	/* Allocate memory for the NexxStr and the NUL-terminated string itself. */
	ns = _GetSpace(environment,NXADDLEN + length);
	if(ns == NULL)
		goto out;

	/* Fill in the NexxStr structure, copy the string and remember the hash value for it. */
	ns->ns_Ivalue	= 0;
	ns->ns_Length	= length;
	ns->ns_Flags	= NSF_STRING;
	ns->ns_Hash		= _StrcpyN((STRPTR)ns->ns_Buff,value,length);

	/* Copying the string did not NUL-terminate it. */
	ns->ns_Buff[length] = '\0';

	result = ns;

out:

	return(result);
}

/****************************************************************************/

#define MAX_REXX_NAME 255

/* Classifies a symbol and returns its stem and optional compound name. */
STATIC LONG
TypeString(STRPTR variable_name,struct Environment * environment,struct NexxStr ** compound_ptr,struct NexxStr ** stem_ptr)
{
	UBYTE name[MAX_REXX_NAME + 1];
	size_t name_length;
	size_t i;
	LONG stem_length;
	const UBYTE * dot;
	struct NexxStr * compound = NULL;
	struct NexxStr * stem = NULL;
	LONG error = ERR10_003; /* no memory available */

	*compound_ptr = NULL;
	*stem_ptr = NULL;

	if(variable_name == NULL || *variable_name == 0)
		return(ERR10_040);

	name_length = strnlen((const char *)variable_name,sizeof(name));
	if(name_length == sizeof(name))
		return(ERR10_009);

	for(i = 0 ; i < name_length ; i++)
		name[i] = toupper((UBYTE)variable_name[i]);
	name[name_length] = 0;

	dot = memchr(name,'.',name_length);
	if(dot != NULL)
	{
		compound = MakeString(environment,(STRPTR)name,(LONG)name_length);
		if(compound == NULL)
			goto out;

		stem_length = (dot - name) + 1;
	}
	else
	{
		stem_length = (LONG)name_length;
	}

	stem = MakeString(environment,(STRPTR)name,stem_length);
	if(stem == NULL)
		goto out;

	if(_IsSymbol((STRPTR)stem->ns_Buff) != stem->ns_Length)
	{
		error = ERR10_040;
		goto out;
	}

	*compound_ptr = compound;
	*stem_ptr = stem;
	return(0);

out:

	if(compound != NULL)
		FreeString(environment,compound);

	if(stem != NULL)
		FreeString(environment,stem);

	return(error);
}

/****************************************************************************/

/* Retrieves the value of a variable from the current storage environment. */
LONG
GetRexxVar(struct RexxMsg *context,STRPTR variable_name,STRPTR * return_value)
{
	struct Environment * environment;
	struct NexxStr * ns;
	struct NexxStr * compound_string;
	struct NexxStr * stem_string;
	LONG error;

	if(return_value == NULL)
		return(ERR10_018);

	*return_value = NULL;

	if(!CheckRexxMsg(context))
	{
		error = ERR10_010; /* invalid message packet */
		goto out;
	}

	/* Find the current storage environment. */
	environment = _CurrentEnv(context->rm_TaskBlock);
	if(environment == NULL)
	{
		error = ERR10_010;
		goto out;
	}

	/* Create the stem and component parts. */
	error = TypeString(variable_name,environment,&compound_string,&stem_string);
	if(error != 0)
		goto out;

	/* Look up the value. NOTE: _FetchValue() will free the two 'struct NexxStr *' provided. */
	ns = _FetchValue(environment,stem_string,compound_string);
	if(ns != NULL)
		*return_value = (STRPTR)ns->ns_Buff;

	error = 0;

out:

	return(error);
}

/****************************************************************************/

/* Assigns a value to a variable in the current storage environment. */
LONG
SetRexxVar(struct RexxMsg *context,STRPTR variable_name,STRPTR value,LONG length)
{
	struct Environment * environment;
	struct NexxStr * compound_string;
	struct NexxStr * stem_string;
	struct Node * symbol_table_node;
	struct NexxStr *value_string;
	LONG error;

	/* The stored string length is an unsigned word. */
	if(length < 0 || length > (LONG)USHRT_MAX)
	{
		error = ERR10_009; /* symbol or string too long */
		goto out;
	}

	if(!CheckRexxMsg(context))
	{
		error = ERR10_010; /* invalid message packet */
		goto out;
	}

	/* Find the current storage environment. */
	environment = _CurrentEnv(context->rm_TaskBlock);
	if(environment == NULL)
	{
		error = ERR10_010;
		goto out;
	}

	/* Create the stem and compound parts */
	error = TypeString(variable_name,environment,&compound_string,&stem_string);
	if(error != 0)
		goto out;

	/* Locate or create the symbol node. NOTE: _EnterSymbol() will put the two 'struct NexxStr *' into
	   the symbol table. It is not nececessary to free them. */
	symbol_table_node = _EnterSymbol(environment,stem_string,compound_string);
	if(symbol_table_node == NULL)
	{
		error = ERR10_003; /* no memory available */
		goto out;
	}

	/* Create the value string. */
	value_string = MakeString(environment,value,length);
	if(value_string == NULL)
	{
		error = ERR10_003; /* no memory available */
		goto out;
	}

	/* Install the value string. */
	_SetValue(environment,value_string,symbol_table_node);

	error = 0;

out:

	return(error);
}
