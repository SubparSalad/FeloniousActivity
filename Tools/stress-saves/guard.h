// Runs one thing with a time limit, so a loop that never ends is written down and the run
// goes on. Whatever it was doing is dropped where it was, so this leaks: only for these tools.
#pragma once

#include "common.h"

#include <csetjmp>
#include <csignal>
#include <sanitizer/common_interface_defs.h>
#include <sys/time.h>

namespace Stress::Guard
{
	inline sigjmp_buf Out;
	inline volatile sig_atomic_t Hangs = 0;
	inline FBytes Current; // what is being tried, kept in $STRESS_OUT when it hangs

	inline void OnAlarm(int)
	{
		Hangs = Hangs + 1;
		if (Hangs <= 6)
		{
			std::fprintf(stderr, "HANG number %d\n", static_cast<int>(Hangs));
			__sanitizer_print_stack_trace();
			const char* Folder = std::getenv("STRESS_OUT");
			WriteWhole(std::string(Folder ? Folder : ".") + "/hang" + std::to_string(Hangs) + ".bin", Current);
		}
		siglongjmp(Out, 1);
	}

	inline void Arm(int Milliseconds)
	{
		itimerval Timer{};
		Timer.it_value.tv_sec = Milliseconds / 1000;
		Timer.it_value.tv_usec = (Milliseconds % 1000) * 1000;
		std::signal(SIGALRM, OnAlarm);
		setitimer(ITIMER_REAL, &Timer, nullptr);
	}
}

#define GUARDED(Milliseconds, ...)                       \
	do                                                    \
	{                                                     \
		if (sigsetjmp(Stress::Guard::Out, 1) == 0)        \
		{                                                 \
			Stress::Guard::Arm(Milliseconds);             \
			__VA_ARGS__;                                  \
			Stress::Guard::Arm(0);                        \
		}                                                 \
	} while (false)
