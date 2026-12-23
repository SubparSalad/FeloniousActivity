// One hour as the deputy. See DeputyModel.h.

#include "Deputy/DeputyModel.h"

#include "Storage/StashModel.h"

#include <algorithm>
#include <iterator>

namespace DeputySim
{
	namespace
	{
		constexpr CaseSim::EWarrant SearchWarrant = CaseSim::EWarrant::Search;

		// The hour's own numbers for who and where. They only have to differ from each other.
		CaseSim::FLink SuspectOf(EDoor Door) { return { CaseSim::ELinkKind::Person, 1u + static_cast<std::uint32_t>(Door) }; }
		CaseSim::FLink PlaceOf(EDoor Door) { return { CaseSim::ELinkKind::Place, 1u + static_cast<std::uint32_t>(Door) }; }
		CaseSim::FLink SpeakerOf(int Lead) { return { CaseSim::ELinkKind::Person, 100u + static_cast<std::uint32_t>(Lead) }; }

		// A list as long as its table, however broken the number is.
		int Within(int Count, int Max) { return std::clamp(Count, 0, Max); }
		bool IsLead(const FData& Data, int Lead) { return Lead >= 0 && Lead < Within(Data.LeadCount, MaxLeads); }
		bool IsSpot(const FData& Data, int Spot) { return Spot >= 0 && Spot < Within(Data.SpotCount, MaxSpots); }
		// Where things are this time. An hour from a save whose row is gone has nothing hidden anywhere.
		FHideRow HideOf(const FHour& Hour, const FData& Data)
		{
			return Hour.Hide >= 0 && Hour.Hide < Within(Data.HideCount, MaxHides) ? Data.Hides[Hour.Hide] : FHideRow{};
		}
		int ProductSpotOf(const FHour& Hour, const FData& Data)
		{
			const FHideRow Row = HideOf(Hour, Data);
			return Hour.bMoved ? Row.MovesTo : Row.ProductSpot;
		}

		CaseSim::FCase& FileOf(FHour& Hour, EDoor Door) { return Hour.Files[static_cast<int>(Door)]; }
		const CaseSim::FCase& FileOf(const FHour& Hour, EDoor Door) { return Hour.Files[static_cast<int>(Door)]; }

		// The same clock for both files.
		void PassHours(FHour& Hour, const FData& Data, int Hours)
		{
			for (int Passed = 0; Passed < Hours; ++Passed)
			{
				for (CaseSim::FCase& File : Hour.Files)
				{
					CaseSim::AdvanceGameHour(File, Data.Case);
				}
			}
		}
		void PassUntil(FHour& Hour, const FData& Data, int HourOfDay)
		{
			const int Now = CaseSim::HourOfDay(Hour.Files[0].Minute);
			const int Ahead = (HourOfDay - Now + CaseSim::HoursPerDay) % CaseSim::HoursPerDay;
			PassHours(Hour, Data, Ahead > 0 ? Ahead : CaseSim::HoursPerDay);
		}

		// What every action checks first.
		EResult Ready(const FHour& Hour, const FData& Data, EPhase Phase)
		{
			return !Data.Rules.bEnabled ? EResult::Off : (Hour.Phase == Phase ? EResult::Done : EResult::NotNow);
		}

		void SpendBlock(FHour& Hour, const FData& Data)
		{
			--Hour.BlocksLeft;
			PassHours(Hour, Data, Within(Data.Rules.BlockHours, CaseSim::HoursPerDay));
		}

		// 1B did nothing: what the file has on that door counts for nothing from now on.
		void Clear(FHour& Hour, const FData& Data, EDoor Door, FNews& OutNews)
		{
			for (int Lead = 0; Lead < Within(Data.LeadCount, MaxLeads); ++Lead)
			{
				if (Data.Leads[Lead].Door == Door)
				{
					CaseSim::WithdrawItem(FileOf(Hour, Door), Hour.Items[Lead]);
				}
			}
			Hour.bCleared = true;
			OutNews.bCleared = true;
		}

		// A lead is worked: its card goes into the file, 2C notices what there was to notice, and
		// it may give away where the stash is.
		void Learn(FHour& Hour, const FData& Data, int Lead, CaseSim::EBasis Basis, int LedBy, FNews& OutNews)
		{
			const FLeadRow& Row = Data.Leads[Lead];
			Hour.bWorked[Lead] = true;
			Hour.Notice += Row.Notice;
			const int Kind = static_cast<int>(Row.Evidence);
			if (Kind >= 0 && Kind < CaseSim::EvidenceCount)
			{
				const bool bSaid = Data.Case.Evidence[Kind].bNeedsConfirming; // somebody's word, and not what the deputy saw
				const CaseSim::FLink Who = bSaid ? SpeakerOf(Lead) : (Row.How == EHow::Knock || Row.How == EHow::Lie ? SuspectOf(Row.Door) : PlaceOf(Row.Door));
				CaseSim::FCase& File = FileOf(Hour, Row.Door);
				Hour.Items[Lead] = CaseSim::RecordLegwork(File, Data.Case, Row.Evidence, Row.Times, PlaceOf(Row.Door), Who, Basis, LedBy);
				const CaseSim::FItem* Item = CaseSim::FindItem(File, Hour.Items[Lead]);
				OutNews.Card = Item != nullptr ? Lead : -1;
				OutNews.bCantUse = Item != nullptr && Item->Excluded != CaseSim::EExclusion::None;
			}
			// Nothing to read in a face that a deputy had no right to be looking at.
			if (HideOf(Hour, Data).ToldBy == Lead && !Hour.bMoved && !OutNews.bCantUse)
			{
				Hour.bKnowsSpot = true;
				OutNews.bTell = true;
			}
		}
		// How the deputy came by it, when nothing was wrong with how.
		CaseSim::EBasis BasisOf(const FData& Data, int Lead)
		{
			const int Kind = static_cast<int>(Data.Leads[Lead].Evidence);
			return Kind >= 0 && Kind < CaseSim::EvidenceCount && Data.Case.Evidence[Kind].bNeedsConfirming ? CaseSim::EBasis::Report : CaseSim::EBasis::PlainView;
		}

		// What is still in the room, found or not.
		bool InTheRoom(const FHour& Hour, EFind Find)
		{
			return !Hour.bMoved || Find == EFind::Product || Find == EFind::Packaging;
		}

		// Somebody goes through one spot. One roll for the spot, however much is in it.
		void Look(FHour& Hour, const FData& Data, int Spot, FNews& OutNews)
		{
			const FSpotRow& Row = Data.Spots[Spot];
			const FHideRow Hide = HideOf(Hour, Data);
			const bool bMissed = StashSim::Overlooked(Row.Concealment, Hour.Random);
			const bool bThere[FindCount] = { Row.bPlants, Spot == ProductSpotOf(Hour, Data), Spot == Hide.PackagingSpot, Spot == Hide.CashSpot };
			for (int Find = 0; Find < FindCount; ++Find)
			{
				const EFind What = static_cast<EFind>(Find);
				const bool bKnown = What == EFind::Product && Hour.bKnowsSpot;
				if (bThere[Find] && InTheRoom(Hour, What) && !Hour.bFound[Find] && (bKnown || !bMissed))
				{
					Hour.bFound[Find] = true;
					OutNews.bFound[Find] = true;
				}
			}
		}

		ECardNote NoteFor(const FHour& Hour, const FData& Data, EDoor Door, int Lead)
		{
			const FLeadRow& Row = Data.Leads[Lead];
			if (Row.Door != Door)
			{
				return ECardNote::OtherDoor;
			}
			const CaseSim::FCase& File = FileOf(Hour, Door);
			const CaseSim::FItem* Item = CaseSim::FindItem(File, Hour.Items[Lead]);
			if (Item != nullptr && (Item->Excluded != CaseSim::EExclusion::None || !(Item->Strength > 0.f)))
			{
				return ECardNote::CantUse;
			}
			const float FreshMinutes = Data.Case.Warrants[static_cast<int>(SearchWarrant)].FreshDays * static_cast<float>(CaseSim::MinutesPerDay);
			if (Item == nullptr || !(CaseSim::ItemStrengthNow(File, Data.Case, *Item) > 0.f) || static_cast<float>(File.Minute - Item->LastAtMinute) > FreshMinutes)
			{
				return ECardNote::OldNews;
			}
			return Row.Shows == EShows::None || Item->bConfirmed ? ECardNote::Counts : ECardNote::NotConfirmed;
		}

		// The defense goes after the one kind of evidence that hurts a case in court the most,
		// and the judge rules on it, for good.
		struct FDefense
		{
			CaseSim::EEvidence Argued = CaseSim::NoEvidence;
			bool bSearchFell = false;
		};
		FDefense Defend(CaseSim::FCase& File, const FData& Data, int CaseNumber)
		{
			FDefense Defense;
			float Keeps[CaseSim::EvidenceCount];
			std::fill(std::begin(Keeps), std::end(Keeps), 1.f);
			float Least = CaseSim::WeighArguments(File, Data.Case, CaseNumber, Keeps).Before.Total;
			for (int Kind = 0; Kind < CaseSim::EvidenceCount; ++Kind)
			{
				const CustodySim::FSpotRow& Weak = Data.Custody.Spots[Kind];
				if (!Weak.bActive || !(Weak.KeepsShare < 1.f))
				{
					continue;
				}
				Keeps[Kind] = Weak.KeepsShare;
				const float Left = CaseSim::WeighArguments(File, Data.Case, CaseNumber, Keeps).After.Total;
				Keeps[Kind] = 1.f;
				if (Left < Least)
				{
					Least = Left;
					Defense.Argued = static_cast<CaseSim::EEvidence>(Kind);
				}
			}
			if (Defense.Argued != CaseSim::NoEvidence)
			{
				const int Kind = static_cast<int>(Defense.Argued);
				Keeps[Kind] = Data.Custody.Spots[Kind].KeepsShare;
				Defense.bSearchFell = CaseSim::RuleOnArguments(File, Data.Case, CaseNumber, Keeps).FellCount > 0;
			}
			return Defense;
		}

		// What the judge sees coming: with this warrant and the plants found, would the search stand up?
		bool IsThin(CaseSim::FCase File, const FData& Data)
		{
			const int CaseNumber = File.CaseNumber;
			CaseSim::FSearch Search;
			Search.Place = File.Warrant.Place;
			Search.bGrowFound = true;
			CaseSim::ResolveSearch(File, Data.Case, Search);
			CaseSim::Arrest(File, Data.Case);
			return Defend(File, Data, CaseNumber).bSearchFell;
		}
	}

	FHour NewHour(const FData& Data, std::uint64_t Seed, int LastHide)
	{
		FHour Hour;
		if (!Data.Rules.bEnabled)
		{
			return Hour;
		}
		// A number of the hour's own, as every other system has: its dice aren't the case file's.
		constexpr std::uint64_t HourStream = 0xD1B54A32D192ED03ull;
		const std::uint64_t Mixed = Seed ^ HourStream;
		Hour.Random = CraftSim::SeededRandom(static_cast<std::uint32_t>(Mixed ^ (Mixed >> 32)));

		// Any layout but the last one.
		const int Hides = Within(Data.HideCount, MaxHides);
		const bool bSkip = LastHide >= 0 && LastHide < Hides && Hides > 1;
		const int Choices = Hides - (bSkip ? 1 : 0);
		if (Choices > 0)
		{
			const int Pick = std::min(static_cast<int>(CraftSim::NextUnit(Hour.Random) * static_cast<float>(Choices)), Choices - 1);
			Hour.Hide = bSkip && Pick >= LastHide ? Pick + 1 : Pick;
		}

		// The night before: the first cards are written, and both files land on the deputy's desk.
		const std::int64_t Night = static_cast<std::int64_t>(Within(Data.Rules.NightNoteHour, CaseSim::HoursPerDay - 1)) * CaseSim::MinutesPerHour;
		for (int Door = 0; Door < DoorCount; ++Door)
		{
			const EDoor At = static_cast<EDoor>(Door);
			Hour.Files[Door] = CaseSim::NewCase(Data.Case, Seed + static_cast<std::uint64_t>(Door), SuspectOf(At), PlaceOf(At), Night);
			CaseSim::HandToPlayer(Hour.Files[Door], Data.Case);
		}
		FNews Unheard;
		for (int Lead = 0; Lead < Within(Data.LeadCount, MaxLeads); ++Lead)
		{
			if (Data.Leads[Lead].How == EHow::InFile)
			{
				Learn(Hour, Data, Lead, BasisOf(Data, Lead), 0, Unheard);
			}
		}
		PassUntil(Hour, Data, Data.Rules.ShiftStartHour);
		Hour.Phase = EPhase::OnShift;
		Hour.Shift = 1;
		Hour.BlocksLeft = Data.Rules.BlocksPerShift;
		Hour.AsksLeft = Data.Rules.JudgeAsksPerShift;
		return Hour;
	}

	EResult Work(FHour& Hour, const FData& Data, int Lead, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (!IsLead(Data, Lead) || Data.Leads[Lead].How != EHow::Legwork)
		{
			return EResult::NoSuchThing;
		}
		const FLeadRow& Row = Data.Leads[Lead];
		if (Hour.bWorked[Lead])
		{
			return EResult::DoneBefore;
		}
		if (Row.bAfterClearing && !Hour.bCleared)
		{
			return EResult::NotYet;
		}
		if (Hour.BlocksLeft <= 0)
		{
			return EResult::NoBlocksLeft;
		}
		if (Row.bFirstBlockOnly && Hour.BlocksLeft < Data.Rules.BlocksPerShift)
		{
			return EResult::OnlyFirst;
		}
		SpendBlock(Hour, Data);
		Learn(Hour, Data, Lead, BasisOf(Data, Lead), 0, OutNews);
		return EResult::Done;
	}

	EResult FollowUp(FHour& Hour, const FData& Data, int Lead, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (!IsLead(Data, Lead))
		{
			return EResult::NoSuchThing;
		}
		const FLeadRow& Row = Data.Leads[Lead];
		if (Hour.bChecked[Lead])
		{
			return EResult::DoneBefore;
		}
		if (Row.Shows == EShows::None || Hour.Items[Lead] == 0 || (Row.Door == EDoor::Apt1B && Hour.bCleared))
		{
			return EResult::NothingToCheck;
		}
		if (Hour.BlocksLeft <= 0)
		{
			return EResult::NoBlocksLeft;
		}
		SpendBlock(Hour, Data);
		Hour.bChecked[Lead] = true;
		if (Row.Shows == EShows::Clears)
		{
			Clear(Hour, Data, Row.Door, OutNews);
		}
		else
		{
			OutNews.bHolds = CaseSim::ConfirmItem(FileOf(Hour, Row.Door), Data.Case, Hour.Items[Lead]);
		}
		return EResult::Done;
	}

	bool IsReason(const FHour& Hour, const FData& Data, EDoor Door, int Reason)
	{
		if (!IsLead(Data, Reason) || Data.Leads[Reason].Door != Door)
		{
			return false;
		}
		const CaseSim::FCase& File = FileOf(Hour, Door);
		const CaseSim::FItem* Item = CaseSim::FindItem(File, Hour.Items[Reason]);
		return Item != nullptr && CaseSim::ItemStrengthNow(File, Data.Case, *Item) > 0.f;
	}

	EResult Knock(FHour& Hour, const FData& Data, int Lead, int Reason, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (!IsLead(Data, Lead) || Data.Leads[Lead].How != EHow::Knock)
		{
			return EResult::NoSuchThing;
		}
		const FLeadRow& Row = Data.Leads[Lead];
		if (Hour.bWorked[Lead])
		{
			return EResult::DoneBefore;
		}
		if (Row.Shows == EShows::Clears && Hour.bCleared)
		{
			return EResult::NothingToCheck;
		}
		if (Row.Door == EDoor::Apt2C && Hour.bMoved)
		{
			return EResult::NobodyHome;
		}
		if (Hour.BlocksLeft <= 0)
		{
			return EResult::NoBlocksLeft;
		}
		// The server checks the reason the deputy gave, before the door opens.
		const CaseSim::EBasis Basis = IsReason(Hour, Data, Row.Door, Reason) ? BasisOf(Data, Lead) : CaseSim::EBasis::NoBasis;
		SpendBlock(Hour, Data);
		if (Row.Shows == EShows::Clears && Basis == CaseSim::EBasis::NoBasis)
		{
			// Nobody shows their brewery to a deputy who can't say why they came. The block is
			// gone, and the door is still there for a better reason.
			OutNews.bCantUse = true;
			return EResult::Done;
		}
		Learn(Hour, Data, Lead, Basis, 0, OutNews);
		if (Row.Shows == EShows::Clears)
		{
			Clear(Hour, Data, Row.Door, OutNews);
		}
		if (Row.Door == EDoor::Apt2C)
		{
			Hour.Phase = EPhase::Talking;
			Hour.Patience = Data.Rules.TalkPatience;
			OutNews.bTalk = true;
		}
		return EResult::Done;
	}

	EResult ShowCard(FHour& Hour, const FData& Data, int Claim, int Lead, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::Talking); First != EResult::Done)
		{
			return First;
		}
		if (Claim < 0 || Claim >= Within(Data.ClaimCount, MaxClaims) || !IsLead(Data, Lead))
		{
			return EResult::NoSuchThing;
		}
		if (Hour.Items[Lead] == 0)
		{
			return EResult::NoCards;
		}
		Hour.Notice += Data.Rules.ShowCardNotice;
		if (Data.Claims[Claim].BrokenBy == Lead)
		{
			// What the lie is worth hangs off the knock: with no true reason to be there, neither counts.
			int Caught = -1;
			int Knocked = 0;
			for (int Other = 0; Other < Within(Data.LeadCount, MaxLeads); ++Other)
			{
				const FLeadRow& Row = Data.Leads[Other];
				Caught = Row.How == EHow::Lie && Row.Door == EDoor::Apt2C ? Other : Caught;
				Knocked = Row.How == EHow::Knock && Row.Door == EDoor::Apt2C ? Hour.Items[Other] : Knocked;
			}
			if (Caught >= 0)
			{
				Learn(Hour, Data, Caught, BasisOf(Data, Caught), Knocked, OutNews);
			}
			Hour.bLieCaught = true;
			OutNews.bLie = true;
			Hour.Patience = 0;
		}
		else
		{
			--Hour.Patience;
		}
		if (Hour.Patience <= 0)
		{
			OutNews.bLawyer = true;
			Hour.Phase = EPhase::OnShift;
		}
		return EResult::Done;
	}

	EResult EndTalk(FHour& Hour, const FData& Data)
	{
		if (const EResult First = Ready(Hour, Data, EPhase::Talking); First != EResult::Done)
		{
			return First;
		}
		Hour.Phase = EPhase::OnShift;
		Hour.Patience = 0;
		return EResult::Done;
	}

	bool HasWarrant(const FHour& Hour)
	{
		const CaseSim::FCase& File = FileOf(Hour, EDoor::Apt2C);
		return File.Warrant.bActive && File.Warrant.Type == SearchWarrant && File.Minute <= File.Warrant.ExpiresAtMinute;
	}

	EResult AskJudge(FHour& Hour, const FData& Data, EDoor Door, const int* Leads, int Count, FAnswer& OutAnswer)
	{
		OutAnswer = FAnswer{};
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (Door >= EDoor::Count)
		{
			return EResult::NoSuchThing;
		}
		if (Hour.AsksLeft <= 0)
		{
			return EResult::AskedToday;
		}
		if (Leads == nullptr || Count <= 0)
		{
			return EResult::NoCards;
		}
		if (Count > std::min(Data.Case.Warrants[static_cast<int>(SearchWarrant)].MaxItems, CaseSim::MaxAffidavitItems))
		{
			return EResult::TooManyCards;
		}
		for (int Index = 0; Index < Count; ++Index)
		{
			if (!IsLead(Data, Leads[Index]) || Hour.Items[Leads[Index]] == 0)
			{
				return EResult::NoSuchThing;
			}
		}
		int Items[CaseSim::MaxAffidavitItems] = {};
		int ItemCount = 0;
		for (int Index = 0; Index < Count; ++Index)
		{
			const ECardNote Note = NoteFor(Hour, Data, Door, Leads[Index]);
			OutAnswer.Notes[OutAnswer.NoteCount++] = Note;
			if (Note != ECardNote::OtherDoor)
			{
				Items[ItemCount++] = Hour.Items[Leads[Index]];
			}
		}
		--Hour.AsksLeft;
		CaseSim::FCase& File = FileOf(Hour, Door);
		// A yes replaces the warrant in hand, and what the court will look at. Keep hold of both.
		const bool bHeldSound = Door == EDoor::Apt2C && HasWarrant(Hour) && !IsThin(File, Data);
		const CaseSim::FWarrant Held = File.Warrant;
		const CaseSim::FRuling HeldRuling = File.LastApproved;
		OutAnswer.Ruling = CaseSim::RequestWarrant(File, Data.Case, SearchWarrant, Items, ItemCount, PlaceOf(Door));
		OutAnswer.bThin = OutAnswer.Ruling.Result == CaseSim::ERuling::Approved && IsThin(File, Data);
		if (OutAnswer.bThin && bHeldSound)
		{
			File.Warrant = Held;
			File.LastApproved = HeldRuling;
		}
		return EResult::Done;
	}

	EResult EndShift(FHour& Hour, const FData& Data, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (Hour.Shift >= Data.Rules.Shifts)
		{
			Hour.Phase = EPhase::Over;
			Hour.Ending = EEnding::OutOfTime;
			OutNews.bOver = true;
			return EResult::Done;
		}
		Hour.Notice += HasWarrant(Hour) ? Data.Rules.WarrantNightNotice : 0;
		if (Hour.Notice >= Data.Rules.NoticeMovesAt && !Hour.bMoved)
		{
			Hour.bMoved = true;
			Hour.bKnowsSpot = false;
			OutNews.bWentDark = true;
		}
		PassUntil(Hour, Data, Data.Rules.ShiftStartHour);
		++Hour.Shift;
		Hour.BlocksLeft = Data.Rules.BlocksPerShift;
		Hour.AsksLeft = Data.Rules.JudgeAsksPerShift;
		return EResult::Done;
	}

	int SearchSeconds(const FHour& Hour, const FData& Data)
	{
		return Within(Hour.BlocksLeft, Data.Rules.BlocksPerShift) * std::max(Data.Rules.SearchSecondsPerBlock, 0);
	}

	EResult StartSearch(FHour& Hour, const FData& Data)
	{
		if (const EResult First = Ready(Hour, Data, EPhase::OnShift); First != EResult::Done)
		{
			return First;
		}
		if (!HasWarrant(Hour))
		{
			return EResult::NoWarrant;
		}
		if (Hour.BlocksLeft <= 0)
		{
			return EResult::NoBlocksLeft;
		}
		Hour.Phase = EPhase::Searching;
		Hour.SecondsLeft = SearchSeconds(Hour, Data);
		Hour.BlocksLeft = 0;
		return EResult::Done;
	}

	EResult CheckSpot(FHour& Hour, const FData& Data, int Spot, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::Searching); First != EResult::Done)
		{
			return First;
		}
		if (!IsSpot(Data, Spot))
		{
			return EResult::NoSuchThing;
		}
		if (Data.Spots[Spot].Seconds > Hour.SecondsLeft)
		{
			return EResult::NoTime;
		}
		Hour.SecondsLeft -= Data.Spots[Spot].Seconds;
		Look(Hour, Data, Spot, OutNews);
		return EResult::Done;
	}

	EResult SendPartner(FHour& Hour, const FData& Data, int Spot, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::Searching); First != EResult::Done)
		{
			return First;
		}
		if (!IsSpot(Data, Spot))
		{
			return EResult::NoSuchThing;
		}
		if (Hour.bPartnerSent)
		{
			return EResult::PartnerBusy;
		}
		Hour.bPartnerSent = true;
		Look(Hour, Data, Spot, OutNews);
		return EResult::Done;
	}

	EResult FinishSearch(FHour& Hour, const FData& Data, FNews& OutNews)
	{
		OutNews = FNews{};
		if (const EResult First = Ready(Hour, Data, EPhase::Searching); First != EResult::Done)
		{
			return First;
		}
		CaseSim::FSearch Search;
		Search.Basis = CaseSim::EBasis::Warrant;
		Search.Place = PlaceOf(EDoor::Apt2C);
		Search.bGrowFound = Hour.bFound[static_cast<int>(EFind::Plants)];
		Search.ProductGrams = Hour.bFound[static_cast<int>(EFind::Product)] ? Data.Rules.ProductGrams : 0.f;
		Search.bPackagingFound = Hour.bFound[static_cast<int>(EFind::Packaging)];
		Search.CashCents = Hour.bFound[static_cast<int>(EFind::Cash)] ? Data.Rules.Cash : 0;
		CaseSim::FCase& File = FileOf(Hour, EDoor::Apt2C);
		if (CaseSim::ResolveSearch(File, Data.Case, Search).FoundCount == 0)
		{
			Hour.Ending = EEnding::NothingThere;
		}
		else
		{
			// A scale and some cash tie nobody to a crime by themselves.
			const CaseSim::FArrestReport Report = CaseSim::Arrest(File, Data.Case);
			Hour.Ending = Report.bHeld && Report.ChargeCount > 0 ? EEnding::Arrested : EEnding::LetGo;
		}
		Hour.Phase = EPhase::Over;
		OutNews.bOver = true;
		return EResult::Done;
	}

	EMood MoodOf(const FHour& Hour, const FData& Data)
	{
		return Hour.bMoved ? EMood::Dark : (Data.Rules.bEnabled && Hour.Notice >= Data.Rules.NoticeWaryAt ? EMood::Wary : EMood::Easy);
	}

	FPage PageOf(const FHour& Hour, const FData& Data)
	{
		FPage Page;
		if (!Data.Rules.bEnabled || Hour.Phase != EPhase::Over)
		{
			return Page;
		}
		Page.Ending = Hour.Ending;
		Page.bCleared = Hour.bCleared;
		for (int Find = 0; Find < FindCount; ++Find)
		{
			const bool bSearched = Hour.Ending != EEnding::OutOfTime && Hour.Ending != EEnding::None;
			Page.bMissed[Find] = bSearched && InTheRoom(Hour, static_cast<EFind>(Find)) && !Hour.bFound[Find];
		}
		if (Hour.Ending != EEnding::Arrested)
		{
			return Page;
		}

		// Court, on a copy: the hour is over, and its file stays as the deputy left it. The arrest
		// started a new case number, so this one is the number before it.
		CaseSim::FCase File = FileOf(Hour, EDoor::Apt2C);
		const int CaseNumber = File.CaseNumber - 1;
		const FDefense Defense = Defend(File, Data, CaseNumber);
		Page.Argued = Defense.Argued;
		Page.bSearchFell = Defense.bSearchFell;
		Page.Court = CaseSim::CourtReview(File, Data.Case, CaseNumber, CaseSim::FlatNoLine(Data.Case));
		const bool bStands = Page.Court.bHeld && Page.Court.ChargeCount > 0;
		Page.Verdict = bStands ? EVerdict::Convicted : EVerdict::Dropped;

		CustodySim::FSentenceAsk Ask;
		Ask.Charges = bStands ? Page.Court.ChargeCount : 0;
		for (int Index = 0; Index < Ask.Charges; ++Index)
		{
			Ask.WorstCharge = std::max(Ask.WorstCharge, Page.Court.Charges[Index].Severity);
		}
		Ask.bLostInCourt = bStands;
		Page.Sentence = CustodySim::WorkOutSentence(Data.Custody, Ask);
		return Page;
	}
}
