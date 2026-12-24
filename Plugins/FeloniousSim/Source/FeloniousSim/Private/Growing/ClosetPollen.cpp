#include "Growing/ClosetPollen.h"

#include <algorithm>
#include <cmath>

namespace PlantSim
{
	namespace
	{
		bool IsPlanted(const FPotInAir& Pot)
		{
			return Pot.Plant != nullptr && Pot.Genes != nullptr;
		}

		// How long a plant has been in flower, counted in half hours of its own growth.
		// The plant keeps the share of its flowering that is done, so that is multiplied
		// by its own flowering days. Rounded, because two plants that have flowered just
		// as long can still differ by a hair when their flowering days differ.
		long long HalfHoursInFlower(const FPotInAir& Pot, const FGeneticsRules& Rules)
		{
			const float Days = Pot.Plant->FlowerProgress * Express(*Pot.Genes, Rules).FloweringDays;
			return std::llround(Days * static_cast<float>(HoursPerDay) * 2.f);
		}

		// The pot whose pollen fills this air, or null when nobody in it sheds.
		const FPotInAir* FatherIn(int Air, const std::vector<FPotInAir>& Pots, const FGeneticsRules& Rules)
		{
			const FPotInAir* Father = nullptr;
			bool bFatherIsMale = false;
			long long Longest = 0;
			for (const FPotInAir& Pot : Pots)
			{
				if (Pot.Air != Air || !IsPlanted(Pot) || !ShedsPollen(*Pot.Genes, *Pot.Plant, Rules))
				{
					continue;
				}
				const bool bMale = IsMale(*Pot.Genes);
				const long long Time = HalfHoursInFlower(Pot, Rules);
				const bool bGoesFirst = Father == nullptr
					|| (bMale != bFatherIsMale ? bMale : (Time != Longest ? Time > Longest : Pot.Pot < Father->Pot));
				if (bGoesFirst)
				{
					Father = &Pot;
					bFatherIsMale = bMale;
					Longest = Time;
				}
			}
			return Father;
		}
	}

	std::vector<FPollinated> SpreadPollen(const std::vector<FPotInAir>& Pots, const FGeneticsRules& Rules)
	{
		std::vector<FPollinated> Seeded;
		if (!Rules.bStrainGenetics)
		{
			return Seeded;
		}
		// Seeds change nothing about who sheds or for how long, so a plant seeded a moment
		// ago can't change who fathers the next one, whatever order the pots come in.
		for (const FPotInAir& Mother : Pots)
		{
			if (!IsPlanted(Mother))
			{
				continue;
			}
			const FPotInAir* Father = FatherIn(Mother.Air, Pots, Rules);
			// Pollinate says no to a male, a plant not in flower and one that has seeds already.
			if (Father != nullptr && Pollinate(*Mother.Genes, *Mother.Plant, *Father->Genes, *Father->Plant, Rules))
			{
				Seeded.push_back({ Mother.Pot, Father->Pot });
			}
		}
		std::sort(Seeded.begin(), Seeded.end(), [](const FPollinated& A, const FPollinated& B) { return A.Pot < B.Pot; });
		return Seeded;
	}
}
