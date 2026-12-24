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
	// ---- The design's starting values. TO MOVE INTO THE TABLES ---------------------------------
	// Data/Economy/DT_Customers.csv: columns TakesHalfChance and WaitsIfNotChance. Everybody
	// later than these three starts at 0.60 and 0.5.
	const FPerson Lenny{ "Lenny", 0.90f, 1.0f };
	const FPerson Kai{ "Kai", 0.75f, 0.4f };
	const FPerson Nadia{ "Nadia", 0.35f, 0.9f };
	const FPerson Later{ "Later", 0.60f, 0.5f };
	// --------------------------------------------------------------------------------------------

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

	// SplitMix64, so the rolls are the same on every computer.
	double NextRoll(std::uint64_t& State)
	{
		State += 0x9E3779B97F4A7C15ull;
		std::uint64_t Mixed = State;
		Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
		Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
		return static_cast<double>((Mixed ^ (Mixed >> 31)) >> 11) * (1.0 / 9007199254740992.0);
	}

	// What a regular pays for a unit of want, over all the answers to one offer, against the full
	// bag. 1 means offering less earns the same as selling what they asked for.
	double OfferedAgainstFull(const FPerson& Person, float Asked, float Offered, FCents FullPrice, FCents OfferPrice)
	{
		const double Takes = TakeChance(Person, Asked, Offered);
		const double Waits = (1.0 - Takes) * static_cast<double>(Person.WaitsIfNotChance);
		const double Elsewhere = 1.0 - Takes - Waits;
		const double Money = Takes * static_cast<double>(OfferPrice);
		const double Want = Takes * UrgeUsed(EAnswer::Takes, Asked, Offered) + Elsewhere * UrgeUsed(EAnswer::Elsewhere, Asked, Offered);
		return Want > 0.0 ? Money / Want / static_cast<double>(FullPrice) : 0.0;
	}
}

SIM_TEST("Offering less: over 10,000 rolls every row of the design's answer table comes within 2 points")
{
	struct FRow
	{
		const FPerson& Person;
		float Asked;
		float Offered;
		double Takes, Waits, Elsewhere; // as the design prints them, in percent
	};
	const FRow Rows[] = {
		{ Lenny, 7.f, 3.5f, 90, 10, 0 },
		{ Lenny, 7.f, 1.f, 26, 74, 0 },
		{ Kai, 3.5f, 1.f, 43, 23, 34 },
		{ Nadia, 3.5f, 1.f, 20, 72, 8 },
	};
	constexpr int Offers = 10000;
	std::uint64_t Stream = 20261224;
	for (const FRow& Row : Rows)
	{
		int Count[3] = {};
		for (int Offer = 0; Offer < Offers; ++Offer)
		{
			++Count[static_cast<int>(Answer(Row.Person, Row.Asked, Row.Offered, NextRoll(Stream)))];
		}
		const double Expected[3] = { Row.Takes, Row.Waits, Row.Elsewhere };
		for (int Which = 0; Which < 3; ++Which)
		{
			EXPECT_NEAR(100.0 * Count[Which] / Offers, Expected[Which], 2.0,
				Row.Person.Name + " offered " + SimTest::Num(Row.Offered) + " g, answer " + SimTest::Num(Which));
		}
		if (Row.Elsewhere == 0)
		{
			EXPECT_TRUE(Count[2] == 0, Row.Person.Name + " never goes elsewhere");
		}
	}
}

SIM_TEST("Offering less: one roll is read as takes, then waits, then elsewhere")
{
	// Kai, half of an eighth-sized want: 0.75 takes, then 0.4 of the rest waits, up to 0.85.
	EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, 0.0) == EAnswer::Takes, "the bottom of the roll takes it");
	EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, 0.7499) == EAnswer::Takes, "just under the chance takes it");
	EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, 0.75) == EAnswer::Waits, "at the chance waits");
	EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, 0.849) == EAnswer::Waits, "still waiting");
	EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, 0.851) == EAnswer::Elsewhere, "the top goes elsewhere");
	const double Top = std::nextafter(1.0, 0.0);
	EXPECT_TRUE(Answer(Lenny, 7.f, 1.f, Top) == EAnswer::Waits, "somebody who always waits still does at the very top");
	EXPECT_NEAR(TakeChance(Lenny, 7.f, 7.f), 1.0, 1e-12, "never more than certain");
}

SIM_TEST("Offering less: broken numbers give an answer that costs nobody anything")
{
	const float Nan = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const float Bad : { Nan, Infinity, -Infinity, 0.f, -1.f })
	{
		EXPECT_TRUE(TakeChance(Lenny, Bad, 1.f) == 0.0 && TakeChance(Lenny, 7.f, Bad) == 0.0, "broken grams are no chance");
		EXPECT_TRUE(Answer(Lenny, Bad, 1.f, 0.0) == EAnswer::Waits && Answer(Lenny, 7.f, Bad, 0.0) == EAnswer::Waits, "broken grams wait");
		EXPECT_TRUE(UrgeUsed(EAnswer::Takes, Bad, 1.f) == 0.0 && UrgeUsed(EAnswer::Takes, 7.f, Bad) == 0.0, "and use no want");
	}
	EXPECT_TRUE(TakeChance(Lenny, 3.5f, 7.f) == 0.0 && Answer(Lenny, 3.5f, 7.f, 0.0) == EAnswer::Waits, "more offered than asked");
	for (const double Roll : { -0.1, 1.0, 2.0, std::numeric_limits<double>::quiet_NaN() })
	{
		EXPECT_TRUE(Answer(Kai, 7.f, 3.5f, Roll) == EAnswer::Waits, "a broken roll waits");
	}
	EXPECT_TRUE(Answer({ "Broken", Nan, 0.f }, 7.f, 3.5f, 0.0) == EAnswer::Elsewhere, "a broken chance of a yes is none");
	EXPECT_TRUE(Answer({ "Broken", 0.f, Nan }, 7.f, 3.5f, 0.99) == EAnswer::Waits, "a broken chance of waiting is certain");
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

SIM_TEST("Offering less: a smaller bag uses its share of their want, waiting none, elsewhere all of it")
{
	EXPECT_NEAR(UrgeUsed(EAnswer::Takes, 7.f, 3.5f), 0.5, 1e-9, "half a bag, half the want");
	EXPECT_TRUE(UrgeUsed(EAnswer::Waits, 7.f, 3.5f) == 0.0, "waiting uses none");
	EXPECT_TRUE(UrgeUsed(EAnswer::Elsewhere, 7.f, 3.5f) == 1.0, "elsewhere uses the sale");
}

SIM_TEST("Offering less, exploit: at one price a gram it never beats selling the full bag by more than rounding")
{
	const std::vector<FPackageSize> Sizes = AllSizes();
	const SimTest::FEconomyData Data = SimTest::LoadEconomyData(DataFolder(), "GrowersCut");
	const BiggerBagSim::FRules Today{}; // no big bags: every size at their own price a gram
	double Most = 0.0;
	double MostGood = 0.0;
	for (const EconomySim::FCustomer& Customer : Data.Setup.Customers)
	{
		const FPerson& Person = Customer.Name == "Lenny" ? Lenny : Customer.Name == "Kai" ? Kai : Customer.Name == "Nadia" ? Nadia : Later;
		for (const float Scale : Data.Setup.GradeMultiplier)
		{
			for (const FPackageSize& Asked : Sizes)
			{
				const int AskedIndex = SizeNamed(Sizes, Asked.Name);
				for (const int Offer : SizesToOffer(Sizes, AskedIndex, Asked.Grams - 0.01f))
				{
					const float Grams = Sizes[static_cast<std::size_t>(Offer)].Grams;
					const FCents Full = BiggerBagSim::BagWorth(Today, Sizes, Customer.PaysPerGram, AskedIndex, Scale, 1);
					const FCents Less = BiggerBagSim::BagWorth(Today, Sizes, Customer.PaysPerGram, Offer, Scale, 1);
					const double Against = OfferedAgainstFull(Person, Asked.Grams, Grams, Full, Less);
					Most = std::max(Most, Against);
					MostGood = Scale == 1.f ? std::max(MostGood, Against) : MostGood;
					EXPECT_LE(static_cast<double>(Less), static_cast<double>(Full) * static_cast<double>(Grams / Asked.Grams) + 100.0,
						Customer.Name + ": under a dollar over the same grams out of the full bag");
				}
			}
		}
	}
	// Rounding to whole dollars is all there is to gain, and only from somebody who never goes
	// elsewhere (Lenny). Good bud: $32 for half of a $63 quarter. The most is with Shake, where a
	// dollar is a lot: $4 for a gram out of a $25 quarter.
	EXPECT_NEAR(MostGood, 1.016, 0.001, "money for each unit of want, against the full bag, Good bud");
	EXPECT_NEAR(Most, 1.12, 0.001, "and the most with any bud");
}

SIM_TEST("Offering less, exploit: against a cheaper big bag, a small bag at small-bag prices pays nearly double")
{
	// A KNOWN HOLE between this design and the bigger bags, kept here so it can't be forgotten.
	// "A smaller bag costs your usual price per gram", but an ounce costs about half as much a
	// gram. So offering an ounce customer a quarter earns far more for the same want. Whoever
	// hangs the two rules onto the selling model has to choose, and then change this test.
	const std::vector<FPackageSize> Sizes = AllSizes();
	const BiggerBagSim::FRules Big{ 15, 2, 14.f, 0.6f, 2 };
	constexpr FCents LennyPays = 900; // DT_Customers.PaysPerGramUSD
	const int Ounce = SizeNamed(Sizes, "Ounce");
	const int Quarter = SizeNamed(Sizes, "Quarter");
	const FCents Full = BiggerBagSim::BagWorth(Big, Sizes, LennyPays, Ounce, 1.f, 15);
	const FCents Less = BiggerBagSim::BagWorth(Big, Sizes, LennyPays, Quarter, 1.f, 15);
	EXPECT_TRUE(Full == 13200 && Less == 6300, "$132 the ounce, $63 the quarter");
	EXPECT_NEAR(OfferedAgainstFull(Lenny, 28.f, 7.f, Full, Less), 1.91, 0.01, "as the two designs stand");
	// One way to close it: the smaller bag costs what the asked bag costs a gram.
	EXPECT_NEAR(OfferedAgainstFull(Lenny, 28.f, 7.f, Full, Full / 4), 1.0, 0.001, "at the ounce's price a gram");
}
