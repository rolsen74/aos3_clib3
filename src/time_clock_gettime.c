/* SPDX-License-Identifier: BSD-3-Clause */

#include <proto/timer.h>
#include <sys/time.h>
#include "time_headers.h"
#include "locale_headers.h"
#include "unistd_headers.h"

int
clock_gettime(clockid_t clock_id,struct timespec *value)
{
	struct Library *TimerBase = __TimerBase;

	if(clock_id != CLOCK_REALTIME && clock_id != CLOCK_MONOTONIC)
	{
		__set_errno(EINVAL);
		return(-1);
	}

	if(value == NULL)
	{
		__set_errno(EFAULT);
		return(-1);
	}

	if(TimerBase == NULL)
	{
		__set_errno(ENOSYS);
		return(-1);
	}

	if(clock_id == CLOCK_REALTIME)
	{
		struct timeval tv;
		long long seconds;

		GetSysTime(&tv);
		seconds = (long long)tv.tv_sec + UNIX_TIME_OFFSET;

		__locale_lock();
		if(__default_locale != NULL)
			seconds += 60LL * __default_locale->loc_GMTOffset;
		__locale_unlock();

		if(seconds < 0 || (unsigned long long)seconds > (time_t)-1)
		{
			__set_errno(EOVERFLOW);
			return(-1);
		}

		value->tv_sec = (time_t)seconds;
		value->tv_nsec = (long)tv.tv_usec * 1000;
	}
	else
	{
		struct EClockVal eclock;
		ULONG frequency = ReadEClock(&eclock);
		unsigned long long ticks,seconds;

		if(frequency == 0)
		{
			__set_errno(ENOSYS);
			return(-1);
		}

		ticks = ((unsigned long long)eclock.ev_hi << 32) | eclock.ev_lo;
		seconds = ticks / frequency;
		if(seconds > (time_t)-1)
		{
			__set_errno(EOVERFLOW);
			return(-1);
		}

		value->tv_sec = (time_t)seconds;
		value->tv_nsec = (long)((ticks % frequency) * 1000000000ULL / frequency);
	}

	return(0);
}
