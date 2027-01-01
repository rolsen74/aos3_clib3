/*
 * $Id: getopt_getopt_long.c,v 1.4 2006-01-08 12:04:22 obarthel Exp $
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

#ifndef _UNISTD_HEADERS_H
#include "unistd_headers.h"
#endif /* _UNISTD_HEADERS_H */

/****************************************************************************/

/* The following is not part of the ISO 'C' (1994) standard. */

/****************************************************************************/

#include <getopt.h>

extern int		opterr;
extern int		optind;
extern int		optopt;
extern char *	optarg;
int optreset = 0;

static int
parse_long_option(int argc,char * const argv[],const struct option *longopts,int *longindex,int silent)
{
	char *name = argv[optind++] + 2;
	char *argument = strchr(name,'=');
	size_t length = argument != NULL ? (size_t)(argument - name) : strlen(name);
	int i,match = -1;
	int ambiguous = 0;

	if(argument != NULL)
		argument++;

	for(i = 0; length != 0 && longopts[i].name != NULL; i++)
	{
		if(strncmp(longopts[i].name,name,length) != 0)
			continue;

		if(strlen(longopts[i].name) == length)
		{
			match = i;
			ambiguous = 0;
			break;
		}

		if(match < 0)
			match = i;
		else
			ambiguous = 1;
	}

	if(match < 0 || ambiguous)
	{
		if(opterr && !silent)
			fprintf(stderr,"%s: %s option -- %s\n",argv[0],ambiguous ? "ambiguous" : "unknown",name);

		return('?');
	}

	if(longopts[match].has_arg == required_argument && argument == NULL)
	{
		if(optind >= argc)
		{
			if(opterr && !silent)
				fprintf(stderr,"%s: option requires an argument -- %s\n",argv[0],longopts[match].name);

			optopt = longopts[match].val;
			return(silent ? ':' : '?');
		}
		argument = argv[optind++];
	}
	else if(longopts[match].has_arg == no_argument && argument != NULL)
	{
		if(opterr && !silent)
			fprintf(stderr,"%s: option does not take an argument -- %s\n",argv[0],longopts[match].name);

		optopt = longopts[match].val;
		return('?');
	}

	optarg = argument;
	if(longindex != NULL)
		*longindex = match;

	if(longopts[match].flag != NULL)
	{
		*longopts[match].flag = longopts[match].val;
		return(0);
	}

	return(longopts[match].val);
}

/****************************************************************************/

/* The default and '+' modes stop at the first non-option argument.
   A leading '-' returns each non-option argument as code 1. */
int
getopt_long(int argc,char * const argv[],const char *optstring,
	const struct option *longopts,int *longindex)
{
	static char *nextchar;
	int return_operands = 0;
	int silent;
	int c;
	const char *option;

	if(__check_abort_enabled)
		__check_abort();

	optarg = NULL;
	optopt = 0;
	if(longindex != NULL)
		*longindex = -1;

	if(argv == NULL || optstring == NULL)
		return(EOF);

	if(*optstring == '+' || *optstring == '-')
		return_operands = (*optstring++ == '-');

	silent = (*optstring == ':');
	if(silent)
		optstring++;

	if(optreset || optind == 0)
	{
		optind = 1;
		optreset = 0;
		nextchar = NULL;
	}

	if(optind < 0 || optind >= argc)
		return(EOF);

	if(nextchar == NULL)
	{
		char *word = argv[optind];

		if(strcmp(word,"--") == 0)
		{
			optind++;
			return(EOF);
		}

		if(word[0] != '-' || word[1] == '\0')
		{
			if(!return_operands)
				return(EOF);

			optarg = argv[optind++];
			return(1);
		}

		if(word[1] == '-')
		{
			if(longopts != NULL)
				return(parse_long_option(argc,argv,longopts,longindex,silent));

			optind++;
			if(opterr && !silent)
				fprintf(stderr,"%s: unknown option -- %s\n",argv[0],word + 2);
			return('?');
		}

		nextchar = word + 1;
	}

	c = (unsigned char)*nextchar++;
	if(*nextchar == '\0')
	{
		nextchar = NULL;
		optind++;
	}

	option = strchr(optstring,c);
	if(c == ':' || option == NULL)
	{
		if(opterr && !silent)
			fprintf(stderr,"%s: illegal option -- %c\n",argv[0],c);

		optopt = c;
		return('?');
	}

	if(option[1] == ':')
	{
		if(nextchar != NULL)
		{
			optarg = nextchar;
			nextchar = NULL;
			optind++;
		}
		else if(option[2] != ':')
		{
			if(optind >= argc)
			{
				if(opterr && !silent)
					fprintf(stderr,"%s: option requires an argument -- %c\n",argv[0],c);

				optopt = c;
				return(silent ? ':' : '?');
			}

			optarg = argv[optind++];
		}
	}

	return(c);
}
