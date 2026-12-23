// See StepCounter.h. This file is never built with the counting switched on, or it would
// count itself for ever.

#include "StepCounter.h"

#include <cstddef>
#include <cstdlib>
#include <new>

namespace
{
	bool bCounting = false;
	SimSpeed::FTally Tally;

	void* Allocate(std::size_t Size)
	{
		Tally.Allocations += bCounting ? 1 : 0;
		return std::malloc(Size > 0 ? Size : 1);
	}
}

namespace SimSpeed
{
	void StartCounting()
	{
		Tally = FTally();
		bCounting = true;
	}

	FTally StopCounting()
	{
		bCounting = false;
		return Tally;
	}
}

void* operator new(std::size_t Size)
{
	if (void* Memory = Allocate(Size))
	{
		return Memory;
	}
	std::abort();
}
void* operator new(std::size_t Size, const std::nothrow_t&) noexcept { return Allocate(Size); }
void operator delete(void* Memory) noexcept { std::free(Memory); }
void operator delete(void* Memory, std::size_t) noexcept { std::free(Memory); }

extern "C"
{
#ifdef SIM_SPEED_COUNTS
	extern const char library_bytes_begin[]; // library-bytes.ld
	extern const char library_bytes_end[];
#endif

	// The compiler puts a call to this at every step of the models.
	void __sanitizer_cov_trace_pc()
	{
		if (!bCounting)
		{
			return;
		}
#ifdef SIM_SPEED_COUNTS
		const char* const From = static_cast<const char*>(__builtin_return_address(0));
		if (From >= library_bytes_begin && From < library_bytes_end)
		{
			++Tally.BytesMoved; // the library moving a byte, which counts the same however it does it
			return;
		}
#endif
		++Tally.Steps;
	}

#ifdef SIM_SPEED_COUNTS
	// The linker sends the models' memcpy, memmove and memset here (-Wl,--wrap).
	void* __real_memcpy(void* To, const void* From, std::size_t Size);
	void* __real_memmove(void* To, const void* From, std::size_t Size);
	void* __real_memset(void* To, int Value, std::size_t Size);

	void* __wrap_memcpy(void* To, const void* From, std::size_t Size)
	{
		Tally.BytesMoved += bCounting ? Size : 0;
		return __real_memcpy(To, From, Size);
	}
	void* __wrap_memmove(void* To, const void* From, std::size_t Size)
	{
		Tally.BytesMoved += bCounting ? Size : 0;
		return __real_memmove(To, From, Size);
	}
	void* __wrap_memset(void* To, int Value, std::size_t Size)
	{
		Tally.BytesMoved += bCounting ? Size : 0;
		return __real_memset(To, Value, Size);
	}
#endif
}
