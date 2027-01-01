/*
 * $Id: stdlib_strtod.c,v 1.12 2006-09-25 14:51:15 obarthel Exp $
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

#ifndef _LOCALE_HEADERS_H
#include "locale_headers.h"
#endif /* _LOCALE_HEADERS_H */

/****************************************************************************/

#ifndef _MATH_FP_SUPPORT_H
#include "math_fp_support.h"
#endif /* _MATH_FP_SUPPORT_H */

/****************************************************************************/

#if defined(FLOATING_POINT_SUPPORT)

/****************************************************************************/

#ifndef _MATH_HEADERS_H
#include "math_headers.h"
#endif /* _MATH_HEADERS_H */

/****************************************************************************/

double
strtod(const char *str, char ** ptr)
{
	const char * stop = str;
	double sum = 0.0;
	double result;
	int is_negative;
	char c;

	ENTER();

	SHOWSTRING(str);
	SHOWPOINTER(ptr);

	assert( str != NULL );

	#if defined(CHECK_FOR_NULL_POINTERS)
	{
		if(str == NULL)
		{
			SHOWMSG("invalid str parameter");

			__set_errno(EFAULT);

			result = __get_huge_val();
			goto out;
		}
	}
	#endif /* CHECK_FOR_NULL_POINTERS */

	/* Skip all leading blanks. */
	while((c = (*str)) != '\0')
	{
		if(NOT isspace((unsigned char)c))
			break;

		str++;
	}

	/* The first character may be a sign. */
	if((*str) == '-')
	{
		/* It's a negative number. */
		is_negative = 1;

		str++;
	}
	else
	{
		/* It's not going to be negative. */
		is_negative = 0;

		/* But there may be a sign we will choose to
		   ignore. */
		if((*str) == '+')
			str++;
	}

	/* We begin by checking for the "inf" and "nan" strings. */
	if(strncasecmp(str,"inf",3) == SAME)
	{
		SHOWMSG("infinity");

		if(strncasecmp(str,"infinity",8) == SAME)
			str += 8;
		else
			str += 3;

		sum = __inf();

		stop = str;
	}
	else if (strncasecmp(str,"nan",3) == SAME)
	{
		SHOWMSG("not a number");

		str += 3;

		/* Does NaN data follow the header? If so, skip it. */
		if((*str) == '(')
		{
			const char * payload = str + 1;

			while((*payload >= '0' && *payload <= '9') ||
			      (*payload >= 'A' && *payload <= 'Z') ||
			      (*payload >= 'a' && *payload <= 'z') || *payload == '_')
				payload++;

			if(*payload == ')')
				str = payload + 1;
		}

		sum = nan(NULL);

		stop = str;
	}
	else
	{
		const char * significand = str;
		size_t num_digits_converted = 0;
		int decimal_point_matches;
		double new_sum;
		int error = 0;
		int radix;

		/* Check for the hex prefix. */
		if(strncasecmp(str,"0x",2) == SAME)
		{
			str += 2;

			radix = 16;
		}
		else
		{
			radix = 10;
		}

		/* Convert all the digits preceding the decimal point. */
		while((c = (*str)) != '\0')
		{
			if ('0' <= c && c <= '9')
				c = c - '0';
			else if ('a' <= c && c <= 'f')
				c = c - 'a' + 10;
			else if ('A' <= c && c <= 'F')
				c = c - 'A' + 10;
			else
				c = radix;

			if(c >= radix)
				break;

			str++;

			if(error == 0)
			{
				new_sum = (radix * sum) + c;
				if(isinf(new_sum))
					error = ERANGE;
				else
					sum = new_sum;
			}

			num_digits_converted++;
		}

		/* Did we find the decimal point? We accept both the
		   locale configured decimal point and the plain old
		   dot. */
		decimal_point_matches = 0;

		__locale_lock();

		if(__locale_table[LC_NUMERIC] != NULL)
		{
			const char * point;

			point = (const char *)__locale_table[LC_NUMERIC]->loc_DecimalPoint;
			if((*str) != '\0' && (*point) == (*str))
			{
				decimal_point_matches = 1;

				/* Skip the decimal point. */
				str++;
			}
		}

		__locale_unlock();

		if(NOT decimal_point_matches)
		{
			if((*str) == '.')
			{
				decimal_point_matches = 1;

				/* Skip the decimal point. */
				str++;
			}
		}

		if(decimal_point_matches)
		{
			double divisor = 1.0 / radix;

			/* Process all digits following the decimal point. */
			while((c = (*str)) != '\0')
			{
				if ('0' <= c && c <= '9')
					c = c - '0';
				else if ('a' <= c && c <= 'f')
					c = c - 'a' + 10;
				else if ('A' <= c && c <= 'F')
					c = c - 'A' + 10;
				else
					c = radix;

				if(c >= radix)
					break;

				str++;

				if(error == 0 && divisor != 0.0)
				{
					new_sum = sum + c * divisor;
					if(new_sum < sum) /* overflow? */
						error = ERANGE;
					else
						sum = new_sum;

					divisor = divisor / radix;
				}

				num_digits_converted++;
			}
		}

		/* The exponent digits are decimal in both syntaxes. */
		if(num_digits_converted > 0 &&
		   ((radix == 10 && ((*str) == 'e' || (*str) == 'E')) ||
		    (radix == 16 && ((*str) == 'p' || (*str) == 'P'))))
		{
			const char * exponent_start = str++;
			const char * digits;
			int exponent = 0;
			int exponent_is_negative = (*str == '-');

			if(*str == '-' || *str == '+')
				str++;

			digits = str;
			while(*str >= '0' && *str <= '9')
			{
				/* Saturate beyond the largest useful exponent and keep scanning. */
				if(exponent < 10000)
					exponent = 10 * exponent + (*str - '0');

				str++;
			}

			if(str == digits)
				str = exponent_start;
			else if (error == 0 && sum != 0.0 && exponent != 0)
			{
				if(radix == 16)
				{
					sum = scalbn(sum,exponent_is_negative ? -exponent : exponent);
				}
				else
				{
					/* Apply bounded powers to keep the scaling factor finite. */
					while(exponent > 0 && sum != 0.0 && !isinf(sum))
					{
						int step = exponent > 300 ? 300 : exponent;

						sum *= pow(10.0,exponent_is_negative ? -step : step);
						exponent -= step;
					}
				}

				if(isinf(sum))
					error = ERANGE;
				else if (sum < DBL_MIN)
					__set_errno(ERANGE);
			}
		}

		if(num_digits_converted == 0)
		{
			sum = 0;

			/* A hex prefix with no following digits still starts with zero. */
			if(radix == 16)
				stop = significand + 1;
		}
		else
		{
			if(error != 0)
			{
				__set_errno(error);

				sum = __get_huge_val();
			}

			stop = str;
		}
	}

	if(is_negative)
		sum = (-sum);

	result = sum;

 out:

	/* If desired, remember where we stopped reading the
	   number from the buffer. */
	if(ptr != NULL)
		(*ptr) = (char *)stop;

	RETURN(result);
	return(result);
}

/****************************************************************************/

#endif /* FLOATING_POINT_SUPPORT */
