// What a harvest is like, what that does to its price, and who says what about it. See Game.h.
//
// The reasons and their prices come from the simulation (Day/BudStory.h). Here they become
// what the page draws, the lines the player and the regulars say, and each harvest's last line.

#include "Game.h"

#include <algorithm>
#include <cmath>

namespace Proto
{
	using DaySim::EBudCause;
	using DaySim::ECutTime;
	using PlantSim::ETrouble;

	namespace
	{
		const char* CauseName(EBudCause Cause)
		{
			switch (Cause)
			{
			case EBudCause::Grow: return "Grow";
			case EBudCause::Cut: return "Cut";
			case EBudCause::Trim: return "Trim";
			}
			return "";
		}

		const char* TroubleName(ETrouble Trouble)
		{
			switch (Trouble)
			{
			case ETrouble::None: return "Uneven"; // no single thing: a pot a bit too dry, too often
			case ETrouble::Dry: return "Dry";
			case ETrouble::Soaked: return "Soaked";
			case ETrouble::Hungry: return "Hungry";
			case ETrouble::Burnt: return "Burnt";
			case ETrouble::Dim: return "Dim";
			case ETrouble::BrokenNights: return "Airy";
			case ETrouble::Seeded: return "Seeded";
			case ETrouble::Count: break;
			}
			return "";
		}

		// The names web/closeups/bud.js draws a trouble by.
		const char* TroubleDrawn(ETrouble Trouble)
		{
			switch (Trouble)
			{
			case ETrouble::None: return "none";
			case ETrouble::Dry: return "dry";
			case ETrouble::Soaked: return "soaked";
			case ETrouble::Hungry: return "hungry";
			case ETrouble::Burnt: return "burn";
			case ETrouble::Dim: return "weak";
			case ETrouble::BrokenNights: return "weak"; // small uneven buds, until airy and seeded buds have pictures of their own
			case ETrouble::Seeded: return "none";
			case ETrouble::Count: break;
			}
			return "none";
		}

		// What gone wrong with a grow looks like to a customer, and in the player's own hand.
		const char* GrowWord(ETrouble Trouble)
		{
			switch (Trouble)
			{
			case ETrouble::Burnt: return "Burnt";
			case ETrouble::BrokenNights: return "Airy";
			case ETrouble::Seeded: return "Seeded";
			default: return "Loose";
			}
		}

		const char* KindOf(const DaySim::FBudStory& Story, EBudCause Cause, bool bNamed)
		{
			if (!bNamed)
			{
				return "Fine";
			}
			switch (Cause)
			{
			case EBudCause::Grow: return TroubleName(Story.Trouble);
			case EBudCause::Cut: return Story.Cut == ECutTime::Late ? "Late" : "Early";
			case EBudCause::Trim: return "Rough";
			}
			return "";
		}
	}

	// What the player did, not what the plant felt. Where there is no bottle, a pot only runs out of
	// food when the can has washed it out: too much water, told as that.
	DaySim::FBudStory FGame::TellBudHere(const PlantSim::FBatch& Batch, const std::string& Strain) const
	{
		DaySim::FBudStory Story = DaySim::TellBud(Batch, SeedKind(Strain).BestHarvest, *SeedKind(Strain).Strain, *W.PlantRules);
		if (!(W.PlantRules->FeedUseMultiplier > 0.f) && Story.Trouble == PlantSim::ETrouble::Hungry)
		{
			Story.Trouble = PlantSim::ETrouble::Soaked;
		}
		return Story;
	}

	const char* FGame::GradeWord(PlantSim::EGrade Grade)
	{
		switch (Grade)
		{
		case PlantSim::EGrade::Shake: return "Shake";
		case PlantSim::EGrade::Mids: return "Mids";
		case PlantSim::EGrade::Good: return "Good";
		case PlantSim::EGrade::Loud: return "Loud";
		case PlantSim::EGrade::Exotic: return "Exotic";
		}
		return "";
	}

	const FTray* FGame::TrayOf(const FShelfBag& Bag) const
	{
		const std::string Key = Bag.From.empty() && Bag.bStash ? StashKey : Bag.From;
		const auto Found = std::find_if(R.Trays.begin(), R.Trays.end(), [&Key](const FTray& Tray) { return Tray.Key == Key; });
		return Found == R.Trays.end() ? nullptr : &*Found;
	}

	FTray* FGame::TrayOf(const FShelfBag& Bag)
	{
		const FTray* Tray = static_cast<const FGame*>(this)->TrayOf(Bag);
		return Tray == nullptr ? nullptr : FindTray(Tray->Key);
	}

	bool FGame::IsNamed(const DaySim::FBudStory& Story, EBudCause Cause) const
	{
		// Little leaves through the bud and seeds in it show for themselves, however few points they cost.
		const bool bShows = Cause == EBudCause::Grow && (Story.Trouble == PlantSim::ETrouble::BrokenNights || Story.Trouble == PlantSim::ETrouble::Seeded);
		return bShows || Story.Lost(Cause) >= static_cast<float>(W.Tune("BudRemarkPoints"));
	}

	// Nobody praises a bud whose small slips come to as much as a mistake they'd name.
	bool FGame::NothingToFault(const DaySim::FBudStory& Story, std::initializer_list<EBudCause> Causes) const
	{
		float Lost = 0.f;
		for (const EBudCause Cause : Causes)
		{
			Lost += std::max(Story.Lost(Cause), 0.f);
		}
		return Lost < static_cast<float>(W.Tune("BudRemarkPoints"));
	}

	// A harvest that is still wet is judged as it will be if it comes down as soon as it is dry, so
	// the price shown the moment it is cut isn't a wet bud's. What has already gone wrong with it stays.
	DaySim::FBudStory FGame::StoryOf(const FTray& Tray) const
	{
		PlantSim::FBatch Batch = Tray.Batch;
		if (CutsWet() && Batch.Stage == PlantSim::EBatchStage::Drying && IsDamp(Tray))
		{
			PlantSim::HangBatch(Batch, *W.PlantRules, false, 0.f);
			// Hour by game hour, as the clock dries it; not for ever, should a table's buds never dry.
			for (int Hour = 0; Hour < 60 * PlantSim::HoursPerDay && Batch.DryProgress < 1.f; ++Hour)
			{
				PlantSim::AdvanceBatchGameHour(Batch, *W.PlantRules, 1.f);
			}
		}
		return TellBudHere(Batch, Tray.Strain);
	}

	// Molded on the line, or left hanging until the smell went: no bud to call flawless.
	bool FGame::IsSpoiled(const FTray& Tray) const
	{
		return CutsWet() && (Tray.Batch.MoldDays > 0.f || Tray.Batch.AromaKeep < static_cast<float>(W.Tune("SmellFullKeep")));
	}

	// ---- What the page draws

	std::string FGame::BudJson(const FTray& Tray, int Package, bool bLines) const
	{
		if (!TellsBuds())
		{
			return "null";
		}
		const DaySim::FBudStory Story = StoryOf(Tray);
		const DaySim::FBudPrice Price = DaySim::PriceBud(Story, Setup(), *W.PlantRules, Package);
		// The jar and the branch came from somebody else, so they have a price but no story of the player's.
		const bool bOwn = !Tray.bStash && !IsGift(Tray);
		const auto Named = [this, bOwn, &Story](EBudCause Cause) { return bOwn && IsNamed(Story, Cause); };
		const bool bGrow = Named(EBudCause::Grow);
		const bool bCut = Named(EBudCause::Cut);
		const bool bTrim = Named(EBudCause::Trim);

		FJson Json;
		Json.Object().Bool("stash", Tray.bStash).Raw("label", LabelJson(Tray)).Str("grade", GradeWord(PlantSim::GradeForScore(Story.Score(), *W.PlantRules)));
		Json.Bool("flawless", bOwn && !bGrow && !bCut && !bTrim && Price.Worth >= Price.Best && !IsSpoiled(Tray));
		// A seed that ripens late can beat the best of an ordinary one: the lamp grew that much, so it can.
		Json.Fixed("harvestGrams", Tray.HarvestGrams, 1).Fixed("bestGrams", bOwn ? std::max(DryWeight(SeedKind(Tray.Strain).BestHarvest), Tray.HarvestGrams) : 0.f, 1);
		// A fine trim is drawn without a leaf, so the picture never shows a fault the words don't.
		Json.Object("look").Fixed("trim", bTrim ? Story.TrimQuality : 1.f, 2).Fixed("health", bGrow ? Story.CareShare : 1.f, 2);
		Json.Str("ripeness", !bCut ? "ready" : Story.Cut == ECutTime::Late ? "late" : "early");
		Json.Str("trouble", bGrow ? TroubleDrawn(Story.Trouble) : "none").Close();

		if (bLines)
		{
			std::vector<std::string> Situations;
			if (bGrow)
			{
				// The one look that isn't the customers' word: "seeds", not "seeded".
				Situations.push_back(Story.Trouble == ETrouble::Seeded ? std::string("LookSeeds") : std::string("Look") + GrowWord(Story.Trouble));
			}
			if (bCut)
			{
				Situations.push_back(Story.Cut == ECutTime::Late ? "LookAmber" : "LookSmall");
			}
			if (bTrim)
			{
				Situations.push_back("LookLeafy");
			}
			if (Situations.empty())
			{
				Situations.push_back(Tray.bStash ? "Inspect_StashJar" : "LookGood");
			}
			Json.Array("lines");
			for (const std::string& Situation : Situations)
			{
				// The first row, always: looking twice shows the same bud, and must not use up a turn of the story's dice.
				const auto Row = std::find_if(W.Barks.begin(), W.Barks.end(),
					[&Situation](const FBarkRow& Bark) { return Bark.Speaker == "Player" && Bark.Situation == Situation; });
				if (Row != W.Barks.end())
				{
					Json.RawItem(SpokenJson(Fill(Row->Name, Row->Line, FMention())));
				}
			}
			Json.Close();
		}

		const bool bPackage = Package >= 0 && Package < static_cast<int>(Setup().PackageSizes.size());
		const FCents Step = std::max<FCents>(1, static_cast<FCents>(W.Tune("PriceStepCents")));
		Json.Object("price").Str("package", bPackage ? Setup().PackageSizes[static_cast<std::size_t>(Package)].Name : "");
		Json.Int("bestCents", bOwn ? Price.Best : Price.Worth).Int("usualCents", Price.Usual).Int("worthCents", Price.Worth);
		// As the phone's price can be set, so the two can be held side by side.
		Json.Int("perGramCents", (Price.WorthPerGram + Step / 2) / Step * Step).Array("steps");
		for (int Index = 0; Index < DaySim::BudCauseCount && bOwn; ++Index)
		{
			const EBudCause Cause = static_cast<EBudCause>(Index);
			Json.Object().Str("cause", CauseName(Cause)).Str("kind", KindOf(Story, Cause, Named(Cause))).Int("cents", -Price.Lost[Index]).Close();
		}
		return Json.Close().Close().Close().Text();
	}

	// What was done to it, in the hand of whoever did it, and never how it turned out. One line so far: the
	// loupe, the line, the stems and the glass each bring theirs. A save from before the label has no hour to write.
	std::string FGame::LabelJson(const FTray& Tray) const
	{
		const std::string Hand = Tray.bStash || IsGift(Tray) ? "Plumber" : "Player";
		FMention Mention;
		Mention.Visit = Tray.Cut;
		FJson Json;
		Json.Object().Str("name", Product(Tray)).Str("hand", Hand).Array("lines");
		const auto Row = std::find_if(W.Barks.begin(), W.Barks.end(),
			[&Hand](const FBarkRow& Bark) { return Bark.Speaker == Hand && Bark.Situation == "Label_Cut"; });
		if (Row != W.Barks.end() && (Tray.bStash || Tray.Cut > 0))
		{
			Json.RawItem(SpokenJson(Fill(Row->Name, Row->Line, Mention)));
		}
		return Json.Close().Close().Text();
	}

	// After the money: what they paid, and why it was that.
	void FGame::PricedCue(const std::string& Speaker, const char* Result, int Package, FCents Asked, FCents Paid)
	{
		const FShelfBag* Bag = FindBag(R.OfferedBag);
		const FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
		if (Tray != nullptr && TellsBuds())
		{
			Cue(FJson().Object().Str("cue", "Priced").Str("customer", Speaker).Str("result", Result).Int("askCents", Asked).Int("paidCents", Paid)
				.Raw("story", BudJson(*Tray, Package, false)).Close().Text());
		}
	}

	// ---- What customers say about it

	// Each regular says a thing about a harvest once. What they said is kept for its last line.
	bool FGame::Remark(const std::string& Speaker, FTray& Tray, const std::string& Situation, const FMention& Mention)
	{
		const std::string Said = Speaker + " " + Situation;
		if (std::find(Tray.Heard.begin(), Tray.Heard.end(), Said) != Tray.Heard.end())
		{
			return false;
		}
		const auto Has = [this, &Speaker](const std::string& Wanted)
		{
			return std::any_of(W.Barks.begin(), W.Barks.end(), [&](const FBarkRow& Row) { return Row.Speaker == Speaker && Row.Situation == Wanted; });
		};
		if (!Has(Situation))
		{
			return false; // somebody with no words for it hasn't said it
		}
		// The first time a run meets a fault or a finish, whoever notices it says it plainly and guesses at the
		// step, where they have such a line. After that everybody has only their own way of putting it.
		const auto IsIt = [&Situation](const std::string& Heard) { return Heard.substr(Heard.find(' ') + 1) == Situation; };
		const bool bMet = std::any_of(R.Trays.begin(), R.Trays.end(),
			[&IsIt](const FTray& Any) { return std::any_of(Any.Heard.begin(), Any.Heard.end(), IsIt); });
		const std::string Plainly = Situation + "_First";
		Tray.Heard.push_back(Said);
		Say(Speaker, !bMet && Has(Plainly) ? Plainly : Situation, Mention);
		return true;
	}

	// At the door they can look and smell: leaf, loose or burnt buds, or nothing to fault.
	bool FGame::RemarkAtDoor(const std::string& Speaker, const FMention& Mention)
	{
		const FShelfBag* Bag = FindBag(R.OfferedBag);
		FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
		if (!TellsBuds() || Tray == nullptr || Tray->bStash || IsGift(*Tray))
		{
			return false;
		}
		const DaySim::FBudStory Story = StoryOf(*Tray);
		const bool bGrow = IsNamed(Story, EBudCause::Grow);
		const bool bTrim = IsNamed(Story, EBudCause::Trim);
		if (!bGrow && !bTrim)
		{
			// Nor from somebody who is about to say it isn't worth the price, for a fault nobody sees at a door.
			const DaySim::FBudPrice Price = DaySim::PriceBud(Story, Setup(), *W.PlantRules, Mention.Package);
			if (NothingToFault(Story, { EBudCause::Grow, EBudCause::Trim }) && Price.Worth >= Price.Usual)
			{
				return Remark(Speaker, *Tray, "BudGood", Mention);
			}
			return false;
		}
		if (bTrim && (!bGrow || Story.Lost(EBudCause::Trim) >= Story.Lost(EBudCause::Grow)))
		{
			return Remark(Speaker, *Tray, "BudLeafy", Mention);
		}
		return Remark(Speaker, *Tray, std::string("Bud") + GrowWord(Story.Trouble), Mention);
	}

	// The bag is theirs, at a price well under what they'd have paid for it. Never said of a bud
	// with anything wrong with it, the cut included, which they only find out about later.
	bool FGame::RemarkUnderpriced(const std::string& Speaker, const FMention& Mention, FCents Paid)
	{
		const double Most = static_cast<double>(WouldPay) * (1.0 - W.Tune("BudUnderpricedShare"));
		const FShelfBag* Bag = FindBag(R.OfferedBag);
		FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
		if (!TellsBuds() || Tray == nullptr || Tray->bStash || IsGift(*Tray) || IsSpoiled(*Tray) || !(static_cast<double>(Paid) <= Most))
		{
			return false;
		}
		const DaySim::FBudStory Story = StoryOf(*Tray);
		if (IsNamed(Story, EBudCause::Grow) || IsNamed(Story, EBudCause::Cut) || IsNamed(Story, EBudCause::Trim)
			|| !NothingToFault(Story, { EBudCause::Grow, EBudCause::Cut, EBudCause::Trim }))
		{
			return false;
		}
		return Remark(Speaker, *Tray, "BudUnderpriced", Mention);
	}

	// A while later they have tried it: cut at the wrong hour, or nothing wrong at all.
	void FGame::RemarkLater(const std::string& Speaker, const FMention& Mention, bool bLightBag)
	{
		const FShelfBag* Bag = FindBag(R.OfferedBag);
		FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
		if (!TellsBuds() || Tray == nullptr || IsGift(*Tray))
		{
			return;
		}
		if (Tray->bStash)
		{
			// Same as always: what every harvest will be held against.
			if (!bLightBag)
			{
				Remark(Speaker, *Tray, "BudUsual", Mention);
			}
			return;
		}
		const DaySim::FBudStory Story = StoryOf(*Tray);
		if (IsNamed(Story, EBudCause::Cut))
		{
			Remark(Speaker, *Tray, Story.Cut == ECutTime::Late ? "BudSleepy" : "BudWeak", Mention);
		}
		else if (!bLightBag && !IsSpoiled(*Tray) && NothingToFault(Story, { EBudCause::Grow, EBudCause::Cut, EBudCause::Trim }))
		{
			// Not in the same breath as a complaint about the weight. The next full bag gets it.
			Remark(Speaker, *Tray, "BudGreat", Mention);
		}
	}

	// ---- A harvest's last line

	void FGame::BudSold(float Grams, FCents Price)
	{
		const FShelfBag* Bag = FindBag(R.OfferedBag);
		FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
		if (Tray != nullptr && !Tray->bStash)
		{
			Tray->SoldGrams += Grams;
			Tray->Made += Price;
		}
	}

	// Sold out: the buds left don't fill the smallest bag anybody orders, and no bag is left that somebody would take.
	void FGame::WriteHarvestLines()
	{
		const float Fills = EconomySim::SmallestOrderGrams(Setup());
		const float Lightest = EconomySim::LightestBagTaken(Setup());
		for (FTray& Tray : R.Trays)
		{
			const bool bBagLeft = std::any_of(R.Bags.begin(), R.Bags.end(),
				[&Tray, Lightest](const FShelfBag& Bag) { return Bag.From == Tray.Key && Bag.Bag.TrueGrams >= Lightest; });
			if (!TellsBuds() || Tray.bStash || IsGift(Tray) || Tray.bToldLast || bBagLeft || !(Tray.SoldGrams > 0.f) || PlantSim::WeightGrams(Tray.Batch) >= Fills)
			{
				continue;
			}
			// Told once the card has been read: a page closed before that tells it the next night, and that is the last time.
			Tray.bToldLast = Tray.bTelling;
			Tray.bTelling = true;
			FMention Mention;
			Mention.HarvestGrams = Tray.HarvestGrams;
			Mention.PerGram = static_cast<FCents>(std::llround(static_cast<double>(Tray.Made) / static_cast<double>(Tray.SoldGrams)));
			std::vector<FSpoken> Lines;
			const auto Add = [this, &Lines, &Mention](const std::string& Situation)
			{
				if (const FBarkRow* Row = PickBark("Narrator", Situation))
				{
					Lines.push_back(Fill(Row->Name, Row->Line, Mention));
				}
			};
			Add("HarvestMade");

			// The two things said most, the first said first among equals. A kind word at the door has no line of its own.
			std::vector<std::pair<std::string, int>> Counts;
			for (const std::string& Said : Tray.Heard)
			{
				const std::string Word = Said.substr(Said.find(' ') + 1 + 3); // without the speaker and "Bud"
				const auto Found = std::find_if(Counts.begin(), Counts.end(), [&Word](const auto& Count) { return Count.first == Word; });
				if (Found != Counts.end())
				{
					++Found->second;
				}
				else if (Word != "Good" && Word != "Underpriced") // neither has a line of its own
				{
					Counts.push_back({ Word, 1 });
				}
			}
			std::stable_sort(Counts.begin(), Counts.end(), [](const auto& A, const auto& B) { return A.second > B.second; });
			for (std::size_t Index = 0; Index < Counts.size() && Index < 2; ++Index)
			{
				Add(Counts[Index].first == "Seeded" ? std::string("HeardSeeds") : "Heard" + Counts[Index].first);
			}
			if (!Lines.empty())
			{
				R.Summary.Harvests.push_back(Lines);
			}
		}
	}
}
