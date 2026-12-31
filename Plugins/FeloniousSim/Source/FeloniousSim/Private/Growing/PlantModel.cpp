// The plant growth model, in plain C++. See PlantModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Growing/PlantModel.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>

namespace PlantSim
{
	namespace
	{
		// Numbers from outside the model (a pour, a lamp, a trim score) go through this
		// first. "Not a number" and infinity never equal anything and slip past every
		// comparison, so one of them kept in the plant would break it, and its save, for good.
		bool IsReal(float Value)
		{
			return std::isfinite(Value);
		}

		float Clamp01(float Value)
		{
			return Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value);
		}

		float AtLeast(float Value, float Floor)
		{
			return Value < Floor ? Floor : Value;
		}

		float Mix(float From, float To, float Share)
		{
			return From + (To - From) * Share;
		}

		float Smaller(float A, float B)
		{
			return A < B ? A : B;
		}

		float Larger(float A, float B)
		{
			return A > B ? A : B;
		}

		// 0 at From, 1 at To, straight in between. Works whichever way round From and To are.
		float Ramp(float Value, float From, float To)
		{
			if (From == To)
			{
				return Value >= To ? 1.f : 0.f;
			}
			return Clamp01((Value - From) / (To - From));
		}

		// Splits a stretch of biological hours into steps of at most one hour, so a fast
		// biology speed can't jump past a stage change or a threshold.
		int StepsFor(float BioHours)
		{
			const int Steps = static_cast<int>(std::ceil(BioHours));
			return Steps < 1 ? 1 : Steps;
		}

		bool IsFloweringStage(EStage Stage)
		{
			return Stage == EStage::Flowering || Stage == EStage::Ripe || Stage == EStage::Overripe;
		}

		void ChangeStage(FPlant& Plant, EStage NewStage)
		{
			Plant.Stage = NewStage;
			Plant.StageHours = 0.f;
			Plant.NightHours = 0;
		}

		void RecordLight(FPlant& Plant, float Intensity)
		{
			Plant.LightHistory[Plant.LightHistoryNext] = AtLeast(Intensity, 0.f);
			Plant.LightHistoryNext = (Plant.LightHistoryNext + 1) % HoursPerDay;
			if (Plant.LightHoursRecorded < HoursPerDay)
			{
				++Plant.LightHoursRecorded;
			}
		}

		// The longest run of dark hours in the last day. The day is counted as a ring, so a night
		// that starts before midnight and ends after it is one night. That also joins the newest
		// hours to the oldest, so just after the lamp's timing changes, the ends of two nights can
		// count as one. Any timing that repeats daily is judged exactly.
		int LongestNightLastDay(const FPlant& Plant)
		{
			int Longest = 0;
			int Run = 0;
			// Twice round the ring joins the end to the start; an all-dark day is still one day long.
			for (int Step = 0; Step < 2 * HoursPerDay; ++Step)
			{
				Run = Plant.LightHistory[Step % HoursPerDay] > 0.f ? 0 : Run + 1;
				Longest = Run > Longest ? Run : Longest;
			}
			return Longest < HoursPerDay ? Longest : HoursPerDay;
		}

		// The unbroken dark hours that make a whole night. The plant's record is 24 hours long, and
		// a night that fills it can't be told from a longer one, so 23 is the most that is asked.
		float WholeNightHours(const FRules& Rules)
		{
			const float Asked = static_cast<float>(HoursPerDay) - Rules.FlowerTriggerLightHours;
			const float Most = static_cast<float>(HoursPerDay - 1);
			return Asked < Most ? Asked : Most;
		}

		// The count a plant starts flowering with, so that on 12 and 12, and after the first night on
		// any steady timer, every night is
		// judged the hour it ends. A plant that starts in the dark is judged the hour that night
		// would be whole; one that starts in the light counts on from the last whole night on its
		// record. With none on record it waits: its count starts when a night becomes whole, or
		// with the first light it sees as a flowering plant.
		int NightHoursAtFloweringStart(const FPlant& Plant, const FRules& Rules)
		{
			const float Whole = WholeNightHours(Rules);
			const int Run = DarkHoursNow(Plant);
			if (static_cast<float>(Run) >= Whole)
			{
				return 0;
			}
			if (Run > 0)
			{
				return HoursPerDay - static_cast<int>(std::ceil(Whole)) + Run;
			}
			int Dark = 0;
			for (int Ago = 0; Ago < Plant.LightHoursRecorded; ++Ago)
			{
				const int Hour = (Plant.LightHistoryNext + 2 * HoursPerDay - 1 - Ago) % HoursPerDay;
				Dark = Plant.LightHistory[Hour] > 0.f ? 0 : Dark + 1;
				if (static_cast<float>(Dark) >= Whole)
				{
					return Ago - Dark + 1; // that night's last hour was this long ago
				}
			}
			return NightHoursWaiting;
		}

		// How fast buds fill for a plant whose night trouble is full: only a whole night, which
		// brings the trouble down, ends it. Picking the male flowers off doesn't.
		float NightBudGrowth(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
		{
			return Plant.NightTrouble >= 1.f && BrokenNightGain(Strain, Rules) > 0.f ? Clamp01(Rules.FullNightTroubleBudGrowth) : 1.f;
		}

		// The share of a day's bud growth a plant still makes: a seeded one puts the rest into seeds.
		// With genes, the strain the model is given already says so (StrainGenetics.h). Without them,
		// the plant's own open male flowers say it here.
		float BudShare(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
		{
			const bool bSeededItself = HasOpenMaleFlowers(Plant) && BrokenNightGain(Strain, Rules) > 0.f;
			return Clamp01(Strain.BudGrowthShare) * (bSeededItself ? Clamp01(Rules.OpenMaleFlowersBudGrowth) : 1.f);
		}

		// Male flowers swell every in-game hour until they open, whatever the lamp does now.
		void SwellMaleFlowers(FPlant& Plant, const FRules& Rules, std::uint32_t& Events)
		{
			if (!Plant.bMaleFlowers || Plant.MaleFlowersOpen >= 1.f)
			{
				// A save may hold any number; past open is open.
				Plant.MaleFlowersOpen = Plant.bMaleFlowers ? 1.f : Plant.MaleFlowersOpen;
				return;
			}
			const float OpenHours = Rules.MaleFlowersOpenGameDays * static_cast<float>(HoursPerDay);
			Plant.MaleFlowersOpen = OpenHours > 0.f ? AtLeast(Plant.MaleFlowersOpen, 0.f) + 1.f / OpenHours : 1.f;
			// Hourly steps of a share don't add up to exactly 1.
			if (Plant.MaleFlowersOpen >= 1.f - 1e-4f)
			{
				Plant.MaleFlowersOpen = 1.f;
				Events |= Event::MaleFlowersOpened;
			}
		}

		// Broken nights, once per in-game hour for a flowering plant. A whole night is an unbroken
		// dark stretch of 24 minus FlowerTriggerLightHours hours. Each one the plant completes is a
		// good night. When 24 hours pass after a whole night without the next one being completed,
		// that was a broken night, and so is every further 24 hours without one. Nights are told
		// apart by when they end, so one short night counts once, wherever in the day it falls.
		// The count starts as NightHoursAtFloweringStart says. A whole night that ends later than
		// the last one did leaves more than 24 hours between them, so an uneven timer counts too.
		void TendNights(FPlant& Plant, const FStrain& Strain, const FRules& Rules, std::uint32_t& Events)
		{
			if (!(BrokenNightGain(Strain, Rules) > 0.f))
			{
				return;
			}
			const float Whole = WholeNightHours(Rules);
			const int Run = DarkHoursNow(Plant);
			if (static_cast<float>(Run) >= Whole)
			{
				// It is a good night the hour it becomes whole; a longer one doesn't count again.
				if (static_cast<float>(Run - 1) < Whole)
				{
					Events |= NightPassed(Plant, Strain, Rules, false);
				}
				Plant.NightHours = 0;
			}
			else if (Run == Plant.LightHoursRecorded)
			{
				// All the plant has on record is this dark stretch (a plant with no day of light
				// behind it, as an old or damaged save can hold), so how long the night has been is
				// unknown. It waits like a plant that has just started flowering.
				Plant.NightHours = NightHoursWaiting;
			}
			else if (Plant.NightHours < 0)
			{
				// Still in the night it started flowering in: the count starts with this lit hour.
				Plant.NightHours = Run == 0 ? 1 : NightHoursWaiting;
			}
			else if (++Plant.NightHours >= HoursPerDay)
			{
				Plant.NightHours = 0;
				Events |= NightPassed(Plant, Strain, Rules, true);
			}
		}

		// The light of the brightest hours on record, as many as Hours says; a part of an hour
		// counts for its part.
		float LightOfBrightest(const FPlant& Plant, float Hours)
		{
			float Lit[HoursPerDay] = {};
			std::copy_n(Plant.LightHistory, Plant.LightHoursRecorded, Lit);
			std::sort(Lit, Lit + Plant.LightHoursRecorded, std::greater<float>());
			float Sum = 0.f;
			for (int Hour = 0; Hour < Plant.LightHoursRecorded; ++Hour)
			{
				Sum += Lit[Hour] * Clamp01(Hours - static_cast<float>(Hour));
			}
			return Sum;
		}

		// How many of the hours on record count towards a day's light. After a whole day, all of them.
		// On the first day a new plant is allowed one night: a seed planted at dusk has had no day yet,
		// and its dark hours say nothing about its lamp. Dark hours up to the dark part of a flowering
		// day are left out, room light through an open door among them; dark past that is counted.
		// Nothing counted means there is no day to judge yet.
		float FirstDayHours(const FPlant& Plant, const FRules& Rules)
		{
			if (Plant.LightHoursRecorded >= HoursPerDay)
			{
				return static_cast<float>(Plant.LightHoursRecorded);
			}
			int Dark = 0;
			for (int Hour = 0; Hour < Plant.LightHoursRecorded; ++Hour)
			{
				Dark += Plant.LightHistory[Hour] <= AtLeast(Rules.RoomLightLevel, 0.f) ? 1 : 0;
			}
			const float OneNight = AtLeast(static_cast<float>(HoursPerDay) - Rules.FlowerLightHours, 0.f);
			return static_cast<float>(Plant.LightHoursRecorded) - Smaller(static_cast<float>(Dark), OneNight);
		}

		// The day's light against what counts as a full day for this stage, 0 to 1.
		float DailyLight(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
		{
			const float Counted = FirstDayHours(Plant, Rules);
			if (Counted <= 0.f)
			{
				return 0.f;
			}
			float Sum = 0.f;
			int Lit = 0;
			for (int Hour = 0; Hour < Plant.LightHoursRecorded; ++Hour)
			{
				Sum += Plant.LightHistory[Hour];
				Lit += Plant.LightHistory[Hour] > 0.f ? 1 : 0;
			}
			// A plant that flowers by light makes no bud from long days: by the books it goes back
			// to leaf. The game has no way back, so the hours past a flowering day grow nothing.
			if (Strain.FloweringType == EFloweringType::Photoperiod && IsFloweringStage(Plant.Stage)
				&& static_cast<float>(Lit) > Rules.FlowerLightHours)
			{
				Sum = LightOfBrightest(Plant, Rules.FlowerLightHours);
			}
			// On the first day, scale what has been seen so far up to a whole day.
			Sum *= static_cast<float>(HoursPerDay) / Counted;

			const float FullDay = IsFloweringStage(Plant.Stage) ? Rules.FlowerLightHours : Rules.VegLightHours;
			return FullDay > 0.f ? Clamp01(Sum / FullDay) : 0.f;
		}

		float WaterScore(const FPlant& Plant, const FRules& Rules)
		{
			const float DrySide = Ramp(Plant.Water, Rules.WaterWiltPoint, Rules.WaterComfortMin);
			const float Soak = Ramp(Plant.RootWetness, Rules.WaterComfortMax, 1.f);
			const float WetSide = Mix(1.f, Rules.WaterSoggyScore, Soak);
			return Smaller(DrySide, WetSide);
		}

		float FeedBurn(const FPlant& Plant, const FRules& Rules)
		{
			return Plant.Feed > Rules.FeedComfortMax ? Ramp(Plant.Feed, Rules.FeedComfortMax, Rules.FeedBurnMax) : 0.f;
		}

		float FeedScore(const FPlant& Plant, const FRules& Rules)
		{
			if (Plant.Feed < Rules.FeedComfortMin)
			{
				return Mix(Rules.FeedStarvedScore, 1.f, Ramp(Plant.Feed, 0.f, Rules.FeedComfortMin));
			}
			return 1.f - FeedBurn(Plant, Rules);
		}

		float Hunger(const FPlant& Plant, const FRules& Rules)
		{
			return Plant.Feed < Rules.FeedComfortMin ? 1.f - Ramp(Plant.Feed, 0.f, Rules.FeedComfortMin) : 0.f;
		}

		// 1 when there is enough light to live on, falling to 0 in darkness.
		float LightStarvationScore(float Daily, const FRules& Rules)
		{
			return Rules.LightStarvationBelow > 0.f ? Ramp(Daily, 0.f, Rules.LightStarvationBelow) : 1.f;
		}

		// The ripe window as a share of flowering, the unit ripeness counts in.
		float RipeWindow(const FStrain& Strain)
		{
			return Strain.FloweringDays > 0.f ? Strain.RipeWindowDays / Strain.FloweringDays : 0.f;
		}

		// Share of the resin heads gone amber at this ripeness, 1 or more: half by the end of
		// the window. The loupe shows this and the potency falls by it, so it can't mislead.
		float AmberShareAt(float Ripe, float Window)
		{
			return Window > 0.f ? Clamp01(0.5f * (Ripe - 1.f) / Window) : 1.f;
		}

		// Share of the strain's potency kept, by when the plant is cut.
		float RipenessPotencyShare(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
		{
			const float Ripe = Ripeness(Plant, Strain, Rules);
			const float Window = RipeWindow(Strain);
			if (Ripe < 1.f)
			{
				return Mix(Rules.EarlyHarvestPotency, 1.f, Clamp01(Ripe));
			}
			float Share = 1.f;
			if (Ripe > 1.f + Window)
			{
				const float DaysPastWindow = (Ripe - 1.f - Window) * Strain.FloweringDays;
				Share = Clamp01(1.f - Rules.OverripePotencyLossPerDay * DaysPastWindow);
			}
			return Clamp01(Share - Rules.AmberPotencyLoss * AmberShareAt(Ripe, Window));
		}

		// One step of biological time: stages, frame and buds.
		void GrowBiologically(FPlant& Plant, const FStrain& Strain, const FRules& Rules, float Hours,
			float Daily, float FrameCare, float BudCare, std::uint32_t& Events)
		{
			Plant.AgeHours += Hours;
			Plant.StageHours += Hours;

			const float Day = static_cast<float>(HoursPerDay);
			const EStage Stage = Plant.Stage;

			// The frame of stems and leaves fills out from sprouting until the plant is ripe.
			if (Stage == EStage::Seedling || Stage == EStage::Vegetative || Stage == EStage::Flowering)
			{
				Plant.Frame += Strain.FrameGrowthPerDay * FrameCare * Plant.Frame * (1.f - Plant.Frame) * Hours / Day;
				Plant.Frame = Clamp01(Plant.Frame);

				// Legginess is the plant's average shortage of light while it grew.
				const float Shortage = 1.f - Daily;
				Plant.Legginess = (Plant.Legginess * Plant.GrowthHours + Shortage * Hours) / (Plant.GrowthHours + Hours);
				Plant.GrowthHours += Hours;
			}

			// Buds put on weight through flowering and the ripe window, then stop.
			if (Stage == EStage::Flowering || Stage == EStage::Ripe)
			{
				const float FloweringHours = Strain.FloweringDays * Day;
				if (FloweringHours > 0.f)
				{
					const float Creep = Stage == EStage::Ripe ? 1.f - Clamp01(Rules.RipeBudGrowthLoss) : 1.f;
					Plant.BudGrams += Strain.MaxDryYieldGrams * BudShare(Plant, Strain, Rules) * Clamp01(Plant.Frame) * BudCare * Creep
						* NightBudGrowth(Plant, Strain, Rules) * Hours / FloweringHours;
				}
				Plant.FlowerStatHours += Hours;
				Plant.FlowerCareSum += BudCare * Hours;
				Plant.FlowerStressSum += Plant.Stress * Hours;
				Plant.FlowerLightSum += Daily * Hours;
			}

			if (IsFloweringStage(Stage) && Strain.FloweringDays > 0.f)
			{
				Plant.FlowerProgress += Hours / (Strain.FloweringDays * Day);
			}

			// Stage changes.
			switch (Stage)
			{
			case EStage::Seed:
				if (Plant.StageHours >= Strain.GerminationDays * Day)
				{
					ChangeStage(Plant, EStage::Seedling);
					Plant.Frame = Rules.SeedlingStartFrame;
					Events |= Event::StageChanged;
				}
				break;
			case EStage::Seedling:
				if (Plant.StageHours >= Strain.SeedlingDays * Day)
				{
					ChangeStage(Plant, EStage::Vegetative);
					Events |= Event::StageChanged;
				}
				break;
			case EStage::Vegetative:
				if (Plant.StageHours >= Strain.VegDays * Day)
				{
					const bool bLongNight = Plant.LightHoursRecorded >= HoursPerDay
						&& static_cast<float>(LongestNightLastDay(Plant)) >= HoursPerDay - Rules.FlowerTriggerLightHours;
					if (Strain.FloweringType == EFloweringType::Autoflower || bLongNight)
					{
						ChangeStage(Plant, EStage::Flowering);
						if (BrokenNightGain(Strain, Rules) > 0.f)
						{
							Plant.NightHours = NightHoursAtFloweringStart(Plant, Rules);
						}
						Events |= Event::StageChanged;
					}
				}
				break;
			case EStage::Flowering:
				if (Ripeness(Plant, Strain, Rules) >= 1.f)
				{
					ChangeStage(Plant, EStage::Ripe);
					Events |= Event::StageChanged;
				}
				break;
			case EStage::Ripe:
			{
				if (Ripeness(Plant, Strain, Rules) >= 1.f + RipeWindow(Strain))
				{
					ChangeStage(Plant, EStage::Overripe);
					Events |= Event::StageChanged;
				}
				break;
			}
			case EStage::Overripe:
			case EStage::Dead:
				break;
			}
		}

		float MoistureForProgress(float Progress, const FRules& Rules)
		{
			if (Progress <= 1.f)
			{
				return Mix(Rules.WetMoisture, Rules.DryMoisture, Clamp01(Progress));
			}
			return Larger(Rules.MinMoisture, Rules.DryMoisture - (Progress - 1.f) * (Rules.DryMoisture - Rules.MinMoisture));
		}

		// Days on the line at speed 1 for this batch's buds, and for this batch as it dried.
		float LineDryDays(const FBatch& Batch, const FRules& Rules)
		{
			return Rules.IdealDryDays * AtLeast(Batch.Thickness, 0.1f);
		}

		// How gentle a dry that took this many days was, 0 to 1. Fat buds are allowed longer.
		float GentleDry(const FBatch& Batch, const FRules& Rules, float DaysToDry)
		{
			return Ramp(DaysToDry, 0.f, Rules.HarshDryDays * AtLeast(Batch.Thickness, 0.1f));
		}

		// How far a batch's drying has got, and the hours it would have taken. What a jar has aired
		// out of the buds beyond that counts as time on the line.
		void DrySoFar(const FBatch& Batch, const FRules& Rules, float& OutProgress, float& OutHours)
		{
			OutProgress = AtLeast(Batch.DryProgress, 0.f);
			OutHours = Batch.DryingHours;
			const float Span = Rules.WetMoisture - Rules.DryMoisture;
			const float Aired = Span > 0.f ? Clamp01((Rules.WetMoisture - Batch.Moisture) / Span) : 0.f;
			if (Aired > OutProgress)
			{
				OutHours += (Aired - OutProgress) * LineDryDays(Batch, Rules) * static_cast<float>(HoursPerDay);
				OutProgress = Aired;
			}
		}

		// Where there is a rail quicker than the line, jarring or selling before the buds are dry
		// mustn't dodge what the rush costs: a batch that isn't judged yet is taken as if the whole
		// dry went at its pace so far.
		float GentleSoFar(const FBatch& Batch, const FRules& Rules)
		{
			if (Batch.DaysToDry >= 0.f || !(Rules.RailDryingSpeed > 1.f))
			{
				return 1.f;
			}
			float Progress = 0.f;
			float Hours = 0.f;
			DrySoFar(Batch, Rules, Progress, Hours);
			if (!(Progress > 0.f) || !(Hours > 0.f))
			{
				return 1.f;
			}
			return GentleDry(Batch, Rules, Hours / static_cast<float>(HoursPerDay) / Progress);
		}

		// The share of a batch's smell that is left, counting what a rush so far will cost it.
		float AromaShare(const FBatch& Batch, const FRules& Rules)
		{
			const float Gentle = GentleSoFar(Batch, Rules);
			return Clamp01(Batch.AromaKeep) * (Gentle < 1.f ? Mix(Rules.FastDryAromaKeep, 1.f, Gentle) : 1.f);
		}

		float SmoothnessFromDrying(const FBatch& Batch, const FRules& Rules)
		{
			if (Batch.DrySmoothnessScore >= 0.f)
			{
				return Batch.DrySmoothnessScore;
			}
			// Never went through drying but already dry enough to sell: rules where the
			// harvest comes off dry (demo version one) count it as a good dry.
			return Batch.Moisture <= Rules.SellableMaxMoisture ? Rules.DrySmoothness * GentleSoFar(Batch, Rules) : 0.f;
		}
	}

	bool IsUsableLamp(const FLamp& Lamp, float HeightAboveSoilCm)
	{
		return IsReal(Lamp.LightOutput) && IsReal(Lamp.BestDistanceCm)
			&& IsReal(Lamp.BurnDistanceCm) && IsReal(HeightAboveSoilCm);
	}

	namespace
	{
		// The number of the highest notch, or 0 for gear that doesn't hang and a chain with no travel.
		float TopNotchOf(const FLampChain& Chain)
		{
			constexpr float SmallestNotchCm = 0.1f;
			if (!(Chain.NotchCm >= SmallestNotchCm))
			{
				return 0.f;
			}
			const float TopNotch = std::floor((Chain.HighestCm - Chain.LowestCm) / Chain.NotchCm + 0.01f);
			return IsReal(TopNotch) && TopNotch >= 1.f ? TopNotch : 0.f;
		}
	}

	int LampStartNotch(const FLampChain& Chain, float LeftAtCm)
	{
		const float TopNotch = TopNotchOf(Chain);
		if (!(TopNotch >= 1.f))
		{
			return 0;
		}
		const float HangsAtCm = IsReal(LeftAtCm) && LeftAtCm > 0.f ? LeftAtCm : Chain.StartCm;
		const float Notch = IsReal(HangsAtCm) ? std::round((HangsAtCm - Chain.LowestCm) / Chain.NotchCm) : 0.f;
		return static_cast<int>(Smaller(AtLeast(Notch, 0.f), TopNotch));
	}

	float LampHeightAfter(const FLampChain& Chain, float HangsAtCm, int Notches)
	{
		const float TopNotch = TopNotchOf(Chain);
		if (!(TopNotch >= 1.f))
		{
			return HangsAtCm;
		}
		const float Notch = static_cast<float>(LampStartNotch(Chain, HangsAtCm)) + static_cast<float>(Notches);
		return Chain.LowestCm + Smaller(AtLeast(Notch, 0.f), TopNotch) * Chain.NotchCm;
	}

	FLight LightAtCanopy(const FLamp& Lamp, bool bLampOn, float DistanceCm)
	{
		FLight Light;
		// A lamp or a distance that isn't a real number gives no light, the same as switched off.
		if (!bLampOn || !IsUsableLamp(Lamp, DistanceCm) || Lamp.LightOutput <= 0.f)
		{
			return Light;
		}
		const float Distance = AtLeast(DistanceCm, 0.f);
		if (Distance <= Lamp.BestDistanceCm || Distance <= 0.f)
		{
			Light.Intensity = Lamp.LightOutput;
		}
		else
		{
			const float Ratio = Lamp.BestDistanceCm / Distance;
			Light.Intensity = Lamp.LightOutput * Ratio * Ratio;
		}
		if (Lamp.BurnDistanceCm > 0.f && Distance < Lamp.BurnDistanceCm)
		{
			Light.Burn = Clamp01((Lamp.BurnDistanceCm - Distance) / Lamp.BurnDistanceCm);
		}
		return Light;
	}

	FPlant NewPlant(const FRules& Rules)
	{
		FPlant Plant;
		Plant.Water = Clamp01(Rules.StartWater);
		Plant.RootWetness = Plant.Water;
		Plant.Feed = AtLeast(Rules.StartFeed, 0.f);
		return Plant;
	}

	void RollRipening(FPlant& Plant, const FRules& Rules, float Roll)
	{
		if (!(Rules.RipeningSpreadGameHours > 0.f || Rules.HairsSpreadGameHours > 0.f))
		{
			return;
		}
		Plant.RipenShift = IsReal(Roll) ? 2.f * Clamp01(Roll) - 1.f : 0.f;
	}

	float Ripeness(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		if (Plant.RipenShift == 0.f || !(Strain.FloweringDays > 0.f))
		{
			return Plant.FlowerProgress;
		}
		// A save may hold any number; a seed is at most the whole spread early or late.
		const float Shift = IsReal(Plant.RipenShift) ? Larger(-1.f, Smaller(Plant.RipenShift, 1.f)) : 0.f;
		const float Hours = Shift * Rules.RipeningSpreadGameHours;
		return Plant.FlowerProgress - Hours * Rules.BiologySpeed / (Strain.FloweringDays * static_cast<float>(HoursPerDay));
	}

	namespace
	{
		// -1 to 1: how early or late this seed's hairs run. It is the seed's own roll, scrambled so
		// that the hairs don't follow how early the seed ripens, and so nothing new has to be saved.
		float HairShift(const FPlant& Plant)
		{
			if (Plant.RipenShift == 0.f || !IsReal(Plant.RipenShift))
			{
				return 0.f;
			}
			std::uint32_t Bits = 0;
			std::memcpy(&Bits, &Plant.RipenShift, sizeof(Bits));
			Bits ^= Bits >> 16;
			Bits *= 0x85ebca6bu;
			Bits ^= Bits >> 13;
			Bits *= 0xc2b2ae35u;
			Bits ^= Bits >> 16;
			return static_cast<float>(Bits >> 8) / 8388608.f - 1.f;
		}

		// How far along the hairs are: the seed's ripeness, run early or late by its hair roll.
		float HairRipeness(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
		{
			const float Ripe = Ripeness(Plant, Strain, Rules);
			if (!(Strain.FloweringDays > 0.f))
			{
				return Ripe;
			}
			const float Hours = HairShift(Plant) * Rules.HairsSpreadGameHours;
			return Ripe - Hours * Rules.BiologySpeed / (Strain.FloweringDays * static_cast<float>(HoursPerDay));
		}
	}

	std::uint32_t AdvanceGameHour(FPlant& Plant, const FStrain& Strain, const FRules& Rules, const FLight& InLight,
		const FSurroundings& Surroundings)
	{
		const float Day = static_cast<float>(HoursPerDay);
		std::uint32_t Events = Event::None;

		// Surroundings that aren't real numbers count as none at all.
		const float WaterUse = IsReal(Surroundings.WaterUse) ? AtLeast(Surroundings.WaterUse, 0.f) : 1.f;

		// The soil keeps drying even around a dead plant.
		if (Plant.Stage == EStage::Dead)
		{
			Plant.Water = Clamp01(Plant.Water - Rules.SoilDryingPerGameDay * WaterUse / Day);
			return Events;
		}

		// Light that isn't a real number counts as none, so it can't reach the light history.
		const FLight Light = IsReal(InLight.Intensity) && IsReal(InLight.Burn) ? InLight : FLight{};

		const bool bWasThirsty = Plant.Water < Rules.WaterComfortMin;
		const bool bWasHungry = Plant.Feed < Rules.FeedComfortMin;
		const bool bIsSeed = Plant.Stage == EStage::Seed;

		// Light follows the in-game clock. Room light that got in while the lamp was off is on the
		// record too, at a level far too low to grow on: a plant can't tell it from a lamp.
		RecordLight(Plant, Light.Intensity > 0.f || !Surroundings.bRoomLight ? Light.Intensity : Rules.RoomLightLevel);
		const float Daily = DailyLight(Plant, Strain, Rules);
		Plant.LastDailyLight = Daily;

		// Water, food, stress and health run on in-game time, whatever the biology speed.
		Plant.Water = Clamp01(Plant.Water - (Rules.SoilDryingPerGameDay + Strain.WaterUsePerGameDay * Plant.Frame) * WaterUse / Day);
		if (Rules.SoggyAverageGameHours > 0.f)
		{
			Plant.RootWetness += (Plant.Water - Plant.RootWetness) * Clamp01(1.f / Rules.SoggyAverageGameHours);
		}

		const float WaterOk = WaterScore(Plant, Rules);
		const float FoodOk = bIsSeed ? 1.f : FeedScore(Plant, Rules);
		// A new plant in its first night has had no day to be judged on yet.
		const bool bNoDayYet = FirstDayHours(Plant, Rules) <= 0.f;
		const float Starving = bIsSeed || bNoDayYet ? 1.f : LightStarvationScore(Daily, Rules);
		const float LampBurn = bIsSeed ? 0.f : Clamp01(Light.Burn);
		const float Condition = bIsSeed || !IsReal(Surroundings.Condition) ? 1.f : Clamp01(Surroundings.Condition);
		Plant.LastWaterScore = WaterOk;
		Plant.LastFeedScore = FoodOk;

		// Care for the frame doesn't need bright light, only enough to live on.
		// Buds grow with the light they get.
		// Whatever is most wrong sets the pace, heat, pests and mold included.
		const float FrameCare = Smaller(Smaller(Smaller(WaterOk, FoodOk), Starving), Condition) * Plant.Health;
		const float BudCare = Daily * Smaller(Smaller(WaterOk, FoodOk), Condition) * Plant.Health;

		Plant.Feed = Smaller(AtLeast(Plant.Feed - Strain.FeedUsePerGameDay * Rules.FeedUseMultiplier * Plant.Frame * BudCare / Day, 0.f), MostSoilFood);

		const float Worst = Smaller(Smaller(Smaller(WaterOk, FoodOk), Smaller(Starving, 1.f - LampBurn)), Condition);
		const float Shrug = 1.f - Clamp01(Strain.Hardiness / 100.f);
		if (Worst < Rules.StressThreshold && Rules.StressThreshold > 0.f)
		{
			// A mild problem only stresses the plant; a bad one also injures it.
			const float Deficit = (Rules.StressThreshold - Worst) / Rules.StressThreshold;
			Plant.Stress += Deficit * Rules.StressGainPerGameDay * Shrug / Day;
			// What the buyer may taste later: each thing that is stressing it gets its own tally.
			const auto Count = [&Plant, &Rules, Shrug, Day](ETrouble Trouble, float Score)
			{
				if (Score < Rules.StressThreshold && IsFloweringStage(Plant.Stage))
				{
					Plant.TroubleStress[static_cast<int>(Trouble)] +=
						(Rules.StressThreshold - Score) / Rules.StressThreshold * Rules.StressGainPerGameDay * Shrug / Day;
				}
			};
			const bool bShortOfFood = Plant.Feed < Rules.FeedComfortMin;
			Count(Plant.Water < Rules.WaterComfortMin ? ETrouble::Dry : ETrouble::Soaked, WaterOk);
			Count(ETrouble::Hungry, bShortOfFood ? FoodOk : 1.f);
			// Too much food and a close lamp burn it the same way, so only the worse one counts.
			Count(ETrouble::Burnt, Smaller(bShortOfFood ? 1.f : FoodOk, 1.f - LampBurn));
			Count(ETrouble::Dim, Starving);
			if (Worst < Rules.DamageThreshold)
			{
				const float Damage = (Rules.DamageThreshold - Worst) / Rules.DamageThreshold;
				Plant.Health -= Damage * Rules.HealthLossPerGameDay * Shrug / Day;
			}
		}
		else
		{
			Plant.Stress -= Rules.StressRecoveryPerGameDay / Day;
			Plant.Health += Rules.HealthRecoveryPerGameDay * (1.f - Plant.Stress) / Day;
		}
		Plant.Stress = Clamp01(Plant.Stress);
		Plant.Health = Clamp01(Plant.Health);

		const float Burning = bIsSeed ? 0.f : Larger(FeedBurn(Plant, Rules), LampBurn);
		if (Burning > 0.f)
		{
			Plant.TipBurn += Burning * Rules.StressGainPerGameDay * Shrug / Day;
		}
		else
		{
			Plant.TipBurn -= Rules.StressRecoveryPerGameDay / Day;
		}
		Plant.TipBurn = Clamp01(Plant.TipBurn);

		if (!bWasThirsty && Plant.Water < Rules.WaterComfortMin)
		{
			Events |= Event::BecameThirsty;
		}
		if (!bIsSeed && !bWasHungry && Plant.Feed < Rules.FeedComfortMin)
		{
			Events |= Event::BecameHungry;
		}

		if (Plant.Health <= 0.f)
		{
			ChangeStage(Plant, EStage::Dead);
			return Events | Event::Died | Event::StageChanged;
		}

		// Nights run on the in-game clock, like the lamp. Male flowers that showed just before
		// the plant was ripe go on swelling; nights only count while it is flowering.
		if (IsFloweringStage(Plant.Stage))
		{
			SwellMaleFlowers(Plant, Rules, Events);
		}
		if (Plant.Stage == EStage::Flowering)
		{
			TendNights(Plant, Strain, Rules, Events);
		}
		if (Plant.Stage == EStage::Flowering || Plant.Stage == EStage::Ripe)
		{
			// What a buyer will find in the bud, counted as the share of a day's bud growth it cost.
			Plant.TroubleStress[static_cast<int>(ETrouble::BrokenNights)] += (1.f - NightBudGrowth(Plant, Strain, Rules)) / Day;
			Plant.TroubleStress[static_cast<int>(ETrouble::Seeded)] += (1.f - BudShare(Plant, Strain, Rules)) / Day;
		}

		// Growth and stages run on biological time.
		const float BioHours = AtLeast(Rules.BiologySpeed, 0.f);
		if (BioHours > 0.f)
		{
			const int Steps = StepsFor(BioHours);
			const float StepHours = BioHours / static_cast<float>(Steps);
			for (int Step = 0; Step < Steps; ++Step)
			{
				GrowBiologically(Plant, Strain, Rules, StepHours, Daily, FrameCare, BudCare, Events);
			}
		}
		return Events;
	}

	void Water(FPlant& Plant, const FRules& Rules, float PotShare)
	{
		if (!IsReal(PotShare))
		{
			return;
		}
		const float Poured = AtLeast(PotShare, 0.f);
		float NewWater = Plant.Water + Poured;
		if (NewWater > 1.f)
		{
			const float Overflow = NewWater - 1.f;
			Plant.Feed -= Plant.Feed * Clamp01(Overflow * Rules.FlushFeedLoss);
			NewWater = 1.f;
		}
		Plant.Water = NewWater;
	}

	void Feed(FPlant& Plant, float Amount)
	{
		if (!IsReal(Amount))
		{
			return;
		}
		Plant.Feed = Smaller(Plant.Feed + AtLeast(Amount, 0.f), MostSoilFood);
	}

	void FeedCapfuls(FPlant& Plant, const FRules& Rules, float Capfuls)
	{
		if (IsReal(Capfuls))
		{
			Feed(Plant, Smaller(Rules.FeedPerCapful * AtLeast(Capfuls, 0.f), MostSoilFood));
		}
	}

	float BrokenNightGain(const FStrain& Strain, const FRules& Rules)
	{
		// A table that lets a plant flower under 24 lit hours asks for no night, so there is none to break.
		if (Strain.FloweringType != EFloweringType::Photoperiod || !(Strain.MaxDryYieldGrams > 0.f)
			|| !(Rules.BrokenNightsToMaleFlowers > 0.f) || !(Rules.FlowerTriggerLightHours < static_cast<float>(HoursPerDay)))
		{
			return 0.f;
		}
		const float Share = Clamp01(Rules.UnstableStrainNightShare);
		const float Nights = Rules.BrokenNightsToMaleFlowers * (Share + (1.f - Share) * Clamp01(Strain.Stability / 100.f));
		return Nights > 1.f ? 1.f / Nights : 1.f;
	}

	std::uint32_t NightPassed(FPlant& Plant, const FStrain& Strain, const FRules& Rules, bool bBroken)
	{
		const float Gain = BrokenNightGain(Strain, Rules);
		if (!(Gain > 0.f) || Plant.Stage != EStage::Flowering)
		{
			return Event::None;
		}
		// A save may hold any number; trouble is a share.
		const float Trouble = Clamp01(Plant.NightTrouble);
		if (!bBroken)
		{
			Plant.NightTrouble = Clamp01(Trouble - AtLeast(Rules.GoodNightFade, 0.f) * Gain);
			return Event::None;
		}
		std::uint32_t Events = Event::NightBroken;
		// Three thirds don't add up to exactly 1.
		Plant.NightTrouble = Trouble + Gain >= 1.f - 1e-4f ? 1.f : Trouble + Gain;
		if (Plant.NightTrouble >= 1.f && !Plant.bMaleFlowers)
		{
			Plant.bMaleFlowers = true;
			Plant.MaleFlowersOpen = 0.f;
			Events |= Event::GrewMaleFlowers;
		}
		return Events;
	}

	int DarkHoursNow(const FPlant& Plant)
	{
		int Run = 0;
		while (Run < Plant.LightHoursRecorded && Run < HoursPerDay
			&& !(Plant.LightHistory[(Plant.LightHistoryNext + 2 * HoursPerDay - 1 - Run) % HoursPerDay] > 0.f))
		{
			++Run;
		}
		return Run;
	}

	bool HasOpenMaleFlowers(const FPlant& Plant)
	{
		return Plant.bMaleFlowers && Plant.MaleFlowersOpen >= 1.f;
	}

	bool PickMaleFlowers(FPlant& Plant)
	{
		if (!Plant.bMaleFlowers || Plant.MaleFlowersOpen >= 1.f)
		{
			return false;
		}
		Plant.bMaleFlowers = false;
		Plant.MaleFlowersOpen = 0.f;
		return true;
	}

	bool CanHarvest(const FPlant& Plant)
	{
		// Ripe counts too: a plant kept in the dark can ripen with no buds on it.
		return IsFloweringStage(Plant.Stage) && Plant.BudGrams > 0.f;
	}

	bool Harvest(const FPlant& Plant, const FStrain& Strain, const FRules& Rules, float TrimQuality, FBatch& OutBatch)
	{
		if (!CanHarvest(Plant) || !IsReal(TrimQuality))
		{
			return false;
		}

		const bool bHasStats = Plant.FlowerStatHours > 0.f;
		const float AverageCare = bHasStats ? Plant.FlowerCareSum / Plant.FlowerStatHours : 0.f;
		// Shares of 1, whatever a damaged save holds: a huge sum over a tiny count would
		// otherwise come out as no number at all.
		const float AverageStress = bHasStats ? Clamp01(Plant.FlowerStressSum / Plant.FlowerStatHours) : Plant.Stress;
		const float AverageLight = bHasStats ? Clamp01(Plant.FlowerLightSum / Plant.FlowerStatHours) : Plant.LastDailyLight;

		const float CareShare = Clamp01(1.f
			- Rules.PotencyStressPenalty * AverageStress
			- Rules.PotencyLowLightPenalty * (1.f - AverageLight));

		FBatch Batch;
		Batch.Stage = EBatchStage::Drying;
		Batch.DryGrams = Plant.BudGrams;
		Batch.Moisture = Rules.WetMoisture;
		Batch.PotencyPercent = Strain.PotencyPercent * RipenessPotencyShare(Plant, Strain, Rules) * CareShare;
		Batch.Care = Clamp01(AverageCare);
		Batch.Light = Clamp01(AverageLight);
		Batch.AromaPotential = Strain.AromaPotential;
		Batch.Consistency = Strain.Stability;
		Batch.TrimQuality = Clamp01(TrimQuality);
		// 1 anywhere in the ripe window, the seed's own hour included, so over 1 means it stood too long.
		const float AtCut = Ripeness(Plant, Strain, Rules);
		Batch.CutRipeness = AtCut > 1.f ? AtLeast(AtCut - RipeWindow(Strain), 1.f) : AtLeast(AtCut, 0.f);
		// Kept apart, so the bud's story can tell what the hour took inside the window from what the grow did.
		Batch.AmberLoss = AtCut > 1.f ? Rules.AmberPotencyLoss * AmberShareAt(AtCut, RipeWindow(Strain)) : 0.f;
		for (int Trouble = 1; Trouble < TroubleCount; ++Trouble)
		{
			if (Plant.TroubleStress[Trouble] > Batch.WorstTroubleStress)
			{
				Batch.WorstTrouble = static_cast<ETrouble>(Trouble);
				Batch.WorstTroubleStress = Plant.TroubleStress[Trouble];
			}
		}
		// Whoever breaks a bud open finds the seeds before anything else.
		if (Plant.TroubleStress[static_cast<int>(ETrouble::Seeded)] > 0.f)
		{
			Batch.WorstTrouble = ETrouble::Seeded;
			Batch.WorstTroubleStress = Plant.TroubleStress[static_cast<int>(ETrouble::Seeded)];
		}
		// A heavier harvest off the same pot has fatter buds, which dry slower.
		if (Rules.UsualHarvestGrams > 0.f)
		{
			Batch.Thickness = Smaller(1.f + Rules.FatBudDrying * (AtLeast(Batch.DryGrams, 0.f) / Rules.UsualHarvestGrams - 1.f), 100.f);
		}
		OutBatch = Batch;
		return true;
	}

	bool HangBatch(FBatch& Batch, const FRules&, bool bOnRail, float TouchingShare)
	{
		if (Batch.Stage != EBatchStage::Drying || !IsReal(TouchingShare))
		{
			return false;
		}
		Batch.bOnRail = bOnRail;
		Batch.Touching = Clamp01(TouchingShare);
		// So a save made before the first hour passes still knows it was hung. Far too small to
		// count: the first hour added to it gives exactly one hour.
		if (!(Batch.DryingHours > 0.f))
		{
			Batch.DryingHours = 1e-20f;
		}
		return true;
	}

	EStemSign StemSign(const FBatch& Batch, const FRules& Rules)
	{
		if (Batch.DryProgress < 1.f)
		{
			return EStemSign::Bends;
		}
		const float LineDays = LineDryDays(Batch, Rules);
		const float PastDays = LineDays * (Batch.DryProgress - 1.f);
		return PastDays <= Rules.SnapDays ? EStemSign::Snaps : EStemSign::Crumbles;
	}

	bool GiftBranch(const FStrain& Strain, const FRules& Rules, float GramsOnceDry, float Quality, FBatch& OutBatch)
	{
		if (!IsReal(GramsOnceDry) || !IsReal(Quality) || !(GramsOnceDry > 0.f) || !(Quality > 0.f))
		{
			return false;
		}
		const float Grown = Clamp01(Quality);
		FBatch Batch;
		Batch.DryGrams = GramsOnceDry * (1.f - Rules.DryMoisture);
		Batch.Moisture = Rules.WetMoisture;
		Batch.PotencyPercent = Strain.PotencyPercent * Grown;
		Batch.Care = Grown;
		Batch.AromaPotential = Strain.AromaPotential;
		Batch.Consistency = Strain.Stability;
		Batch.TrimQuality = Grown;
		OutBatch = Batch;
		return true;
	}

	void AdvanceBatchGameHour(FBatch& Batch, const FRules& Rules, float DryingSpeed)
	{
		const float Day = static_cast<float>(HoursPerDay);
		const float BioHours = AtLeast(Rules.BiologySpeed, 0.f);
		if (BioHours <= 0.f)
		{
			return;
		}
		const int Steps = StepsFor(BioHours);
		const float Hours = BioHours / static_cast<float>(Steps);
		// A drying speed that isn't a real number counts as a spot where nothing dries.
		const float Speed = IsReal(DryingSpeed) ? AtLeast(DryingSpeed, 0.f) : 0.f;

		for (int Step = 0; Step < Steps; ++Step)
		{
			if (Batch.Stage == EBatchStage::Drying)
			{
				Batch.DryingHours += Hours;
				if (Rules.IdealDryDays > 0.f)
				{
					const float Spot = Batch.bOnRail ? AtLeast(Rules.RailDryingSpeed, 0.f) : 1.f;
					Batch.DryProgress += Speed * Spot * Hours / (LineDryDays(Batch, Rules) * Day);
				}
				// Branches that touch hold the damp between them.
				if (Batch.DryProgress < 1.f)
				{
					Batch.MoldDays += Clamp01(Batch.Touching) * Rules.TouchingMoldPerDay * Hours / Day;
				}

				if (Batch.DryProgress >= 1.f && Batch.DaysToDry < 0.f)
				{
					// The first moment it is dry decides how harsh the dry was: the fewer days it
					// took, the more smoothness and smell it cost.
					Batch.DaysToDry = Batch.DryingHours / Day;
					const float Gentle = GentleDry(Batch, Rules, Batch.DaysToDry);
					Batch.AromaKeep *= Mix(Rules.FastDryAromaKeep, 1.f, Gentle);
					Batch.DrySmoothnessScore = Rules.DrySmoothness * Gentle;
				}
				else if (Batch.DryProgress > 1.f)
				{
					Batch.AromaKeep -= Rules.OverDryAromaLossPerDay * Hours / Day;
				}

				// Fat buds are allowed their longer time before slow turns to mold.
				if (Batch.DryProgress < 1.f && Batch.DryingHours > Rules.MoldDryDays * AtLeast(Batch.Thickness, 1.f) * Day)
				{
					Batch.MoldDays += Hours / Day;
				}
				Batch.Moisture = MoistureForProgress(Batch.DryProgress, Rules);
			}
			else
			{
				const float Activity = JarWaterActivity(Batch, Rules);
				// The damp inside keeps coming out to the surface, lid on or off.
				const float Rising = Batch.SweatInside * Clamp01(Rules.SweatRisePerDay * Hours / Day);
				Batch.SweatInside -= Rising;
				Batch.Sweat += Rising;
				if (Batch.bLidOff)
				{
					Batch.Sweat *= 1.f - Clamp01(Rules.SweatAirPerDay * Hours / Day);
					Batch.AromaKeep -= Rules.LidOffAromaLossPerDay * Hours / Day;
					// And the buds go on drying, at JarDryingPace of the line, as far as dry.
					const float LineHours = LineDryDays(Batch, Rules) * Day;
					if (Batch.Moisture > Rules.DryMoisture && LineHours > 0.f)
					{
						const float Lost = Rules.JarDryingPace * (Rules.WetMoisture - Rules.DryMoisture) * Hours / LineHours;
						Batch.Moisture = Larger(Rules.DryMoisture, Batch.Moisture - Lost);
					}
				}
				else
				{
					Batch.CureHours += Hours;
					if (Activity > Rules.JarMoldActivity)
					{
						Batch.MoldDays += Rules.DampJarMoldPace * Hours / Day;
					}
					if (Batch.Sweat >= 1.f)
					{
						Batch.AromaKeep -= Rules.SweatAromaLossPerDay * Batch.SweatInside * Hours / Day;
					}
				}
				if (Activity < Rules.JarDryActivity)
				{
					Batch.AromaKeep -= Rules.DryJarAromaLossPerDay * Hours / Day;
				}
			}
			Batch.AromaKeep = Clamp01(Batch.AromaKeep);
		}
	}

	void MoveToJar(FBatch& Batch, const FRules& Rules)
	{
		if (Batch.Stage != EBatchStage::Drying)
		{
			return;
		}
		Batch.Stage = EBatchStage::Curing;
		// The wetter it goes in, the more there is to sweat out.
		const float Wetness = Rules.DryMoisture > 0.f ? Clamp01(Batch.Moisture) / Rules.DryMoisture : 1.f;
		Batch.SweatInside = Smaller(Rules.SweatAtSnap * Wetness, 100.f);
		Batch.Sweat = 0.f;
		Batch.bLidOff = false;
		Batch.bAired = false;
	}

	bool BackToLine(FBatch& Batch, const FRules& Rules)
	{
		if (Batch.Stage != EBatchStage::Curing)
		{
			return false;
		}
		// What the jar's airing already dried counts as time on the line. Buds aired below dry
		// stay that dry: past 1 the line gives the same moisture back.
		DrySoFar(Batch, Rules, Batch.DryProgress, Batch.DryingHours);
		const float Below = Rules.DryMoisture - Rules.MinMoisture;
		if (Batch.Moisture < Rules.DryMoisture && Below > 0.f)
		{
			Batch.DryProgress = Larger(Batch.DryProgress, 1.f + Clamp01((Rules.DryMoisture - Batch.Moisture) / Below));
		}
		Batch.Stage = EBatchStage::Drying;
		Batch.bOnRail = false;
		Batch.Touching = 0.f;
		Batch.CureHours = 0.f;
		Batch.Sweat = 0.f;
		Batch.SweatInside = 0.f;
		Batch.bLidOff = false;
		Batch.bAired = false;
		return true;
	}

	bool SetLid(FBatch& Batch, const FRules& Rules, bool bOff)
	{
		if (Batch.Stage != EBatchStage::Curing)
		{
			return false;
		}
		if (bOff && !Batch.bLidOff)
		{
			Burp(Batch, Rules);
		}
		Batch.bLidOff = bOff;
		return true;
	}

	EJarSign JarSign(const FBatch& Batch, const FRules& Rules)
	{
		if (Batch.Stage != EBatchStage::Curing)
		{
			return EJarSign::Crisp;
		}
		if (JarWaterActivity(Batch, Rules) > Rules.JarMoldActivity)
		{
			return EJarSign::Fog;
		}
		return Batch.Sweat >= 1.f ? EJarSign::Soft : EJarSign::Crisp;
	}

	void Burp(FBatch& Batch, const FRules& Rules)
	{
		if (Batch.Stage != EBatchStage::Curing || Batch.bLidOff)
		{
			return;
		}
		Batch.bAired = true;
		if (Batch.Moisture > Rules.RoomMoisture)
		{
			const float Aired = Batch.Moisture - Clamp01(Rules.BurpExchange) * (Batch.Moisture - Rules.RoomMoisture);
			// Water needs time to leave a bud. However often the lid comes off, the buds stay at least as
			// damp as they'd be if they had hung on the line for JarDryingPace of the time they've been in the jar.
			const float DryHours = LineDryDays(Batch, Rules) * static_cast<float>(HoursPerDay);
			const float OnTheLine = Batch.DryProgress + (DryHours > 0.f ? Rules.JarDryingPace * Batch.CureHours / DryHours : 0.f);
			Batch.Moisture = Smaller(Batch.Moisture, Larger(Aired, MoistureForProgress(OnTheLine, Rules)));
		}
	}

	float JarWaterActivity(const FBatch& Batch, const FRules& Rules)
	{
		return Clamp01(Rules.JarActivityAtDry + (Batch.Moisture - Rules.DryMoisture) * Rules.JarActivityPerMoisture);
	}

	float WeightGrams(const FBatch& Batch)
	{
		const float Moisture = Batch.Moisture < 0.99f ? Batch.Moisture : 0.99f;
		return Batch.DryGrams / (1.f - (Moisture > 0.f ? Moisture : 0.f));
	}

	float TakeGrams(FBatch& Batch, float Grams)
	{
		const float Have = WeightGrams(Batch);
		if (!(Grams > 0.f) || !(Have > 0.f))
		{
			return 0.f;
		}
		const float Taken = Smaller(Grams, Have);
		Batch.DryGrams = Taken < Have ? Batch.DryGrams * (1.f - Taken / Have) : 0.f;
		return Taken;
	}

	EGrade GradeForScore(float Overall, const FRules& Rules)
	{
		if (Overall >= Rules.GradeExoticMin)
		{
			return EGrade::Exotic;
		}
		if (Overall >= Rules.GradeLoudMin)
		{
			return EGrade::Loud;
		}
		if (Overall >= Rules.GradeGoodMin)
		{
			return EGrade::Good;
		}
		if (Overall >= Rules.GradeMidsMin)
		{
			return EGrade::Mids;
		}
		return EGrade::Shake;
	}

	FQuality GradeBatch(const FBatch& Batch, const FRules& Rules)
	{
		const float Day = static_cast<float>(HoursPerDay);
		FQuality Quality;

		Quality.PotencyPercent = AtLeast(Batch.PotencyPercent, 0.f);
		Quality.Potency = 100.f * Clamp01(Batch.PotencyPercent * Rules.PotencyScorePerPercent / 100.f);
		Quality.Aroma = 100.f * Clamp01(Batch.AromaPotential / 100.f
			* Mix(1.f - Rules.AromaCareWeight, 1.f, Batch.Care)
			* AromaShare(Batch, Rules));
		Quality.Look = 100.f * Clamp01(Mix(Batch.Care, Batch.TrimQuality, Rules.LookTrimWeight));

		float Smoothness = SmoothnessFromDrying(Batch, Rules);
		if (Batch.Stage == EBatchStage::Curing && Rules.CureHalfDays > 0.f)
		{
			const float CureDays = Batch.CureHours / Day;
			Smoothness += Rules.CureSmoothnessMax * (1.f - std::exp2(-CureDays / Rules.CureHalfDays));
		}
		// What was sprayed on it can be tasted, and isn't good for anyone.
		const float Taint = AtLeast(Batch.Taint, 0.f);
		Quality.Smoothness = 100.f * Clamp01((Smoothness - Taint) / 100.f);
		Quality.Safety = 100.f * Clamp01((100.f - Rules.MoldSafetyLossPerDay * Batch.MoldDays - Taint) / 100.f);
		Quality.Consistency = 100.f * Clamp01(Batch.Consistency / 100.f);

		const float WeightSum = Rules.WeightPotency + Rules.WeightAroma + Rules.WeightLook
			+ Rules.WeightSmoothness + Rules.WeightSafety + Rules.WeightConsistency;
		if (WeightSum > 0.f)
		{
			Quality.Overall = (Quality.Potency * Rules.WeightPotency
				+ Quality.Aroma * Rules.WeightAroma
				+ Quality.Look * Rules.WeightLook
				+ Quality.Smoothness * Rules.WeightSmoothness
				+ Quality.Safety * Rules.WeightSafety
				+ Quality.Consistency * Rules.WeightConsistency) / WeightSum;
		}
		Quality.Grade = GradeForScore(Quality.Overall, Rules);
		Quality.CutRipeness = Batch.CutRipeness;
		Quality.WorstTrouble = Batch.WorstTrouble;
		Quality.WorstTroubleStress = Batch.WorstTroubleStress;
		Quality.bReadyToSell = Batch.DryGrams > 0.f && Batch.Moisture <= Rules.SellableMaxMoisture;
		Quality.WeightGrams = WeightGrams(Batch);
		return Quality;
	}

	float HeightCm(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		return Strain.HeightAtFullFrameCm * Plant.Frame * (1.f + Rules.LowLightStretch * Clamp01(Plant.Legginess));
	}

	FLook LookOf(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		FLook Look;
		Look.Stage = Plant.Stage;
		Look.Size = Plant.Frame;
		Look.HeightCm = HeightCm(Plant, Strain, Rules);
		Look.BudFill = Strain.MaxDryYieldGrams > 0.f ? Plant.BudGrams / Strain.MaxDryYieldGrams : 0.f;
		Look.TipBurn = Plant.TipBurn;
		Look.Legginess = Plant.Legginess;
		Look.bMaleFlowers = Plant.bMaleFlowers;
		Look.MaleFlowersOpen = Plant.bMaleFlowers ? Clamp01(Plant.MaleFlowersOpen) : 0.f;
		Look.bNightLeaves = IsFloweringStage(Plant.Stage) && Plant.NightTrouble > 0.f;
		// It would be flowering already if it had had its night: only that is missing.
		Look.bWaitingForNight = Plant.Stage == EStage::Vegetative && Strain.FloweringType == EFloweringType::Photoperiod
			&& Strain.MaxDryYieldGrams > 0.f && Plant.StageHours >= Strain.VegDays * static_cast<float>(HoursPerDay);
		Look.WaterLevel = Plant.Water;

		if (Plant.Stage == EStage::Dead)
		{
			Look.Droop = 1.f;
			Look.Yellowing = 1.f;
		}
		else
		{
			Look.Droop = 1.f - Plant.LastWaterScore;
			Look.Yellowing = Larger(1.f - Plant.Health, Plant.Stage == EStage::Seed ? 0.f : Hunger(Plant, Rules));
		}

		// Trichomes under a loupe: clear while the buds fill, all cloudy at ripe, then turning
		// amber, half amber by the end of the ripe window. The harvest loses potency by the same
		// amber share (AmberPotencyLoss), so the loupe can't mislead.
		if (IsFloweringStage(Plant.Stage) || (Plant.Stage == EStage::Dead && Plant.FlowerProgress > 0.f))
		{
			const float Progress = Ripeness(Plant, Strain, Rules);
			if (Rules.HairsBrownRipeness > 0.f)
			{
				const float Span = Rules.HairsBrownRipeness - Rules.HairsTurnRipeness;
				const float Hairs = HairRipeness(Plant, Strain, Rules);
				Look.BrownHairShare = Span > 0.f ? Clamp01((Hairs - Rules.HairsTurnRipeness) / Span)
					: Hairs >= Rules.HairsBrownRipeness ? 1.f : 0.f;
			}
			if (Progress < 1.f)
			{
				Look.CloudyShare = Clamp01(Progress);
				Look.ClearShare = 1.f - Look.CloudyShare;
				Look.AmberShare = 0.f;
			}
			else
			{
				Look.AmberShare = AmberShareAt(Progress, RipeWindow(Strain));
				Look.CloudyShare = 1.f - Look.AmberShare;
				Look.ClearShare = 0.f;
			}
		}
		return Look;
	}

	float SmellOf(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		float StageShare = 0.f;
		switch (Plant.Stage)
		{
		case EStage::Seed:
		case EStage::Dead:
			StageShare = 0.f;
			break;
		case EStage::Seedling:
		case EStage::Vegetative:
			StageShare = Rules.SmellVegFactor;
			break;
		case EStage::Flowering:
			StageShare = Mix(Rules.SmellVegFactor, 1.f, Clamp01(Ripeness(Plant, Strain, Rules)));
			break;
		case EStage::Ripe:
		case EStage::Overripe:
			StageShare = 1.f;
			break;
		}
		return Rules.SmellAtRipe * StageShare * Clamp01(Strain.AromaPotential / 100.f);
	}

	float SmellOf(const FBatch& Batch, const FRules& Rules)
	{
		if (Batch.DryGrams <= 0.f)
		{
			return 0.f;
		}
		return Rules.SmellAtRipe * Clamp01(Batch.AromaPotential / 100.f) * AromaShare(Batch, Rules);
	}
}
