/* SPDX-License-Identifier: BSD-3-Clause */

#include <devices/timer.h>
#include <exec/errors.h>
#include "unistd_headers.h"
#include "time_headers.h"
#include "signal_headers.h"

/* Reserve a signal without touching any bits assigned to Ctrl-C handling. */
STATIC struct MsgPort *
create_sleep_port(void)
{
	struct MsgPort *port;
	LONG bit;

	for(bit = 16;bit < 32;bit++)
	{
		if(FLAG_IS_CLEAR(__break_signal_mask,1UL << bit) && AllocSignal(bit) != -1)
			break;
	}
	if(bit == 32)
	{
		__set_errno(EAGAIN);
		return(NULL);
	}

	port = AllocMem(sizeof(*port),MEMF_PUBLIC | MEMF_CLEAR);
	if(port == NULL)
	{
		FreeSignal(bit);
		__set_errno(ENOMEM);
		return(NULL);
	}

	port->mp_Node.ln_Type = NT_MSGPORT;
	port->mp_Flags = PA_SIGNAL;
	port->mp_SigBit = bit;
	port->mp_SigTask = FindTask(NULL);
	NewList(&port->mp_MsgList);
	return(port);
}

/* Calculate the unslept duration after the timer request was cancelled. */
STATIC void
sleep_remaining(const struct timespec *requested,const struct timespec *start,
	const struct timespec *now,struct timespec *remaining)
{
	struct timespec elapsed;

	*remaining = *requested;
	if(now->tv_sec < start->tv_sec ||
	   (now->tv_sec == start->tv_sec && now->tv_nsec < start->tv_nsec))
		return;

	elapsed.tv_sec = now->tv_sec - start->tv_sec;
	elapsed.tv_nsec = now->tv_nsec - start->tv_nsec;
	if(elapsed.tv_nsec < 0)
	{
		elapsed.tv_sec--;
		elapsed.tv_nsec += 1000000000;
	}

	if(elapsed.tv_sec > requested->tv_sec ||
	   (elapsed.tv_sec == requested->tv_sec && elapsed.tv_nsec >= requested->tv_nsec))
	{
		remaining->tv_sec = 0;
		remaining->tv_nsec = 0;
	}
	else
	{
		remaining->tv_sec = requested->tv_sec - elapsed.tv_sec;
		remaining->tv_nsec = requested->tv_nsec - elapsed.tv_nsec;
		if(remaining->tv_nsec < 0)
		{
			remaining->tv_sec--;
			remaining->tv_nsec += 1000000000;
		}
	}
}

int
nanosleep(const struct timespec *request,struct timespec *remaining)
{
	struct MsgPort *port;
	struct timerequest *timer;
	struct timespec requested,start,interrupted;
	ULONG seconds,micros,break_signals = 0,pending_breaks = 0;
	ULONG break_mask = __check_abort_enabled ? __break_signal_mask : 0;
	int error = 0;
	LONG io_result;
	int saved_errno = errno;
	BOOL have_start = FALSE,have_interrupt_time = FALSE;

	if(request == NULL)
	{
		__set_errno(EFAULT);
		return(-1);
	}

	requested = *request;
	if(requested.tv_nsec < 0 || requested.tv_nsec >= 1000000000)
	{
		__set_errno(EINVAL);
		return(-1);
	}

	seconds = requested.tv_sec;
	micros = (requested.tv_nsec + 999) / 1000;
	if(micros == 1000000)
	{
		if(seconds == (ULONG)-1)
		{
			__set_errno(EOVERFLOW);
			return(-1);
		}
		seconds++;
		micros = 0;
	}
	if(seconds == 0 && micros == 0)
		return(0);

	port = create_sleep_port();
	if(port == NULL)
		return(-1);

	timer = (struct timerequest *)CreateIORequest(port,sizeof(*timer));
	if(timer == NULL)
	{
		error = ENOMEM;
		goto delete_port;
	}
	if(OpenDevice(TIMERNAME,UNIT_MICROHZ,(struct IORequest *)timer,0) != 0)
	{
		error = ENOSYS;
		goto delete_request;
	}

	if(remaining != NULL && break_mask != 0)
		have_start = clock_gettime(CLOCK_MONOTONIC,&start) == 0;

	timer->tr_node.io_Command = TR_ADDREQUEST;
	timer->tr_time.tv_secs = seconds;
	timer->tr_time.tv_micro = micros;
	SendIO((struct IORequest *)timer);

	while(CheckIO((struct IORequest *)timer) == NULL)
	{
		ULONG signal = Wait((1UL << port->mp_SigBit) | break_mask);

		break_signals = signal & break_mask;
		if(__signal_handler_table[SIGINT - SIGABRT] == SIG_IGN)
			break_signals = 0;
		else if(break_signals != 0 && __signal_is_blocked(SIGINT))
		{
			pending_breaks |= break_signals;
			break_signals = 0;
		}

		if(break_signals != 0 && CheckIO((struct IORequest *)timer) == NULL)
		{
			if(have_start)
				have_interrupt_time = clock_gettime(CLOCK_MONOTONIC,&interrupted) == 0;
			AbortIO((struct IORequest *)timer);
			break;
		}
	}

	io_result = WaitIO((struct IORequest *)timer);
	if(io_result != 0)
		error = io_result == IOERR_ABORTED && break_signals != 0 ? EINTR : EIO;
	if(error == EINTR && remaining != NULL)
	{
		if(have_interrupt_time)
			sleep_remaining(&requested,&start,&interrupted,remaining);
		else
			*remaining = requested;
	}

	CloseDevice((struct IORequest *)timer);
 delete_request:
	DeleteIORequest((struct IORequest *)timer);
 delete_port:
	FreeSignal(port->mp_SigBit);
	FreeMem(port,sizeof(*port));

	if(break_signals != 0)
	{
		SetSignal(break_signals,break_signals);
		__check_abort();
	}

	if(pending_breaks != 0)
		SetSignal(pending_breaks,pending_breaks);

	__set_errno(error != 0 ? error : saved_errno);
	return(error == 0 ? 0 : -1);
}
