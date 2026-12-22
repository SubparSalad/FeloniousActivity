// The player's Nerve, in plain C++. See NerveModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Nerve/NerveModel.h"

#include "../Saving/RowNames.h"

#include <algorithm>
#include <cmath>

namespace NerveSim
{
	namespace
	{
		// The value if it's a real number above 0, otherwise 0, so a broken table or save
		// never leaves anyone rattled for good.
		float Sane(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? Value : 0.f;
		}

		float SaneUpTo(float Value, float Most)
		{
			return std::min(Sane(Value), Most);
		}

		// In-game minutes from one moment to another, never below 0. In double precision, so
		// no pair of minutes can overflow.
		double MinutesBetween(FMinute From, FMinute To)
		{
			return std::max(0.0, static_cast<double>(To) - static_cast<double>(From));
		}

		// What is left of the last fright at this minute.
		float JoltAt(const FNerve& Nerve, const FRules& Rules, FMinute Minute)
		{
			const double Settle = static_cast<double>(Sane(Rules.SettleMinutes));
			const double Passed = MinutesBetween(Nerve.JoltMinute, Minute);
			if (Passed >= Settle)
			{
				return 0.f;
			}
			return static_cast<float>(static_cast<double>(SaneUpTo(Nerve.Jolt, MaxNerve)) * (1.0 - Passed / Settle));
		}

		// The band this much Nerve falls in, or nullptr when there is none.
		const FBandRow* BandFor(const FData& Data, float Nerve)
		{
			const FBandRow* Found = nullptr;
			for (const FBandRow& Band : Data.Bands)
			{
				if (Nerve >= Band.MinNerve)
				{
					Found = &Band;
				}
			}
			return Found;
		}
	}

	float NerveAt(const FNerve& Nerve, const FData& Data, FMinute Minute)
	{
		return Data.bEnabled ? std::min(SaneUpTo(Nerve.Lasting, MaxNerve) + JoltAt(Nerve, Data.Rules, Minute), MaxNerve) : 0.f;
	}

	float SteadinessAt(const FNerve& Nerve, const FData& Data, FMinute Minute)
	{
		const FBandRow* Band = Data.bEnabled ? BandFor(Data, NerveAt(Nerve, Data, Minute)) : nullptr;
		const float Steadiness = Band != nullptr ? SaneUpTo(Band->Steadiness, 1.f) : 1.f;
		return Steadiness > 0.f ? Steadiness : 1.f;
	}

	bool Feel(FNerve& Nerve, const FData& Data, const char* Event, FMinute Minute, float GainTimes)
	{
		if (!Data.bEnabled || Event == nullptr || *Event == '\0')
		{
			return false;
		}
		const auto Row = std::find_if(Data.Events.begin(), Data.Events.end(),
			[Event](const FEventRow& Candidate) { return SaveSim::SameRowName(Candidate.Event, Event); });
		if (Row == Data.Events.end())
		{
			return false;
		}

		const FNerve Before = Nerve;
		const float Gain = Sane(GainTimes);
		const float Rise = Sane(Sane(Row->NerveChange) * Gain);
		const float Calm = Sane(-Row->NerveChange);
		Nerve.Lasting = SaneUpTo(SaneUpTo(Nerve.Lasting, MaxNerve) + Rise - Calm, MaxNerve);
		const float Jolt = Sane(Sane(Row->Jolt) * Gain);
		if (Jolt > 0.f)
		{
			Nerve.Jolt = SaneUpTo(JoltAt(Nerve, Data.Rules, Minute) + Jolt, MaxNerve);
			Nerve.JoltMinute = Before.Jolt > 0.f ? std::max(Before.JoltMinute, Minute) : Minute;
		}
		return Nerve.Lasting != Before.Lasting || Nerve.Jolt != Before.Jolt || Nerve.JoltMinute != Before.JoltMinute;
	}

	void Sleep(FNerve& Nerve, const FData& Data, FMinute From, FMinute To)
	{
		const FBandRow* Band = Data.bEnabled ? BandFor(Data, NerveAt(Nerve, Data, From)) : nullptr;
		const double FullNight = static_cast<double>(Sane(Data.Rules.FullNightHours)) * 60.0;
		if (Band == nullptr || !(FullNight > 0.0))
		{
			return;
		}
		const double Share = std::min(1.0, MinutesBetween(From, To) / FullNight);
		Nerve.Lasting = Sane(SaneUpTo(Nerve.Lasting, MaxNerve) - static_cast<float>(static_cast<double>(Sane(Band->SleepRestore)) * Share));
	}
}
