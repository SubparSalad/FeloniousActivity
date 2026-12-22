// The stash model, in plain C++. See StashModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Storage/StashModel.h"

#include <algorithm>
#include <cmath>

namespace StashSim
{
	namespace
	{
		inline constexpr double CentsPer1000USD = 100000.0;

		// A thousandth of a milliliter: rounding never turns away the last bag that fits.
		inline constexpr double RoundingLiters = 1e-6;

		// The value if it's a real number above 0, otherwise 0, so a broken table never
		// makes room or hides anything.
		float Sane(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? Value : 0.f;
		}

		float SaneUpTo(float Value, float Most)
		{
			return std::min(Sane(Value), Most);
		}

		double GramsToLiters(float Grams, const FRules& Rules)
		{
			return static_cast<double>(Grams) / 100.0 * static_cast<double>(Sane(Rules.LitersPer100Grams));
		}

		double CashToLiters(FCents Cents, const FRules& Rules)
		{
			return static_cast<double>(Cents) / CentsPer1000USD * static_cast<double>(Sane(Rules.LitersPer1000USD));
		}

		// Whether there is a stash to put things in, take them out of or search.
		EResult HasStash(const FStash& Stash, const FData& Data)
		{
			return !Data.bEnabled ? EResult::Off : (Stash.bBuilt ? EResult::Done : EResult::NotBuilt);
		}

		double Used(const FStash& Stash, const FRules& Rules)
		{
			double Liters = CashToLiters(Stash.Cash, Rules);
			for (const FStoredBag& Stored : Stash.Bags)
			{
				Liters += GramsToLiters(Stored.Bag.TrueGrams, Rules);
			}
			return Liters;
		}

		// Something that takes no room comes from a broken table, so it doesn't fit either.
		bool Fits(const FStash& Stash, const FData& Data, double Liters)
		{
			return Liters > 0.0 && Used(Stash, Data.Rules) + Liters <= static_cast<double>(SpotOf(Stash, Data).SizeLiters) + RoundingLiters;
		}
	}

	EResult Build(FStash& Stash, const FData& Data, const CraftSim::FCraftResult& Work, FMinute Minute)
	{
		if (!Data.bEnabled)
		{
			return EResult::Off;
		}
		if (Stash.bBuilt)
		{
			return EResult::AlreadyBuilt;
		}
		if (!(Work.OutputAmount > 0.f))
		{
			return EResult::BuildFailed;
		}
		Stash.bBuilt = true;
		Stash.Finish = Work.Finish;
		Stash.BuiltAtMinute = Minute;
		return EResult::Done;
	}

	EResult PutBag(FStash& Stash, const FData& Data, const CraftSim::FBag& Bag, int& OutId)
	{
		OutId = 0;
		if (const EResult Ready = HasStash(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		if (!(Bag.TrueGrams > 0.f))
		{
			return EResult::Nothing;
		}
		if (!Fits(Stash, Data, GramsToLiters(Bag.TrueGrams, Data.Rules)))
		{
			return EResult::Full;
		}
		OutId = Stash.NextBagId++;
		Stash.Bags.push_back({ OutId, Bag });
		return EResult::Done;
	}

	EResult TakeBag(FStash& Stash, const FData& Data, int Id, CraftSim::FBag& OutBag)
	{
		if (const EResult Ready = HasStash(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		const auto Found = std::find_if(Stash.Bags.begin(), Stash.Bags.end(), [Id](const FStoredBag& Stored) { return Stored.Id == Id; });
		if (Found == Stash.Bags.end())
		{
			return EResult::NoSuchBag;
		}
		OutBag = Found->Bag;
		Stash.Bags.erase(Found);
		return EResult::Done;
	}

	EResult PutCash(FStash& Stash, const FData& Data, FCents& Jar, FCents Amount)
	{
		if (const EResult Ready = HasStash(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		if (Amount <= 0)
		{
			return EResult::Nothing;
		}
		if (Amount > Jar)
		{
			return EResult::NotEnough;
		}
		if (!Fits(Stash, Data, CashToLiters(Amount, Data.Rules)))
		{
			return EResult::Full;
		}
		Jar -= Amount;
		Stash.Cash += Amount;
		return EResult::Done;
	}

	EResult TakeCash(FStash& Stash, const FData& Data, FCents& Jar, FCents Amount)
	{
		if (const EResult Ready = HasStash(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		if (Amount <= 0)
		{
			return EResult::Nothing;
		}
		if (Amount > Stash.Cash)
		{
			return EResult::NotEnough;
		}
		Stash.Cash -= Amount;
		Jar += Amount;
		return EResult::Done;
	}

	float UsedLiters(const FStash& Stash, const FData& Data)
	{
		return HasStash(Stash, Data) == EResult::Done ? static_cast<float>(Used(Stash, Data.Rules)) : 0.f;
	}

	FSpot SpotOf(const FStash& Stash, const FData& Data)
	{
		FSpot Spot;
		if (HasStash(Stash, Data) == EResult::Done)
		{
			Spot.SizeLiters = Sane(Data.Spot.SizeLiters);
			Spot.SmellReductionPercent = SaneUpTo(Data.Spot.SmellReductionPercent, 100.f);
			Spot.Concealment = SaneUpTo(Data.Spot.BestConcealment, 100.f) * SaneUpTo(Stash.Finish, 1.f);
		}
		return Spot;
	}

	FFound Search(FStash& Stash, const FData& Data, CraftSim::FRandom& Random)
	{
		FFound Found;
		if (HasStash(Stash, Data) != EResult::Done)
		{
			return Found;
		}
		Found.bFound = CraftSim::NextUnit(Random) * 100.f >= SpotOf(Stash, Data).Concealment;
		if (Found.bFound)
		{
			Found.Bags.swap(Stash.Bags);
			for (const FStoredBag& Stored : Found.Bags)
			{
				Found.ProductGrams += Stored.Bag.TrueGrams;
			}
			Found.Cash = Stash.Cash;
			Stash.Cash = 0;
		}
		return Found;
	}
}
