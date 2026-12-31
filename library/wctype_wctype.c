/*
 * $Id: wctype_wctype.c,v 1.3 2006-01-08 12:04:27 obarthel Exp $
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

#ifndef _WCTYPE_HEADERS_H
#include "wctype_headers.h"
#endif /* _WCTYPE_HEADERS_H */

#include <string.h>

/****************************************************************************/

wctype_t
wctype(const char *property)
{
	static const struct
	{
		const char *name;
		wctype_t desc;
	} properties[] =
	{
		{ "alnum", __WCTYPE_ALNUM },
		{ "alpha", __WCTYPE_ALPHA },
		{ "blank", __WCTYPE_BLANK },
		{ "cntrl", __WCTYPE_CNTRL },
		{ "digit", __WCTYPE_DIGIT },
		{ "graph", __WCTYPE_GRAPH },
		{ "lower", __WCTYPE_LOWER },
		{ "print", __WCTYPE_PRINT },
		{ "punct", __WCTYPE_PUNCT },
		{ "space", __WCTYPE_SPACE },
		{ "upper", __WCTYPE_UPPER },
		{ "xdigit", __WCTYPE_XDIGIT }
	};
	size_t i;

	if(property != NULL)
	{
		for(i = 0; i < sizeof(properties) / sizeof(properties[0]); i++)
		{
			if(strcmp(property, properties[i].name) == 0)
				return(properties[i].desc);
		}
	}

	return(0);
}
