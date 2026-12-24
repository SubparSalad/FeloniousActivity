// The closet's pots and lamps: how many there are, where they stand and hang, and the light each
// pot gets. The design is docs/proposals/lamps-and-gear.md, the light rule is Growing/GrowLights.h
// and the places are DT_GrowSpots. With one pot and one lamp everything here is as it always was.

#include "Game.h"

#include "Growing/GrowLights.h"

#include <algorithm>

namespace Proto
{
	namespace
	{
		// What is owned beyond the starter kit's one, by DT_Equipment row (FRun::Gear).
		constexpr const char* ExtraPotRow = "Pot_11L";
		constexpr const char* ExtraLampRow = LampRow;

		int Owned(const std::map<std::string, std::int32_t>& Gear, const char* Row)
		{
			const auto Found = Gear.find(Row);
			return Found == Gear.end() ? 0 : std::max(0, Found->second);
		}
	}

	int FGame::LampCountOf(const FRun& Run) const
	{
		return W.LampPairSideCm.size() == 2 && Owned(Run.Gear, ExtraLampRow) > 0 ? 2 : 1;
	}

	float FGame::LampSide(int Lamp) const
	{
		return LampCount() == 2 ? W.LampPairSideCm[static_cast<std::size_t>(Lamp)] : 0.f;
	}

	float FGame::PotSide(std::size_t Pot) const
	{
		return Pot < W.PotSideCm.size() ? W.PotSideCm[Pot] : 0.f;
	}

	float FGame::PlantHeight(std::size_t Pot) const
	{
		const FRunPot& InPot = R.Pots[Pot];
		return InPot.bPlanted ? PlantSim::HeightCm(InPot.Plant, StrainOf(InPot), *W.PlantRules) : 0.f;
	}

	float FGame::PlantHeight() const
	{
		float Tallest = 0.f;
		for (std::size_t Pot = 0; Pot < R.Pots.size(); ++Pot)
		{
			Tallest = std::max(Tallest, PlantHeight(Pot));
		}
		return Tallest;
	}

	PlantSim::FLight FGame::LightOn(std::size_t Pot, bool bLampsOn) const
	{
		std::vector<PlantSim::FHungLamp> Lamps;
		for (int Lamp = 0; Lamp < LampCount(); ++Lamp)
		{
			Lamps.push_back({ W.Lamp, LampSide(Lamp), LampHeight(Lamp), W.LampSpreadPercent });
		}
		return PlantSim::LightAtPlace(Lamps, bLampsOn, PotSide(Pot), PlantHeight(Pot));
	}

	std::size_t FGame::PotsOwned(const FRun& Run) const
	{
		return std::clamp<std::size_t>(1 + static_cast<std::size_t>(Owned(Run.Gear, ExtraPotRow)), 1, W.PotSideCm.size());
	}

	void FGame::FitCloset(FRun& Run) const
	{
		const std::size_t Pots = PotsOwned(Run);
		while (Run.Pots.size() < Pots)
		{
			const std::string Key = "Pot" + std::to_string(Run.Pots.size() + 1);
			Run.Pots.emplace_back(Key.c_str());
		}
		// A pot with something in it stays, whatever is owned: nothing is thrown away.
		while (Run.Pots.size() > Pots && !Run.Pots.back().bPlanted && !Run.Pots.back().bSoil)
		{
			Run.Pots.pop_back();
		}
		Run.PourPot = std::min(Run.PourPot, static_cast<int>(Run.Pots.size()) - 1);
		Run.TrimPot = std::min(Run.TrimPot, static_cast<int>(Run.Pots.size()) - 1);
		Run.HeldLamp = std::min(Run.HeldLamp, LampCountOf(Run) - 1);
		if (LampCountOf(Run) == 2 && !(Run.Lamp2Cm > 0.f))
		{
			Run.Lamp2Cm = Run.LampCm; // it is hung level with the first
		}
	}

	void FGame::Own(const std::vector<std::string>& Words)
	{
		// Gear is bought in the shop, which the page doesn't have yet (step 9). Until then only the
		// Sandbox, where nothing counts, can hand it out.
		if (R.Stickers.bCounts)
		{
			Refuse("NotSandbox");
			return;
		}
		const std::string Row = Words.size() > 1 ? Words[1] : "";
		const std::size_t Places = Row == ExtraPotRow ? W.PotSideCm.size() : Row == ExtraLampRow ? std::max<std::size_t>(1, W.LampPairSideCm.size()) : 0;
		if (Places == 0 || Words.size() < 3 || Words[2].size() != 1 || Words[2][0] < '0' || static_cast<std::size_t>(Words[2][0] - '0') >= Places)
		{
			Refuse("BadNumber");
			return;
		}
		if (Row == ExtraPotRow)
		{
			for (std::size_t Index = static_cast<std::size_t>(Words[2][0] - '0') + 1; Index < R.Pots.size(); ++Index)
			{
				if (R.Pots[Index].bPlanted || R.Pots[Index].bSoil)
				{
					Refuse("PotInUse"); // a pot with something in it isn't taken away
					return;
				}
			}
		}
		StopPouring();
		LetGoOfLamp();
		R.Gear[Row] = Words[2][0] - '0';
		FitCloset(R);
		Saved();
	}

	int FGame::Numbered(const std::vector<std::string>& Words, const char* Prefix, std::size_t Count)
	{
		const std::string Start = Prefix;
		for (std::size_t Index = 1; Index < Words.size(); ++Index)
		{
			const std::string& Word = Words[Index];
			if (Word.size() == Start.size() + 1 && Word.compare(0, Start.size(), Start) == 0)
			{
				const int Number = Word.back() - '0';
				return Number >= 1 && static_cast<std::size_t>(Number) <= Count ? Number - 1 : -1;
			}
		}
		return 0;
	}
}
