// Buds cut wet: the line and the lamp's rail, the tray they come down into, the curing jars and
// the Plumber's branch. See Game.h and Tools/prototype/interface.md.
//
// A harvest stays one batch in one tray (FRun::Trays), and the simulation does the drying, the
// curing and the mold (Growing/PlantModel.h). What the screen shows of it, four branches with
// places of their own, is kept only while the page is open. A save has the batch: whether it was
// hung, on which rail, and what share of it touches, and the branches are laid out from that.
//
// Where a harvest is, without a field of its own in the save:
//   in the basket   stage Drying, not on the table, never advanced
//   hanging         the same, with a branch on a rail: it dries each game hour
//   in the tray     stage Drying, on the table
//   in its jar      stage Curing, on the table: it cures each game hour
// Where buds don't come off wet (VersionOne), none of this ever starts.

#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Proto
{
	namespace
	{
		constexpr float Crumbs = 0.05f;     // less than this is written as 0.0 g: nothing left
		constexpr float PourDone = 0.06f;   // what's left of a pour when the tray's tenth of a gram is all in
		constexpr int Longest = 1000;       // the length of a rail, as the page counts it

		std::string WordAt(const std::vector<std::string>& Words, std::size_t Index)
		{
			return Index < Words.size() ? Words[Index] : std::string();
		}

		// A plain number such as 0.7105263157894737, which a page gets by dividing. No signs but a
		// leading minus, no exponents, no "nan".
		bool ReadNumber(const std::string& Text, double& Out)
		{
			const std::string Digits = !Text.empty() && Text[0] == '-' ? Text.substr(1) : Text;
			if (Digits.empty() || Digits.size() > 30 || Digits.find_first_not_of("0123456789.") != std::string::npos
				|| Digits.find('.') != Digits.rfind('.') || Digits.find_first_of("0123456789") == std::string::npos)
			{
				return false;
			}
			Out = std::strtod(Text.c_str(), nullptr);
			return true;
		}

		const char* RailName(ESpot Spot)
		{
			switch (Spot)
			{
			case ESpot::Basket: return "basket";
			case ESpot::Line: return "line";
			case ESpot::Lamp: return "lamp";
			case ESpot::Tray: return "tray";
			}
			return "";
		}

		bool OnRail(const FSprig& Sprig) { return Sprig.Spot == ESpot::Line || Sprig.Spot == ESpot::Lamp; }
	}

	// ---- What a tray is

	bool FGame::IsGift(const FTray& Tray) { return Tray.Key.rfind("Branch", 0) == 0; }

	bool FGame::IsDamp(const FTray& Tray) const { return Tray.Batch.Moisture > W.PlantRules->SellableMaxMoisture; }

	bool FGame::IsBranchy(const FTray& Tray) const
	{
		// A tray that was cut dry, by the rules an older save was played by, was never wet and never hung.
		return CutsWet() && !Tray.bStash && Tray.Batch.Stage == PlantSim::EBatchStage::Drying && PlantSim::WeightGrams(Tray.Batch) >= Crumbs
			&& (IsDamp(Tray) || Tray.Batch.DryingHours > 0.f);
	}

	float FGame::DryWeight(const PlantSim::FBatch& Batch) const
	{
		return CutsWet() ? Batch.DryGrams / (1.f - W.PlantRules->DryMoisture) : PlantSim::WeightGrams(Batch);
	}

	int FGame::HarvestNumber(const FTray& Tray) const
	{
		int Number = 0;
		for (const FTray& Any : R.Trays)
		{
			Number += Any.bStash ? 0 : 1;
			if (Any.Key == Tray.Key)
			{
				break;
			}
		}
		return Number;
	}

	int FGame::BranchesOf(const FTray& Tray) const
	{
		return IsGift(Tray) ? 1 : std::max(1, static_cast<int>(W.Tune("BranchesPerHarvest")));
	}

	// ---- Laying the branches out

	void FGame::AddBranches(const FTray& Tray)
	{
		FHarvestLook Look;
		Look.Sprigs.resize(static_cast<std::size_t>(BranchesOf(Tray)));
		R.Drying[Tray.Key] = Look;
	}

	void FGame::RebuildBranches()
	{
		R.Drying.clear();
		R.bPourLidOff = false;
		for (const FTray& Tray : R.Trays)
		{
			if (!Tray.bStash)
			{
				AddBranches(Tray);
				if (Tray.bOnTable)
				{
					for (FSprig& Sprig : R.Drying[Tray.Key].Sprigs)
					{
						Sprig.Spot = ESpot::Tray;
					}
				}
			}
		}
		const int Apart = static_cast<int>(W.Tune("LineApart"));
		for (const bool bRail : { false, true })
		{
			// The branches go up in groups: one alone has room, two or more in a group touch.
			std::vector<std::vector<FSprig*>> Groups;
			for (const bool bLone : { false, true }) // a branch on its own goes last, to find who it touched
			{
				for (const FTray& Tray : R.Trays)
				{
					const PlantSim::FBatch& Batch = Tray.Batch;
					if (!IsHanging(Tray) || (BranchesOf(Tray) == 1) != bLone || Batch.bOnRail != bRail
						|| !(Batch.DryingHours > 0.f || Batch.bOnRail || Batch.Touching > 0.f))
					{
						continue;
					}
					std::vector<FSprig>& Sprigs = R.Drying[Tray.Key].Sprigs;
					const int Count = static_cast<int>(Sprigs.size());
					int Touching = std::clamp(static_cast<int>(std::lround(Batch.Touching * static_cast<float>(Count))), 0, Count);
					Touching = Touching == 1 && Count > 1 ? 2 : Touching; // it takes two
					for (int Index = 0; Index < Count; ++Index)
					{
						FSprig* Sprig = &Sprigs[static_cast<std::size_t>(Index)];
						Sprig->Spot = bRail ? ESpot::Lamp : ESpot::Line;
						if (Index > 0 && Index < Touching)
						{
							Groups.back().push_back(Sprig);
						}
						else if (bLone && Touching > 0 && !Groups.empty())
						{
							const auto Pair = std::find_if(Groups.rbegin(), Groups.rend(), [](const std::vector<FSprig*>& Group) { return Group.size() > 1; });
							(Pair != Groups.rend() ? *Pair : Groups.back()).push_back(Sprig);
						}
						else
						{
							Groups.push_back({ Sprig });
						}
					}
				}
			}
			if (Groups.empty())
			{
				continue;
			}
			const int Near = Apart / 2;
			int Inside = 0;
			for (const std::vector<FSprig*>& Group : Groups)
			{
				Inside += static_cast<int>(Group.size() - 1) * Near;
			}
			const int Gaps = static_cast<int>(Groups.size()) - 1;
			const int Far = Gaps > 0 ? std::min(Apart * 2, std::max(0, Longest - Inside) / Gaps) : 0;
			int At = std::max(0, Longest - Inside - Gaps * Far) / 2;
			for (const std::vector<FSprig*>& Group : Groups)
			{
				for (FSprig* Sprig : Group)
				{
					Sprig->At = std::min(At, Longest);
					At += Near;
				}
				At += Far - Near;
			}
		}
	}

	bool FGame::Touches(const std::string& Key, std::size_t Index) const
	{
		const FSprig& Sprig = R.Drying.at(Key).Sprigs[Index];
		if (!OnRail(Sprig))
		{
			return false;
		}
		const int Apart = static_cast<int>(W.Tune("LineApart"));
		for (const FTray& Tray : R.Trays)
		{
			if (!IsHanging(Tray))
			{
				continue;
			}
			const std::vector<FSprig>& Others = R.Drying.at(Tray.Key).Sprigs;
			for (std::size_t Other = 0; Other < Others.size(); ++Other)
			{
				if ((Tray.Key != Key || Other != Index) && Others[Other].Spot == Sprig.Spot && std::abs(Others[Other].At - Sprig.At) < Apart)
				{
					return true;
				}
			}
		}
		return false;
	}

	void FGame::HangAll(const std::string& Clipped)
	{
		for (FTray& Tray : R.Trays)
		{
			if (!IsHanging(Tray))
			{
				continue;
			}
			const std::vector<FSprig>& Sprigs = R.Drying[Tray.Key].Sprigs;
			int Touching = 0;
			bool bHung = false;
			bool bRail = false;
			for (std::size_t Index = 0; Index < Sprigs.size(); ++Index)
			{
				if (OnRail(Sprigs[Index]))
				{
					bHung = true;
					bRail = Sprigs[Index].Spot == ESpot::Lamp;
					Touching += Touches(Tray.Key, Index) ? 1 : 0;
				}
			}
			const float Share = static_cast<float>(Touching) / static_cast<float>(Sprigs.size());
			if (bHung && (Tray.Key == Clipped || Tray.Batch.bOnRail != bRail || Tray.Batch.Touching != Share)
				&& PlantSim::HangBatch(Tray.Batch, *W.PlantRules, bRail, Share))
			{
				Log(SessionSim::TrayHung(Tray.Key, bRail, Share));
			}
		}
	}

	ESpot FGame::SpotOf(const FTray& Tray, const FSprig& Sprig) const
	{
		// Taken down still damp, it shows in the basket again, to be hung back.
		return Sprig.Spot == ESpot::Tray && Tray.bOnTable && IsDamp(Tray) ? ESpot::Basket : Sprig.Spot;
	}

	std::pair<FTray*, FSprig*> FGame::FindBranch(const std::string& Word)
	{
		const int Per = std::max(1, static_cast<int>(W.Tune("BranchesPerHarvest")));
		for (FTray& Tray : R.Trays)
		{
			if (!IsBranchy(Tray))
			{
				continue;
			}
			std::vector<FSprig>& Sprigs = R.Drying[Tray.Key].Sprigs;
			const int First = (HarvestNumber(Tray) - 1) * Per + 1;
			for (std::size_t Index = 0; Index < Sprigs.size(); ++Index)
			{
				if (Word == std::to_string(First + static_cast<int>(Index)))
				{
					return { &Tray, &Sprigs[Index] };
				}
			}
		}
		return { nullptr, nullptr };
	}

	// ---- What the player does

	bool FGame::PlayDrying(const std::string& Verb, const std::vector<std::string>& Words)
	{
		if (Verb == "clip")
		{
			Clip(Words);
		}
		else if (Verb == "weigh")
		{
			WeighBranch(Words);
		}
		else if (Verb == "down")
		{
			TakeDown(Words);
		}
		else if (Verb == "fill")
		{
			FillJar(Words);
		}
		else if (Verb == "lid")
		{
			Lid(Words);
		}
		else
		{
			return false;
		}
		return true;
	}

	// clip <branch> line|lamp <at, 0 to 1000>
	void FGame::Clip(const std::vector<std::string>& Words)
	{
		const auto [Tray, Sprig] = FindBranch(WordAt(Words, 1));
		if (Tray == nullptr || (Sprig->Spot == ESpot::Tray && !IsDamp(*Tray)))
		{
			Refuse("NoBranch");
			return;
		}
		const std::string Rail = WordAt(Words, 2);
		double At = 0.0;
		if ((Rail != "line" && Rail != "lamp") || !ReadNumber(WordAt(Words, 3), At))
		{
			Refuse("NoPlace");
			return;
		}
		const ESpot Spot = Rail == "lamp" ? ESpot::Lamp : ESpot::Line;
		FHarvestLook& Look = R.Drying[Tray->Key];
		if (Tray->bOnTable) // damp, out of the tray and back up: the others wait in the basket
		{
			Tray->bOnTable = false;
			Look.Poured = 0.f;
			for (FSprig& Other : Look.Sprigs)
			{
				Other.Spot = ESpot::Basket;
			}
			if (R.Tray == Tray->Key && !(R.Pan.TrueGrams > 0.f))
			{
				R.Tray.clear();
			}
		}
		for (FSprig& Other : Look.Sprigs)
		{
			Other.Spot = OnRail(Other) ? Spot : Other.Spot; // a harvest hangs on one rail
		}
		Sprig->Spot = Spot;
		Sprig->At = static_cast<int>(std::llround(std::clamp(At, 0.0, static_cast<double>(Longest))));
		HangAll(Tray->Key);
		Saved();
	}

	void FGame::WeighBranch(const std::vector<std::string>& Words)
	{
		const auto [Tray, Sprig] = FindBranch(WordAt(Words, 1));
		if (Tray == nullptr || SpotOf(*Tray, *Sprig) == ESpot::Tray)
		{
			Refuse("NoBranch");
			return;
		}
		if (!Sprig->bTagged) // the tag keeps the first weight written on it
		{
			Sprig->bTagged = true;
			Sprig->TagGrams = PlantSim::WeightGrams(Tray->Batch) / static_cast<float>(BranchesOf(*Tray));
			Sprig->TagHour = Now() / EconomySim::MinutesPerHour;
		}
	}

	void FGame::TakeDown(const std::vector<std::string>& Words)
	{
		const auto [Tray, Sprig] = FindBranch(WordAt(Words, 1));
		if (Tray == nullptr || SpotOf(*Tray, *Sprig) == ESpot::Tray)
		{
			Refuse("NoBranch");
			return;
		}
		if (!OnRail(*Sprig))
		{
			Refuse("NotHung");
			return;
		}
		Sprig->Spot = ESpot::Tray;
		FHarvestLook& Look = R.Drying[Tray->Key];
		if (std::all_of(Look.Sprigs.begin(), Look.Sprigs.end(), [](const FSprig& Any) { return Any.Spot == ESpot::Tray; }))
		{
			Tray->bOnTable = true;
			Look.Poured = 0.f;
			// Dry ones go to the scale by themselves, as a fresh tray does where buds come off dry.
			if (!IsDamp(*Tray) && !(R.Pan.TrueGrams > 0.f) && !SeatSim::AnotherHasIt(R.Holds, SeatSim::EThing::Scale, Seat))
			{
				R.Tray = Tray->Key;
			}
		}
		HangAll("");
		Saved();
	}

	// ---- The jars: a jar holds one whole harvest

	const FTray* FGame::PourTray() const
	{
		const FTray* First = nullptr;
		for (const FTray& Tray : R.Trays)
		{
			if (IsBranchy(Tray) && Tray.bOnTable)
			{
				if (R.Drying.at(Tray.Key).Poured > 0.f)
				{
					return &Tray; // the one already going into a jar
				}
				First = First == nullptr ? &Tray : First;
			}
		}
		return First;
	}

	FTray* FGame::PourTray()
	{
		const FTray* Tray = static_cast<const FGame*>(this)->PourTray();
		return Tray == nullptr ? nullptr : FindTray(Tray->Key);
	}

	// Jars are numbered like the harvests, so a jar keeps its number from the first bud to the last bag.
	int FGame::EmptyJar() const
	{
		if (const FTray* Down = PourTray())
		{
			return HarvestNumber(*Down);
		}
		int Harvests = 0;
		for (const FTray& Tray : R.Trays)
		{
			if (IsHanging(Tray))
			{
				return HarvestNumber(Tray);
			}
			Harvests += Tray.bStash ? 0 : 1;
		}
		return Harvests + 1;
	}

	const FTray* FGame::JarredHarvest(int Jar) const
	{
		for (const FTray& Tray : R.Trays)
		{
			if (!Tray.bStash && Tray.Batch.Stage == PlantSim::EBatchStage::Curing && PlantSim::WeightGrams(Tray.Batch) >= Crumbs && HarvestNumber(Tray) == Jar)
			{
				return &Tray;
			}
		}
		return nullptr;
	}

	// fill <jar> <grams>
	void FGame::FillJar(const std::vector<std::string>& Words)
	{
		const std::string Jar = WordAt(Words, 1);
		for (const FTray& Tray : R.Trays)
		{
			if (JarredHarvest(HarvestNumber(Tray)) == &Tray && Jar == std::to_string(HarvestNumber(Tray)))
			{
				Refuse("JarFull");
				return;
			}
		}
		if (!CutsWet() || Jar != std::to_string(EmptyJar()))
		{
			Refuse("NoJar");
			return;
		}
		FTray* Tray = PourTray();
		const float Left = Tray == nullptr ? 0.f : LooseGrams(*Tray) - R.Drying[Tray->Key].Poured;
		if (!(Left > 0.f))
		{
			Refuse("TrayEmpty");
			return;
		}
		double Grams = 0.0;
		if (!ReadNumber(WordAt(Words, 2), Grams) || !(Grams > 0.0))
		{
			Refuse("NoAmount");
			return;
		}
		const float Moved = static_cast<float>(std::min(Grams, static_cast<double>(Left)));
		if (Left - Moved > PourDone)
		{
			R.Drying[Tray->Key].Poured += Moved;
			return;
		}
		// The last of it: the harvest is in its jar.
		JarHarvest(*Tray);
		Saved();
	}

	void FGame::JarHarvest(FTray& Tray)
	{
		R.Drying[Tray.Key].Poured = 0.f;
		PlantSim::MoveToJar(Tray.Batch, *W.PlantRules);
		Log(SessionSim::TrayJarred(Tray.Key));
		if (R.bPourLidOff && PlantSim::SetLid(Tray.Batch, *W.PlantRules, true))
		{
			Log(SessionSim::JarLid(Tray.Key, true));
		}
		R.bPourLidOff = false;
		SettlePanNow();
	}

	void FGame::ClampPour(FTray& Tray)
	{
		const auto Look = R.Drying.find(Tray.Key);
		if (Look == R.Drying.end() || !(Look->second.Poured > 0.f))
		{
			return;
		}
		// A bag may have come out of what was already poured: the jar has no more than there is.
		const float Loose = LooseGrams(Tray);
		Look->second.Poured = Loose < Crumbs ? 0.f : std::min(Look->second.Poured, Loose);
		if (Look->second.Poured > 0.f && Loose - Look->second.Poured <= PourDone)
		{
			JarHarvest(Tray);
		}
	}

	// lid <jar> on|off
	void FGame::Lid(const std::vector<std::string>& Words)
	{
		const std::string Jar = WordAt(Words, 1);
		const std::string How = WordAt(Words, 2);
		if (How != "on" && How != "off")
		{
			Refuse("Unknown");
			return;
		}
		for (FTray& Tray : R.Trays)
		{
			if (Jar == std::to_string(HarvestNumber(Tray)) && JarredHarvest(HarvestNumber(Tray)) == &Tray)
			{
				if (PlantSim::SetLid(Tray.Batch, *W.PlantRules, How == "off"))
				{
					Log(SessionSim::JarLid(Tray.Key, How == "off"));
					SettlePanNow();
					Saved();
				}
				return;
			}
		}
		if (!CutsWet() || Jar != std::to_string(EmptyJar()))
		{
			Refuse("NoJar");
			return;
		}
		R.bPourLidOff = How == "off";
	}

	// ---- The clock

	void FGame::DryHour()
	{
		if (!CutsWet())
		{
			return;
		}
		for (FTray& Tray : R.Trays)
		{
			if (Tray.bStash || PlantSim::WeightGrams(Tray.Batch) < Crumbs)
			{
				continue;
			}
			const std::vector<FSprig>& Sprigs = R.Drying[Tray.Key].Sprigs;
			const bool bHung = IsHanging(Tray) && std::any_of(Sprigs.begin(), Sprigs.end(), OnRail);
			if (bHung || Tray.Batch.Stage == PlantSim::EBatchStage::Curing)
			{
				// What waits in the basket doesn't dry, so a harvest dries by the share of it that is out.
				// The log carries that share, and a replay dries by it. The rail by the lamp is quicker
				// by the batch's own memory of where it hangs.
				const auto Out = std::count_if(Sprigs.begin(), Sprigs.end(), [](const FSprig& Any) { return Any.Spot != ESpot::Basket; });
				const float Share = bHung ? static_cast<float>(Out) / static_cast<float>(Sprigs.size()) : 1.f;
				PlantSim::AdvanceBatchGameHour(Tray.Batch, *W.PlantRules, Share);
				Log(SessionSim::TrayHours(Tray.Key, 1, Share), Now(), 0);
			}
		}
		SettlePanNow();
	}

	void FGame::SettlePanNow()
	{
		if (const FTray* Tray = FindTray(R.Tray))
		{
			CraftSim::SettlePan(R.Pan, Tray->Batch);
		}
	}

	// ---- The Plumber's branch

	FMinute FGame::BranchMinute() const
	{
		return EconomySim::StartOfDay(static_cast<int>(W.Tune("PlumberBranchDay"))) + static_cast<int>(W.Tune("PlumberBranchHour")) * EconomySim::MinutesPerHour;
	}

	void FGame::GiveBranch()
	{
		FTray Tray;
		Tray.Key = "Branch1";
		if (!CutsWet() || R.Economy.bEvicted || FindTray(Tray.Key) != nullptr
			|| !PlantSim::GiftBranch(*W.Starter().Strain, *W.PlantRules, Setup().Rules.BranchGrams, Setup().Rules.BranchQuality, Tray.Batch))
		{
			return; // the rules give none, or this run has had it
		}
		Tray.HarvestGrams = Setup().Rules.BranchGrams;
		R.Trays.push_back(Tray);
		AddBranches(Tray);
		Log(SessionSim::BranchGiven(Tray.Key, W.Starter().StrainRow, W.PlantRulesRow, Setup().Rules.BranchGrams, Setup().Rules.BranchQuality));
		Cue(FJson().Object().Str("cue", "Branch").Str("type", "Branch").Close().Text());
		Saved();
	}

	// ---- What the screens are told

	std::string FGame::DryingJson() const
	{
		const PlantSim::FRules& Rules = *W.PlantRules;
		const float Line = Setup().Rules.RefuseBelowSafety;
		const auto Moldy = [&Rules, Line](const PlantSim::FBatch& Batch)
		{
			return Line > 0.f ? PlantSim::GradeBatch(Batch, Rules).Safety < Line : Batch.MoldDays > 0.f;
		};
		const int Per = std::max(1, static_cast<int>(W.Tune("BranchesPerHarvest")));
		const std::int64_t HourNow = Now() / EconomySim::MinutesPerHour;

		FJson Json;
		Json.Object().Object("line").Int("apart", static_cast<long long>(W.Tune("LineApart"))).Array("branches");
		for (const FTray& Tray : R.Trays)
		{
			if (!IsBranchy(Tray))
			{
				continue;
			}
			const PlantSim::FBatch& Batch = Tray.Batch;
			const std::vector<FSprig>& Sprigs = R.Drying.at(Tray.Key).Sprigs;
			const float Count = static_cast<float>(Sprigs.size());
			const float LineDays = Rules.IdealDryDays * std::max(Batch.Thickness, 0.1f);
			const float Crumbles = 1.f + (LineDays > 0.f ? Rules.SnapDays / LineDays : 0.f);
			const PlantSim::EStemSign Sign = PlantSim::StemSign(Batch, Rules);
			const char* Stem = Sign == PlantSim::EStemSign::Snaps ? "snaps" : Sign == PlantSim::EStemSign::Crumbles ? "crumbles"
				: Batch.DryProgress < static_cast<float>(W.Tune("StemCreaksFrom")) ? "bends" : "creaks";
			const bool bMoldy = Moldy(Batch);
			for (std::size_t Index = 0; Index < Sprigs.size(); ++Index)
			{
				const FSprig& Sprig = Sprigs[Index];
				const ESpot Spot = SpotOf(Tray, Sprig);
				Json.Object().Int("id", (HarvestNumber(Tray) - 1) * Per + static_cast<int>(Index) + 1).Str("place", RailName(Spot));
				Json.Int("at", OnRail(Sprig) ? Sprig.At : 0).Fixed("fat", Batch.Thickness, 2);
				Json.Fixed("wetGrams", Batch.DryGrams / (1.f - Rules.WetMoisture) / Count, 1).Fixed("grams", PlantSim::WeightGrams(Batch) / Count, 1);
				Json.Str("stem", Stem).Fixed("dryness", std::clamp(Batch.DryProgress / Crumbles, 0.f, 1.f), 3).Array("touching");
				for (const FTray& Other : R.Trays)
				{
					if (!OnRail(Sprig) || !IsHanging(Other))
					{
						continue;
					}
					const std::vector<FSprig>& Others = R.Drying.at(Other.Key).Sprigs;
					for (std::size_t Next = 0; Next < Others.size(); ++Next)
					{
						if ((Other.Key != Tray.Key || Next != Index) && Others[Next].Spot == Sprig.Spot
							&& std::abs(Others[Next].At - Sprig.At) < static_cast<int>(W.Tune("LineApart")))
						{
							Json.IntItem((HarvestNumber(Other) - 1) * Per + static_cast<int>(Next) + 1);
						}
					}
				}
				Json.Close().Bool("moldy", bMoldy);
				if (Sprig.bTagged)
				{
					// On the clock's own scale, so that clock.hour less this is how long ago, also past midnight.
					Json.Object("tag").Fixed("grams", Sprig.TagGrams, 1)
						.Int("hour", EconomySim::HourOf(Now()) - (HourNow - Sprig.TagHour)).Close();
				}
				else
				{
					Json.Null("tag");
				}
				Json.Close();
			}
		}
		Json.Close().Close();

		const FTray* Down = PourTray();
		float Grams = 0.f;
		float Damp = 0.f;
		if (Down != nullptr)
		{
			Grams = std::max(0.f, LooseGrams(*Down) - R.Drying.at(Down->Key).Poured);
			Damp = std::clamp((Down->Batch.Moisture - Rules.SellableMaxMoisture) / (Rules.WetMoisture - Rules.SellableMaxMoisture), 0.f, 1.f);
		}
		Json.Object("tray").Fixed("grams", Grams, 1).Fixed("damp", Damp, 3).Close();

		const auto Smell = [this](const char* Sign, const PlantSim::FBatch& Batch, bool bMoldy) -> std::string
		{
			const std::string Word = Sign;
			if (Word == "empty")
			{
				return "";
			}
			return bMoldy ? "Musty, like a wet basement" : Word == "fog" ? "Sharp, like cut grass" : Word == "soft" ? "Muggy and sweet"
				: Batch.AromaKeep >= static_cast<float>(W.Tune("SmellFullKeep")) ? "Full and rich" : "Faint";
		};
		const auto SignOf = [&Rules](const PlantSim::FBatch& Batch)
		{
			const PlantSim::EJarSign Sign = PlantSim::JarSign(Batch, Rules);
			return Sign == PlantSim::EJarSign::Fog ? "fog" : Sign == PlantSim::EJarSign::Soft ? "soft" : "crisp";
		};
		const int Empty = EmptyJar();
		bool bEmptyDone = false;
		const auto EmptyJson = [&]()
		{
			bEmptyDone = true;
			const float Poured = Down == nullptr ? 0.f : R.Drying.at(Down->Key).Poured;
			PlantSim::FBatch Jarred = Down == nullptr ? PlantSim::FBatch() : Down->Batch;
			PlantSim::MoveToJar(Jarred, Rules);
			const char* Sign = Poured > 0.f ? SignOf(Jarred) : "empty";
			// It holds the harvest it waits for, so one bud's worth of pouring is never nothing.
			float Holds = Down != nullptr ? PlantSim::WeightGrams(Down->Batch) : DryWeight(W.Starter().BestHarvest);
			for (const FTray& Tray : R.Trays)
			{
				Holds = Down == nullptr && IsHanging(Tray) && HarvestNumber(Tray) == Empty ? Tray.HarvestGrams : Holds;
			}
			Json.Object().Int("id", Empty).Fixed("grams", Poured, 1).Fixed("holds", Holds, 1).Bool("lidOff", R.bPourLidOff).Str("sign", Sign);
			if (Poured > 0.f)
			{
				Json.Bool("pouring", true); // the one being filled: a jar with less than it holds may be done
			}
			Json.Fixed("damp", 0.0, 3).Bool("aired", false).Str("smell", Smell(Sign, Jarred, Poured > 0.f && Moldy(Jarred)));
			Json.Fixed("fog", !R.bPourLidOff && std::string(Sign) == "fog" ? 0.5 : 0.0, 3).Close();
		};
		Json.Array("jars");
		for (const FTray& Tray : R.Trays)
		{
			const int Number = HarvestNumber(Tray);
			if (JarredHarvest(Number) != &Tray)
			{
				continue;
			}
			if (!bEmptyDone && Empty < Number)
			{
				EmptyJson();
			}
			const PlantSim::FBatch& Batch = Tray.Batch;
			const char* Sign = SignOf(Batch);
			const float Holds = std::max(PlantSim::WeightGrams(Batch), Tray.HarvestGrams);
			const float Activity = PlantSim::JarWaterActivity(Batch, Rules);
			const bool bFog = !Batch.bLidOff && std::string(Sign) == "fog";
			Json.Object().Int("id", Number).Fixed("grams", LooseGrams(Tray), 1).Fixed("holds", Holds, 1).Bool("lidOff", Batch.bLidOff).Str("sign", Sign);
			Json.Fixed("damp", std::clamp(Batch.Sweat, 0.f, 1.f), 3).Bool("aired", Batch.bAired).Str("smell", Smell(Sign, Batch, Moldy(Batch)));
			Json.Fixed("fog", bFog ? std::clamp((Activity - Rules.JarMoldActivity) * 8.f + 0.3f, 0.f, 1.f) : 0.f, 3).Close();
		}
		if (!bEmptyDone)
		{
			EmptyJson();
		}
		return Json.Close().Close().Text();
	}
}
