// Broken nights on the grower's cut (docs/proposals/broken-nights.md, version 3): the second
// packet, a Rent Party, grown from seed on the real tables under the starter lamp, and the closet
// that keeps the room's light off it (DaySim::FCloset). The rule's own arithmetic, on round
// numbers, is tested in PlantModelTests.cpp.

#include "TestFramework.h"
#include "PlantData.h"

#include "Day/BudStory.h"
#include "Day/DayModel.h"
#include "Growing/PlantModel.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	const SimTest::FPlantData& Tables()
	{
		static const SimTest::FPlantData Loaded = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			return SimTest::LoadPlantData(std::string(Root ? Root : ".") + "/Data/Growing");
		}();
		return Loaded;
	}

	// The cut's row with its hunger and ripeness, which the live row keeps off until the page has the bottle and the loupe.
	const FRules& Cut()
	{
		static const FRules Rules = SimTest::WithFeedingAndLoupe(Tables().RulesRow("GrowersCut"));
		return Rules;
	}

	const FStrain& Packet(const char* Name = "RentParty")
	{
		return Tables().Strain(Name);
	}

	// The starter lamp's light (Lamp_GC75) at its best distance, as the player hangs it.
	float StarterLight()
	{
		static const float Light = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			const SimTest::FCsvTable Gear = SimTest::ReadCsv(std::string(Root ? Root : ".") + "/Data/Growing/DT_Equipment.csv");
			const int Column = SimTest::ColumnIndex(Gear, "LightOutput");
			float Value = 0.f;
			for (const std::vector<std::string>& Row : Gear.Rows)
			{
				if (Row[0] == "Lamp_GC75" && Column >= 0)
				{
					SimTest::ParseNumber(Row[static_cast<std::size_t>(Column)], Value);
				}
			}
			return Value;
		}();
		return Light;
	}

	void ExpectTablesLoaded()
	{
		for (const std::string& Problem : Tables().Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		EXPECT_TRUE(Tables().Strains.count("RentParty") == 1 && Tables().Strains.count("ShortNotice") == 1 && Tables().Rules.count("GrowersCut") == 1,
			"the rows these tests use are there");
		EXPECT_TRUE(StarterLight() > 0.f, "and so is the starter lamp");
	}

	// ---- A grow, from seed to its peak ----

	enum class EDial
	{
		FlowerLight,    // 12 on, 12 off from the day it is planted
		TurnedWhenReady // always on, and turned to 12 on, 12 off when the two white hairs show
	};

	struct FWay
	{
		int PlantedAt = 7; // the hour of the day
		int LampOnAt = 8;
		EDial Dial = EDial::TurnedWhenReady;
		float Roll = 0.5f;             // which seed: 0 ripens early, 1 late
		std::vector<int> BrokenNights; // 1 is the first night of flowering; the room's light gets in for an hour in the middle of it
		bool bPicksMaleFlowers = true;
		int LitHoursInFlower = 12;
	};

	struct FGrown
	{
		FPlant Plant;
		int Hours = 0;
		int FlowersAt = -1;
		int PeakAt = -1;
		std::vector<int> VerdictsAt; // the hours a night was judged broken
		int LeafAt = -1;             // the first hour the new leaf shows among the buds
		int MaleFlowersAt = -1;
		float Grams = 0.f; // dry, at the peak
	};

	int ClockOf(const FWay& Way, int Hours)
	{
		return (Way.PlantedAt + Hours) % HoursPerDay;
	}

	int HoursSinceLampOn(const FWay& Way, int Hours)
	{
		return (ClockOf(Way, Hours) - Way.LampOnAt + HoursPerDay) % HoursPerDay;
	}

	FGrown GrowToPeak(const FWay& Way, const FRules& Rules = Cut())
	{
		const FStrain& Strain = Packet();
		FGrown Grown;
		FPlant& Plant = Grown.Plant;
		Plant = NewPlant(Rules);
		RollRipening(Plant, Rules, Way.Roll);
		bool bTurned = Way.Dial == EDial::FlowerLight;
		int Night = 0;
		while (Grown.Hours < 16 * HoursPerDay && Plant.Stage != EStage::Dead && Grown.PeakAt < 0)
		{
			const int Clock = ClockOf(Way, Grown.Hours);
			if (Clock >= 7 && Clock <= 22) // awake
			{
				bTurned = bTurned || LookOf(Plant, Strain, Rules).bWaitingForNight;
				if (Plant.Water < 0.35f || (Clock == 22 && Plant.Water < 0.6f))
				{
					Water(Plant, Rules, Rules.WaterComfortMax - Plant.Water);
				}
				if (Plant.Feed < 0.4f)
				{
					Feed(Plant, 0.1f);
				}
				if (Way.bPicksMaleFlowers)
				{
					PickMaleFlowers(Plant);
				}
			}
			const int LitHours = Plant.Stage == EStage::Flowering ? Way.LitHoursInFlower : 12;
			const bool bLampOn = !bTurned || HoursSinceLampOn(Way, Grown.Hours) < LitHours;
			FSurroundings Closet;
			if (Plant.Stage == EStage::Flowering && HoursSinceLampOn(Way, Grown.Hours) == 18)
			{
				++Night;
				Closet.bRoomLight = std::count(Way.BrokenNights.begin(), Way.BrokenNights.end(), Night) > 0;
			}
			const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, FLight{ bLampOn ? StarterLight() : 0.f, 0.f }, Closet);
			++Grown.Hours;
			if (Events & Event::NightBroken)
			{
				Grown.VerdictsAt.push_back(Grown.Hours);
			}
			const FLook Look = LookOf(Plant, Strain, Rules);
			const auto First = [&Grown](int& At, bool bNow) { At = At < 0 && bNow ? Grown.Hours : At; };
			First(Grown.FlowersAt, Plant.Stage == EStage::Flowering);
			First(Grown.LeafAt, Look.bNightLeaves);
			First(Grown.MaleFlowersAt, Look.bMaleFlowers);
			First(Grown.PeakAt, Ripeness(Plant, Strain, Rules) >= 1.f);
		}
		Grown.Grams = Plant.BudGrams;
		return Grown;
	}

	// Every waking hour to plant in, three lamp timings, both ways to use the dial, and an early, a middle and a late seed.
	template <typename TCheck>
	void ForEveryWay(const std::vector<int>& BrokenNights, const TCheck& Check)
	{
		for (const EDial Dial : { EDial::FlowerLight, EDial::TurnedWhenReady })
		{
			for (const int LampOnAt : { 6, 8, 10 })
			{
				for (int PlantedAt = 7; PlantedAt <= 22; ++PlantedAt)
				{
					for (const float Roll : { 0.f, 0.5f, 1.f })
					{
						FWay Way;
						Way.PlantedAt = PlantedAt;
						Way.LampOnAt = LampOnAt;
						Way.Dial = Dial;
						Way.Roll = Roll;
						const FGrown Whole = GrowToPeak(Way);
						Way.BrokenNights = BrokenNights;
						Check(Way, Whole, GrowToPeak(Way), "planted at " + std::to_string(PlantedAt) + ", lamp on at " + std::to_string(LampOnAt)
							+ (Dial == EDial::FlowerLight ? ", 12 and 12 from the start" : ", dial turned at the white hairs") + ", seed roll " + SimTest::Num(Roll));
					}
				}
			}
		}
	}

	// A leafy or flowering plant that wants for nothing, at 12 on, 12 off, the lamp about to come on.
	FPlant ContentPlant(EStage Stage)
	{
		FPlant Plant;
		Plant.Stage = Stage;
		Plant.Water = 0.5f;
		Plant.RootWetness = 0.5f;
		Plant.Feed = 0.5f;
		Plant.Frame = 0.5f;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			Plant.LightHistory[Hour] = Hour < 12 ? 1.f : 0.f;
		}
		Plant.LightHoursRecorded = HoursPerDay;
		return Plant;
	}

	const FLight LampOff{ 0.f, 0.f };
	const FLight LampOn{ 1.f, 0.f };

	float BudsInAnHour(FPlant Plant, const FStrain& Strain, const FRules& Rules)
	{
		const float Before = Plant.BudGrams;
		AdvanceGameHour(Plant, Strain, Rules, LampOn);
		return Plant.BudGrams - Before;
	}
}

// ---------------------------------------------------------------------------
// What a broken night costs
// ---------------------------------------------------------------------------

SIM_TEST("broken nights on the cut: one costs nothing, and neither do two with a whole night between them")
{
	ExpectTablesLoaded();
	for (const std::vector<int>& Nights : std::vector<std::vector<int>>{ { 1 }, { 2 }, { 1, 3 } })
	{
		ForEveryWay(Nights, [&](const FWay&, const FGrown& Whole, const FGrown& Broken, const std::string& What)
		{
			EXPECT_TRUE(Whole.PeakAt > 0 && Whole.VerdictsAt.empty() && Whole.LeafAt < 0 && Whole.MaleFlowersAt < 0, "a dark closet breaks no night: " + What);
			EXPECT_TRUE(!Broken.VerdictsAt.empty() && Broken.LeafAt == Broken.VerdictsAt.front(), "the first broken night puts new leaf among the buds: " + What);
			EXPECT_TRUE(Broken.MaleFlowersAt < 0, "and no male flowers: " + What);
			EXPECT_TRUE(Broken.PeakAt == Whole.PeakAt, "it peaks the same hour: " + What);
			EXPECT_NEAR(Broken.Grams, Whole.Grams, 0.02, "and weighs the same: " + What);
		});
	}
}

SIM_TEST("broken nights on the cut: the first two in a row cost 8 to 17% of the weight with every male flower picked, and a third costs more")
{
	ExpectTablesLoaded();
	float Least = 1.f;
	float Most = 0.f;
	float Sum = 0.f;
	int Grows = 0;
	int Thirds = 0;
	ForEveryWay({ 1, 2 }, [&](FWay Way, const FGrown& Whole, const FGrown& Broken, const std::string& What)
	{
		const float Lost = 1.f - Broken.Grams / Whole.Grams;
		Least = std::min(Least, Lost);
		Most = std::max(Most, Lost);
		Sum += Lost;
		++Grows;
		EXPECT_TRUE(Broken.VerdictsAt.size() == 2 && Broken.MaleFlowersAt == Broken.VerdictsAt.back(), "male flowers show as the second is judged: " + What);
		EXPECT_TRUE(!HasOpenMaleFlowers(Broken.Plant), "and are picked in time: " + What);

		Way.BrokenNights = { 1, 2, 3 };
		const FGrown Third = GrowToPeak(Way);
		if (Third.VerdictsAt.size() == 3) // an early seed peaks before its third night is over
		{
			++Thirds;
			EXPECT_LT(Third.Grams, Broken.Grams, "a third night costs more: " + What);
		}
	});
	EXPECT_GT(Thirds, Grows / 2, "most plants have a third night to break");
	std::printf("    two broken nights in a row, flowers picked: %.1f to %.1f%% lighter, %.1f%% on average over %d grows\n",
		static_cast<double>(100.f * Least), static_cast<double>(100.f * Most), static_cast<double>(100.f * Sum / static_cast<float>(Grows)), Grows);
	EXPECT_GE(Least, 0.08f, "the least it costs");
	EXPECT_LE(Most, 0.17f, "the most it costs");
}

SIM_TEST("broken nights on the cut: every night is judged as the lamp comes on, so the leaf shows before the next can be broken")
{
	ExpectTablesLoaded();
	ForEveryWay({ 1, 2 }, [&](const FWay& Way, const FGrown&, const FGrown& Broken, const std::string& What)
	{
		for (const int At : Broken.VerdictsAt)
		{
			EXPECT_NEAR(HoursSinceLampOn(Way, At), 0, 0, "the verdict comes with the light: " + What);
		}
		EXPECT_TRUE(Broken.VerdictsAt.size() == 2 && Broken.VerdictsAt[1] - Broken.VerdictsAt[0] == HoursPerDay, "a day apart: " + What);
	});
}

// ---------------------------------------------------------------------------
// Light that isn't the lamp's
// ---------------------------------------------------------------------------

SIM_TEST("broken nights: an hour of the room's light breaks a night as an hour of the lamp does, and grows nothing")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet();
	FPlant ByRoom = ContentPlant(EStage::Flowering);
	FPlant ByLamp = ByRoom;
	FPlant Untouched = ByRoom;
	for (int Hour = 0; Hour < 3 * HoursPerDay; ++Hour)
	{
		const bool bLamp = Hour % HoursPerDay < 12;
		const bool bLooked = Hour == 18;
		FSurroundings Room;
		Room.bRoomLight = bLooked;
		const std::uint32_t A = AdvanceGameHour(ByRoom, Strain, Rules, bLamp ? LampOn : LampOff, Room);
		const std::uint32_t B = AdvanceGameHour(ByLamp, Strain, Rules, bLamp || bLooked ? LampOn : LampOff);
		const std::uint32_t C = AdvanceGameHour(Untouched, Strain, Rules, bLamp ? LampOn : LampOff);
		EXPECT_TRUE(A == B && ByRoom.NightHours == ByLamp.NightHours && ByRoom.NightTrouble == ByLamp.NightTrouble, "judged alike, hour " + std::to_string(Hour));
		EXPECT_TRUE(((A & Event::NightBroken) != 0) == (Hour == HoursPerDay - 1), "broken once, as that night ends, hour " + std::to_string(Hour));
		EXPECT_TRUE(!(C & Event::NightBroken), "a dark night is not");
	}
	EXPECT_NEAR(ByRoom.BudGrams, Untouched.BudGrams, 0.01, "the room's light fills no buds");

	// While the lamp is on the room's light adds nothing, and on the older rows it never counts.
	FPlant Lit = ContentPlant(EStage::Flowering);
	FPlant LitTwice = Lit;
	FSurroundings Room;
	Room.bRoomLight = true;
	AdvanceGameHour(Lit, Strain, Rules, LampOn);
	AdvanceGameHour(LitTwice, Strain, Rules, LampOn, Room);
	EXPECT_TRUE(LitTwice.BudGrams == Lit.BudGrams && LitTwice.LastDailyLight == Lit.LastDailyLight, "under the lamp it makes no difference");
	for (const char* Row : { "VersionOne", "Demo", "Standard" })
	{
		FPlant Old = ContentPlant(EStage::Flowering);
		AdvanceGameHour(Old, Strain, Tables().RulesRow(Row), LampOff, Room);
		EXPECT_NEAR(DarkHoursNow(Old), 13, 0, std::string("the room is no light on the row ") + Row);
	}
}

SIM_TEST("broken nights: a Short Notice doesn't mind light in its dark")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet("ShortNotice");
	FPlant Looked = ContentPlant(EStage::Flowering);
	FPlant Dark = Looked;
	for (int Hour = 0; Hour < 2 * HoursPerDay; ++Hour)
	{
		FSurroundings Room;
		Room.bRoomLight = Hour % HoursPerDay >= 12;
		const FLight& Lamp = Hour % HoursPerDay < 12 ? LampOn : LampOff;
		EXPECT_TRUE(!(AdvanceGameHour(Looked, Strain, Rules, Lamp, Room) & Event::NightBroken), "no night of it is ever broken");
		AdvanceGameHour(Dark, Strain, Rules, Lamp);
	}
	EXPECT_TRUE(Looked.NightTrouble == 0.f && !LookOf(Looked, Strain, Rules).bNightLeaves, "and it shows nothing");
	EXPECT_NEAR(Looked.BudGrams, Dark.BudGrams, 0.01, "and weighs the same");
}

SIM_TEST("broken nights: a leafy plant that never gets a whole night shows two white hairs and never flowers")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet();
	FPlant Plant = ContentPlant(EStage::Vegetative);
	EXPECT_TRUE(!LookOf(Plant, Strain, Rules).bWaitingForNight, "a young plant has no hairs yet");
	Plant.StageHours = Strain.VegDays * HoursPerDay;
	std::fill(Plant.LightHistory, Plant.LightHistory + HoursPerDay, 1.f); // raised with the lamp always on
	for (int Hour = 0; Hour < 5 * HoursPerDay; ++Hour)
	{
		Plant.Water = Plant.Feed = 0.5f;
		FSurroundings Room;
		Room.bRoomLight = Hour % HoursPerDay == 18; // one look, every night
		AdvanceGameHour(Plant, Strain, Rules, Hour % HoursPerDay < 12 ? LampOn : LampOff, Room);
		EXPECT_TRUE(Plant.Stage == EStage::Vegetative && LookOf(Plant, Strain, Rules).bWaitingForNight, "it waits, hour " + std::to_string(Hour));
	}
	EXPECT_TRUE(Plant.NightTrouble == 0.f && !LookOf(Plant, Strain, Rules).bNightLeaves, "a plant that isn't flowering has no broken nights");
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		AdvanceGameHour(Plant, Strain, Rules, Hour < 12 ? LampOn : LampOff);
	}
	EXPECT_TRUE(Plant.Stage == EStage::Flowering && !LookOf(Plant, Strain, Rules).bWaitingForNight, "one whole night and it flowers, the hairs' message done");

	FPlant Auto = ContentPlant(EStage::Vegetative);
	Auto.StageHours = 1000.f;
	EXPECT_TRUE(!LookOf(Auto, Packet("ShortNotice"), Rules).bWaitingForNight, "a Short Notice waits for no night");
}

SIM_TEST("long days in flower never pay for a plant that flowers by the dark, and a Short Notice still takes every hour")
{
	ExpectTablesLoaded();
	for (const int LitHours : { 13, 14, 18, 24 })
	{
		for (const int PlantedAt : { 7, 13, 19 })
		{
			for (const EDial Dial : { EDial::FlowerLight, EDial::TurnedWhenReady })
			{
				FWay Way;
				Way.PlantedAt = PlantedAt;
				Way.Dial = Dial;
				const FGrown Steady = GrowToPeak(Way);
				Way.LitHoursInFlower = LitHours;
				const FGrown Relit = GrowToPeak(Way);
				EXPECT_LT(Relit.Grams, Steady.Grams, std::to_string(LitHours) + " lit hours in flower weigh less than 12, planted at " + std::to_string(PlantedAt));
			}
		}
	}
	// With no night trouble at all, the hours past twelve add nothing: neither more nor less.
	FRules Quiet = Cut();
	Quiet.BrokenNightsToMaleFlowers = 0.f;
	FPlant Twelve = ContentPlant(EStage::Flowering);
	for (float& Hour : Twelve.LightHistory)
	{
		Hour *= StarterLight();
	}
	FPlant Always = Twelve;
	FPlant AutoTwelve = Twelve;
	FPlant AutoAlways = Twelve;
	for (int Hour = 0; Hour < 2 * HoursPerDay; ++Hour)
	{
		const FLight Lamp{ StarterLight(), 0.f };
		const FLight& Timer = Hour % HoursPerDay < 12 ? Lamp : LampOff;
		AdvanceGameHour(Twelve, Packet(), Quiet, Timer);
		AdvanceGameHour(Always, Packet(), Quiet, Lamp);
		AdvanceGameHour(AutoTwelve, Packet("ShortNotice"), Quiet, Timer);
		AdvanceGameHour(AutoAlways, Packet("ShortNotice"), Quiet, Lamp);
	}
	EXPECT_NEAR(Always.BudGrams, Twelve.BudGrams, 0.01, "a lamp that never goes off fills Rent Party's buds no faster");
	EXPECT_GT(AutoAlways.BudGrams, 1.15f * AutoTwelve.BudGrams, "and Short Notice's a good deal faster");
}

// ---------------------------------------------------------------------------
// The full meter
// ---------------------------------------------------------------------------

SIM_TEST("broken nights: buds fill slower from the second in a row until a whole night, whatever is picked")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet();
	FPlant Plant = ContentPlant(EStage::Flowering);
	const float Usual = BudsInAnHour(Plant, Strain, Rules);
	EXPECT_GT(Usual, 0.f, "buds fill");

	NightPassed(Plant, Strain, Rules, true);
	EXPECT_TRUE(LookOf(Plant, Strain, Rules).bNightLeaves && !Plant.bMaleFlowers, "one broken night: leaf, no male flowers");
	EXPECT_TRUE(BudsInAnHour(Plant, Strain, Rules) == Usual, "and buds as fast as ever");

	NightPassed(Plant, Strain, Rules, true);
	EXPECT_TRUE(LookOf(Plant, Strain, Rules).bNightLeaves && Plant.bMaleFlowers, "a second: male flowers, and the leaf is still there");
	EXPECT_NEAR(BudsInAnHour(Plant, Strain, Rules), 0.6 * static_cast<double>(Usual), 1e-5, "and buds at six tenths of the speed");
	PickMaleFlowers(Plant);
	EXPECT_NEAR(BudsInAnHour(Plant, Strain, Rules), 0.6 * static_cast<double>(Usual), 1e-5, "picking them doesn't end it");

	FRules Off = Rules;
	Off.FullNightTroubleBudGrowth = 1.f;
	EXPECT_TRUE(BudsInAnHour(Plant, Strain, Off) == Usual, "a 1 in the table switches it off");
	Off = Rules;
	Off.BrokenNightsToMaleFlowers = 0.f;
	EXPECT_TRUE(BudsInAnHour(Plant, Strain, Off) == Usual, "so does a table without broken nights, for a plant saved with trouble");

	int Nights = 0;
	while (LookOf(Plant, Strain, Rules).bNightLeaves && Nights < 10)
	{
		NightPassed(Plant, Strain, Rules, false);
		++Nights;
		EXPECT_TRUE(BudsInAnHour(Plant, Strain, Rules) == Usual, "one whole night does");
	}
	EXPECT_NEAR(Nights, 4, 0, "and the leaf is gone after two whole nights for each broken one");
}

SIM_TEST("broken nights: the harvest remembers them, and names seeds before airy buds")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet();
	const auto Trouble = [&](FPlant Plant)
	{
		Plant.Stage = EStage::Ripe;
		Plant.FlowerProgress = 1.f;
		Plant.BudGrams = 20.f;
		FBatch Batch;
		EXPECT_TRUE(Harvest(Plant, Strain, Rules, Rules.DefaultTrimQuality, Batch), "it can be cut");
		return Batch.WorstTrouble;
	};
	FPlant Plant = ContentPlant(EStage::Flowering);
	NightPassed(Plant, Strain, Rules, true);
	AdvanceGameHour(Plant, Strain, Rules, LampOn);
	EXPECT_TRUE(Trouble(Plant) == ETrouble::None, "one broken night is forgotten");
	NightPassed(Plant, Strain, Rules, true);
	PickMaleFlowers(Plant);
	for (int Hour = 0; Hour < 12; ++Hour)
	{
		AdvanceGameHour(Plant, Strain, Rules, LampOn);
	}
	EXPECT_TRUE(Trouble(Plant) == ETrouble::BrokenNights, "two in a row are what held it back");
	FStrain Seeded = Strain;
	Seeded.BudGrowthShare = 0.65f; // what the seeds leave the buds
	AdvanceGameHour(Plant, Seeded, Rules, LampOn);
	EXPECT_TRUE(Trouble(Plant) == ETrouble::Seeded, "an hour of growing seeds is named first");
}

SIM_TEST("broken nights: a strain that waits for the dark has a best harvest to be held against, and its bud says it went to seed")
{
	ExpectTablesLoaded();
	const FLamp Lamp{ StarterLight(), 45.f, 30.f };
	for (const char* Row : { "VersionOne", "GrowersCut" })
	{
		const FRules& Rules = Tables().RulesRow(Row);
		FBatch Best;
		EXPECT_TRUE(DaySim::BestHarvest(Packet(), Rules, Lamp, 1.f, Best), std::string(Row) + ": it flowers, ripens and is cut");
		EXPECT_TRUE(Best.WorstTrouble == ETrouble::None, std::string(Row) + ": nothing went wrong, a broken night least of all");
		FBatch Careful;
		EXPECT_TRUE(Harvest(GrowToPeak(FWay(), Rules).Plant, Packet(), Rules, 1.f, Careful), std::string(Row) + ": a player's plant");
		EXPECT_LE(WeightGrams(Careful), WeightGrams(Best) * 1.05f, std::string(Row) + ": no careful player grows much more");
		EXPECT_GE(WeightGrams(Careful), WeightGrams(Best) * 0.75f, std::string(Row) + ": and none grows much less");
	}

	FBatch Best;
	EXPECT_TRUE(DaySim::BestHarvest(Packet(), Cut(), Lamp, 1.f, Best), "the best on the cut");
	FWay Way;
	Way.BrokenNights = { 1, 2 };
	Way.bPicksMaleFlowers = false;
	FPlant Seeded = GrowToPeak(Way).Plant;
	Seeded.TroubleStress[static_cast<int>(ETrouble::Seeded)] = 1.f;
	FStrain Weaker = Packet();
	Weaker.PotencyPercent *= 0.75f; // what seeds do to a plant's strength (StrainGenetics' Express)
	FBatch Batch;
	EXPECT_TRUE(Harvest(Seeded, Weaker, Cut(), 1.f, Batch), "a seeded plant can be cut");
	EXPECT_TRUE(DaySim::TellBud(Batch, Best, Packet(), Cut()).Trouble == ETrouble::Seeded, "the bud blames the seeds");
}

// ---------------------------------------------------------------------------
// The closet
// ---------------------------------------------------------------------------

namespace
{
	const DaySim::FWindow Window{ 6, 20 }; // daylight from 6 a.m. to 8 p.m.

	// The hours of a day the room's light reached the plant, as a string of 24 letters from
	// midnight: L for lit, a dot for dark. Asleep or awake, the game steps the closet every hour.
	std::string DayOf(DaySim::FCloset Closet)
	{
		std::string Hours;
		DaySim::TakeHour(Closet, 0, Window); // midnight: forget the hour before
		for (int Hour = 1; Hour <= HoursPerDay; ++Hour)
		{
			Hours += DaySim::TakeHour(Closet, Hour * 60, Window).bRoomLight ? 'L' : '.';
		}
		return Hours;
	}

	DaySim::FCloset ClosetWith(bool bDoorOpen, bool bSwitchOn)
	{
		DaySim::FCloset Closet;
		Closet.bDoorOpen = bDoorOpen;
		Closet.bSwitchOn = bSwitchOn;
		return Closet;
	}
}

SIM_TEST("the closet: a shut door keeps every light out, and an open one lets in the room's lamp and the daylight")
{
	const std::string Dark(24, '.');
	EXPECT_TRUE(DayOf(ClosetWith(false, true)) == Dark && DayOf(ClosetWith(false, false)) == Dark, "shut, it is dark whatever the switch says");
	EXPECT_TRUE(DayOf(ClosetWith(true, true)) == std::string(24, 'L'), "open with the switch on, every hour is lit");
	EXPECT_TRUE(DayOf(ClosetWith(true, false)) == "......LLLLLLLLLLLLLL....", "open with the switch off, only the daylight gets in: " + DayOf(ClosetWith(true, false)));
}

SIM_TEST("the closet: a look of a minute lights that hour and no other")
{
	const auto LookAt = [](DaySim::FMinute Minute, bool bSwitchOn)
	{
		DaySim::FCloset Closet = ClosetWith(false, bSwitchOn);
		std::string Hours;
		DaySim::TakeHour(Closet, 20 * 60, Window);
		for (int Hour = 21; Hour <= 24; ++Hour)
		{
			if (Minute >= (Hour - 1) * 60 && Minute < Hour * 60)
			{
				DaySim::SetClosetDoor(Closet, true, Minute, Window);
				DaySim::SetClosetDoor(Closet, false, Minute, Window);
			}
			Hours += DaySim::TakeHour(Closet, Hour * 60, Window).bRoomLight ? 'L' : '.';
		}
		return Hours;
	};
	EXPECT_TRUE(LookAt(22 * 60 + 5, true) == "..L.", "a peek at 10:05 p.m. with the room lit counts");
	EXPECT_TRUE(LookAt(22 * 60 + 5, false) == "....", "in a dark room it doesn't");
	EXPECT_TRUE(LookAt(22 * 60, true) == "..L.", "on the stroke of ten it belongs to the hour that starts");

	// The switch flicked on for a moment with the door already open is a look as well.
	DaySim::FCloset Closet = ClosetWith(true, false);
	DaySim::TakeHour(Closet, 21 * 60, Window);
	DaySim::SetRoomSwitch(Closet, true, 21 * 60 + 10, Window);
	DaySim::SetRoomSwitch(Closet, false, 21 * 60 + 11, Window);
	EXPECT_TRUE(DaySim::TakeHour(Closet, 22 * 60, Window).bRoomLight && !DaySim::TakeHour(Closet, 23 * 60, Window).bRoomLight, "the switch flicked with the door open lights one hour");
}

SIM_TEST("the closet: the dial's hours wrap past midnight, the same hour twice is always on, and it refuses hours no clock has")
{
	const auto LampDay = [](int On, int Off)
	{
		DaySim::FCloset Closet;
		EXPECT_TRUE(DaySim::TurnDial(Closet, On, Off, 0), "the dial turns");
		std::string Hours;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			Hours += DaySim::DialHasLampOn(Closet, Hour) ? 'L' : '.';
		}
		return Hours;
	};
	EXPECT_TRUE(LampDay(8, 20) == "........LLLLLLLLLLLL....", "8 to 8");
	EXPECT_TRUE(LampDay(20, 8) == "LLLLLLLL............LLLL", "the other way round, over midnight");
	EXPECT_TRUE(LampDay(6, 0) == "......LLLLLLLLLLLLLLLLLL", "18 hours, off at midnight");
	EXPECT_TRUE(LampDay(0, 0) == std::string(24, 'L') && LampDay(9, 9) == std::string(24, 'L'), "the same hour twice is always on");
	DaySim::FCloset Closet;
	DaySim::TurnDial(Closet, 8, 20, 0);
	EXPECT_TRUE(!DaySim::TurnDial(Closet, -1, 20, 0) && !DaySim::TurnDial(Closet, 8, 24, 0) && Closet.LampOnHour == 8 && Closet.LampOffHour == 20, "an hour no clock has changes nothing");
}

SIM_TEST("the closet: the dial is no free torch: turned on and back in the dark, it lights that hour")
{
	DaySim::FCloset Closet;
	DaySim::TurnDial(Closet, 8, 20, 21 * 60);
	DaySim::TakeHour(Closet, 22 * 60, Window);
	DaySim::TurnDial(Closet, 9, 21, 22 * 60 + 5); // neither lamp burns at ten in the evening
	EXPECT_TRUE(!DaySim::TakeHour(Closet, 23 * 60, Window).bRoomLight, "a turn that lights nothing is no light");
	DaySim::TurnDial(Closet, 0, 0, 23 * 60 + 10);
	DaySim::TurnDial(Closet, 8, 20, 23 * 60 + 12);
	const DaySim::FClosetHour Flash = DaySim::TakeHour(Closet, 24 * 60, Window);
	EXPECT_TRUE(!Flash.bLampOn && Flash.bRoomLight, "two minutes of lamp are light in the dark");
	EXPECT_TRUE(!DaySim::TakeHour(Closet, 25 * 60, Window).bRoomLight, "and only in that hour");
}

SIM_TEST("the closet: left open overnight it breaks the night asleep, by the room's lamp or by the sunrise, and shut it never does")
{
	const FRules& Rules = Cut();
	const FStrain& Strain = Packet();
	const auto BrokenBy = [&](bool bDoorOpen, bool bSwitchOn, int LampOnHour)
	{
		DaySim::FCloset Closet = ClosetWith(bDoorOpen, bSwitchOn);
		DaySim::TurnDial(Closet, LampOnHour, (LampOnHour + 12) % HoursPerDay, 0);
		FPlant Plant = ContentPlant(EStage::Flowering);
		int Broken = 0;
		// From the hour the lamp comes on, two days, nobody touching a thing.
		DaySim::TakeHour(Closet, LampOnHour * 60, Window);
		for (int Hour = LampOnHour; Hour < LampOnHour + 2 * HoursPerDay; ++Hour)
		{
			const DaySim::FClosetHour Ended = DaySim::TakeHour(Closet, (Hour + 1) * 60, Window);
			EXPECT_TRUE(Ended.bLampOn == ((Hour - LampOnHour) % HoursPerDay < 12), "the dial answers for the hour that ended");
			FSurroundings Room;
			Room.bRoomLight = Ended.bRoomLight;
			Broken += AdvanceGameHour(Plant, Strain, Rules, Ended.bLampOn ? LampOn : LampOff, Room) & Event::NightBroken ? 1 : 0;
		}
		return Broken;
	};
	for (const int LampOnHour : { 6, 7, 8, 10 })
	{
		const std::string What = ", lamp on at " + std::to_string(LampOnHour);
		EXPECT_NEAR(BrokenBy(false, true, LampOnHour), 0, 0, "shut, no night is broken" + What);
		EXPECT_NEAR(BrokenBy(true, true, LampOnHour), 2, 0, "open with the room's light on, both are" + What);
		EXPECT_NEAR(BrokenBy(true, false, LampOnHour), 2, 0, "open in a dark room, the evening or the morning breaks them" + What);
	}
}
