// Automated tests for what the regulars say out loud at your door (SayAtDoor in Phone/PhoneFeed.h),
// with the shipped lines and the real selling code.
// Run them with: bash Tools/test-sim.sh

#include "PhonePlays.h"
#include "StoryLines.h"
#include "TestFramework.h"

#include "Phone/PhoneFeed.h"

#include <string>
#include <vector>

using EconomySim::ELine;

SIM_TEST("every regular of version one has spoken words for each moment at the door")
{
	const SimTest::FEconomyData Data = SimTest::LoadEconomyData(SimTest::DataFolder(), "VersionOne");
	StorySim::FLineBook Lines(SimTest::ShippedLines(), 1, Data.Slices);
	EconomySim::FEvents Ignored;
	const EconomySim::FEconomy Economy = EconomySim::NewEconomy(Data.Setup, 420, 7, Ignored);
	const PhoneSim::FFeed Feed{ Economy, Data.Setup, Lines, "Northern Lights Auto", 20, [] { return 0.5; } };

	EXPECT_TRUE(Data.Setup.Customers.size() == 3, "three regulars");
	for (std::size_t Customer = 0; Customer < Data.Setup.Customers.size(); ++Customer)
	{
		const std::string Name = Data.Setup.Customers[Customer].Name;
		for (const ELine Line : { ELine::DoorHello, ELine::Haggle, ELine::MetInMiddle, ELine::HeldPays, ELine::HeldLeaves, ELine::TooExpensive, ELine::Thanks })
		{
			EconomySim::FEvent Event;
			Event.Customer = static_cast<int>(Customer);
			Event.Package = 0;
			Event.Amount = 6300;
			Event.Grams = 7.f;
			Event.Line = Line;
			const StorySim::FSaid Said = PhoneSim::SayAtDoor(Event, Line, Feed);
			const StorySim::FLine* Row = Lines.Find(Said.Row);
			EXPECT_TRUE(Row != nullptr, Name + " says nothing for " + PhoneSim::SituationOf(Line));
			if (Row != nullptr)
			{
				EXPECT_TRUE(Row->Channel == "Door" && Row->Speaker == Name, Said.Row + " is theirs, and spoken");
			}
		}
		EconomySim::FEvent NoAnswer;
		NoAnswer.Customer = static_cast<int>(Customer);
		NoAnswer.Line = ELine::NoAnswer;
		EXPECT_TRUE(PhoneSim::SayAtDoor(NoAnswer, ELine::NoAnswer, Feed).Row.empty(), Name + " texts that nobody answered, and doesn't say it");
	}
	EconomySim::FEvent Rent;
	Rent.Line = ELine::RentTaken;
	EXPECT_TRUE(PhoneSim::SayAtDoor(Rent, ELine::RentTaken, Feed).Row.empty(), "a bill has nobody at the door");
}
