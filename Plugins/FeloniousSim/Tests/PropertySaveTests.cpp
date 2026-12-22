// Automated tests for saving and loading the places the players rent and own (section 65).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - years of renting, buying, paying late and losing places end the same with the game closed
//     and opened again all along, even with a letter from the landlord on the mat;
//   - places are saved by name, so a new row in the table never turns one into another;
//   - numbers that would break the model are refused.

#include "PropertyData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Property/PropertyModel.h"
#include "Saving/PropertySaveSections.h"

#include <limits>
#include <string>
#include <vector>

using namespace PropertySim;
using SaveSim::ReadProperty;
using SaveSim::WriteProperty;
namespace Play = SimTest::PlayProperty;

SIM_TEST("property save: years of renting, buying, paying late and losing places end the same with the game closed after every 1, 6 or 40 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Property.Problems.empty() && Play::Tables().Rules.bEnabled, "there are places in these rules");
	const FProperty Start = Play::Start();
	const int Steps = 3000;
	for (const int Every : { 1, 6, 40 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The years were worth comparing: everything that can happen to a place but the end of a thirty-year loan did.
	FProperty Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (const EEvent Type : { EEvent::BillDue, EEvent::FeeAdded, EEvent::NoticeServed, EEvent::RoomsTornOut, EEvent::PlaceLost, EEvent::HomeMoved })
	{
		EXPECT_TRUE(All.find("event " + std::to_string(static_cast<int>(Type))) != std::string::npos, std::string("the script led to ") + EventNames[static_cast<int>(Type)]);
	}

	// And the check can tell: a landlord who forgot the date on the letter would never throw anybody out.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 6, &Play::Step, [](const FProperty& In, FProperty& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		for (FPlace& Place : Out.Places)
		{
			Place.OutDay = 0;
		}
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot the landlord's letter would be noticed");
}

SIM_TEST("property save: places are saved by name, and one the game no longer has is left out")
{
	const FProperty Property = SimTest::SaveSample::Property();
	const std::vector<std::string> Today = { "Studio", "House", "Shop", "LockUp" };
	const SaveSim::FSection Saved = WriteProperty(Property, Today);
	FProperty Back;
	std::string Problem;
	EXPECT_TRUE(ReadProperty(Saved, { "New", "LockUp", "House", "Studio" }, Back, Problem), "it loads with the table in another order: " + Problem);
	EXPECT_TRUE(Has(Back, 3) && Has(Back, 2) && Find(Back, 2)->LoanLeft == Find(Property, 1)->LoanLeft && Back.Home == 2, "the house is still the house, and still home");
	EXPECT_TRUE(!Has(Back, 1) && Find(Back, 1)->NotBeforeDay > 0, "and the lock-up is still lost");

	EXPECT_TRUE(ReadProperty(Saved, { "Studio", "LockUp" }, Back, Problem), "it loads without the house: " + Problem);
	EXPECT_TRUE(Back.Places.size() == 2 && Has(Back, 0) && Back.Home == -1, "the studio is home again");
}

SIM_TEST("property save: places with broken numbers are refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FProperty Property = SimTest::SaveSample::Property();
		Break(Property);
		FProperty Out;
		Out.PayThisWeek = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadProperty(WriteProperty(Property, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.PayThisWeek == 5 && Out.Places.empty(),
			What + " is refused");
	};
	Refused("the same place twice", [](FProperty& Property) { Property.Places[2].Row = Property.Places[1].Row; });
	Refused("a debt that was never due", [](FProperty& Property) { Property.Places[1].LateSinceDay = 0; });
	Refused("a debt below nothing", [](FProperty& Property) { Property.Places[1].Owed = -1; });
	Refused("a loan on a place you rent", [](FProperty& Property) { Property.Places[1].Hold = EHold::Rented; });
	Refused("a loan nobody pays back", [](FProperty& Property) { Property.Places[1].LoanPerWeek = 0; });
	Refused("a loan too big to add up", [](FProperty& Property) { Property.Places[1].LoanLeft = std::numeric_limits<FCents>::max(); });
	Refused("a bill before the game began", [](FProperty& Property) { Property.Places[1].NextBillDay = -7; });
	Refused("a clock from before the game", [](FProperty& Property) { Property.Minute = -1; });
}
