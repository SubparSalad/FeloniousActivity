// The stash model, in plain C++. See StashModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Storage/StashModel.h"

#include <algorithm>
#include <cmath>

namespace StashSim
{
	namespace
	{
		inline constexpr double MinutesPerDay = 24.0 * 60.0;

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
			return static_cast<double>(Cents) / CashSim::CentsPer1000USD * static_cast<double>(Sane(Rules.LitersPer1000USD));
		}

		// Whether there is a stash to put things in, take them out of or search.
		EResult HasStash(const FStash& Stash, const FData& Data)
		{
			return !Data.bEnabled ? EResult::Off : (Stash.bBuilt ? EResult::Done : EResult::NotBuilt);
		}

		// The same for bricks, which come with a later version than the stash.
		EResult HasBricks(const FStash& Stash, const FData& Data)
		{
			return !Data.Bricks.bEnabled ? EResult::Off : HasStash(Stash, Data);
		}

		double BrickToLiters(const CashSim::FBrick& Brick, const FData& Data)
		{
			return CashSim::BrickLiters(Brick, Data.Bricks, Data.Rules.LitersPer1000USD);
		}

		double Used(const FStash& Stash, const FData& Data)
		{
			double Liters = CashToLiters(CashSim::LooseCash(Stash.Cash, Stash.Bricks), Data.Rules);
			for (const CashSim::FBrick& Brick : Stash.Bricks)
			{
				Liters += BrickToLiters(Brick, Data);
			}
			for (const FStoredBag& Stored : Stash.Bags)
			{
				Liters += GramsToLiters(Stored.Bag.TrueGrams, Data.Rules);
			}
			return Liters;
		}

		// The top brick of one pile goes on top of another, and the cash in it goes along.
		void MoveBrick(CashSim::FBricks& From, FCents& FromPile, CashSim::FBricks& To, FCents& ToPile)
		{
			const CashSim::FBrick Brick = From.back();
			From.pop_back();
			FromPile -= Brick.Cash;
			ToPile += Brick.Cash;
			To.push_back(Brick);
		}

		// Something that takes no room comes from a broken table, so it doesn't fit either.
		bool Fits(const FStash& Stash, const FData& Data, double Liters)
		{
			return Liters > 0.0 && Used(Stash, Data) + Liters <= static_cast<double>(Sane(Data.Spot.SizeLiters)) + RoundingLiters;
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

	float FreshLook(const FStash& Stash, const FData& Data, FMinute Minute)
	{
		const double FreshMinutes = static_cast<double>(Sane(Data.Rules.FreshDays)) * MinutesPerDay;
		if (HasStash(Stash, Data) != EResult::Done || !(FreshMinutes > 0.0))
		{
			return 0.f;
		}
		const double Since = static_cast<double>(Minute) - static_cast<double>(Stash.BuiltAtMinute);
		const double Left = std::clamp(1.0 - Since / FreshMinutes, 0.0, 1.0);
		return static_cast<float>(Left) * (1.f - SaneUpTo(Stash.Aged, 1.f));
	}

	EResult Age(FStash& Stash, const FData& Data, const CraftSim::FCraftResult& Work, FMinute Minute)
	{
		if (const EResult Ready = HasStash(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		if (!(Work.OutputAmount > 0.f))
		{
			return EResult::BuildFailed;
		}
		if (!(FreshLook(Stash, Data, Minute) > 0.f))
		{
			return EResult::LooksOld;
		}
		Stash.Aged = std::max(SaneUpTo(Stash.Aged, 1.f), SaneUpTo(Work.Finish, 1.f));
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
		if (Amount > CashSim::LooseCash(Stash.Cash, Stash.Bricks))
		{
			return EResult::NotEnough;
		}
		Stash.Cash -= Amount;
		Jar += Amount;
		return EResult::Done;
	}

	EResult PutBrick(FStash& Stash, const FData& Data, FCents& Jar, CashSim::FBricks& JarBricks)
	{
		if (const EResult Ready = HasBricks(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		CashSim::OpenToPay(JarBricks, Jar); // a brick that has been spent isn't there to move
		if (JarBricks.empty())
		{
			return EResult::NoBrick;
		}
		if (!Fits(Stash, Data, BrickToLiters(JarBricks.back(), Data)))
		{
			return EResult::Full;
		}
		MoveBrick(JarBricks, Jar, Stash.Bricks, Stash.Cash);
		return EResult::Done;
	}

	EResult TakeBrick(FStash& Stash, const FData& Data, FCents& Jar, CashSim::FBricks& JarBricks)
	{
		if (const EResult Ready = HasBricks(Stash, Data); Ready != EResult::Done)
		{
			return Ready;
		}
		if (Stash.Bricks.empty())
		{
			return EResult::NoBrick;
		}
		CashSim::OpenToPay(JarBricks, Jar);
		MoveBrick(Stash.Bricks, Stash.Cash, JarBricks, Jar);
		return EResult::Done;
	}

	float UsedLiters(const FStash& Stash, const FData& Data)
	{
		return HasStash(Stash, Data) == EResult::Done ? static_cast<float>(Used(Stash, Data)) : 0.f;
	}

	FSpot SpotOf(const FStash& Stash, const FData& Data, FMinute Minute)
	{
		FSpot Spot;
		if (HasStash(Stash, Data) == EResult::Done)
		{
			Spot.SizeLiters = Sane(Data.Spot.SizeLiters);
			Spot.SmellReductionPercent = SaneUpTo(Data.Spot.SmellReductionPercent, 100.f);
			// New work gives away the share of its concealment that FreshConcealmentPercent doesn't leave it.
			const float GivenAway = FreshLook(Stash, Data, Minute) * (1.f - SaneUpTo(Data.Rules.FreshConcealmentPercent, 100.f) / 100.f);
			Spot.Concealment = SaneUpTo(Data.Spot.BestConcealment, 100.f) * SaneUpTo(Stash.Finish, 1.f) * (1.f - GivenAway);
		}
		return Spot;
	}

	bool Overlooked(float Concealment, CraftSim::FRandom& Random)
	{
		return CraftSim::NextUnit(Random) * 100.f < Concealment;
	}

	FFound Search(FStash& Stash, const FData& Data, FMinute Minute, CraftSim::FRandom& Random)
	{
		FFound Found;
		if (HasStash(Stash, Data) != EResult::Done)
		{
			return Found;
		}
		Found.bFound = !Overlooked(SpotOf(Stash, Data, Minute).Concealment, Random);
		if (Found.bFound)
		{
			Found.Bags.swap(Stash.Bags);
			for (const FStoredBag& Stored : Found.Bags)
			{
				Found.ProductGrams += Stored.Bag.TrueGrams;
			}
			Found.Cash = Stash.Cash;
			Stash.Cash = 0;
			Stash.Bricks.clear();
		}
		return Found;
	}
}
