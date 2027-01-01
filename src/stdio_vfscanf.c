/*
 * $Id: stdio_vfscanf.c,v 1.22 2015-04-24 13:00:12 obarthel Exp $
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

/*#define DEBUG*/

#ifndef _STDLIB_NULL_POINTER_CHECK_H
#include "stdlib_null_pointer_check.h"
#endif /* _STDLIB_NULL_POINTER_CHECK_H */

/****************************************************************************/

#ifndef _STDIO_HEADERS_H
#include "stdio_headers.h"
#include <wchar.h>
#include <wctype.h>
#include <stdint.h>
#endif /* _STDIO_HEADERS_H */

#ifndef _LOCALE_HEADERS_H
#include "locale_headers.h"
#endif /* _LOCALE_HEADERS_H */

/****************************************************************************/

#if defined(FLOATING_POINT_SUPPORT) && !defined(_MATH_HEADERS_H)
#include "math_headers.h"
#endif /* FLOATING_POINT_SUPPORT && !_MATH_HEADERS_H */

/****************************************************************************/

/*
 * Uncomment this to activate '%lld' support and the like. Better still,
 * define this is in the Makefile!
 */
/*#define USE_64_BIT_INTS*/

/****************************************************************************/

STATIC int
scan_get(FILE *stream,const wchar_t **input)
{
	if(input == NULL)
		return(__getc(stream));

	if(**input == L'\0')
		return(EOF);

	return(*(*input)++);
}

STATIC int
scan_unget(int c,FILE *stream,const wchar_t **input)
{
	if(input == NULL)
		return(ungetc(c,stream));

	--(*input);
	return(c);
}

STATIC BOOL
in_wide_scanset(const wchar_t *set,size_t length,wint_t c)
{
	size_t i;

	for(i = 0;i < length;i++)
	{
		if(set[i] == L'-' && i > 0 && i < length - 1)
		{
			if((wint_t)set[i-1] <= c && c <= (wint_t)set[i+1])
				return(TRUE);
			i++;
		}
		else if((wint_t)set[i] == c)
		{
			return(TRUE);
		}
	}
	return(FALSE);
}

STATIC int
store_scanned_char(void *dest,int position,int c,BOOL wide)
{
	if(wide)
	{
		if(dest != NULL)
			((wchar_t *)dest)[position] = (wchar_t)c;
	}
	else
	{
		if((unsigned int)c > UCHAR_MAX)
		{
			__set_errno(EILSEQ);
			return(-1);
		}
		if(dest != NULL)
			((unsigned char *)dest)[position] = (unsigned char)c;
	}
	return(0);
}

#define SCAN_FORMAT_AT(index) (wide_format != NULL ? wide_format[(index)] : (unsigned char)format[(index)])
#define SCAN_GET() scan_get(stream,input)
#define SCAN_UNGET(c) scan_unget((c),stream,input)
#define SCAN_SPACE(c) (wide_format != NULL ? iswspace((wint_t)(c)) : isspace(c))
#define SCAN_LOWER(c) (wide_format != NULL ? towlower((wint_t)(c)) : tolower(c))
#define SCAN_STORE(type,value) do { \
	type *argument = va_arg(arg,type *); \
	if(argument == NULL) \
	{ \
		__set_errno(EFAULT); \
		goto out; \
	} \
	*argument = (type)(value); \
} while(0)


STATIC int
scan_format(FILE *stream,const wchar_t **input,const char *format,
	const wchar_t *wide_format,va_list arg)
{
	enum parameter_size_t
	{
		parameter_size_byte,
		parameter_size_long,
		parameter_size_short,
		parameter_size_size_t,
		parameter_size_ptrdiff_t,
		parameter_size_long_long,
		parameter_size_long_double,
		parameter_size_intmax_t,
		parameter_size_default
	};

	enum parameter_size_t parameter_size;
	int total_num_chars_read = 0;
	int num_chars_processed;
	BOOL assignment_suppressed;
	int maximum_field_width;
	int result = EOF;
	size_t format_pos = 0;
	int num_conversions = 0;
	int num_assignments = 0;
	int conversion_type;
	int c;

	ENTER();

	if(__check_abort_enabled)
		__check_abort();

	if(stream != NULL)
	{
		flockfile(stream);
		if(wide_format != NULL)
		{
			int orientation = fwide(stream,1);

			if(orientation < 0)
				__set_errno(EINVAL);
			if(orientation <= 0)
				goto out;
		}
		if(__fgetc_check(stream) < 0)
			goto out;

		if(wide_format == NULL)
			clearerr(stream);
	}

	while((c = SCAN_FORMAT_AT(format_pos)) != '\0')
	{
		D(("next format character is '%lc'",c));

		if(SCAN_SPACE(c))
		{
			/* Skip all blank spaces in the stream. */
			format_pos++;

			while((c = SCAN_GET()) != EOF)
			{
				if(SCAN_SPACE(c))
				{
					total_num_chars_read++;
				}
				else
				{
					/* End of the white space; we push the last
					 * character read back into the stream.
					 */
					if(SCAN_UNGET(c) == EOF)
						goto out;

					/* Resume scanning. */
					break;
				}
			}

			/* Resume scanning. */
			continue;
		}
		else if (c != '%')
		{
			int d;

			SHOWMSG("next character must match exactly");

			/* Match the next character in the stream. */
			format_pos++;

			d = SCAN_GET();
			if(d == EOF)
			{
				SHOWMSG("end of file");

				/* Hit the end of the stream. */
				if(num_conversions == 0)
					goto out;

				break;
			}
			else if (c == d)
			{
				SHOWMSG("it matches");

				total_num_chars_read++;
			}
			else
			{
				SHOWMSG("it does not match");

				if(SCAN_UNGET(d) == EOF)
					goto out;

				break;
			}

			/* Resume scanning. */
			continue;
		}

		format_pos++;

		c = SCAN_FORMAT_AT(format_pos);

		if(c == '*')
		{
			/* If the first letter of the format specification
			 * is an asterisk, no output will be produced for
			 * this parameter.
			 */
			assignment_suppressed = TRUE;

			format_pos++;

			c = SCAN_FORMAT_AT(format_pos);
		}
		else
		{
			assignment_suppressed = FALSE;
		}

		maximum_field_width = -1;

		if('0' <= c && c <= '9')
		{
			int sum = 0;

			/* This could be the field width specification. */
			while(TRUE)
			{
				c = SCAN_FORMAT_AT(format_pos);

				if('0' <= c && c <= '9')
				{
					if(sum > (INT_MAX - (c - '0')) / 10)
					{
						__set_errno(EOVERFLOW);
						goto out;
					}

					sum = 10 * sum + (c - '0');
					format_pos++;
				}
				else
				{
					break;
				}
			}

			maximum_field_width = sum;
		}
		else if (c == '\0')
		{
			/* And that's the end of the string. */
			break;
		}

		c = SCAN_FORMAT_AT(format_pos);

		if(c == 'h')
		{
			/* Parameter is a short integer. */
			parameter_size = parameter_size_short;

			SHOWMSG("short integer");

			format_pos++;
		}
		else if (c == 'j')
		{
			parameter_size = parameter_size_intmax_t;

			SHOWMSG("largest integer");

			format_pos++;
		}
		else if (c == 'l')
		{
			/* Parameter is a long integer or a double precision floating point value. */
			parameter_size = parameter_size_long;

			SHOWMSG("long integer");

			format_pos++;
		}
		else if (c == 'L')
		{
			/* Parameter is a long double floating point value. */
			parameter_size = parameter_size_long_double;

			SHOWMSG("long double");

			format_pos++;
		}
		else if (c == 't')
		{
			parameter_size = parameter_size_ptrdiff_t;

			SHOWMSG("pointer difference");

			format_pos++;
		}
		else if (c == 'z')
		{
			parameter_size = parameter_size_size_t;

			SHOWMSG("size");

			format_pos++;
		}
		else if (c == '\0')
		{
			/* And that's the end of the string. */
			break;
		}
		else
		{
			/* Parameter is a long integer or a single precision floating point value. */
			parameter_size = parameter_size_default;

			SHOWMSG("default");
		}

		/* Now for the conversion type. */
		c = SCAN_FORMAT_AT(format_pos);
		if(c == '\0')
			break;

		#if defined(USE_64_BIT_INTS) && defined(__GNUC__)
		{
			D(("c = '%lc'",c));

			/* Check for long long parameters. */
			if(parameter_size == parameter_size_long && c == 'l')
			{
				SHOWMSG("this is a long long parameter");

				parameter_size = parameter_size_long_long;

				format_pos++;

				/* The conversion type follows. */
				c = SCAN_FORMAT_AT(format_pos);
				if(c == '\0')
					break;
			}
		}
		#endif /* __GNUC__ */

		/* Check for byte parameters. */
		if(parameter_size == parameter_size_short && c == 'h')
		{
			parameter_size = parameter_size_byte;

			SHOWMSG("byte-sized integer");

			format_pos++;

			/* The conversion type follows. */
			c = SCAN_FORMAT_AT(format_pos);
			if(c == '\0')
				break;
		}

		switch(c)
		{
			/* It's a pointer. */
			case 'p':

				conversion_type = 'p';
				format_pos++;
				break;

			/* It's a floating point number. */
			case 'a':
			case 'A':
			case 'e':
			case 'E':
			case 'f':
			case 'F':
			case 'g':
			case 'G':

				conversion_type = 'f';
				format_pos++;
				break;

			case 'c':	/* character(s) */
			case 'd':	/* signed integer */
			case 'i':	/* signed integer in decimal, octal or hexadecimal format */
			case 'n':	/* number of characters processed */
			case 'o':	/* integer (octal) */
			case 's':	/* string */
			case 'u':	/* unsigned integer */
			case 'x':	/* unsigned integer in hexadecimal format */
			case 'X':	/* unsigned integer in hexadecimal format */
			case '%':	/* the % character */
			case '[':	/* a range of characters */

				conversion_type = c == 'X' ? 'x' : c;
				format_pos++;
				break;

			default:

				/* Must be something else */
				continue;
		}

		/* Skip any initial whitespace characters. Exceptions are %c, %n and %[. */
		if(conversion_type != 'c' &&
		   conversion_type != 'n' &&
		   conversion_type != '[')
		{
			while((c = SCAN_GET()) != EOF)
			{
				if(SCAN_SPACE(c))
				{
					total_num_chars_read++;
				}
				else
				{
					/* End of the white space; we push the last
					 * character read back into the stream.
					 */
					if(SCAN_UNGET(c) == EOF)
						goto out;

					/* Proceed with the conversion operation. */
					break;
				}
			}
		}

		num_chars_processed = 0;

		D(("conversion type = '%lc'",c));

		if(conversion_type == 'c')
		{
			void *c_ptr;
			BOOL wide_result = parameter_size == parameter_size_long;
			int i;

			/* The maximum field width is actually the number
			 * of characters that should be read. Default is
			 * 1 character.
			 */
			if(maximum_field_width < 0)
				maximum_field_width = 1;

			if(NOT assignment_suppressed)
			{
				assert( arg != NULL );

				#if defined(CHECK_FOR_NULL_POINTERS)
				{
					if(arg == NULL)
					{
						__set_errno(EFAULT);
						goto out;
					}
				}
				#endif /* CHECK_FOR_NULL_POINTERS */

				c_ptr = wide_result ? (void *)va_arg(arg,wchar_t *) : (void *)va_arg(arg,char *);

				assert( c_ptr != NULL );

				#if defined(CHECK_FOR_NULL_POINTERS)
				{
					if(c_ptr == NULL)
					{
						__set_errno(EFAULT);
						goto out;
					}
				}
				#endif /* CHECK_FOR_NULL_POINTERS */
			}
			else
			{
				c_ptr = NULL;
			}

			for(i = 0 ; i < maximum_field_width ; i++)
			{
				c = SCAN_GET();
				if(c == EOF)
				{
					/* Bail out if we hit the end of the stream. */
					if(num_conversions == 0)
						goto out;

					break;
				}

				total_num_chars_read++;

				if(store_scanned_char(c_ptr,num_chars_processed,c,wide_result) < 0)
					goto out;

				num_chars_processed++;
			}

			/* Did we read as many characters as we wanted? */
			if(num_chars_processed != maximum_field_width)
				break;

			if(NOT assignment_suppressed)
				num_assignments++;

			num_conversions++;
		}
		else if (conversion_type == 'f')
		{
			#if defined(FLOATING_POINT_SUPPORT)
			{
				__long_double_t sum = 0.0;
				__long_double_t new_sum;
				BOOL is_negative = FALSE;
				BOOL decimal_point_matches = FALSE;
				BOOL have_exponent = FALSE,exponent_digits = FALSE;
				int item_start = total_num_chars_read;
				void * next_parameter = NULL;

				if(NOT assignment_suppressed)
				{
					assert( arg != NULL );

					#if defined(CHECK_FOR_NULL_POINTERS)
					{
						if(arg == NULL)
						{
							__set_errno(EFAULT);
							goto out;
						}
					}
					#endif /* CHECK_FOR_NULL_POINTERS */

					if(parameter_size == parameter_size_default)
					{
						SHOWMSG("short format (float)");

						next_parameter = va_arg(arg,float *);
					}
					else if (parameter_size == parameter_size_long)
					{
						SHOWMSG("long format (double)");

						next_parameter = va_arg(arg,double *);
					}
					else
					{
						SHOWMSG("extended format (long double)");

						next_parameter = va_arg(arg,long double *);
					}

					assert( next_parameter != NULL );

					#if defined(CHECK_FOR_NULL_POINTERS)
					{
						if(next_parameter == NULL)
						{
							__set_errno(EFAULT);
							goto out;
						}
					}
					#endif /* CHECK_FOR_NULL_POINTERS */

				}

				if(maximum_field_width != 0)
				{
					c = SCAN_GET();
					if(c != EOF)
					{
						/* Skip the sign. */
						if(c == '-')
						{
							SHOWMSG("negative floating point number");

							is_negative = 1;

							total_num_chars_read++;

							if(maximum_field_width > 0)
								maximum_field_width--;
						}
						else if (c == '+')
						{
							SHOWMSG("ignoring positive sign");

							total_num_chars_read++;

							if(maximum_field_width > 0)
								maximum_field_width--;
						}
						else
						{
							D(("first character '%lc' is not a sign",c));

							/* It's not a sign; reread this later. */
							if(SCAN_UNGET(c) == EOF)
							{
								SHOWMSG("couldn't push this character back");
								goto out;
							}
						}
					}
				}

				/* Now it gets complicated. We need to pick up a keyword
				   such as "inf", "infinity" or "nan" if it's present.
				   This is tricky because we won't be able to push all
				   the characters back we read during scanning. */
				if(maximum_field_width != 0)
				{
					const char infinity_string[] = "infinity";
					const char infinity_nan[] = "nan";
					char chars_read_so_far[80];
					size_t num_chars_read_so_far = 0;
					size_t infinity_match = 0;
					size_t nan_match = 0;
					BOOL nan_payload_complete = FALSE;

					while(maximum_field_width != 0 && num_chars_read_so_far < sizeof(chars_read_so_far) && (c = SCAN_GET()) != EOF)
					{
						D(("c = '%lc'",c));

						if(SCAN_LOWER(c) == infinity_string[infinity_match])
						{
							SHOWVALUE(infinity_match);

							nan_match = 0;

							chars_read_so_far[num_chars_read_so_far++] = c;
							if(maximum_field_width > 0)
								maximum_field_width--;

							/* Did we match the complete word? */
							infinity_match++;
							if(infinity_match == sizeof(infinity_string)-1)
							{
								SHOWMSG("we have a match for infinity");
								break;
							}
						}
						else if (infinity_match == 3) /* Did we match the "inf" of "infinity"? */
						{
							SHOWVALUE(infinity_match);

							nan_match = 0;

							if(SCAN_UNGET(c) == EOF)
							{
								SHOWMSG("couldn't push this character back");
								goto out;
							}

							SHOWMSG("we have a match for inf");
							break;
						}
						else if (SCAN_LOWER(c) == infinity_nan[nan_match])
						{
							SHOWVALUE(nan_match);

							infinity_match = 0;

							chars_read_so_far[num_chars_read_so_far++] = c;
							if(maximum_field_width > 0)
								maximum_field_width--;

							/* Did we match the complete word? */
							nan_match++;
							if(nan_match == sizeof(infinity_nan)-1)
							{
								SHOWMSG("we have a match for nan");

								/* Check for the () to follow the nan. */
								if(maximum_field_width != 0 && num_chars_read_so_far < sizeof(chars_read_so_far) && (c = SCAN_GET()) != EOF)
								{
									/* Is this the opening parenthesis of the "nan()" keyword? */
									if(c == '(')
									{
										SHOWMSG("there's something following the nan");

										nan_match++;

										if(maximum_field_width > 0)
											maximum_field_width--;

										/* Look for the closing parenthesis. */
										while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
										{
											nan_match++;

											if(maximum_field_width > 0)
												maximum_field_width--;

											if(c == ')')
											{
												nan_payload_complete = TRUE;
												break;
											}
										}
									}
									else
									{
										if(SCAN_UNGET(c) == EOF)
										{
											SHOWMSG("couldn't push this character back");
											goto out;
										}
									}
								}

								break;
							}
						}
						else
						{
							SHOWMSG("we didn't find a match for infinity/nan");

							nan_match = infinity_match = 0;

							if(SCAN_UNGET(c) == EOF)
							{
								SHOWMSG("couldn't push this character back");
								goto out;
							}

							maximum_field_width += num_chars_read_so_far;

							/* Let's try our best here... */
							while(num_chars_read_so_far > 0)
								SCAN_UNGET(chars_read_so_far[--num_chars_read_so_far]);

							break;
						}
					}

					SHOWVALUE(infinity_match);

					if((infinity_match != 0 && infinity_match != 3 && infinity_match != sizeof(infinity_string)-1)
					   || (nan_match != 0 && nan_match != 3 && !nan_payload_complete))
						break;

					if(infinity_match >= 3)
					{
						SHOWMSG("infinity");

						sum = __inf();

						total_num_chars_read += infinity_match;
						num_chars_processed = infinity_match;
					}
					else if (nan_match >= 3)
					{
						SHOWMSG("not a number");

						sum = nan(NULL);

						total_num_chars_read += nan_match;
						num_chars_processed = nan_match;
					}
				}

				/* If we didn't find a keyword above, look for digits. */
				if(num_chars_processed == 0)
				{
					int radix = 10;

					/* Check if there's a hex prefix introducing this number. */
					if(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
					{
						D(("c = '%lc'",c));

						if(c == '0')
						{
							/* Use the leading zero as is. */
							total_num_chars_read++;
							num_chars_processed++;

							if(maximum_field_width > 0)
								maximum_field_width--;

							if(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
							{
								if(SCAN_LOWER(c) == 'x')
								{
									SHOWMSG("found the 0x prefix; setting radix to 16");

									/* The floating point number will be encoded
									   in hexadecimal/binary notation. */
									radix = 16;

									total_num_chars_read++;
									num_chars_processed = 0;

									if(maximum_field_width > 0)
										maximum_field_width--;
								}
								else
								{
									/* Put this back. */
									if(SCAN_UNGET(c) == EOF)
									{
										SHOWMSG("couldn't push this character back");
										goto out;
									}
								}
							}
						}
						else
						{
							/* Put this back. */
							if(SCAN_UNGET(c) == EOF)
							{
								SHOWMSG("couldn't push this character back");
								goto out;
							}
						}
					}

					if(maximum_field_width != 0)
					{
						int digit;

						while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
						{
							/* Is this a digit? */
							if('0' <= c && c <= '9')
								digit = c - '0';
							else if ('a' <= c && c <= 'f')
								digit = c - 'a' + 10;
							else if ('A' <= c && c <= 'F')
								digit = c - 'A' + 10;
							else
								digit = radix;

							if(digit < radix)
							{
								D(("got another digit '%lc'",c));

								new_sum = (radix * sum) + digit;
								if(new_sum < sum) /* overflow? */
								{
									/* Put this back. */
									if(SCAN_UNGET(c) == EOF)
									{
										SHOWMSG("couldn't push this character back");
										goto out;
									}

									break;
								}

								sum = new_sum;
							}
							else
							{
								D(("'%lc' is not a digit",c));

								/* It's not a digit; reread this later. */
								if(SCAN_UNGET(c) == EOF)
								{
									SHOWMSG("couldn't push this character back");
									goto out;
								}

								break;
							}

							total_num_chars_read++;
							num_chars_processed++;

							if(maximum_field_width > 0)
								maximum_field_width--;
						}

						if(c == EOF && num_chars_processed == 0 && num_conversions == 0 && total_num_chars_read == item_start)
							goto out;
					}

					if(maximum_field_width != 0)
					{
						SHOWMSG("looking for decimal point");

						c = SCAN_GET();
						if(c != EOF)
						{
							D(("c = '%lc'",c));

							__locale_lock();

							/* Did we find the decimal point? We accept both the
							 * locale configured decimal point and the plain old
							 * dot.
							 */
							if(__locale_table[LC_NUMERIC] != NULL)
							{
								const unsigned char * point;

								point = (const unsigned char *)__locale_table[LC_NUMERIC]->loc_DecimalPoint;

								if(c == (*point) || c == '.')
								{
									SHOWMSG("found a decimal point");

									decimal_point_matches = TRUE;
								}
								else
								{
									D(("'%lc' is not a decimal point",c));
								}
							}
							else
							{
								if(c == '.')
								{
									SHOWMSG("found a decimal point");

									decimal_point_matches = TRUE;
								}
								else
								{
									D(("'%lc' is not a decimal point",c));
								}
							}

							__locale_unlock();

							if(decimal_point_matches)
							{
								total_num_chars_read++;

								if(maximum_field_width > 0)
									maximum_field_width--;
							}
							else if ((radix == 10 && (c == 'e' || c == 'E')) ||
							         (radix == 16 && (c == 'p' || c == 'P')))
							{
								SHOWMSG("found an exponent specifier");

								total_num_chars_read++;

								have_exponent = TRUE;

								if(maximum_field_width > 0)
									maximum_field_width--;
							}
							else
							{
								if(SCAN_UNGET(c) == EOF)
								{
									SHOWMSG("couldn't push this character back");
									goto out;
								}
							}
						}

						if(decimal_point_matches)
						{
							double multiplier = 1.0 / radix;
							int digit;

							SHOWMSG("found a decimal point");

							/* Process all digits following the decimal point. */
							while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
							{
								/* Is this a digit? */
								if('0' <= c && c <= '9')
									digit = c - '0';
								else if ('a' <= c && c <= 'f')
									digit = c - 'a' + 10;
								else if ('A' <= c && c <= 'F')
									digit = c - 'A' + 10;
								else
									digit = radix;

								if(digit < radix)
								{
									D(("got another digit '%lc'",c));

									if(multiplier != 0.0)
									{
										new_sum = sum + digit * multiplier;
										if(new_sum < sum) /* overflow? */
										{
											SHOWMSG("got an overflow");

											/* Put this back. */
											if(SCAN_UNGET(c) == EOF)
											{
												SHOWMSG("couldn't push this character back");
												goto out;
											}

											break;
										}

										sum = new_sum;

										multiplier = multiplier / radix;
									}

									total_num_chars_read++;
									num_chars_processed++;

									if(maximum_field_width > 0)
										maximum_field_width--;
								}
								else if ((radix == 10 && (c == 'e' || c == 'E')) ||
								         (radix == 16 && (c == 'p' || c == 'P')))
								{
									SHOWMSG("found an exponent specifier");

									total_num_chars_read++;


									if(maximum_field_width > 0)
										maximum_field_width--;

									have_exponent = TRUE;
									break;
								}
								else
								{
									if(SCAN_UNGET(c) == EOF)
									{
										SHOWMSG("couldn't push this character back");
										goto out;
									}

									break;
								}
							}
						}

						if(have_exponent && num_chars_processed == 0)
							break;
						if(have_exponent)
						{
							BOOL exponent_is_negative = FALSE;

							int exponent = 0;
							int exponent_radix;

							SHOWMSG("processing exponent");

							/* The exponent may be a binary number. */
							exponent_radix = 10;

							if(maximum_field_width != 0)
							{
								c = SCAN_GET();
								if(c != EOF)
								{
									int digit;

									D(("c = '%lc'",c));

									/* Skip the sign. */
									if(c == '-')
									{
										exponent_is_negative = TRUE;

										total_num_chars_read++;
										num_chars_processed++;

										if(maximum_field_width > 0)
											maximum_field_width--;
									}
									else if (c == '+')
									{
										total_num_chars_read++;
										num_chars_processed++;

										if(maximum_field_width > 0)
											maximum_field_width--;
									}
									else
									{
										/* It's not a sign; reread this later. */
										if(SCAN_UNGET(c) == EOF)
										{
											SHOWMSG("couldn't push this character back");
											goto out;
										}
									}

									while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
									{
										if('0' <= c && c <= '9')
											digit = c - '0';
										else
											digit = exponent_radix;

										if(digit < exponent_radix)
										{
											D(("got another digit '%lc'",c));

											if(exponent > (INT_MAX - digit) / exponent_radix)
											{
												SHOWMSG("overflow!");

												if(SCAN_UNGET(c) == EOF)
												{
													SHOWMSG("couldn't push this character back");
													goto out;
												}

												break;
											}

											exponent = exponent_radix * exponent + digit;
											exponent_digits = TRUE;

											total_num_chars_read++;
											num_chars_processed++;

											if(maximum_field_width > 0)
												maximum_field_width--;
										}
										else
										{
											SHOWMSG("invalid digit");

											if(SCAN_UNGET(c) == EOF)
											{
												SHOWMSG("couldn't push this character back");
												goto out;
											}

											break;
										}
									}

									/* If the exponent is valid, scale the number
									 * accordingly.
									 */
									if(exponent != 0)
									{
										if(exponent_is_negative)
										{
											double divisor;

											/* A negative exponent means division. */
											divisor = pow(radix == 16 ? 2.0 : 10.0,(double)exponent);
											if(divisor != 0.0)
												sum = sum / divisor;
										}
										else
										{
											/* A positive exponent means multiplication. */
											new_sum = sum * pow(radix == 16 ? 2.0 : 10.0,(double)exponent);
											if(new_sum >= sum)
												sum = new_sum;
											else
												sum = __get_huge_val();
										}
									}
								}
							}
						}
					}
				}

				SHOWMSG("conversion finished..");

				if(have_exponent && !exponent_digits)
					break;

				if(num_chars_processed == 0 && c == EOF && num_conversions == 0 &&
				   total_num_chars_read == item_start)
					goto out;

				if(num_chars_processed > 0)
				{
					if(NOT assignment_suppressed)
					{
						if(is_negative)
							sum = (-sum);

						if(parameter_size == parameter_size_default)
						{
							*((float *)next_parameter) = sum;
						}
						else if (parameter_size == parameter_size_long)
						{
							*((double *)next_parameter) = sum;
						}
						else
						{
							*((long double *)next_parameter) = (long double)sum;
						}

						num_assignments++;

						D(("number of assignments = %ld\n", num_assignments));
					}

					num_conversions++;

					D(("number of conversions = %ld\n", num_conversions));
				}
				else
				{
					break;
				}
			}
			#else
			{
				if(NOT assignment_suppressed)
				{
					void * UNUSED next_parameter;

					assert( arg != NULL );

					#if defined(CHECK_FOR_NULL_POINTERS)
					{
						if(arg == NULL)
						{
							__set_errno(EFAULT);
							goto out;
						}
					}
					#endif /* CHECK_FOR_NULL_POINTERS */

					if(parameter_size == parameter_size_default)
					{
						SHOWMSG("short format (float)");

						next_parameter = va_arg(arg,float *);
					}
					else if (parameter_size == parameter_size_long)
					{
						SHOWMSG("long format (double)");

						next_parameter = va_arg(arg,double *);
					}
					else
					{
						SHOWMSG("extended format (long double)");

						next_parameter = va_arg(arg,long double *);
					}

					assert( next_parameter != NULL );

					#if defined(CHECK_FOR_NULL_POINTERS)
					{
						if(next_parameter == NULL)
						{
							__set_errno(EFAULT);
							goto out;
						}
					}
					#endif /* CHECK_FOR_NULL_POINTERS */
				}
			}
			#endif /* FLOATING_POINT_SUPPORT */
		}
		else if (conversion_type == 'd' ||
		         conversion_type == 'i' ||
		         conversion_type == 'o' ||
		         conversion_type == 'u' ||
		         conversion_type == 'x' || conversion_type == 'p')
		{
			BOOL signed_result = conversion_type == 'd' || conversion_type == 'i';
			uintmax_t limit = UINT_MAX;
			uintmax_t sum = 0;
			BOOL is_negative = FALSE;
			int radix;
			int item_start = total_num_chars_read;

			if(parameter_size == parameter_size_long)
				limit = ULONG_MAX;
			else if(parameter_size == parameter_size_intmax_t || parameter_size == parameter_size_long_long)
				limit = UINTMAX_MAX;
			else if(conversion_type == 'p')
				limit = UINTPTR_MAX;

			radix = conversion_type == 'i' ? 0 : conversion_type == 'o' ? 8 :
				(conversion_type == 'x' || conversion_type == 'p') ? 16 : 10;

			if(maximum_field_width != 0)
			{
				c = SCAN_GET();
				if(c == '-' || c == '+')
				{
					is_negative = c == '-';
					total_num_chars_read++;
					if(maximum_field_width > 0)
						maximum_field_width--;
					c = maximum_field_width != 0 ? SCAN_GET() : EOF;
				}

				if(c == '0' && (radix == 0 || radix == 16))
				{
					if(radix == 0)
						radix = 8;
					total_num_chars_read++;
					num_chars_processed++;
					if(maximum_field_width > 0)
						maximum_field_width--;
					c = maximum_field_width != 0 ? SCAN_GET() : EOF;

					if(c == 'x' || c == 'X')
					{
						radix = 16;
						num_chars_processed = 0;
						total_num_chars_read++;
						if(maximum_field_width > 0)
							maximum_field_width--;
					}
					else if(c != EOF && SCAN_UNGET(c) == EOF)
						goto out;
				}
				else if(c != EOF && SCAN_UNGET(c) == EOF)
					goto out;
			}

			if(radix == 0)
				radix = 10;

			if(maximum_field_width != 0)
			{
				int digit;

				while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
				{
					/* Is this a digit or hexadecimal value? */
					if('0' <= c && c <= '9')
						digit = c - '0';
					else if ('a' <= c && c <= 'f')
						digit = c - 'a' + 10;
					else if ('A' <= c && c <= 'F')
						digit = c - 'A' + 10;
					else
						digit = radix;

					/* Is this a valid digit? */
					if(digit >= radix)
					{
						SHOWMSG("digit is larger than radix");

						if(SCAN_UNGET(c) == EOF)
							goto out;

						break;
					}

					if(sum > (limit - digit) / radix)
					{
						if(SCAN_UNGET(c) == EOF)
							goto out;

						break;
					}

					total_num_chars_read++;
					num_chars_processed++;

					sum = radix * sum + digit;

					if(maximum_field_width > 0)
						maximum_field_width--;
				}

				if(c == EOF && num_chars_processed == 0 && num_conversions == 0 && total_num_chars_read == item_start)
					goto out;
			}

			if(num_chars_processed > 0)
			{
				if(NOT assignment_suppressed)
				{
					if(is_negative)
						sum = 0 - sum;

					if(conversion_type == 'p')
						SCAN_STORE(void *, (uintptr_t)sum);
					else if(signed_result)
					{
						switch(parameter_size)
						{
							case parameter_size_byte: SCAN_STORE(signed char,sum); break;
							case parameter_size_short: SCAN_STORE(short,sum); break;
							case parameter_size_long: SCAN_STORE(long,sum); break;
#if defined(USE_64_BIT_INTS) && defined(__GNUC__)
							case parameter_size_long_long: SCAN_STORE(long long,sum); break;
#endif
							case parameter_size_intmax_t: SCAN_STORE(intmax_t,sum); break;
							case parameter_size_size_t: SCAN_STORE(ssize_t,sum); break;
							case parameter_size_ptrdiff_t: SCAN_STORE(ptrdiff_t,sum); break;
							default: SCAN_STORE(int,sum); break;
						}
					}
					else
					{
						switch(parameter_size)
						{
							case parameter_size_byte: SCAN_STORE(unsigned char,sum); break;
							case parameter_size_short: SCAN_STORE(unsigned short,sum); break;
							case parameter_size_long: SCAN_STORE(unsigned long,sum); break;
#if defined(USE_64_BIT_INTS) && defined(__GNUC__)
							case parameter_size_long_long: SCAN_STORE(unsigned long long,sum); break;
#endif
							case parameter_size_intmax_t: SCAN_STORE(uintmax_t,sum); break;
							case parameter_size_size_t: SCAN_STORE(size_t,sum); break;
							default: SCAN_STORE(unsigned int,sum); break;
						}
					}

					num_assignments++;
				}

				num_conversions++;
			}
			else
			{
				break;
			}
		}
		else if (conversion_type == 's')
		{
			void *s_ptr;
			BOOL wide_result = parameter_size == parameter_size_long;

			if(NOT assignment_suppressed)
			{
				assert( arg != NULL );

				#if defined(CHECK_FOR_NULL_POINTERS)
				{
					if(arg == NULL)
					{
						__set_errno(EFAULT);
						goto out;
					}
				}
				#endif /* CHECK_FOR_NULL_POINTERS */

				s_ptr = wide_result ? (void *)va_arg(arg,wchar_t *) : (void *)va_arg(arg,char *);

				assert( s_ptr != NULL );

				#if defined(CHECK_FOR_NULL_POINTERS)
				{
					if(s_ptr == NULL)
					{
						__set_errno(EFAULT);
						goto out;
					}
				}
				#endif /* CHECK_FOR_NULL_POINTERS */
			}
			else
			{
				s_ptr = NULL;
			}

			if(maximum_field_width != 0)
			{
				while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
				{
					/* Blank spaces stop the conversion process. */
					if(SCAN_SPACE(c))
					{
						if(SCAN_UNGET(c) == EOF)
							goto out;

						break;
					}

					total_num_chars_read++;
					num_chars_processed++;

					if(store_scanned_char(s_ptr,num_chars_processed - 1,c,wide_result) < 0)
						goto out;
					if(!assignment_suppressed)
						store_scanned_char(s_ptr,num_chars_processed,0,wide_result);

					if(maximum_field_width > 0)
						maximum_field_width--;
				}

				/* The conversion is considered to have failed if an EOF was
				   encountered before any non-whitespace characters could be
				   converted. */
				if(c == EOF && num_chars_processed == 0 && num_conversions == 0)
					goto out;
			}

			if(num_chars_processed == 0)
				break;

			if(NOT assignment_suppressed)
				num_assignments++;

			num_conversions++;
		}
		else if(conversion_type == 'n')
		{
			if(!assignment_suppressed)
			{
				switch(parameter_size)
				{
					case parameter_size_byte: SCAN_STORE(signed char,total_num_chars_read); break;
					case parameter_size_short: SCAN_STORE(short,total_num_chars_read); break;
					case parameter_size_long: SCAN_STORE(long,total_num_chars_read); break;
#if defined(USE_64_BIT_INTS) && defined(__GNUC__)
					case parameter_size_long_long: SCAN_STORE(long long,total_num_chars_read); break;
#endif
					case parameter_size_intmax_t: SCAN_STORE(intmax_t,total_num_chars_read); break;
					case parameter_size_size_t: SCAN_STORE(ssize_t,total_num_chars_read); break;
					case parameter_size_ptrdiff_t: SCAN_STORE(ptrdiff_t,total_num_chars_read); break;
					default: SCAN_STORE(int,total_num_chars_read); break;
				}
			}
		}
		else if (conversion_type == '%')
		{
			int d;

			d = SCAN_GET();
			if(d == EOF)
			{
				SHOWMSG("end of file");

				/* Hit the end of the stream. */
				if(num_conversions == 0)
					goto out;

				break;
			}
			else if(d == '%')
			{
				total_num_chars_read++;
			}
			else
			{
				/* This is not what we expected. We're finished. */
				if(SCAN_UNGET(d) == EOF)
					goto out;

				break;
			}
		}
		else if (conversion_type == '[')
		{
			void *dest = NULL;
			BOOL wide_result = parameter_size == parameter_size_long;
			BOOL pick = TRUE;
			BOOL leading_close;
			unsigned char set[256];
			size_t start,length,i;

			if(SCAN_FORMAT_AT(format_pos) == '^')
			{
				pick = FALSE;
				format_pos++;
			}

			leading_close = SCAN_FORMAT_AT(format_pos) == ']';
			if(leading_close)
				format_pos++;
			start = format_pos;
			while(SCAN_FORMAT_AT(format_pos) != 0 && SCAN_FORMAT_AT(format_pos) != ']')
				format_pos++;
			length = format_pos - start;
			if(SCAN_FORMAT_AT(format_pos) != ']')
				break;
			format_pos++;

			if(!assignment_suppressed)
			{
				dest = wide_result ? (void *)va_arg(arg,wchar_t *) : (void *)va_arg(arg,char *);
				if(dest == NULL)
				{
					__set_errno(EFAULT);
					goto out;
				}
			}

			if(wide_format == NULL)
			{
				memset(set,!pick,sizeof(set));
				if(leading_close)
					set[']'] = pick;
				for(i = 0;i < length;i++)
				{
					c = SCAN_FORMAT_AT(start + i);
					if(c == '-' && i > 0 && i < length - 1)
					{
						int first = SCAN_FORMAT_AT(start + i - 1);
						int last = SCAN_FORMAT_AT(start + i + 1);

						while(first <= last)
							set[first++] = pick;
						i++;
					}
					else
						set[c] = pick;
				}
			}

			while(maximum_field_width != 0 && (c = SCAN_GET()) != EOF)
			{
				BOOL accepted = wide_format != NULL
					? ((leading_close && c == ']') || in_wide_scanset(wide_format + start,length,c)) == pick
					: set[c];

				if(!accepted)
				{
					if(SCAN_UNGET(c) == EOF)
						goto out;
					break;
				}

				if(store_scanned_char(dest,num_chars_processed,c,wide_result) < 0)
					goto out;
				if(!assignment_suppressed)
					store_scanned_char(dest,num_chars_processed + 1,0,wide_result);

				total_num_chars_read++;
				num_chars_processed++;
				if(maximum_field_width > 0)
					maximum_field_width--;
			}

			if(num_chars_processed == 0)
			{
				if(maximum_field_width != 0 && c == EOF && num_conversions == 0)
					goto out;
				break;
			}

			if(!assignment_suppressed)
				num_assignments++;
			num_conversions++;
		}
	}

	result = num_assignments;

 out:

	if(result == EOF && num_conversions != 0)
		result = num_assignments;
	if(stream != NULL)
		funlockfile(stream);

	RETURN(result);
	return(result);
}

#undef SCAN_FORMAT_AT
#undef SCAN_GET
#undef SCAN_UNGET
#undef SCAN_SPACE
#undef SCAN_LOWER
#undef SCAN_STORE

int
vfscanf(FILE *stream,const char *format,va_list arg)
{
	if(stream == NULL || format == NULL)
	{
		__set_errno(EFAULT);
		return(EOF);
	}

	return(scan_format(stream,NULL,format,NULL,arg));
}

int
__wide_vscanf(FILE *stream,const wchar_t *input,const wchar_t *format,va_list arg)
{
	if(format == NULL || (stream == NULL && input == NULL))
	{
		__set_errno(EFAULT);
		return(EOF);
	}

	return(scan_format(stream,stream == NULL ? &input : NULL,NULL,format,arg));
}
