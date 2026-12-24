// Val, who buys the extra, in plain C++. See BulkBuyers.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/BulkBuyers.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace BulkBuyerSim
{
	namespace
	{
		using namespace EconomySim;

		// Units and safety limits, not balance numbers.
		constexpr std::uint64_t StreamSalt = 0x3C79AC492BA7B653ull; // hers alone: no other system starts from the run's seed with it
		constexpr double SlopGrams = 0.001;                        // float rounding when a jar is poured out in pieces
		constexpr float MostGramsEver = 1000.f;                    // keeps the sum inside 64 bits
		constexpr FCents MostCentsAGram = 100000;                  // the same
		constexpr std::int64_t Millionths = 1000000;

		// SplitMix64, as the economy uses: the whole state is one number, so a save can hold it.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		// A whole number from 0 to Most, both ends included.
		FMinute UpTo(std::uint64_t& State, FMinute Most)
		{
			return static_cast<FMinute>(NextRandom(State) % static_cast<std::uint64_t>(std::max<FMinute>(Most, 0) + 1));
		}

		// An hour or a day from a table, as a whole number. 0 when it's broken.
		int Whole(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? static_cast<int>(std::min(Value, 100000.f)) : 0;
		}

		FMinute HourOn(int Day, float Hour)
		{
			return StartOfDay(Day) + std::min(Whole(Hour), 23) * MinutesPerHour;
		}

		// Her next day from FromDay on: rolls the minute of her text and of her knock.
		void Plan(FBuyer& Buyer, const FData& Data, const EconomySim::FRules& GameRules, int FromDay)
		{
			int Day = std::max({ FromDay, Whole(Data.Rules.FirstDay), 1 });
			for (int Tries = 0; Tries < 6 && WeekdayOf(GameRules, Day) != Data.Weekday; ++Tries)
			{
				++Day;
			}
			const FMinute TextSpan = HourOn(Day, Data.Rules.TextLastHour) - HourOn(Day, Data.Rules.TextFirstHour);
			const FMinute VisitSpan = HourOn(Day, Data.Rules.VisitLastHour) - HourOn(Day, Data.Rules.VisitFirstHour);
			Buyer.Phase = EPhase::Idle;
			Buyer.TextMinute = HourOn(Day, Data.Rules.TextFirstHour) + UpTo(Buyer.RandomState, TextSpan);
			Buyer.VisitMinute = HourOn(Day, Data.Rules.VisitFirstHour) + KnockStepMinutes * UpTo(Buyer.RandomState, VisitSpan / KnockStepMinutes);
			Buyer.LeaveMinute = 0;
		}

		// Today, if it's her day and her texting hours haven't begun; otherwise the next one.
		void PlanFromNow(FBuyer& Buyer, const FData& Data, const EconomySim::FRules& GameRules, FMinute Now)
		{
			const int Today = DayOf(Now);
			Plan(Buyer, Data, GameRules, Now <= HourOn(Today, Data.Rules.TextFirstHour) ? Today : Today + 1);
		}

		// This week is over, however it went: never the same day twice.
		void NextWeek(FBuyer& Buyer, const FData& Data, const EconomySim::FRules& GameRules, FMinute Now)
		{
			Plan(Buyer, Data, GameRules, std::max(DayOf(Now), DayOf(Buyer.TextMinute)) + 1);
		}

		// Whether her minutes make no sense together, as only a damaged save or a clock set back can
		// leave them. Left alone, she might never come again.
		bool IsLost(const FBuyer& Buyer, const FData& Data, FMinute Now)
		{
			if (Buyer.TextMinute <= 0)
			{
				return true; // not planned yet
			}
			const FMinute FirstDay = StartOfDay(std::max(Whole(Data.Rules.FirstDay), 1));
			return Buyer.TextMinute - std::max(Now, FirstDay) > (DaysPerWeek + 1) * MinutesPerDay
				|| DayOf(Buyer.VisitMinute) != DayOf(Buyer.TextMinute)
				|| (Buyer.Phase == EPhase::AtDoor && Buyer.LeaveMinute - Buyer.VisitMinute > MinutesPerDay);
		}

		// Whether a regular is due at your door within half an hour of this minute.
		bool Clashes(const FEconomy& Economy, FMinute Minute)
		{
			return std::any_of(Economy.Orders.begin(), Economy.Orders.end(), [Minute](const FOrder& Order)
			{
				const bool bComing = Order.Status == EOrderStatus::Accepted || Order.Status == EOrderStatus::AtDoor
					|| Order.Status == EOrderStatus::Haggling || Order.Status == EOrderStatus::Offered || Order.Status == EOrderStatus::PushedByText;
				return bComing && !Order.bBringIt && std::abs(Order.VisitMinute - Minute) <= RegularGapMinutes;
			});
		}

		// A regular at your door right now. Somebody you brought an order to is at their own.
		bool RegularAtDoor(const FEconomy& Economy)
		{
			return std::any_of(Economy.Orders.begin(), Economy.Orders.end(), [](const FOrder& Order)
			{
				return !Order.bBringIt && (Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling);
			});
		}

		// The minute of that day nobody knocks after: NightStartHour, for her as for the regulars.
		FMinute NightOn(const EconomySim::FRules& GameRules, int Day)
		{
			return StartOfDay(Day) + std::clamp(GameRules.NightStartHour > 0 ? GameRules.NightStartHour : 24, 0, 24) * MinutesPerHour;
		}

		// Another quarter hour for her knock, not before Earliest and clear of the regulars: later in
		// her hours if there is one, else earlier in them, else after them, before the night. No dice.
		// False when the evening is full.
		bool MoveKnock(FBuyer& Buyer, const FEconomy& Economy, const FData& Data, const EconomySim::FRules& GameRules, FMinute Earliest)
		{
			const int Day = DayOf(Buyer.VisitMinute);
			const FMinute First = HourOn(Day, Data.Rules.VisitFirstHour);
			const FMinute Last = HourOn(Day, Data.Rules.VisitLastHour);
			const FMinute Night = NightOn(GameRules, Day);
			const FMinute From = (std::max(First, Earliest) + KnockStepMinutes - 1) / KnockStepMinutes * KnockStepMinutes;
			const auto Take = [&Buyer, &Economy](FMinute Start, FMinute End)
			{
				for (FMinute Slot = Start; Slot < End; Slot += KnockStepMinutes)
				{
					if (!Clashes(Economy, Slot))
					{
						Buyer.VisitMinute = Slot;
						return true;
					}
				}
				return false;
			};
			return Take(std::max(From, Buyer.VisitMinute), Last + 1) || Take(From, std::min(Buyer.VisitMinute, Last + 1))
				|| Take(std::max(From, Last + KnockStepMinutes), Night);
		}

		void Say(FEvents& OutEvents, EEventType Type, FMinute Minute, FCents Amount = 0, float Grams = 0.f)
		{
			OutEvents.push_back({ Type, Minute, Amount, Grams });
		}

		// Whether the tin can be poured into or closed right now.
		EResult AtTheTin(const FBuyer& Buyer, const FEconomy& Economy, const FData& Data)
		{
			if (!Data.bEnabled)
			{
				return EResult::Off;
			}
			if (Economy.bEvicted || Buyer.Phase != EPhase::AtDoor || Economy.Minute >= Buyer.LeaveMinute)
			{
				return EResult::NotAtDoor;
			}
			return RegularAtDoor(Economy) ? EResult::RegularFirst : EResult::Done;
		}

		bool IsJar(const std::vector<FJar>& Jars, int Jar)
		{
			return Jar >= 0 && static_cast<std::size_t>(Jar) < Jars.size() && Jars[static_cast<std::size_t>(Jar)].Batch != nullptr
				&& Jars[static_cast<std::size_t>(Jar)].PlantRules != nullptr;
		}

		// Whether this many grams of this jar may go in the tin.
		EResult CheckJar(const FData& Data, const FJar& Jar, double Grams)
		{
			// The weight first: an empty jar has no grade to speak of.
			if (!(static_cast<double>(PlantSim::WeightGrams(*Jar.Batch)) + SlopGrams >= Grams))
			{
				return EResult::NotEnough;
			}
			const PlantSim::FQuality Quality = PlantSim::GradeBatch(*Jar.Batch, *Jar.PlantRules);
			if (!Quality.bReadyToSell)
			{
				return EResult::NotDry;
			}
			return Quality.Safety >= Data.Rules.RefuseBelowSafety ? EResult::Done : EResult::Unsafe;
		}

		// Whether the jar this was poured from is still where it was in the list.
		bool IsSameJar(const std::vector<FJar>& Jars, const FPour& Entry)
		{
			return IsJar(Jars, Entry.Jar) && Jars[static_cast<std::size_t>(Entry.Jar)].Batch == Entry.Batch;
		}

		// The grams in the tin that come out of this batch, even if it is listed as two jars.
		double GramsFrom(const FTin& Tin, const std::vector<FJar>& Jars, const PlantSim::FBatch* Batch)
		{
			double Grams = 0.0;
			for (const FPour& Entry : Tin.Pours)
			{
				if (IsJar(Jars, Entry.Jar) && Jars[static_cast<std::size_t>(Entry.Jar)].Batch == Batch)
				{
					Grams += Entry.Grams;
				}
			}
			return Grams;
		}

		double MostTheTinTakes(const FData& Data)
		{
			const float Most = Data.Rules.MostGramsPerVisit;
			return std::isfinite(Most) && Most > 0.f ? static_cast<double>(std::min(Most, MostGramsEver)) : 0.0;
		}

		// Whole milligrams, rounded down, so splitting a pour never rounds anything up.
		std::int64_t Milligrams(double Grams)
		{
			return Grams > 0.0 ? static_cast<std::int64_t>(std::floor(std::min(Grams, static_cast<double>(MostGramsEver)) * 1000.0 + 0.001)) : 0;
		}

		// What one jar's bud is worth to her, in millionths of her full price: never more than the whole.
		std::int64_t ShareOf(const FSetup& Setup, const FJar& Jar)
		{
			const PlantSim::FQuality Quality = PlantSim::GradeBatch(*Jar.Batch, *Jar.PlantRules);
			FBag Bag;
			Bag.Grade = Quality.Grade;
			Bag.Safety = Quality.Safety;
			Bag.Score = Quality.Overall;
			const float Scale = QualityPriceScale(Setup, Bag);
			return Scale > 0.f ? std::llround(static_cast<double>(std::min(Scale, 1.f)) * static_cast<double>(Millionths)) : 0;
		}
	}

	FBuyer NewBuyer(const FData& Data, const EconomySim::FRules& GameRules, std::uint64_t Seed, FMinute Now)
	{
		FBuyer Buyer;
		if (Data.bEnabled)
		{
			Buyer.RandomState = Seed ^ StreamSalt;
			PlanFromNow(Buyer, Data, GameRules, Now);
		}
		return Buyer;
	}

	void AdvanceTo(FBuyer& Buyer, const FEconomy& Economy, const FSetup& Setup, const FData& Data, float SpareGrams, FEvents& OutEvents)
	{
		if (!Data.bEnabled)
		{
			return;
		}
		if (Economy.bEvicted)
		{
			Buyer.Phase = EPhase::Idle; // the room is gone: no text, no knock
			return;
		}
		const FMinute Now = Economy.Minute;
		// Not planned yet, or her day went by without the game seeing it: she comes once, next time.
		if (IsLost(Buyer, Data, Now) || (Buyer.Phase == EPhase::Idle && DayOf(Now) > DayOf(Buyer.TextMinute)))
		{
			PlanFromNow(Buyer, Data, Setup.Rules, Now);
		}
		if (Buyer.Phase == EPhase::Idle && Now >= Buyer.TextMinute)
		{
			if (Now < HourOn(DayOf(Buyer.TextMinute), Data.Rules.VisitLastHour) && SpareGrams >= Data.Rules.MinSpareGrams)
			{
				Buyer.Phase = EPhase::Texted;
				Say(OutEvents, EEventType::Texted, Buyer.TextMinute);
			}
			else
			{
				NextWeek(Buyer, Data, Setup.Rules, Now); // nothing to spare, so no text you can't use
			}
		}
		if (Buyer.Phase == EPhase::Texted && Now >= HourOn(DayOf(Buyer.TextMinute), Data.Rules.VisitLastHour))
		{
			NextWeek(Buyer, Data, Setup.Rules, Now); // never answered
		}
		if (Buyer.Phase == EPhase::ToldYes)
		{
			// A regular you've said yes to since then has the door.
			if (Clashes(Economy, Buyer.VisitMinute) && !MoveKnock(Buyer, Economy, Data, Setup.Rules, Now))
			{
				Say(OutEvents, EEventType::Left, Now); // she can't get near your door tonight
				NextWeek(Buyer, Data, Setup.Rules, Now);
			}
			else if (Now >= Buyer.VisitMinute)
			{
				Buyer.Phase = EPhase::AtDoor;
				Buyer.LeaveMinute = Buyer.VisitMinute + std::max(1, Setup.Rules.DoorWaitMinutes); // as long as a regular
				Say(OutEvents, EEventType::Knocked, Buyer.VisitMinute);
			}
		}
		if (Buyer.Phase == EPhase::AtDoor && Now >= Buyer.LeaveMinute)
		{
			Say(OutEvents, EEventType::Left, Buyer.LeaveMinute);
			NextWeek(Buyer, Data, Setup.Rules, Now);
		}
	}

	bool Answer(FBuyer& Buyer, const FEconomy& Economy, const FSetup& Setup, const FData& Data, bool bYes)
	{
		const FMinute Now = Economy.Minute;
		if (!Data.bEnabled || Economy.bEvicted || Buyer.Phase != EPhase::Texted
			|| Now >= HourOn(DayOf(Buyer.TextMinute), Data.Rules.VisitLastHour))
		{
			return false;
		}
		if (!bYes)
		{
			NextWeek(Buyer, Data, Setup.Rules, Now);
			return true;
		}
		// A late yes, after the minute she had in mind, gets the next free quarter hour, if there is one.
		if ((Buyer.VisitMinute < Now || Clashes(Economy, Buyer.VisitMinute)) && !MoveKnock(Buyer, Economy, Data, Setup.Rules, Now))
		{
			return false;
		}
		Buyer.Phase = EPhase::ToldYes;
		return true;
	}

	EResult Pour(FTin& Tin, const FBuyer& Buyer, const FEconomy& Economy, const FData& Data, const std::vector<FJar>& Jars, int Jar, float Grams)
	{
		const EResult Here = AtTheTin(Buyer, Economy, Data);
		if (Here != EResult::Done)
		{
			return Here;
		}
		if (!IsJar(Jars, Jar))
		{
			return EResult::NoSuchJar;
		}
		if (!std::isfinite(Grams) || !(Grams > 0.f) || Milligrams(static_cast<double>(Grams)) <= 0)
		{
			return EResult::NoAmount;
		}
		const bool bSameVisit = Tin.VisitMinute == Buyer.VisitMinute;
		const FJar& From = Jars[static_cast<std::size_t>(Jar)];
		const double Already = bSameVisit ? GramsFrom(Tin, Jars, From.Batch) : 0.0;
		const EResult Jarful = CheckJar(Data, From, Already + static_cast<double>(Grams));
		if (Jarful != EResult::Done)
		{
			return Jarful;
		}
		if ((bSameVisit ? GramsIn(Tin) : 0.0) + static_cast<double>(Grams) > MostTheTinTakes(Data) + SlopGrams)
		{
			return EResult::TinFull;
		}
		if (!bSameVisit)
		{
			Tin.Pours.clear();
			Tin.VisitMinute = Buyer.VisitMinute;
		}
		for (FPour& Entry : Tin.Pours)
		{
			if (Entry.Jar == Jar)
			{
				Entry.Grams += static_cast<double>(Grams);
				return EResult::Done;
			}
		}
		Tin.Pours.push_back({ Jar, static_cast<double>(Grams), From.Batch });
		return EResult::Done;
	}

	void TipBack(FTin& Tin)
	{
		Tin.Pours.clear();
	}

	double GramsIn(const FTin& Tin)
	{
		double Grams = 0.0;
		for (const FPour& Entry : Tin.Pours)
		{
			Grams += Entry.Grams;
		}
		return Grams;
	}

	FCents ValueOf(const FTin& Tin, const FSetup& Setup, const FData& Data, const std::vector<FJar>& Jars)
	{
		// Whole numbers all the way: cents a gram x milligrams x millionths. The one division, at the
		// end, rounds the whole tin down to whole dollars.
		const std::int64_t PerGram = std::clamp<FCents>(Data.PaysPerGram, 0, MostCentsAGram);
		std::int64_t Sum = 0;
		std::int64_t Room = Milligrams(MostTheTinTakes(Data)); // never paid for more than the tin takes
		for (const FPour& Entry : Tin.Pours)
		{
			if (!IsSameJar(Jars, Entry))
			{
				continue;
			}
			const FJar& Jar = Jars[static_cast<std::size_t>(Entry.Jar)];
			const double InJar = static_cast<double>(PlantSim::WeightGrams(*Jar.Batch));
			if (CheckJar(Data, Jar, Entry.Grams) != EResult::Done)
			{
				continue;
			}
			const std::int64_t Weight = std::min(Milligrams(std::min(Entry.Grams, InJar)), Room);
			Room -= Weight;
			Sum += PerGram * Weight * ShareOf(Setup, Jar);
		}
		const std::int64_t PerDollar = CentsPerDollar * 1000 * Millionths;
		return Sum / PerDollar * CentsPerDollar;
	}

	EResult Close(FTin& Tin, FBuyer& Buyer, FEconomy& Economy, const FSetup& Setup, const FData& Data, const std::vector<FJar>& Jars,
		FEvents& OutEvents)
	{
		const EResult Here = AtTheTin(Buyer, Economy, Data);
		if (Here != EResult::Done)
		{
			return Here;
		}
		if (Tin.VisitMinute != Buyer.VisitMinute || Tin.Pours.empty())
		{
			// Nothing for her: she says so and goes.
			Tin.Pours.clear();
			Say(OutEvents, EEventType::Left, Economy.Minute);
			NextWeek(Buyer, Data, Setup.Rules, Economy.Minute);
			return EResult::Done;
		}
		// Everything is checked again before anything moves: a jar may have changed since the pour.
		for (const FPour& Entry : Tin.Pours)
		{
			if (!IsSameJar(Jars, Entry))
			{
				return EResult::NoSuchJar;
			}
			const FJar& Jar = Jars[static_cast<std::size_t>(Entry.Jar)];
			const EResult Jarful = CheckJar(Data, Jar, GramsFrom(Tin, Jars, Jar.Batch));
			if (Jarful != EResult::Done)
			{
				return Jarful;
			}
		}
		const double Grams = GramsIn(Tin);
		if (Grams > MostTheTinTakes(Data) + SlopGrams)
		{
			return EResult::TinFull;
		}
		const FCents Paid = ValueOf(Tin, Setup, Data, Jars);
		if (Paid <= 0)
		{
			return EResult::TooLittle;
		}

		for (const FPour& Entry : Tin.Pours)
		{
			PlantSim::TakeGrams(*Jars[static_cast<std::size_t>(Entry.Jar)].Batch, static_cast<float>(Entry.Grams));
		}
		Economy.Cash += Paid;
		Economy.Today.MoneyIn += Paid;
		Buyer.LastGrams = static_cast<float>(Grams);
		Buyer.LastDay = DayOf(Economy.Minute);
		Tin.Pours.clear();
		Say(OutEvents, EEventType::Paid, Economy.Minute, Paid, Buyer.LastGrams);
		NextWeek(Buyer, Data, Setup.Rules, Economy.Minute);
		return EResult::Done;
	}
}
