// The day's notes and the phone in the save (Saving/DaySaveSections.h): section 3.

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Saving/DaySaveSections.h"

#include <limits>
#include <string>

using namespace SaveSim;
namespace Play = SimTest::PlayDay;

SIM_TEST("day save: weeks of texts, watering, sales and nights end the same with the game closed after every 1, 7 or 45 things")
{
	constexpr int Steps = 6000;
	for (const int Every : { 1, 7, 45 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(FDaySave(), Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " things: " + Different);
	}

	// The weeks were worth comparing: every line of the summary was said, the phone buzzed again, and somebody passed out.
	FDaySave Save;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Save, Number, All);
	}
	for (const DaySim::EPlantLine Line : { DaySim::EPlantLine::PlantDied, DaySim::EPlantLine::NothingPlanted, DaySim::EPlantLine::PlantReady, DaySim::EPlantLine::Burned,
			 DaySim::EPlantLine::Soggy, DaySim::EPlantLine::Thirsty, DaySim::EPlantLine::Stretching })
	{
		EXPECT_TRUE(All.find(std::string("plant ") + DaySim::Situation(Line) + ", money") != std::string::npos, std::string("the script reaches ") + DaySim::Situation(Line));
	}
	for (const DaySim::EMoneyLine Line : { DaySim::EMoneyLine::PassedOut, DaySim::EMoneyLine::RentTomorrowCovered, DaySim::EMoneyLine::RentTomorrow, DaySim::EMoneyLine::RentPaid,
			 DaySim::EMoneyLine::Shorted, DaySim::EMoneyLine::GoodDay, DaySim::EMoneyLine::NoSales })
	{
		EXPECT_TRUE(All.find(std::string(", money ") + DaySim::Situation(Line) + "; ") != std::string::npos, std::string("the script reaches ") + DaySim::Situation(Line));
	}
	EXPECT_TRUE(All.find("again ") != std::string::npos && All.find("text 0; ") != std::string::npos && All.find("woke 1; ") != std::string::npos,
		"the phone buzzes again, gets a text in the night and buzzes in the morning");
	EXPECT_TRUE(All.find("out 1 ") != std::string::npos && All.find("out 0 ") != std::string::npos, "somebody stays up too long, and somebody doesn't");

	// And the check can tell what a forgetful save would lose, one value at a time.
	const auto Forgets = [](const char* What, void (*Lose)(FDaySave&))
	{
		const std::string Different = SimTest::DiffersAfterReloads(FDaySave(), Steps, 7, &Play::Step, [Lose](const FDaySave& In, FDaySave& Out)
		{
			Out = In;
			Lose(Out);
			return true;
		});
		EXPECT_TRUE(!Different.empty(), std::string("a save that forgot ") + What + " would be noticed");
	};
	Forgets("which day the player woke on", [](FDaySave& Out) { Out.Day.WokeDay = 1; });
	Forgets("the light bag", [](FDaySave& Out) { Out.Day.bShorted = false; });
	Forgets("the rent that was paid", [](FDaySave& Out) { Out.Day.bRentPaid = false; });
	Forgets("the watering", [](FDaySave& Out) { Out.Day.bWatered = false; });
	Forgets("the soaked roots of the morning", [](FDaySave& Out) { Out.Day.bWokeSoaked = false; });
	Forgets("a death not yet told", [](FDaySave& Out) { Out.Day.bPlantDied = false; });
	Forgets("how burnt the plant was", [](FDaySave& Out) { Out.Day.TipBurnBefore = 0.f; });
	Forgets("how leggy the plant was", [](FDaySave& Out) { Out.Day.LegginessBefore = 0.f; });
	Forgets("that the phone was lit", [](FDaySave& Out) { Out.Phone.bLit = false; });
	Forgets("how often the phone still buzzes", [](FDaySave& Out) { Out.Phone.BuzzesLeft = 0; });
	Forgets("when the phone buzzes next", [](FDaySave& Out) { Out.Phone.NextBuzz = 0; });
	Forgets("that the closet stood open", [](FDaySave& Out) { Out.Closet.bDoorOpen = false; });
	Forgets("that the room's light was off", [](FDaySave& Out) { Out.Closet.bSwitchOn = true; });
	Forgets("a look in the dark a moment ago", [](FDaySave& Out) { Out.Closet.bLitThisHour = false; });
	Forgets("when the lamp comes on", [](FDaySave& Out) { Out.Closet.LampOnHour = 0; });
	Forgets("when the lamp goes off", [](FDaySave& Out) { Out.Closet.LampOffHour = 0; });
}

SIM_TEST("day save: every value comes back, and numbers that would break the day are refused")
{
	const FDaySave Sample = SimTest::SaveSample::Day();
	FDaySave Back;
	std::string Problem;
	EXPECT_TRUE(ReadDay(WriteDay(Sample), Back, Problem), "the sample loads: " + Problem);
	EXPECT_TRUE(Back.Day.WokeDay == 4 && Back.Day.TipBurnBefore == 0.125f && Back.Day.LegginessBefore == 0.25f && Back.Day.bWokeSoaked && Back.Day.bWatered
		&& Back.Day.bPlantDied && Back.Day.bShorted && Back.Day.bRentPaid, "the day's notes come back");
	EXPECT_TRUE(Back.Phone.bLit && Back.Phone.BuzzesLeft == 1 && Back.Phone.NextBuzz == Sample.Phone.NextBuzz, "the phone comes back");
	EXPECT_TRUE(Back.Closet.bDoorOpen && !Back.Closet.bSwitchOn && Back.Closet.bLitThisHour && Back.Closet.LampOnHour == 8 && Back.Closet.LampOffHour == 20,
		"the closet comes back");

	// A first morning: nothing set. It loads as it is, not as the sample that was there before.
	Back = Sample;
	EXPECT_TRUE(ReadDay(WriteDay(FDaySave()), Back, Problem), "a first morning loads");
	EXPECT_TRUE(Back.Day.WokeDay == 1 && !Back.Day.bWatered && !Back.Day.bShorted && Back.Day.TipBurnBefore == 0.f && !Back.Phone.bLit && Back.Phone.BuzzesLeft == 0,
		"and is a first morning");

	const auto Refused = [&Sample](const std::string& What, const FSection& Broken)
	{
		FDaySave Out;
		Out.Day.WokeDay = 9;
		Out.Phone.BuzzesLeft = 2;
		std::string Why;
		EXPECT_TRUE(!ReadDay(Broken, Out, Why) && !Why.empty() && Out.Day.WokeDay == 9 && Out.Phone.BuzzesLeft == 2 && !Out.Day.bShorted, What + " is refused, and changes nothing");
		(void)Sample;
	};
	const auto With = [&Sample](void (*Change)(FDaySave&))
	{
		FDaySave Changed = Sample;
		Change(Changed);
		return WriteDay(Changed);
	};
	Refused("day 0", With([](FDaySave& S) { S.Day.WokeDay = 0; }));
	Refused("a day before the first", With([](FDaySave& S) { S.Day.WokeDay = -3; }));
	Refused("a day past the last there can be", With([](FDaySave& S) { S.Day.WokeDay = std::numeric_limits<int>::max(); }));
	Refused("tip burn that is no number", With([](FDaySave& S) { S.Day.TipBurnBefore = std::numeric_limits<float>::quiet_NaN(); }));
	Refused("legginess that is no number", With([](FDaySave& S) { S.Day.LegginessBefore = std::numeric_limits<float>::infinity(); }));
	Refused("fewer buzzes left than none", With([](FDaySave& S) { S.Phone.BuzzesLeft = -1; }));
	Refused("a buzz before the run began", With([](FDaySave& S) { S.Phone.NextBuzz = -60; }));
	Refused("a lamp that comes on at 24", With([](FDaySave& S) { S.Closet.LampOnHour = 24; }));
	Refused("a lamp that goes off before midnight began", With([](FDaySave& S) { S.Closet.LampOffHour = -1; }));

	// Read as day 1, a player up since day 4 would be long past passing out.
	FSection LostDay = WriteDay(Sample);
	LostDay.Payload = SimTest::WithoutField(LostDay.Payload, { 1, 1 });
	Refused("a save that lost which day the player woke on", LostDay);
	FSection LostNotes = WriteDay(Sample);
	LostNotes.Payload = SimTest::WithoutField(LostNotes.Payload, { 1 });
	Refused("a save that lost the day's notes", LostNotes);

	// A save with no word about the phone is one with a dark phone.
	FSection NoPhone = WriteDay(Sample);
	NoPhone.Payload = SimTest::WithoutField(NoPhone.Payload, { 2 });
	FDaySave Dark;
	EXPECT_TRUE(ReadDay(NoPhone, Dark, Problem) && !Dark.Phone.bLit && Dark.Day.WokeDay == 4, "no phone in the save: a dark phone, and the day still loads");

	// Nor does a save from before the closet had a door: it is shut, and its lamp always on.
	FSection NoCloset = WriteDay(Sample);
	NoCloset.Payload = SimTest::WithoutField(NoCloset.Payload, { 3 });
	FDaySave Shut;
	EXPECT_TRUE(ReadDay(NoCloset, Shut, Problem) && !Shut.Closet.bDoorOpen && Shut.Closet.bSwitchOn && !Shut.Closet.bLitThisHour
		&& DaySim::DialHasLampOn(Shut.Closet, 3) && Shut.Day.WokeDay == 4, "no closet in the save: a shut one with its lamp always on, and the day still loads");

	FSection Newer = WriteDay(Sample);
	Newer.Version = DayVersion + 1;
	Refused("a day from a newer version of the game", Newer);
}

SIM_TEST("day save: a run starts, and a save from before the day was kept opens, awake since the day it is")
{
	const DaySim::FDay Start = DaySim::FirstDay(7 * 60);
	EXPECT_TRUE(Start.WokeDay == 1 && !Start.bWatered && !Start.bPlantDied && !Start.bShorted && !Start.bRentPaid && !Start.bWokeSoaked
		&& Start.TipBurnBefore == 0.f && Start.LegginessBefore == 0.f, "a new run: day 1, nothing happened");
	EXPECT_TRUE(DaySim::FirstDay(4 * EconomySim::MinutesPerDay + 15 * 60).WokeDay == 5, "a save at 3 p.m. on day 5: awake since day 5");
}

SIM_TEST("day save: a save without the day opens awake since its clock's day, and a saved day has to fit the clock")
{
	using namespace SaveSim;
	const DaySim::FHours& Hours = SimTest::PlayDay::Tables().Hours;
	const DaySim::FMinute Afternoon = 4 * EconomySim::MinutesPerDay + 15 * 60; // 3 p.m. on day 5

	const FDaySave Missing = DayWhenMissing(Afternoon);
	EXPECT_TRUE(Missing.Day.WokeDay == 5 && !Missing.Phone.bLit, "no section: awake since day 5, phone dark");
	EXPECT_TRUE(!DaySim::PassesOut(Afternoon, Missing.Day.WokeDay, Hours), "and nobody passes out on the spot");
	EXPECT_TRUE(DaySim::PassesOut(Afternoon, FDaySave().Day.WokeDay, Hours), "which a plain day-1 record would do, so it isn't what a missing section means");
	EXPECT_TRUE(DayFitsClock(Missing, Afternoon, Hours), "it fits its own clock");

	FDaySave Saved = Missing;
	const DaySim::FMinute LastMinute = DaySim::PassOutMinute(5, Hours);
	EXPECT_TRUE(DayFitsClock(Saved, LastMinute, Hours), "still up after midnight, until the minute they pass out");
	EXPECT_TRUE(!DayFitsClock(Saved, LastMinute + 1, Hours), "past that minute they'd be asleep: the day is too old for the clock");
	Saved.Day.WokeDay = 6;
	EXPECT_TRUE(!DayFitsClock(Saved, Afternoon, Hours), "woke tomorrow: refused");
	Saved.Day.WokeDay = 3;
	EXPECT_TRUE(!DayFitsClock(Saved, Afternoon, Hours), "awake since the day before yesterday: refused");
	FDaySave Start;
	Start.Day = DaySim::FirstDay(7 * 60);
	EXPECT_TRUE(DayFitsClock(Start, 7 * 60, Hours), "a new run fits");
}
