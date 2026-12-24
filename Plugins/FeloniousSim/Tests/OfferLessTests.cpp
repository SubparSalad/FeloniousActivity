// Automated tests for offering less by text (docs/proposals/cheap-buyer-and-offers.md, Part 1):
// the answer a customer gives, the sizes there is a button for, when the answer comes, what it
// does to their want, and whether offering less can be turned into more money than selling the
// full bag. Run them with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "TestFramework.h"

#include "Economy/BiggerBags.h"
#include "Economy/OfferLess.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace OfferLessSim;
using EconomySim::FCents;
using EconomySim::FPackageSize;

namespace
{
	const std::string& DataFolder()
	{
		static const std::string Folder = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			return std::string(Root ? Root : ".") + "/Data";
		}();
		return Folder;
	}

	// Every bag size in the table, whichever version lets it in.
	std::vector<FPackageSize> AllSizes()
	{
		std::vector<std::string> Problems;
		const SimTest::FTableReader Table = SimTest::OpenTable(DataFolder(), "Economy/DT_PackageSizes.csv", Problems);
		std::vector<FPackageSize> Sizes;
		for (const std::vector<std::string>& Row : Table.Table.Rows)
		{
			FPackageSize Size;
			Size.Name = Table.Text(Row, "Name");
			Size.Grams = static_cast<float>(Table.Number(Row, "Grams"));
			EconomySim::DollarsToCents(Table.Number(Row, "StreetPriceUSD"), Size.StreetPrice);
			Size.PriceShare = static_cast<float>(Table.Number(Row, "PriceShare"));
			Sizes.push_back(Size);
		}
		EXPECT_TRUE(Problems.empty() && Sizes.size() >= 5, "the bag sizes load");
		return Sizes;
	}

	int SizeNamed(const std::vector<FPackageSize>& Sizes, const std::string& Name)
	{
		for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
		{
			if (Sizes[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "there is a size called " + Name);
		return 0;
	}

	// A customer of the first version, as the table has them.
	FPerson PersonNamed(const std::string& Name)
	{
		static const SimTest::FEconomyData Data = SimTest::LoadEconomyData(DataFolder(), "GrowersCut");
		const int Index = Data.CustomerIndex(Name);
		EXPECT_TRUE(Index >= 0, "there is a customer called " + Name);
		return Index < 0 ? FPerson() : FPerson{ Name, Data.Setup.Customers[static_cast<std::size_t>(Index)].TakesHalfChance };
	}

	// SplitMix64, so the rolls are the same on every computer.
	double NextRoll(std::uint64_t& State)
	{
		State += 0x9E3779B97F4A7C15ull;
		std::uint64_t Mixed = State;
		Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
		Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
		return static_cast<double>((Mixed ^ (Mixed >> 31)) >> 11) * (1.0 / 9007199254740992.0);
	}

	// What a yes to a smaller bag brings for each unit of want, against the full bag. 1 means
	// offering less earns the same as selling what they asked for. Waiting brings and costs nothing.
	double OfferedAgainstFull(float Asked, float Offered, FCents FullPrice)
	{
		return static_cast<double>(OfferPrice(FullPrice, Asked, Offered)) / UrgeUsed(EAnswer::Takes, Asked, Offered) / static_cast<double>(FullPrice);
	}
}

SIM_TEST("Offering less: over 10,000 rolls every row of the design's answer table comes within 2 points")
{
	struct FRow
	{
		const FPerson& Person;
		float Asked;
		float Offered;
		double Takes; // as the design prints it, in percent. The rest wait
	};
	const FRow Rows[] = {
		{ PersonNamed("Lenny"), 7.f, 3.5f, 90 },
		{ PersonNamed("Lenny"), 7.f, 1.f, 26 },
		{ PersonNamed("Kai"), 3.5f, 1.f, 43 },
		{ PersonNamed("Nadia"), 3.5f, 1.f, 20 },
	};
	constexpr int Offers = 10000;
	std::uint64_t Stream = 20261224;
	for (const FRow& Row : Rows)
	{
		int Taken = 0;
		for (int Offer = 0; Offer < Offers; ++Offer)
		{
			Taken += Answer(Row.Person, Row.Asked, Row.Offered, NextRoll(Stream)) == EAnswer::Takes ? 1 : 0;
		}
		EXPECT_NEAR(100.0 * Taken / Offers, Row.Takes, 2.0, Row.Person.Name + " offered " + SimTest::Num(Row.Offered) + " g");
	}
}

SIM_TEST("Offering less: a roll under the chance takes it, and any other waits")
{
	EXPECT_TRUE(Answer(PersonNamed("Kai"), 7.f, 3.5f, 0.0) == EAnswer::Takes, "the bottom of the roll takes it");
	EXPECT_TRUE(Answer(PersonNamed("Kai"), 7.f, 3.5f, 0.7499) == EAnswer::Takes, "just under the chance takes it");
	EXPECT_TRUE(Answer(PersonNamed("Kai"), 7.f, 3.5f, 0.75) == EAnswer::Waits, "at the chance waits");
	EXPECT_TRUE(Answer(PersonNamed("Kai"), 7.f, 3.5f, std::nextafter(1.0, 0.0)) == EAnswer::Waits, "the top of the roll waits");
	EXPECT_NEAR(TakeChance(PersonNamed("Lenny"), 7.f, 7.f), 1.0, 1e-12, "never more than certain");
}

SIM_TEST("Offering less: broken numbers give an answer that costs nobody anything")
{
	const float Nan = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const float Bad : { Nan, Infinity, -Infinity, 0.f, -1.f })
	{
		EXPECT_TRUE(TakeChance(PersonNamed("Lenny"), Bad, 1.f) == 0.0 && TakeChance(PersonNamed("Lenny"), 7.f, Bad) == 0.0, "broken grams are no chance");
		EXPECT_TRUE(Answer(PersonNamed("Lenny"), Bad, 1.f, 0.0) == EAnswer::Waits && Answer(PersonNamed("Lenny"), 7.f, Bad, 0.0) == EAnswer::Waits, "broken grams wait");
		EXPECT_TRUE(UrgeUsed(EAnswer::Takes, Bad, 1.f) == 0.0 && UrgeUsed(EAnswer::Takes, 7.f, Bad) == 0.0, "and use no want");
	}
	EXPECT_TRUE(TakeChance(PersonNamed("Lenny"), 3.5f, 7.f) == 0.0 && Answer(PersonNamed("Lenny"), 3.5f, 7.f, 0.0) == EAnswer::Waits, "more offered than asked");
	for (const double Roll : { -0.1, 1.0, 2.0, std::numeric_limits<double>::quiet_NaN() })
	{
		EXPECT_TRUE(Answer(PersonNamed("Kai"), 7.f, 3.5f, Roll) == EAnswer::Waits, "a broken roll waits");
	}
	EXPECT_TRUE(Answer({ "Broken", Nan }, 7.f, 3.5f, 0.0) == EAnswer::Waits, "a broken chance of a yes is none");
	EXPECT_TRUE(OfferPrice(0, 7.f, 3.5f) == 0 && OfferPrice(-6300, 7.f, 3.5f) == 0, "no price to start from");
	EXPECT_TRUE(OfferPrice(6300, Nan, 3.5f) == 0 && OfferPrice(6300, 7.f, Infinity) == 0 && OfferPrice(6300, 3.5f, 7.f) == 0, "broken grams have no price");
}

SIM_TEST("Offering less: there is a button for every smaller bag you can fill, and no other")
{
	const std::vector<FPackageSize> Sizes = AllSizes();
	for (int Asked = 0; Asked < static_cast<int>(Sizes.size()); ++Asked)
	{
		for (int Twentieths = 0; Twentieths <= 640; ++Twentieths)
		{
			const float Spare = static_cast<float>(Twentieths) / 20.f;
			const std::vector<int> Offers = SizesToOffer(Sizes, Asked, Spare);
			const bool bShort = Spare + 0.001f < Sizes[static_cast<std::size_t>(Asked)].Grams;
			std::size_t Fillable = 0;
			for (const FPackageSize& Size : Sizes)
			{
				Fillable += bShort && Size.Grams < Sizes[static_cast<std::size_t>(Asked)].Grams && Size.Grams <= Spare + 0.001f ? 1u : 0u;
			}
			EXPECT_TRUE(Offers.size() == Fillable, "every bag that fits is there, and none when you aren't short");
			float Last = Sizes[static_cast<std::size_t>(Asked)].Grams;
			for (const int Offer : Offers)
			{
				const float Grams = Sizes[static_cast<std::size_t>(Offer)].Grams;
				EXPECT_TRUE(Grams <= Spare + 0.001f && Grams < Last, "it can be filled, and they come largest first");
				Last = Grams;
			}
		}
	}
	const int Quarter = SizeNamed(Sizes, "Quarter");
	EXPECT_TRUE(SizesToOffer(Sizes, Quarter, 5.f).size() == 2 && SizesToOffer(Sizes, Quarter, 5.f)[0] == SizeNamed(Sizes, "Eighth"),
		"5 g against a quarter: an eighth, then a gram");
	EXPECT_TRUE(SizesToOffer(Sizes, -1, 5.f).empty() && SizesToOffer(Sizes, 99, 5.f).empty(), "no such size");
	EXPECT_TRUE(SizesToOffer(Sizes, Quarter, std::numeric_limits<float>::quiet_NaN()).empty()
		&& SizesToOffer(Sizes, Quarter, std::numeric_limits<float>::infinity()).empty() && SizesToOffer(Sizes, Quarter, -1.f).empty(),
		"broken grams offer nothing");
}

SIM_TEST("Offering less: an answer never comes after the knock")
{
	constexpr FMinute Now = 600;
	for (FMinute Visit = Now; Visit <= Now + 30; ++Visit)
	{
		for (int Reply = -2; Reply <= 40; ++Reply)
		{
			const FMinute At = AnswerMinute(Now, Reply, Visit);
			EXPECT_TRUE(At >= Now && At <= Visit, "between now and the knock");
			EXPECT_TRUE(At == (Reply > 0 && Now + Reply <= Visit ? Now + Reply : Now), "their usual time, or right away");
		}
	}
	EXPECT_TRUE(AnswerMinute(Now, std::numeric_limits<int>::max(), Now + 5) == Now, "a huge reply time answers right away");
	EXPECT_TRUE(AnswerMinute(Now, 5, Now - 1) == Now, "a knock that is past can't be waited for");
}

SIM_TEST("Offering less: a smaller bag uses its share of their want, and waiting none")
{
	EXPECT_NEAR(UrgeUsed(EAnswer::Takes, 7.f, 3.5f), 0.5, 1e-9, "half a bag, half the want");
	EXPECT_TRUE(UrgeUsed(EAnswer::Waits, 7.f, 3.5f) == 0.0, "waiting uses none");
}

SIM_TEST("Offering less: the smaller bag costs the same a gram as the one they asked for")
{
	EXPECT_TRUE(OfferPrice(6300, 7.f, 3.5f) == 3200, "an eighth out of a $63 quarter, to the dollar");
	EXPECT_TRUE(OfferPrice(3500, 3.5f, 1.f) == 1000, "a gram out of a $35 eighth");
	EXPECT_TRUE(OfferPrice(14000, 28.f, 14.f) == 7000, "a half out of a $140 ounce goes at the ounce's price");
}

SIM_TEST("Offering less, exploit: it never beats selling the full bag by more than rounding, in any size")
{
	// Before the smaller bag took the asked bag's price a gram, a quarter offered to an ounce
	// customer brought 1.9 times the money for the same want: the ounce goes at half price.
	const std::vector<FPackageSize> Sizes = AllSizes();
	const SimTest::FEconomyData Data = SimTest::LoadEconomyData(DataFolder(), "GrowersCut");
	const BiggerBagSim::FRules Big{ 15, 2, 2 }; // as in BiggerBagsTests.cpp
	double Most = 0.0;
	double MostGood = 0.0;
	for (const EconomySim::FCustomer& Customer : Data.Setup.Customers)
	{
		const std::string& Usual = Data.Setup.PackageSizes[static_cast<std::size_t>(Customer.UsualOrder)].Name;
		const BiggerBagSim::FPerson Person{ SizeNamed(Sizes, Usual), SizeNamed(Sizes, "Ounce") };
		for (const float Scale : Data.Setup.GradeMultiplier)
		{
			for (int Asked = Person.UsualOrder; Asked < static_cast<int>(Sizes.size()); ++Asked)
			{
				const float AskedGrams = Sizes[static_cast<std::size_t>(Asked)].Grams;
				const FCents Full = BiggerBagSim::BagWorth(Big, Sizes, Person, Customer.PaysPerGram, Asked, Scale, 15);
				for (const int Offer : SizesToOffer(Sizes, Asked, AskedGrams - 0.01f))
				{
					const float Grams = Sizes[static_cast<std::size_t>(Offer)].Grams;
					const double Against = OfferedAgainstFull(AskedGrams, Grams, Full);
					Most = std::max(Most, Against);
					MostGood = Scale == 1.f ? std::max(MostGood, Against) : MostGood;
					EXPECT_LE(static_cast<double>(OfferPrice(Full, AskedGrams, Grams)), static_cast<double>(Full) * static_cast<double>(Grams / AskedGrams) + 50.01,
						Customer.Name + ": within half a dollar of the same grams out of the full bag");
				}
			}
		}
	}
	EXPECT_LE(MostGood, 1.12, "money for each unit of want against the full bag, Good bud: " + SimTest::Num(MostGood));
	EXPECT_LE(Most, 1.20, "and with any bud: " + SimTest::Num(Most));
}
