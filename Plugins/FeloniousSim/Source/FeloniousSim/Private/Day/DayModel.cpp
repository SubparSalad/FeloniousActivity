// The jar, the name on the label, the phone, the night and the summary's lines. See DayModel.h.

#include "Day/DayModel.h"

#include <cmath>
#include <cstdio>

namespace DaySim
{
	// ---- The jar in the closet on the first morning

	bool CarefulHarvest(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float TrimQuality,
		PlantSim::FBatch& OutBatch, int HoursRipe)
	{
		PlantSim::FPlant Grown = PlantSim::NewPlant(Rules);
		const PlantSim::FLight Lit = PlantSim::LightAtCanopy(Lamp, true, Lamp.BestDistanceCm);
		const PlantSim::FLight Dark = PlantSim::LightAtCanopy(Lamp, false, Lamp.BestDistanceCm);
		const bool bNeedsNights = Strain.FloweringType == PlantSim::EFloweringType::Photoperiod;
		const int WholeNight = static_cast<int>(std::ceil(static_cast<float>(PlantSim::HoursPerDay) - Rules.FlowerTriggerLightHours));
		int HoursOfShortDays = 0;
		for (int Hour = 0; Hour < PlantSim::HoursPerDay * JarGrowDaysMax; ++Hour)
		{
			if (Grown.Stage == PlantSim::EStage::Ripe && HoursRipe-- <= 0)
			{
				break;
			}
			if (Grown.Water < Rules.WaterComfortMin + JarWaterMargin)
			{
				PlantSim::Water(Grown, Rules, JarPourShare);
			}
			if (Rules.FeedUseMultiplier > 0.f && Grown.Feed < Rules.FeedComfortMin)
			{
				PlantSim::FeedCapfuls(Grown, Rules, 1.f);
			}
			// Every short day starts with its night, so each night is whole.
			const bool bShortDays = bNeedsNights && (HoursOfShortDays > 0
				|| (Grown.Stage == PlantSim::EStage::Vegetative && Grown.StageHours >= Strain.VegDays * static_cast<float>(PlantSim::HoursPerDay)));
			const bool bNight = bShortDays && HoursOfShortDays++ % PlantSim::HoursPerDay < WholeNight;
			PlantSim::AdvanceGameHour(Grown, Strain, Rules, bNight ? Dark : Lit);
		}
		return PlantSim::Harvest(Grown, Strain, Rules, TrimQuality, OutBatch);
	}

	bool HangUntilDry(PlantSim::FBatch& Batch, const PlantSim::FRules& Rules)
	{
		// Looked at every biological hour, so it comes down once dry: a whole game hour can be
		// most of a day of hanging too long, which costs smell.
		PlantSim::FRules Watched = Rules;
		Watched.BiologySpeed = std::min(Rules.BiologySpeed, 1.f);
		const float Longest = static_cast<float>(PlantSim::HoursPerDay * JarDryDaysMax);
		while (Watched.BiologySpeed > 0.f && Batch.DryProgress < 1.f && Batch.DryingHours < Longest)
		{
			PlantSim::AdvanceBatchGameHour(Batch, Watched, 1.f);
		}
		return Batch.DryProgress >= 1.f;
	}

	bool StartingJar(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float Grams,
		PlantSim::FBatch& OutBatch)
	{
		PlantSim::FBatch Cut;
		if (!CarefulHarvest(Strain, Rules, Lamp, Rules.DefaultTrimQuality, Cut))
		{
			return false;
		}
		if (Cut.Moisture > Rules.DryMoisture) // cut wet
		{
			if (!HangUntilDry(Cut, Rules))
			{
				return false;
			}
			PlantSim::MoveToJar(Cut, Rules);
			Cut.SweatInside = 0.f; // and aired until the sweat is done
			Cut.bAired = true;
		}
		const float Weight = PlantSim::WeightGrams(Cut);
		Cut.DryGrams *= Weight > 0.f ? std::max(0.f, Grams) / Weight : 0.f;
		OutBatch = Cut;
		return true;
	}

	// ---- The name on the label

	bool WaitsForName(const std::string& GivenName, bool bOwnCross)
	{
		return bOwnCross && GivenName.empty();
	}

	const std::string& NameOnBag(const std::string& GivenName, const std::string& StrainName, const std::string& JarName, bool bFromStartingJar)
	{
		return bFromStartingJar ? JarName : GivenName.empty() ? StrainName : GivenName;
	}

	const std::string& NameOnSale(const std::string& GivenName, const std::string& StrainName, const std::string& JarName, bool bHarvested)
	{
		return NameOnBag(GivenName, StrainName, JarName, !bHarvested);
	}

	// ---- The phone buzzing again

	namespace
	{
		void Buzz(FPhone& Phone, const FPhoneRules& Rules, FMinute Now)
		{
			Phone.BuzzesLeft = Rules.RebuzzTimes;
			Phone.NextBuzz = Now + Rules.RebuzzMinutes;
		}
	}

	bool TextArrived(FPhone& Phone, const FPhoneRules& Rules, FMinute Now, bool bAsleep)
	{
		Phone.bLit = true;
		if (bAsleep)
		{
			return false;
		}
		Buzz(Phone, Rules, Now);
		return true;
	}

	bool WokeUp(FPhone& Phone, const FPhoneRules& Rules, FMinute Now)
	{
		if (!Phone.bLit)
		{
			return false;
		}
		Buzz(Phone, Rules, Now);
		return true;
	}

	bool BuzzesAgain(FPhone& Phone, const FPhoneRules& Rules, FMinute Now)
	{
		if (!Phone.bLit || Phone.BuzzesLeft <= 0 || Now < Phone.NextBuzz)
		{
			return false;
		}
		Phone.BuzzesLeft -= 1;
		Phone.NextBuzz = Now + Rules.RebuzzMinutes;
		return true;
	}

	void PickedUp(FPhone& Phone)
	{
		Phone.bLit = false;
		Phone.BuzzesLeft = 0;
	}

	void ThreadRead(FPhone& Phone, int UnreadLeft)
	{
		Phone.bLit = Phone.bLit && UnreadLeft > 0;
	}

	// ---- Bedtime, the night and passing out

	FHours HoursOf(const EconomySim::FRules& Selling, int PassOutHour)
	{
		FHours Hours;
		Hours.WakeUpHour = Selling.WakeUpHour;
		Hours.NightStartHour = Selling.NightStartHour;
		Hours.PassOutHour = PassOutHour;
		return Hours;
	}

	bool IsNight(FMinute Now, const FHours& Hours)
	{
		const int Hour = EconomySim::HourOf(Now);
		return Hour >= Hours.NightStartHour || Hour < Hours.WakeUpHour;
	}

	FMinute PassOutMinute(int WokeDay, const FHours& Hours)
	{
		return EconomySim::StartOfDay(WokeDay + 1) + static_cast<FMinute>(Hours.PassOutHour) * EconomySim::MinutesPerHour;
	}

	bool PassesOut(FMinute Now, int WokeDay, const FHours& Hours)
	{
		return Now >= PassOutMinute(WokeDay, Hours);
	}

	FMinute NextMorning(FMinute Now, const FHours& Hours)
	{
		const int Day = EconomySim::DayOf(Now);
		const int MorningOf = EconomySim::HourOf(Now) < Hours.WakeUpHour ? Day : Day + 1;
		return EconomySim::StartOfDay(MorningOf) + static_cast<FMinute>(Hours.WakeUpHour) * EconomySim::MinutesPerHour;
	}

	// ---- The closet: its door, the room's light and the lamp's dial

	namespace
	{
		void LetLightIn(FCloset& Closet, FMinute Now, const FWindow& Window)
		{
			Closet.bLitThisHour = Closet.bLitThisHour || (Closet.bDoorOpen && (Closet.bSwitchOn || IsDaylight(Now, Window)));
		}
	}

	bool IsDaylight(FMinute Now, const FWindow& Window)
	{
		const int Hour = EconomySim::HourOf(Now);
		return Hour >= Window.SunriseHour && Hour < Window.SunsetHour;
	}

	bool DialHasLampOn(const FCloset& Closet, int Hour)
	{
		if (Closet.LampOnHour == Closet.LampOffHour)
		{
			return true;
		}
		return Closet.LampOnHour < Closet.LampOffHour ? Hour >= Closet.LampOnHour && Hour < Closet.LampOffHour
			: Hour >= Closet.LampOnHour || Hour < Closet.LampOffHour;
	}

	bool TurnDial(FCloset& Closet, int OnHour, int OffHour, FMinute Now)
	{
		if (OnHour < 0 || OnHour >= PlantSim::HoursPerDay || OffHour < 0 || OffHour >= PlantSim::HoursPerDay)
		{
			return false;
		}
		const int Hour = EconomySim::HourOf(Now);
		const bool bWasOn = DialHasLampOn(Closet, Hour);
		Closet.LampOnHour = OnHour;
		Closet.LampOffHour = OffHour;
		Closet.bLitThisHour = Closet.bLitThisHour || bWasOn || DialHasLampOn(Closet, Hour);
		return true;
	}

	void SetClosetDoor(FCloset& Closet, bool bOpen, FMinute Now, const FWindow& Window)
	{
		Closet.bDoorOpen = bOpen;
		LetLightIn(Closet, Now, Window);
	}

	void SetRoomSwitch(FCloset& Closet, bool bOn, FMinute Now, const FWindow& Window)
	{
		Closet.bSwitchOn = bOn;
		LetLightIn(Closet, Now, Window);
	}

	FClosetHour TakeHour(FCloset& Closet, FMinute Now, const FWindow& Window)
	{
		const int Ended = (EconomySim::HourOf(Now) + PlantSim::HoursPerDay - 1) % PlantSim::HoursPerDay;
		const FClosetHour Hour{ DialHasLampOn(Closet, Ended), Closet.bLitThisHour };
		Closet.bLitThisHour = false;
		LetLightIn(Closet, Now, Window);
		return Hour;
	}

	// ---- The second seed packet

	bool SecondPacketIsHere(const FSecondPacket& Packet, FMinute Now)
	{
		return !Packet.Strain.empty() && Packet.SeedCount > 0
			&& Now >= EconomySim::StartOfDay(Packet.Day) + static_cast<FMinute>(Packet.Hour) * EconomySim::MinutesPerHour;
	}

	bool TakeSecondPacket(const FSecondPacket& Packet, FMinute Now, std::map<std::string, std::int32_t>& Seeds,
		std::map<std::string, std::int32_t>& Items)
	{
		if (!SecondPacketIsHere(Packet, Now) || Seeds.count(Packet.Strain) != 0)
		{
			return false;
		}
		Seeds[Packet.Strain] = Packet.SeedCount;
		if (!Packet.Gear.empty())
		{
			std::int32_t& Owned = Items[Packet.Gear];
			Owned = std::max(Owned, 1);
		}
		return true;
	}

	// ---- The day so far

	FDay FirstDay(FMinute Now)
	{
		FDay Today;
		Today.WokeDay = EconomySim::DayOf(Now);
		return Today;
	}

	bool RootsSoaked(const FPot& Pot, const PlantSim::FRules& Rules)
	{
		return Pot.bPlanted && Pot.Plant.RootWetness > Rules.WaterComfortMax;
	}

	void SeedPlanted(FDay& Today)
	{
		Today.TipBurnBefore = 0.f;
		Today.LegginessBefore = 0.f;
		Today.bWokeSoaked = false;
	}

	void Watered(FDay& Today)
	{
		Today.bWatered = true;
	}

	void PlantHourPassed(FDay& Today, std::uint32_t Events)
	{
		Today.bPlantDied = Today.bPlantDied || (Events & PlantSim::Event::Died) != 0;
	}

	void Heard(FDay& Today, const EconomySim::FEvent& Event)
	{
		if (Event.Type == EconomySim::EEventType::SaleCompleted)
		{
			Today.bShorted = Today.bShorted || Event.BagLine == EconomySim::ELine::LightBag;
		}
		else if (Event.Type == EconomySim::EEventType::BillPaid)
		{
			Today.bRentPaid = true;
		}
	}

	// ---- The summary's two lines

	const char* Situation(EPlantLine Line)
	{
		switch (Line)
		{
		case EPlantLine::PlantDied: return "Summary_PlantDied";
		case EPlantLine::NothingPlanted: return "Summary_NothingPlanted";
		case EPlantLine::PlantReady: return "Summary_PlantReady";
		case EPlantLine::PlantPastBest: return "Summary_PlantPastBest";
		case EPlantLine::Burned: return "Summary_Burned";
		case EPlantLine::FeedBurned: return "Summary_Trouble_FeedBurn";
		case EPlantLine::Soggy: return "Summary_Soggy";
		case EPlantLine::Thirsty: return "Summary_Thirsty";
		case EPlantLine::Stretching: return "Summary_Stretching";
		case EPlantLine::None: break;
		}
		return "";
	}

	const char* Situation(EMoneyLine Line)
	{
		switch (Line)
		{
		case EMoneyLine::PassedOut: return "Summary_PassedOut";
		case EMoneyLine::RentTomorrowCovered: return "Summary_RentTomorrowCovered";
		case EMoneyLine::RentTomorrow: return "Summary_RentTomorrow";
		case EMoneyLine::RentPaid: return "Summary_RentPaid";
		case EMoneyLine::Shorted: return "Summary_Shorted";
		case EMoneyLine::GoodDay: return "Summary_GoodDay";
		case EMoneyLine::MixedDay: return "Summary_MixedDay";
		case EMoneyLine::FirstDay: return "Summary_FirstDay";
		case EMoneyLine::NoSales: return "Summary_NoSales";
		case EMoneyLine::None: break;
		}
		return "";
	}

	const char* FixedRow(EPlantLine Line, int WokeDay)
	{
		if (Line != EPlantLine::NothingPlanted)
		{
			return nullptr;
		}
		return WokeDay == 1 ? "Narrator_Summary_NothingPlanted_01" : "Narrator_Summary_NothingPlanted_02";
	}

	bool NoPlant(const FPot& Pot)
	{
		return !Pot.bPlanted || Pot.Plant.Stage == PlantSim::EStage::Dead;
	}

	namespace
	{
		// Whether it is the food that burns the plant: the soil is too rich, and burns at least as hard as the lamp.
		bool FoodBurns(const FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp)
		{
			const float TooMuch = Pot.Plant.Feed - Rules.FeedComfortMax;
			if (!(TooMuch > 0.f))
			{
				return false;
			}
			const float FromFood = TooMuch / (Rules.FeedBurnMax - Rules.FeedComfortMax); // 1 at FeedBurnMax, as PlantSim burns
			const float Distance = Pot.LampCm - PlantSim::HeightCm(Pot.Plant, Strain, Rules);
			return FromFood >= PlantSim::LightAtCanopy(Lamp, true, Distance).Burn;
		}
	}

	EPlantLine PlantLine(const FDay& Today, const FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine)
	{
		const PlantSim::FPlant& Plant = Pot.Plant;
		if (Today.bPlantDied)
		{
			return EPlantLine::PlantDied;
		}
		if (NoPlant(Pot))
		{
			return Pot.SeedsLeft > 0 ? EPlantLine::NothingPlanted : EPlantLine::None;
		}
		if (Plant.Stage == PlantSim::EStage::Ripe)
		{
			return EPlantLine::PlantReady;
		}
		if (Plant.Stage == PlantSim::EStage::Overripe)
		{
			return EPlantLine::PlantPastBest;
		}
		if (Plant.TipBurn > Today.TipBurnBefore)
		{
			return bFeedBurnLine && FoodBurns(Pot, Strain, Rules, Lamp) ? EPlantLine::FeedBurned : EPlantLine::Burned;
		}
		// More water on a pot that was still soaked: one full pour can't do this, however early the day ends.
		if (Today.bWokeSoaked && Today.bWatered && RootsSoaked(Pot, Rules) && Plant.Water > Rules.WaterComfortMax)
		{
			return EPlantLine::Soggy;
		}
		if (Plant.Water < Rules.WaterComfortMin)
		{
			return EPlantLine::Thirsty;
		}
		const float Gap = Pot.LampCm - PlantSim::HeightCm(Plant, Strain, Rules);
		if (Plant.Legginess > Today.LegginessBefore && Gap > Lamp.BestDistanceCm)
		{
			return EPlantLine::Stretching;
		}
		return EPlantLine::None;
	}

	EPlantLine TakePlantLine(FDay& Today, const FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine)
	{
		const EPlantLine Line = PlantLine(Today, Pot, Strain, Rules, Lamp, bFeedBurnLine);
		Today.bPlantDied = false;
		Today.TipBurnBefore = Pot.Plant.TipBurn;
		Today.LegginessBefore = Pot.Plant.Legginess;
		return Line;
	}

	EPlantLine TakeClosetLine(FDay& Today, const std::vector<FPot>& Pots, const std::vector<PlantSim::FStrain>& Strains, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine, std::size_t& OutPot)
	{
		// How much a line matters, the most first.
		const EPlantLine Order[] = { EPlantLine::PlantDied, EPlantLine::Thirsty, EPlantLine::PlantPastBest, EPlantLine::PlantReady, EPlantLine::FeedBurned,
			EPlantLine::Burned, EPlantLine::Soggy, EPlantLine::Stretching, EPlantLine::NothingPlanted, EPlantLine::None };
		const auto RankOf = [&Order](EPlantLine Line) { return std::find(std::begin(Order), std::end(Order), Line) - std::begin(Order); };

		OutPot = 0;
		EPlantLine Best = EPlantLine::None;
		float TipBurn = 0.f;
		float Legginess = 0.f;
		const bool bAnyPlanted = std::any_of(Pots.begin(), Pots.end(), [](const FPot& Pot) { return !NoPlant(Pot); }); // a dead one isn't growing
		for (std::size_t Index = 0; Index < Pots.size() && Index < Strains.size(); ++Index)
		{
			EPlantLine Line = PlantLine(Today, Pots[Index], Strains[Index], Rules, Lamp, bFeedBurnLine);
			if (bAnyPlanted && Line == EPlantLine::NothingPlanted)
			{
				Line = EPlantLine::None; // an empty pot beside a growing plant is nothing to say
			}
			// Every pot says a death, so the words are about the pot the dead plant is in.
			const bool bTheDeadOne = Line == EPlantLine::PlantDied && Pots[Index].bPlanted && Pots[Index].Plant.Stage == PlantSim::EStage::Dead;
			if (Index == 0 || RankOf(Line) < RankOf(Best) || bTheDeadOne)
			{
				Best = Line;
				OutPot = Index;
			}
			if (Pots.size() == 1 || !NoPlant(Pots[Index])) // a dead plant's damage mustn't hide another's
			{
				TipBurn = std::max(TipBurn, Pots[Index].Plant.TipBurn);
				Legginess = std::max(Legginess, Pots[Index].Plant.Legginess);
			}
		}
		Today.bPlantDied = false;
		Today.TipBurnBefore = TipBurn;
		Today.LegginessBefore = Legginess;
		return Best;
	}

	EMoneyLine MoneyLine(const FDay& Today, bool bPassedOut, bool bNoPlant, const EconomySim::FEconomy& Economy,
		const EconomySim::FSetup& Setup)
	{
		const EconomySim::FDayLedger& Day = Economy.Yesterday;
		if (bPassedOut)
		{
			return EMoneyLine::PassedOut;
		}
		// The first bill is the rent.
		if (!Economy.Bills.empty() && !Setup.Bills.empty() && Economy.Bills[0].NextDueDay - Day.Day == 1)
		{
			return Day.CashAtEnd >= Setup.Bills[0].Amount ? EMoneyLine::RentTomorrowCovered : EMoneyLine::RentTomorrow;
		}
		if (Today.bRentPaid)
		{
			return EMoneyLine::RentPaid;
		}
		if (Today.bShorted)
		{
			return EMoneyLine::Shorted;
		}
		if (Day.BagsSold > 0 && (Day.Day > 1 || bNoPlant))
		{
			return Day.CustomersLost > 0 ? EMoneyLine::MixedDay : EMoneyLine::GoodDay;
		}
		if (!bNoPlant) // the other two lines are about a plant that grew
		{
			return Day.Day == 1 ? EMoneyLine::FirstDay : EMoneyLine::NoSales;
		}
		return EMoneyLine::None;
	}

	FDay NextDay(const FDay& Today, int WokeDay, bool bRootsSoaked)
	{
		FDay Tomorrow;
		Tomorrow.WokeDay = WokeDay;
		Tomorrow.TipBurnBefore = Today.TipBurnBefore;
		Tomorrow.LegginessBefore = Today.LegginessBefore;
		Tomorrow.bWokeSoaked = bRootsSoaked;
		Tomorrow.bPlantDied = Today.bPlantDied;
		return Tomorrow;
	}

	// ---- For the debug room

	namespace
	{
		std::string Clock(FMinute Minute)
		{
			char Text[48];
			std::snprintf(Text, sizeof(Text), "day %d, %02d:%02d", EconomySim::DayOf(Minute), EconomySim::HourOf(Minute),
				static_cast<int>(Minute % EconomySim::MinutesPerHour));
			return Text;
		}
	}

	std::vector<std::string> LookLines(const FDay& Today, const FPhone& Phone, const FPot& Pot, FMinute Now, const FHours& Hours,
		const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, bool bFeedBurnLine)
	{
		std::vector<std::string> Lines;
		Lines.push_back("Day: it is " + Clock(Now) + (IsNight(Now, Hours) ? " (night)" : " (day)") + ", awake since day " + std::to_string(Today.WokeDay)
			+ ". Passes out at " + Clock(PassOutMinute(Today.WokeDay, Hours)) + ". A sleep now ends at " + Clock(NextMorning(Now, Hours)) + ".");
		Lines.push_back(!Phone.bLit ? std::string("Phone: dark.")
			: Phone.BuzzesLeft > 0 ? "Phone: lit, buzzes again at " + Clock(Phone.NextBuzz) + " (" + std::to_string(Phone.BuzzesLeft) + " left)."
			: std::string("Phone: lit, and done buzzing."));
		const EPlantLine Line = PlantLine(Today, Pot, Strain, Rules, Lamp, bFeedBurnLine);
		Lines.push_back(std::string("Summary: the plant line now would be ") + (Line == EPlantLine::None ? "nothing" : Situation(Line))
			+ (Today.bWatered ? ". Watered today" : ". Not watered today") + (Today.bWokeSoaked ? ", woke soaked" : "") + (Today.bShorted ? ", a light bag" : "")
			+ (Today.bRentPaid ? ", rent paid" : "") + ".");
		return Lines;
	}
}
