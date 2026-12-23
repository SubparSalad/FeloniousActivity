// The case file. See CaseModel.h for how a case builds.

#include "Case/CaseModel.h"

#include <cmath>

namespace CaseSim
{
	namespace
	{
		float Clamp(float Value, float Low, float High)
		{
			if (!std::isfinite(Value))
			{
				return Low;
			}
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		int ClampInt(int Value, int Low, int High)
		{
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		// Rounds down, also for times before midnight of day 1.
		std::int64_t FloorDiv(std::int64_t Value, std::int64_t By)
		{
			const std::int64_t Quotient = Value / By;
			return (Value % By != 0 && Value < 0) ? Quotient - 1 : Quotient;
		}

		std::int64_t DaysToMinutes(int Days)
		{
			return static_cast<std::int64_t>(Days) * MinutesPerDay;
		}

		// splitmix64, as in the heat model: the whole random state is one number,
		// so a save can store it and a reload can't re-roll a custody gap.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(std::uint64_t& State)
		{
			return static_cast<float>(NextRandom(State) >> 40) / 16777216.f;
		}

		// One draw per roll, whatever the chance, so the stream stays in step.
		bool Roll(FCase& Case, float Chance)
		{
			return RandomShare(Case.RandomState) < Chance;
		}

		bool Enabled(const FData& Data)
		{
			return Data.Rules.bEnabled;
		}

		int KindIndex(EEvidence Kind)
		{
			return static_cast<int>(Kind);
		}

		const FEvidenceRow& RowOf(const FData& Data, EEvidence Kind)
		{
			static const FEvidenceRow Missing{};
			const int Index = KindIndex(Kind);
			return Index >= 0 && Index < EvidenceCount ? Data.Evidence[Index] : Missing;
		}

		int ItemCountOf(const FCase& Case)
		{
			return ClampInt(Case.ItemCount, 0, MaxItems);
		}

		int TiedCountOf(const FCase& Case)
		{
			return ClampInt(Case.TiedCount, 0, MaxTies);
		}

		int SearchCountOf(const FCase& Case)
		{
			return ClampInt(Case.SearchCount, 0, MaxSearches);
		}

		bool LinksTied(const FCase& Case, const FItem& Item)
		{
			const int Count = ClampInt(Item.LinkCount, 0, MaxLinks);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (IsTied(Case, Item.Links[Index]))
				{
					return true;
				}
			}
			return false;
		}

		bool LinksTo(const FItem& Item, FLink Link)
		{
			const int Count = ClampInt(Item.LinkCount, 0, MaxLinks);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (SameLink(Item.Links[Index], Link))
				{
					return true;
				}
			}
			return false;
		}

		bool SameLinks(const FItem& A, const FLink* Links, int Count)
		{
			if (A.LinkCount != Count)
			{
				return false;
			}
			for (int Index = 0; Index < Count; ++Index)
			{
				if (!SameLink(A.Links[Index], Links[Index]))
				{
					return false;
				}
			}
			return true;
		}

		// Which items a score looks at: the live case, or a case already in court,
		// whose items keep what they counted for at the arrest.
		struct FView
		{
			bool bCourt = false;
			int CaseNumber = 0;
		};

		FView LiveView(const FCase& Case)
		{
			return FView{ false, Case.CaseNumber };
		}

		float FadeLeft(const FEvidenceRow& Row, const FItem& Item, std::int64_t Minute)
		{
			if (!(Row.FadeDays > 0.f))
			{
				return 1.f;
			}
			const std::int64_t Elapsed = Minute - Item.LastAtMinute;
			if (Elapsed <= 0)
			{
				return 1.f;
			}
			const double Left = 1.0 - static_cast<double>(Elapsed) / (static_cast<double>(Row.FadeDays) * MinutesPerDay);
			return Left > 0.0 ? static_cast<float>(Left) : 0.f;
		}

		bool LabPending(const FCase& Case, const FEvidenceRow& Row, const FItem& Item)
		{
			return Row.LabDays > 0 && Case.Minute < Item.AddedAtMinute + DaysToMinutes(Row.LabDays);
		}

		// What an item counts for. bIgnoreExclusion: as if it hadn't been thrown
		// out, for the judge's "tainted" reason. bForCourt: with the lab assumed
		// done, for the strength it takes to court.
		float ItemValue(const FCase& Case, const FData& Data, const FItem& Item, FView View, bool bIgnoreExclusion, bool bForCourt = false)
		{
			if (!Enabled(Data))
			{
				return 0.f;
			}
			const int Kind = KindIndex(Item.Kind);
			if (Kind < 0 || Kind >= EvidenceCount || !Data.Evidence[Kind].bActive || Item.CaseNumber != View.CaseNumber)
			{
				return 0.f;
			}
			if (Item.Excluded != EExclusion::None && !bIgnoreExclusion)
			{
				return 0.f;
			}
			const float Full = Clamp(Item.Strength, 0.f, 1000.f);
			if (View.bCourt)
			{
				return Item.bWithCourt ? Full : 0.f;
			}
			if (Item.bWithCourt)
			{
				return 0.f;
			}
			const FEvidenceRow& Row = Data.Evidence[Kind];
			const FRules& Rules = Data.Rules;
			if ((Row.bNeedsOpenCase && Case.State != ECaseState::Open) || !LinksTied(Case, Item))
			{
				return 0.f;
			}
			float Value = Full * FadeLeft(Row, Item, Case.Minute);
			if (Item.Custody == ECustody::SkippedStep)
			{
				Value *= Clamp(Rules.SkippedStepShare, 0.f, 1.f);
			}
			if (Row.bNeedsConfirming && !Item.bConfirmed)
			{
				Value *= Clamp(Rules.UnconfirmedShare, 0.f, 1.f);
			}
			if (!bForCourt && LabPending(Case, Row, Item))
			{
				Value *= Clamp(Rules.LabPendingShare, 0.f, 1.f);
			}
			return Value;
		}

		// Adds up strength by kind into a case strength: each kind up to its cap,
		// then the corroboration bonus for every independent source past the first.
		// What a case counts for once this many independent sources add to it.
		float CorroborationTimes(const FRules& Rules, int Sources)
		{
			const int Extra = Sources > 1 ? ClampInt(Sources - 1, 0, ClampInt(Rules.MaxCorroboratingSources, 0, SourceCount)) : 0;
			return 1.f + Clamp(Rules.CorroborationPercent, 0.f, 200.f) / 100.f * static_cast<float>(Extra);
		}

		FBreakdown Aggregate(const FData& Data, const float (&ByKind)[EvidenceCount])
		{
			FBreakdown Split;
			const FRules& Rules = Data.Rules;
			for (int Kind = 0; Kind < EvidenceCount; ++Kind)
			{
				const FEvidenceRow& Row = Data.Evidence[Kind];
				if (!Row.bActive)
				{
					continue;
				}
				const float Capped = Clamp(ByKind[Kind], 0.f, Clamp(Row.MaxStrength, 0.f, 1000.f));
				Split.ByKind[Kind] = Capped;
				const int Source = ClampInt(static_cast<int>(Row.Source), 0, SourceCount - 1);
				Split.BySource[Source] += Capped;
			}
			float Sum = 0.f;
			const float CountsFrom = Clamp(Rules.SourceCountsFrom, 0.f, 1000.f);
			for (int Source = 0; Source < SourceCount; ++Source)
			{
				Sum += Split.BySource[Source];
				if (Split.BySource[Source] > 0.f && Split.BySource[Source] >= CountsFrom)
				{
					++Split.Sources;
				}
			}
			Split.CorroborationTimes = CorroborationTimes(Rules, Split.Sources);
			Split.Total = Sum * Split.CorroborationTimes;
			return Split;
		}

		// The whole case in one view, or one track of it.
		FBreakdown Score(const FCase& Case, const FData& Data, FView View, bool bOneTrack = false, ETrack Track = ETrack::Street)
		{
			float ByKind[EvidenceCount] = {};
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				const int Kind = KindIndex(Item.Kind);
				if (Kind < 0 || Kind >= EvidenceCount || (bOneTrack && Data.Evidence[Kind].Track != Track))
				{
					continue;
				}
				ByKind[Kind] += ItemValue(Case, Data, Item, View, false);
			}
			return Aggregate(Data, ByKind);
		}

		FItem* FindItemMutable(FCase& Case, int ItemId)
		{
			if (ItemId <= 0)
			{
				return nullptr;
			}
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (Case.Items[Index].Id == ItemId)
				{
					return &Case.Items[Index];
				}
			}
			return nullptr;
		}

		bool LeadsToOthers(const FCase& Case, int ItemId)
		{
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (Case.Items[Index].LedBy == ItemId)
				{
					return true;
				}
			}
			return false;
		}

		void RemoveItemAt(FCase& Case, int At)
		{
			const int Count = ItemCountOf(Case);
			for (int Next = At + 1; Next < Count; ++Next)
			{
				Case.Items[Next - 1] = Case.Items[Next];
			}
			Case.ItemCount = Count - 1;
		}

		void CountFaded(FCase& Case, const FItem& Item)
		{
			const int Kind = KindIndex(Item.Kind);
			if (Item.CaseNumber == Case.CaseNumber && !Item.bWithCourt && Kind >= 0 && Kind < EvidenceCount)
			{
				++Case.FadedAway[Kind];
			}
		}

		// Drops items that have faded to nothing, counting them for discovery.
		// Items that were thrown out stay, so the player can see the chain fall,
		// and so do items that led to others.
		void RemoveFaded(FCase& Case, const FData& Data)
		{
			for (int Index = ItemCountOf(Case) - 1; Index >= 0; --Index)
			{
				const FItem& Item = Case.Items[Index];
				const FEvidenceRow& Row = RowOf(Data, Item.Kind);
				if (Item.bWithCourt || Item.Excluded != EExclusion::None || !(Row.FadeDays > 0.f)
					|| FadeLeft(Row, Item, Case.Minute) > 0.f || LeadsToOthers(Case, Item.Id))
				{
					continue;
				}
				CountFaded(Case, Item);
				RemoveItemAt(Case, Index);
			}
		}

		// Frees one place in a full item list: a faded item first, then the oldest
		// item already in court, then the item that counts for least now.
		void MakeRoom(FCase& Case, const FData& Data)
		{
			RemoveFaded(Case, Data);
			if (ItemCountOf(Case) < MaxItems)
			{
				return;
			}
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (Case.Items[Index].bWithCourt && !LeadsToOthers(Case, Case.Items[Index].Id))
				{
					RemoveItemAt(Case, Index);
					return;
				}
			}
			int Weakest = -1;
			float WeakestValue = 0.f;
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				// A warrant search's record stays: it dates what police may ask about a second time.
				const bool bRaidRecord = Item.Kind == EEvidence::SearchRecord && Item.Basis == EBasis::Warrant
					&& Item.CaseNumber == Case.CaseNumber && !Item.bWithCourt;
				if (bRaidRecord || LeadsToOthers(Case, Item.Id))
				{
					continue;
				}
				const float Value = ItemValue(Case, Data, Item, LiveView(Case), false);
				if (Weakest < 0 || Value < WeakestValue)
				{
					Weakest = Index;
					WeakestValue = Value;
				}
			}
			if (Weakest < 0)
			{
				Weakest = 0;
			}
			CountFaded(Case, Case.Items[Weakest]);
			RemoveItemAt(Case, Weakest);
		}

		// Throws an item out, and everything that came from it.
		void ExcludeWithFruit(FCase& Case, int ItemId, EExclusion Why)
		{
			FItem* Root = FindItemMutable(Case, ItemId);
			if (Root == nullptr)
			{
				return;
			}
			if (Root->Excluded == EExclusion::None)
			{
				Root->Excluded = Why;
			}
			bool bChanged = true;
			while (bChanged)
			{
				bChanged = false;
				const int Count = ItemCountOf(Case);
				for (int Index = 0; Index < Count; ++Index)
				{
					FItem& Item = Case.Items[Index];
					if (Item.Excluded != EExclusion::None || Item.LedBy <= 0)
					{
						continue;
					}
					const FItem* Parent = FindItemMutable(Case, Item.LedBy);
					if (Parent != nullptr && Parent->Excluded != EExclusion::None)
					{
						Item.Excluded = EExclusion::FruitOfExcluded;
						bChanged = true;
					}
				}
			}
		}

		struct FNewItem
		{
			EEvidence Kind = EEvidence::NeighborTip;
			EFeed From = EFeed::Police;
			int FeedIndex = -1;
			float Strength = 0.f;
			float Grams = 0.f;
			std::int64_t Cents = 0;
			FLink Links[MaxLinks] = {};
			int LinkCount = 0;
			EBasis Basis = EBasis::Report;
			int LedBy = 0;
			std::int64_t Minute = 0;
		};

		// Puts an item in the case, merging it into a recent item of the same kind
		// when its row says so. Returns the item's id, or 0.
		int AddItem(FCase& Case, const FData& Data, FNewItem New)
		{
			if (!Enabled(Data))
			{
				return 0;
			}
			const FEvidenceRow& Row = RowOf(Data, New.Kind);
			if (!Row.bActive)
			{
				return 0;
			}
			New.Strength = Clamp(New.Strength, 0.f, 1000.f);
			New.Grams = Clamp(New.Grams, 0.f, 1000000.f);
			New.Cents = New.Cents < 0 ? 0 : New.Cents;
			New.LinkCount = ClampInt(New.LinkCount, 0, MaxLinks);
			if (New.LinkCount == 0)
			{
				New.Links[0] = Case.Suspect;
				New.LinkCount = 1;
			}
			const int BasisIndex = ClampInt(static_cast<int>(New.Basis), 0, BasisCount - 1);
			New.Basis = static_cast<EBasis>(BasisIndex);

			if (Row.MergeDays > 0)
			{
				const std::int64_t Window = DaysToMinutes(Row.MergeDays);
				for (int Index = ItemCountOf(Case) - 1; Index >= 0; --Index)
				{
					FItem& Item = Case.Items[Index];
					if (Item.Kind != New.Kind || Item.From != New.From || Item.FeedIndex != New.FeedIndex || Item.Basis != New.Basis
						|| Item.LedBy != New.LedBy || Item.Excluded != EExclusion::None || Item.bWithCourt
						|| Item.CaseNumber != Case.CaseNumber || !SameLinks(Item, New.Links, New.LinkCount))
					{
						continue;
					}
					const std::int64_t SinceFirst = New.Minute - Item.AddedAtMinute;
					if (SinceFirst < 0 || SinceFirst >= Window)
					{
						continue;
					}
					// Two items fading at the same even rate add up to one that starts at
					// their strength-weighted time: the same strength until the older one
					// would have run out, and very nearly the same after.
					const double Total = static_cast<double>(Item.Strength) + static_cast<double>(New.Strength);
					if (Total > 0.0)
					{
						const double Time = (static_cast<double>(Item.Strength) * static_cast<double>(Item.LastAtMinute)
							+ static_cast<double>(New.Strength) * static_cast<double>(New.Minute)) / Total;
						Item.LastAtMinute = static_cast<std::int64_t>(std::llround(Time));
					}
					Item.Strength = Clamp(static_cast<float>(Total), 0.f, 1000.f);
					Item.Grams += New.Grams;
					Item.Cents += New.Cents;
					++Item.Reports;
					return Item.Id;
				}
			}

			Case.ItemCount = ItemCountOf(Case);
			if (Case.ItemCount >= MaxItems)
			{
				MakeRoom(Case, Data);
			}
			FItem& Item = Case.Items[Case.ItemCount++];
			Item = FItem{};
			Item.Id = Case.NextItemId++;
			Item.CaseNumber = Case.CaseNumber;
			Item.Kind = New.Kind;
			Item.From = New.From;
			Item.FeedIndex = New.FeedIndex;
			Item.Strength = New.Strength;
			Item.Grams = New.Grams;
			Item.Cents = New.Cents;
			Item.AddedAtMinute = New.Minute;
			Item.LastAtMinute = New.Minute;
			for (int Index = 0; Index < New.LinkCount; ++Index)
			{
				Item.Links[Index] = New.Links[Index];
			}
			Item.LinkCount = New.LinkCount;
			Item.Basis = New.Basis;
			Item.LedBy = New.LedBy > 0 && New.LedBy < Item.Id ? New.LedBy : 0;
			if (Row.bChainOfCustody)
			{
				const float Draw = RandomShare(Case.RandomState);
				const float Gap = Clamp(Data.Rules.CustodyGapChance, 0.f, 1.f);
				const float Skipped = Clamp(Data.Rules.SkippedStepChance, 0.f, 1.f);
				Item.Custody = Draw < Gap ? ECustody::Gap : (Draw < Gap + Skipped ? ECustody::SkippedStep : ECustody::Intact);
			}
			if (Item.Basis == EBasis::NoBasis)
			{
				Item.Excluded = EExclusion::NoBasis;
			}
			else if (Item.LedBy > 0)
			{
				const FItem* Parent = FindItemMutable(Case, Item.LedBy);
				if (Parent != nullptr && Parent->Excluded != EExclusion::None)
				{
					Item.Excluded = EExclusion::FruitOfExcluded;
				}
			}
			return Item.Id;
		}

		FNewItem OneLink(EEvidence Kind, FLink Link, std::int64_t Minute)
		{
			FNewItem New;
			New.Kind = Kind;
			New.Links[0] = Link;
			New.LinkCount = 1;
			New.Minute = Minute;
			return New;
		}

		// Confirms the strongest items that wait for a detective.
		int ConfirmItems(FCase& Case, const FData& Data, int HowMany)
		{
			int Confirmed = 0;
			for (; Confirmed < HowMany; ++Confirmed)
			{
				int Best = -1;
				float BestValue = 0.f;
				const int Count = ItemCountOf(Case);
				for (int Index = 0; Index < Count; ++Index)
				{
					const FItem& Item = Case.Items[Index];
					if (Item.bConfirmed || !RowOf(Data, Item.Kind).bNeedsConfirming)
					{
						continue;
					}
					const float Value = ItemValue(Case, Data, Item, LiveView(Case), false);
					if (Value > BestValue)
					{
						Best = Index;
						BestValue = Value;
					}
				}
				if (Best < 0)
				{
					break;
				}
				Case.Items[Best].bConfirmed = true;
			}
			return Confirmed;
		}

		bool AnyCounting(const FCase& Case, const FData& Data, bool (*Test)(const FEvidenceRow&, const FItem&))
		{
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				if (Test(RowOf(Data, Item.Kind), Item) && ItemValue(Case, Data, Item, LiveView(Case), false) > 0.f)
				{
					return true;
				}
			}
			return false;
		}

		std::int64_t NextHourMinute(std::int64_t After, int Hour)
		{
			const std::int64_t At = static_cast<std::int64_t>(ClampInt(Hour, 0, HoursPerDay - 1)) * MinutesPerHour;
			std::int64_t Next = FloorDiv(After - At, MinutesPerDay) * MinutesPerDay + At;
			while (Next <= After)
			{
				Next += MinutesPerDay;
			}
			return Next;
		}

		// No charge, no arrest: whether an arrest would hold, with probable cause and
		// something to charge. Defined beside BuildReport.
		bool CanCharge(const FCase& Case, const FData& Data);

		// The detective's warrants for the day: a search of the place first, then,
		// once the place has been searched or if the judge won't sign a search, an
		// arrest warrant. An arrest warrant waits until there is something to charge.
		// When a warrant search of this case was last made, or -1 if there's none on file.
		std::int64_t LastWarrantSearchMinute(const FCase& Case)
		{
			std::int64_t Last = -1;
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				if (Item.Kind == EEvidence::SearchRecord && Item.Basis == EBasis::Warrant && Item.CaseNumber == Case.CaseNumber
					&& !Item.bWithCourt && Item.LastAtMinute > Last)
				{
					Last = Item.LastAtMinute;
				}
			}
			return Last;
		}

		void TryWarrants(FCase& Case, const FData& Data, FHourReport& Report)
		{
			if (Case.Warrant.bActive || Case.Minute < Case.NextWarrantAtMinute)
			{
				return;
			}
			const float CaseStrength = Strength(Case, Data);
			const EWarrant Order[WarrantCount] = { EWarrant::Search, EWarrant::Arrest };
			for (const EWarrant Type : Order)
			{
				const FWarrantRow& Row = Data.Warrants[static_cast<int>(Type)];
				if (!Row.bActive || CaseStrength < LineStrength(Row.NeedsLine, Data) || (Type == EWarrant::Arrest && !CanCharge(Case, Data)))
				{
					continue;
				}
				// A search is asked for once a case. If it left nothing to charge, police may ask again:
				// not before RetryWarrantDays have passed, and only on what has turned up since.
				std::int64_t NewerThan = -1;
				if (Type == EWarrant::Search && Case.bSearchedSinceOpen)
				{
					NewerThan = LastWarrantSearchMinute(Case);
					if (NewerThan < 0 || CanCharge(Case, Data)
						|| Case.Minute < NewerThan + DaysToMinutes(ClampInt(Data.Rules.RetryWarrantDays, 0, 60)))
					{
						continue;
					}
				}
				const FLink Place = Type == EWarrant::Search ? BestPlace(Case, Data, NewerThan) : Case.Suspect;
				int Items[MaxAffidavitItems] = {};
				const int Count = BuildAffidavit(Case, Data, Type, Place, Items, MaxAffidavitItems, NewerThan);
				// A second search goes to the judge only if what's new is enough on its own.
				if (NewerThan >= 0 && JudgeWarrant(Case, Data, Type, Items, Count, Place).Result != ERuling::Approved)
				{
					continue;
				}
				const FRuling Ruling = RequestWarrant(Case, Data, Type, Items, Count, Place);
				if (Report.RulingCount < WarrantCount)
				{
					Report.Rulings[Report.RulingCount++] = Ruling;
				}
				if (Ruling.Result == ERuling::Approved)
				{
					return;
				}
			}
		}

		// A sign of the case reaches the player, true or false (L5).
		void Whisper(FCase& Case, const FData& Data, FHourReport& Report)
		{
			const FRules& Rules = Data.Rules;
			if (Case.State == ECaseState::Open)
			{
				EWhisper True = EWhisper::AskingAround;
				if (Case.Warrant.bActive && !Case.Warrant.bServed)
				{
					True = EWhisper::FriendOnTheForce;
				}
				else if (AnyCounting(Case, Data, [](const FEvidenceRow&, const FItem& Item) { return Item.Kind == EEvidence::UndercoverBuy; }))
				{
					True = EWhisper::NewCustomerTooKeen;
				}
				else if (AnyCounting(Case, Data, [](const FEvidenceRow& Row, const FItem&) { return Row.bNeedsOpenCase; }))
				{
					True = EWhisper::RecordsPulled;
				}
				else if (Strength(Case, Data) >= LineStrength(ELine::ReasonableSuspicion, Data))
				{
					True = EWhisper::SameCarTwice;
				}
				if (Roll(Case, Clamp(Rules.WhisperChancePerDay, 0.f, 1.f)))
				{
					Report.Whisper = True;
					Report.bWhisperTrue = true;
				}
				return;
			}
			if (Roll(Case, Clamp(Rules.FalseWhisperChancePerDay, 0.f, 1.f)))
			{
				Report.Whisper = Roll(Case, 0.5f) ? EWhisper::AskingAround : EWhisper::SameCarTwice;
				Report.bWhisperTrue = false;
			}
		}

		// The detective's daily review.
		void Review(FCase& Case, const FData& Data, FHourReport& Report)
		{
			const FRules& Rules = Data.Rules;
			Report.bReview = true;
			RemoveFaded(Case, Data);
			if (Case.State != ECaseState::Open)
			{
				const bool bOpener = AnyCounting(Case, Data, [](const FEvidenceRow& Row, const FItem&) { return Row.bOpensCase; });
				if (bOpener || Strength(Case, Data) >= Rules.OpenCaseAt)
				{
					Case.State = ECaseState::Open;
					Case.OpenedAtMinute = Case.Minute;
					Case.ColdReviews = 0;
					Case.bSearchedSinceOpen = false;
					Report.bCaseOpened = true;
				}
			}
			if (Case.State == ECaseState::Open)
			{
				Report.Confirmed = ConfirmItems(Case, Data, ClampInt(Rules.ConfirmsPerDay, 0, MaxItems));
				if (Strength(Case, Data) < Rules.ColdBelow)
				{
					if (++Case.ColdReviews >= Rules.ColdAfterDays)
					{
						Case.State = ECaseState::Cold;
						Case.OpenedAtMinute = 0;
						Case.ColdReviews = 0;
						Report.bCaseWentCold = true;
					}
				}
				else
				{
					Case.ColdReviews = 0;
				}
			}
			if (Case.State == ECaseState::Open)
			{
				TryWarrants(Case, Data, Report);
			}
			Whisper(Case, Data, Report);
		}

		// The report on a case, live or in court. Doesn't change the case. Charges are filed at StandsAt.
		FArrestReport BuildReport(const FCase& Case, const FData& Data, FView View, float StandsAt)
		{
			FArrestReport Report;
			Report.CaseNumber = View.CaseNumber;
			Report.Minute = Case.Minute;
			Report.PriorArrests = View.bCourt ? ClampInt(Case.Arrests - 1, 0, 1 << 20) : Case.Arrests;
			if (!Enabled(Data))
			{
				return Report;
			}
			const FBreakdown Split = Score(Case, Data, View);
			Report.Strength = Split.Total;
			Report.Line = LineFor(Split.Total, Data);
			for (int Track = 0; Track < TrackCount; ++Track)
			{
				Report.TrackStrength[Track] = Score(Case, Data, View, true, static_cast<ETrack>(Track)).Total;
			}
			// What gave the player away: the leads that brought police, not what
			// they found once they came.
			{
				float Leads[EvidenceCount] = {};
				const int Count = ItemCountOf(Case);
				for (int Index = 0; Index < Count; ++Index)
				{
					const FItem& Item = Case.Items[Index];
					const int Kind = KindIndex(Item.Kind);
					if (Kind >= 0 && Kind < EvidenceCount && Item.LedBy == 0 && Item.Kind != EEvidence::SearchRecord)
					{
						Leads[Kind] += ItemValue(Case, Data, Item, View, false);
					}
				}
				Report.TopCount = TopKinds(Aggregate(Data, Leads), Report.TopKinds, 3);
			}

			// What is in the case, and the first item of each kind that still counts.
			int FirstOfKind[EvidenceCount] = {};
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				const int Kind = KindIndex(Item.Kind);
				if (Kind < 0 || Kind >= EvidenceCount || Item.CaseNumber != View.CaseNumber || Item.Excluded != EExclusion::None)
				{
					continue;
				}
				const bool bCounts = ItemValue(Case, Data, Item, View, false) > 0.f;
				if (bCounts && FirstOfKind[Kind] == 0)
				{
					FirstOfKind[Kind] = Item.Id;
				}
				if (bCounts && Item.Kind == EEvidence::ProductSeized)
				{
					Report.GramsSeized += Item.Grams;
				}
				if (bCounts && Item.Kind == EEvidence::UndercoverBuy)
				{
					Report.GramsBought += Item.Grams;
				}
				// Seized and marked money stays seized whatever happens to the case;
				// a lawyer fights a seizure separately.
				if (Item.Kind == EEvidence::CashSeized)
				{
					Report.CashSeizedCents += Item.Cents;
				}
				else if (Data.Evidence[Kind].bSeizes)
				{
					Report.AssetsMarkedCents += Item.Cents;
				}
				if (bCounts && Item.Custody != ECustody::Intact && Report.ChallengeableCount < MaxItems)
				{
					Report.Challengeable[Report.ChallengeableCount++] = Item.Id;
				}
			}

			Report.bHeld = StandsAt > 0.f && Split.Total >= StandsAt;
			if (!Report.bHeld)
			{
				return Report;
			}
			const float Grams = Report.GramsSeized + Report.GramsBought;
			const int Charges = ClampInt(Data.ChargeCount, 0, MaxCharges);
			bool bApplies[MaxCharges] = {};
			for (int Index = 0; Index < Charges; ++Index)
			{
				const FChargeRow& Row = Data.Charges[Index];
				const auto Has = [&FirstOfKind](EEvidence Kind)
				{
					const int At = KindIndex(Kind);
					return Kind == NoEvidence || (At >= 0 && At < EvidenceCount && FirstOfKind[At] != 0);
				};
				const int Track = ClampInt(static_cast<int>(Row.Track), 0, TrackCount - 1);
				bApplies[Index] = Row.bActive && (Row.Needs != NoEvidence || Row.MinTrackStrength > 0.f) && Has(Row.Needs)
					&& Has(Row.AlsoNeeds) && Grams >= Row.MinGrams && Report.TrackStrength[Track] >= Row.MinTrackStrength;
			}
			for (int Index = 0; Index < Charges; ++Index)
			{
				if (!bApplies[Index])
				{
					continue;
				}
				const FChargeRow& Row = Data.Charges[Index];
				// One offense, one charge: only the most severe tier of a group is filed.
				bool bBeaten = false;
				for (int Other = 0; Other < Charges && !bBeaten; ++Other)
				{
					const FChargeRow& Rival = Data.Charges[Other];
					bBeaten = Other != Index && bApplies[Other] && Rival.Group == Row.Group
						&& (Rival.Severity > Row.Severity || (Rival.Severity == Row.Severity && Other < Index));
				}
				if (bBeaten || Report.ChargeCount >= MaxCharges)
				{
					continue;
				}
				FFiledCharge& Filed = Report.Charges[Report.ChargeCount++];
				Filed.Charge = Index;
				Filed.Severity = Row.Severity;
				Filed.BailCents = Row.BailCents < 0 ? 0 : Row.BailCents;
				const auto First = [&FirstOfKind](EEvidence Kind)
				{
					const int At = KindIndex(Kind);
					return At >= 0 && At < EvidenceCount ? FirstOfKind[At] : 0;
				};
				Filed.Evidence[0] = First(Row.Needs);
				Filed.Evidence[1] = First(Row.AlsoNeeds);
				for (const int Id : Filed.Evidence)
				{
					const FItem* Item = FindItem(Case, Id);
					if (!View.bCourt && Item != nullptr && AwaitingLab(Case, Data, *Item))
					{
						Filed.bAwaitingLab = true;
					}
				}
				Report.BailCents += Filed.BailCents;
			}
			return Report;
		}

		bool CanCharge(const FCase& Case, const FData& Data)
		{
			return BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt).ChargeCount > 0;
		}
	}

	FCase NewCase(const FData& Data, std::uint64_t Seed, FLink Suspect, FLink Home, std::int64_t Minute)
	{
		(void)Data;
		// The game hands the run's one seed to every system. The case file starts its stream
		// from a number of its own, as heat and the regulars' memory do, or the detective's
		// paperwork would follow the selling model's dice roll for roll.
		constexpr std::uint64_t CaseStream = 0x8EBC6AF09C88C6E3ull;
		FCase Case;
		Case.Minute = Minute;
		Case.RandomState = Seed ^ CaseStream;
		Case.Suspect = Suspect;
		TieLink(Case, Suspect);
		TieLink(Case, Home);
		return Case;
	}

	FHourReport AdvanceGameHour(FCase& Case, const FData& Data)
	{
		FHourReport Report;
		Report.PreviousLine = LineFor(Strength(Case, Data), Data);
		const std::int64_t From = Case.Minute;
		Case.Minute += MinutesPerHour;

		if (Enabled(Data))
		{
			// Lab results that came back this hour.
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				const FEvidenceRow& Row = RowOf(Data, Item.Kind);
				if (Row.bActive && Row.LabDays > 0 && !Item.bWithCourt && Item.Excluded == EExclusion::None)
				{
					const std::int64_t Back = Item.AddedAtMinute + DaysToMinutes(Row.LabDays);
					Report.LabResults += Back > From && Back <= Case.Minute ? 1 : 0;
				}
			}

			const std::int64_t ReviewAt = NextHourMinute(From, Data.Rules.ReviewHour);
			if (ReviewAt <= Case.Minute && !Case.bWorkedByPlayer)
			{
				Review(Case, Data, Report);
			}

			FWarrant& Warrant = Case.Warrant;
			if (Warrant.bActive && !Warrant.bServed && Warrant.ServeAtMinute <= Case.Minute && !Case.bWorkedByPlayer)
			{
				if (Warrant.Type == EWarrant::Arrest && !CanCharge(Case, Data))
				{
					// What it was signed for has been thrown out or has faded: no charge, no arrest.
					Warrant = FWarrant{};
					Report.bWarrantExpired = true;
				}
				else
				{
					Warrant.bServed = true;
					Report.bServeWarrant = true;
					Report.ServeType = Warrant.Type;
					Report.ServePlace = Warrant.Place;
				}
			}
			else if (Warrant.bActive && Case.Minute >= Warrant.ExpiresAtMinute)
			{
				Warrant = FWarrant{};
				Report.bWarrantExpired = true;
			}
		}

		Report.Strength = Strength(Case, Data);
		Report.Line = LineFor(Report.Strength, Data);
		Report.State = Case.State;
		return Report;
	}

	float SyncHeat(FCase& Case, const FData& Data, const float (&LifetimeAdded)[HeatSim::EventCount], FLink Place)
	{
		float Added = 0.f;
		for (int Event = 0; Event < HeatSim::EventCount; ++Event)
		{
			const float Now = LifetimeAdded[Event];
			if (!std::isfinite(Now))
			{
				continue;
			}
			// Lower than last time: a new heat run, all of whose heat is new.
			const float Seen = std::isfinite(Case.HeatSeen[Event]) ? Case.HeatSeen[Event] : 0.f;
			const float New = Now >= Seen ? Now - Seen : Now;
			Case.HeatSeen[Event] = Now;
			const FFeedRow& Feed = Data.HeatFeeds[Event];
			if (!Enabled(Data) || !Feed.bActive || !(New > 0.f))
			{
				continue;
			}
			FNewItem Item = OneLink(Feed.Evidence, Place, Case.Minute);
			Item.From = EFeed::Heat;
			Item.FeedIndex = Event;
			Item.Strength = New * Clamp(Feed.StrengthPerUnit, 0.f, 100.f);
			Item.Basis = RowOf(Data, Feed.Evidence).Source == ESource::Police ? EBasis::PlainView : EBasis::Report;
			if (Item.Strength > 0.f && AddItem(Case, Data, Item) != 0)
			{
				Added += Item.Strength;
			}
		}
		return Added;
	}

	int FindMoneySignal(const char* Name)
	{
		return FindName(MoneySignalNames, MoneySignalCount, Name);
	}

	int RecordMoneySignal(FCase& Case, const FData& Data, EMoneySignal Signal, float Size, std::int64_t Cents,
		FLink Link, std::int64_t Minute)
	{
		const int Index = static_cast<int>(Signal);
		if (Index < 0 || Index >= MoneySignalCount)
		{
			return 0;
		}
		const FFeedRow& Feed = Data.MoneyFeeds[Index];
		if (!Feed.bActive)
		{
			return 0;
		}
		// A signal can't be from the future, and one from before the case clock
		// started counts from then.
		const std::int64_t At = Minute > Case.Minute ? Case.Minute : (Minute < 0 ? 0 : Minute);
		FNewItem Item = OneLink(Feed.Evidence, Link, At);
		Item.From = EFeed::Money;
		Item.FeedIndex = Index;
		Item.Strength = Clamp(Size, 0.f, 100.f) * Clamp(Feed.StrengthPerUnit, 0.f, 100.f);
		Item.Cents = Cents;
		Item.Basis = EBasis::Report;
		return Item.Strength > 0.f ? AddItem(Case, Data, Item) : 0;
	}

	FLink FrontLink(int Front)
	{
		return FLink{ ELinkKind::Business, Front < 0 ? 0u : static_cast<std::uint32_t>(Front) };
	}

	int RecordMoneySignals(FCase& Case, const FData& Data, const LaunderingSim::FSignal* Signals, int Count)
	{
		int Recorded = 0;
		for (int Index = 0; Signals != nullptr && Index < Count; ++Index)
		{
			const LaunderingSim::FSignal& Signal = Signals[Index];
			const int From = static_cast<int>(Signal.Signal);
			const int Found = From >= 0 && From < LaunderingSim::SignalCount ? FindMoneySignal(LaunderingSim::SignalNames[From]) : -1;
			if (Found < 0 || !Enabled(Data) || !Data.MoneyFeeds[Found].bActive)
			{
				continue;
			}
			FLink Link = Case.Suspect;
			if (Signal.Link == LaunderingSim::ELink::Front)
			{
				Link = FrontLink(Signal.LinkId);
				TieLink(Case, Link);
			}
			Recorded += RecordMoneySignal(Case, Data, static_cast<EMoneySignal>(Found), Signal.Size, Signal.AmountCents, Link, Signal.Minute) != 0 ? 1 : 0;
		}
		return Recorded;
	}

	int FindCrewSignal(const char* Name)
	{
		return FindName(CrewSignalNames, CrewSignalCount, Name);
	}

	FLink CrewLink(int Worker)
	{
		// The game numbers people from 1 up. Crew members get their own range far
		// above, so nobody's number is ever a crew member's by accident.
		constexpr std::uint32_t FirstCrewPerson = 1u << 30;
		return FLink{ ELinkKind::Person, FirstCrewPerson + (Worker < 0 ? 0u : static_cast<std::uint32_t>(Worker)) };
	}

	int RecordCrewSignals(FCase& Case, const FData& Data, const CrewSim::FSignal* Signals, int Count, int Player)
	{
		int Recorded = 0;
		for (int Index = 0; Signals != nullptr && Index < Count; ++Index)
		{
			const CrewSim::FSignal& Signal = Signals[Index];
			const int From = static_cast<int>(Signal.Signal);
			const int Found = From >= 0 && From < CrewSim::SignalCount ? FindCrewSignal(CrewSim::SignalNames[From]) : -1;
			if (Found < 0 || !Enabled(Data) || !Data.CrewFeeds[Found].bActive)
			{
				continue;
			}
			const FFeedRow& Feed = Data.CrewFeeds[Found];
			const bool bMet = Player >= 0 && Player < CrewSim::MaxPlayers && (Signal.Met >> Player & 1) != 0;
			const FLink Person = CrewLink(Signal.Worker);
			const FLink Place{ ELinkKind::Place, Signal.Post };

			FNewItem Item = OneLink(Feed.Evidence, Person, Signal.Minute > Case.Minute ? Case.Minute : (Signal.Minute < 0 ? 0 : Signal.Minute));
			const auto AddLink = [&Item](FLink Link)
			{
				if (Item.LinkCount < MaxLinks)
				{
					Item.Links[Item.LinkCount++] = Link;
				}
			};
			switch (Signal.Signal)
			{
			case CrewSim::ESignal::SeenWithYou:
				if (!bMet)
				{
					continue; // seen with somebody else
				}
				AddLink(Case.Suspect);
				if (Case.State == ECaseState::Open)
				{
					TieLink(Case, Person); // a detective is watching, and writes the name down
				}
				break;
			case CrewSim::ESignal::CrewArrested:
				if (Signal.bInside)
				{
					AddLink(Place);
				}
				if (Signal.bOnPayroll)
				{
					TieLink(Case, Person); // the wage records say who they work for
				}
				break;
			default: // CrewTalked and CrewTipped: they say what they know
				if (Signal.bInside)
				{
					AddLink(Place);
				}
				if (bMet)
				{
					AddLink(Case.Suspect);
					if (Signal.bInside)
					{
						TieLink(Case, Place); // "that's where they grow it"
					}
				}
				break;
			}
			Item.From = EFeed::Crew;
			Item.FeedIndex = Found;
			Item.Strength = Clamp(Signal.Size, 0.f, 100.f) * Clamp(Feed.StrengthPerUnit, 0.f, 100.f);
			Item.Grams = Clamp(Signal.Grams, 0.f, 1.0e6f);
			Item.Basis = RowOf(Data, Feed.Evidence).Source == ESource::Police ? EBasis::PlainView : EBasis::Report;
			Recorded += Item.Strength > 0.f && AddItem(Case, Data, Item) != 0 ? 1 : 0;
		}
		return Recorded;
	}

	int RecordUndercoverBuy(FCase& Case, const FData& Data, float Grams, std::int64_t PaidCents, FLink Place)
	{
		FNewItem Item = OneLink(EEvidence::UndercoverBuy, Place, Case.Minute);
		Item.Links[1] = Case.Suspect;
		Item.LinkCount = SameLink(Place, Case.Suspect) ? 1 : 2;
		Item.Strength = RowOf(Data, EEvidence::UndercoverBuy).Strength;
		Item.Grams = Grams;
		Item.Cents = PaidCents;
		Item.Basis = EBasis::Undercover;
		return AddItem(Case, Data, Item);
	}

	int RecordEvidence(FCase& Case, const FData& Data, EEvidence Kind, float Times, FLink Link, EBasis Basis, int LedBy)
	{
		FNewItem Item = OneLink(Kind, Link, Case.Minute);
		Item.Strength = RowOf(Data, Kind).Strength * Clamp(Times, 0.f, 1000.f);
		Item.Basis = Basis;
		Item.LedBy = LedBy;
		return AddItem(Case, Data, Item);
	}

	void HandToPlayer(FCase& Case, const FData& Data)
	{
		if (!Enabled(Data))
		{
			return;
		}
		Case.bWorkedByPlayer = true;
		if (Case.State != ECaseState::Open)
		{
			Case.State = ECaseState::Open;
			Case.OpenedAtMinute = Case.Minute;
			Case.ColdReviews = 0;
			Case.bSearchedSinceOpen = false;
		}
	}

	int RecordLegwork(FCase& Case, const FData& Data, EEvidence Kind, float Times, FLink Place, FLink Who, EBasis Basis, int LedBy)
	{
		FNewItem Item = OneLink(Kind, Place, Case.Minute);
		Item.Links[1] = Who;
		Item.LinkCount = SameLink(Place, Who) ? 1 : 2;
		Item.Strength = RowOf(Data, Kind).Strength * Clamp(Times, 0.f, 1000.f);
		Item.Basis = Basis;
		Item.LedBy = LedBy;
		return AddItem(Case, Data, Item);
	}

	bool ConfirmItem(FCase& Case, const FData& Data, int ItemId)
	{
		FItem* Item = FindItemMutable(Case, ItemId);
		if (Item == nullptr || Item->bConfirmed || !RowOf(Data, Item->Kind).bNeedsConfirming || !(ItemStrengthNow(Case, Data, *Item) > 0.f))
		{
			return false;
		}
		Item->bConfirmed = true;
		return true;
	}

	bool WithdrawItem(FCase& Case, int ItemId)
	{
		FItem* Item = FindItemMutable(Case, ItemId);
		if (Item == nullptr || Item->bWithCourt || !(Item->Strength > 0.f))
		{
			return false;
		}
		Item->Strength = 0.f;
		return true;
	}

	void TieLink(FCase& Case, FLink Link)
	{
		Case.TiedCount = TiedCountOf(Case);
		if (!IsTied(Case, Link) && Case.TiedCount < MaxTies)
		{
			Case.Tied[Case.TiedCount++] = Link;
		}
	}

	bool IsTied(const FCase& Case, FLink Link)
	{
		const int Count = TiedCountOf(Case);
		for (int Index = 0; Index < Count; ++Index)
		{
			if (SameLink(Case.Tied[Index], Link))
			{
				return true;
			}
		}
		return false;
	}

	float Strength(const FCase& Case, const FData& Data)
	{
		return Score(Case, Data, LiveView(Case)).Total;
	}

	float TrackStrength(const FCase& Case, const FData& Data, ETrack Track)
	{
		return Score(Case, Data, LiveView(Case), true, Track).Total;
	}

	float LineStrength(ELine Line, const FData& Data)
	{
		switch (Line)
		{
		case ELine::ReasonableSuspicion:
			return Data.Rules.ReasonableSuspicionAt;
		case ELine::ProbableCause:
			return Data.Rules.ProbableCauseAt;
		case ELine::BeyondReasonableDoubt:
			return Data.Rules.BeyondDoubtAt;
		default:
			return 0.f;
		}
	}

	ELine LineFor(float CaseStrength, const FData& Data)
	{
		if (!Enabled(Data) || !std::isfinite(CaseStrength))
		{
			return ELine::None;
		}
		const FRules& Rules = Data.Rules;
		if (Rules.BeyondDoubtAt > 0.f && CaseStrength >= Rules.BeyondDoubtAt)
		{
			return ELine::BeyondReasonableDoubt;
		}
		if (Rules.ProbableCauseAt > 0.f && CaseStrength >= Rules.ProbableCauseAt)
		{
			return ELine::ProbableCause;
		}
		if (Rules.ReasonableSuspicionAt > 0.f && CaseStrength >= Rules.ReasonableSuspicionAt)
		{
			return ELine::ReasonableSuspicion;
		}
		return ELine::None;
	}

	FBreakdown Breakdown(const FCase& Case, const FData& Data)
	{
		return Score(Case, Data, LiveView(Case));
	}

	int TopKinds(const FBreakdown& Split, EEvidence* Out, int MaxCount)
	{
		bool Used[EvidenceCount] = {};
		int Written = 0;
		while (Out != nullptr && Written < MaxCount)
		{
			int Best = -1;
			for (int Kind = 0; Kind < EvidenceCount; ++Kind)
			{
				if (!Used[Kind] && Split.ByKind[Kind] > 0.f && (Best < 0 || Split.ByKind[Kind] > Split.ByKind[Best]))
				{
					Best = Kind;
				}
			}
			if (Best < 0)
			{
				break;
			}
			Used[Best] = true;
			Out[Written++] = static_cast<EEvidence>(Best);
		}
		return Written;
	}

	float ItemStrengthNow(const FCase& Case, const FData& Data, const FItem& Item)
	{
		const FView View{ Item.bWithCourt, Item.CaseNumber };
		return View.bCourt || Item.CaseNumber == Case.CaseNumber ? ItemValue(Case, Data, Item, View, false) : 0.f;
	}

	bool AwaitingLab(const FCase& Case, const FData& Data, const FItem& Item)
	{
		const FEvidenceRow& Row = RowOf(Data, Item.Kind);
		return Enabled(Data) && Row.bActive && !Item.bWithCourt && LabPending(Case, Row, Item);
	}

	const FItem* FindItem(const FCase& Case, int ItemId)
	{
		return FindItemMutable(const_cast<FCase&>(Case), ItemId);
	}

	FLink BestPlace(const FCase& Case, const FData& Data, std::int64_t NewerThanMinute)
	{
		FLink Best;
		bool bFound = false;
		float BestStrength = -1.f;
		const int Ties = TiedCountOf(Case);
		for (int Tie = 0; Tie < Ties; ++Tie)
		{
			const FLink Place = Case.Tied[Tie];
			if (Place.Kind != ELinkKind::Place)
			{
				continue;
			}
			float About = 0.f;
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				if (LinksTo(Item, Place) && !(NewerThanMinute >= 0 && Item.LastAtMinute <= NewerThanMinute))
				{
					About += ItemValue(Case, Data, Item, LiveView(Case), false);
				}
			}
			if (About > BestStrength)
			{
				Best = Place;
				BestStrength = About;
				bFound = true;
			}
		}
		return bFound ? Best : Case.Suspect;
	}

	namespace
	{
		// What an item counts for in an affidavit: fresh evidence in full, stale
		// evidence for StaleShare. A search warrant reads only evidence about its place.
		float AffidavitWeight(const FCase& Case, const FWarrantRow& Row, EWarrant Type, FLink Place, const FItem& Item)
		{
			if (Type == EWarrant::Search && !LinksTo(Item, Place))
			{
				return 0.f;
			}
			const std::int64_t Age = Case.Minute - Item.LastAtMinute;
			const double FreshMinutes = static_cast<double>(Clamp(Row.FreshDays, 0.f, 365.f)) * MinutesPerDay;
			return static_cast<double>(Age) > FreshMinutes ? Clamp(Row.StaleShare, 0.f, 1.f) : 1.f;
		}
	}

	int BuildAffidavit(const FCase& Case, const FData& Data, EWarrant Type, FLink Place, int* OutItems, int MaxCount,
		std::int64_t NewerThanMinute)
	{
		const int TypeIndex = static_cast<int>(Type);
		if (OutItems == nullptr || TypeIndex < 0 || TypeIndex >= WarrantCount || !Enabled(Data))
		{
			return 0;
		}
		const FWarrantRow& Row = Data.Warrants[TypeIndex];
		const int Room = ClampInt(MaxCount < Row.MaxItems ? MaxCount : Row.MaxItems, 0, MaxAffidavitItems);
		float Weight[MaxItems] = {};
		bool Taken[MaxItems] = {};
		const int Count = ItemCountOf(Case);
		for (int Index = 0; Index < Count; ++Index)
		{
			const FItem& Item = Case.Items[Index];
			const bool bSeenBefore = NewerThanMinute >= 0 && Item.LastAtMinute <= NewerThanMinute;
			Weight[Index] = bSeenBefore ? 0.f
				: ItemValue(Case, Data, Item, LiveView(Case), false) * AffidavitWeight(Case, Row, Type, Place, Item);
		}

		// The detective lists the items that count for most with the judge, who adds them
		// up as Aggregate does: each kind up to its cap, a source counted once it is strong
		// enough, and the whole made stronger by every extra source. Listing the strongest
		// item of every source instead filled a noisy seller's affidavit with tips and left
		// the undercover buys out.
		//
		// The strongest few items of each kind, strongest first, and what the first one, two
		// and so on of them count for.
		int Top[EvidenceCount][MaxAffidavitItems] = {};
		int TopCount[EvidenceCount] = {};
		float KindStrength[EvidenceCount][MaxAffidavitItems + 1] = {};
		for (int Index = 0; Index < Count && Room > 0; ++Index)
		{
			const int Kind = KindIndex(Case.Items[Index].Kind);
			if (Kind < 0 || Kind >= EvidenceCount || !Data.Evidence[Kind].bActive || !(Weight[Index] > 0.f))
			{
				continue;
			}
			int At = TopCount[Kind];
			if (At == Room && !(Weight[Index] > Weight[Top[Kind][At - 1]]))
			{
				continue;
			}
			At = At < Room ? At : Room - 1;
			for (; At > 0 && Weight[Index] > Weight[Top[Kind][At - 1]]; --At)
			{
				Top[Kind][At] = Top[Kind][At - 1];
			}
			Top[Kind][At] = Index;
			TopCount[Kind] += TopCount[Kind] < Room ? 1 : 0;
		}
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			const float Cap = Clamp(Data.Evidence[Kind].MaxStrength, 0.f, 1000.f);
			float Sum = 0.f;
			for (int Taking = 1; Taking <= TopCount[Kind]; ++Taking)
			{
				Sum += Weight[Top[Kind][Taking - 1]];
				KindStrength[Kind][Taking] = Clamp(Sum, 0.f, Cap);
			}
		}
		// The most each source can add with up to so many places, and how many of them
		// each of its kinds takes.
		float SourceStrength[SourceCount][MaxAffidavitItems + 1] = {};
		int KindTakes[EvidenceCount][MaxAffidavitItems + 1] = {};
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			if (TopCount[Kind] == 0)
			{
				continue;
			}
			float (&Best)[MaxAffidavitItems + 1] = SourceStrength[ClampInt(static_cast<int>(Data.Evidence[Kind].Source), 0, SourceCount - 1)];
			for (int Places = Room; Places >= 1; --Places)
			{
				for (int Taking = 1; Taking <= TopCount[Kind] && Taking <= Places; ++Taking)
				{
					const float With = Best[Places - Taking] + KindStrength[Kind][Taking];
					if (With > Best[Places])
					{
						Best[Places] = With;
						KindTakes[Kind][Places] = Taking;
					}
				}
			}
		}
		// The most the sources add together with up to so many places, for each number of
		// sources that count. Below zero: it can't be done.
		const float CountsFrom = Clamp(Data.Rules.SourceCountsFrom, 0.f, 1000.f);
		float Sum[SourceCount + 1][SourceCount + 1][MaxAffidavitItems + 1];
		int SourceTakes[SourceCount][SourceCount + 1][MaxAffidavitItems + 1] = {};
		for (int Counted = 0; Counted <= SourceCount; ++Counted)
		{
			for (int Places = 0; Places <= Room; ++Places)
			{
				Sum[0][Counted][Places] = Counted == 0 ? 0.f : -1.f;
			}
		}
		for (int Source = 0; Source < SourceCount; ++Source)
		{
			for (int Counted = 0; Counted <= SourceCount; ++Counted)
			{
				for (int Places = 0; Places <= Room; ++Places)
				{
					Sum[Source + 1][Counted][Places] = -1.f;
					for (int Taking = 0; Taking <= Places; ++Taking)
					{
						const float Adds = SourceStrength[Source][Taking];
						const int Counts = Adds > 0.f && Adds >= CountsFrom ? 1 : 0;
						const float Before = Counted >= Counts ? Sum[Source][Counted - Counts][Places - Taking] : -1.f;
						if (Before >= 0.f && Before + Adds > Sum[Source + 1][Counted][Places])
						{
							Sum[Source + 1][Counted][Places] = Before + Adds;
							SourceTakes[Source][Counted][Places] = Taking;
						}
					}
				}
			}
		}
		// The strongest affidavit the judge would sign, or if there is none, the strongest.
		const float Needed = LineStrength(Row.NeedsLine, Data);
		int BestCounted = 0;
		float BestTotal = -1.f;
		bool bBestSigned = false;
		for (int Counted = 0; Counted <= SourceCount; ++Counted)
		{
			if (Sum[SourceCount][Counted][Room] < 0.f)
			{
				continue;
			}
			const float Total = Sum[SourceCount][Counted][Room] * CorroborationTimes(Data.Rules, Counted);
			const bool bSigned = Total >= Needed && Counted >= Row.MinSources;
			if ((bSigned && !bBestSigned) || (bSigned == bBestSigned && Total >= BestTotal))
			{
				BestCounted = Counted;
				BestTotal = Total;
				bBestSigned = bSigned;
			}
		}
		int Chosen = 0;
		for (int Source = SourceCount - 1, Counted = BestCounted, Places = Room; Source >= 0; --Source)
		{
			const int SourcePlaces = SourceTakes[Source][Counted][Places];
			const float Adds = SourceStrength[Source][SourcePlaces];
			Counted -= Adds > 0.f && Adds >= CountsFrom ? 1 : 0;
			Places -= SourcePlaces;
			for (int Kind = EvidenceCount - 1, Left = SourcePlaces; Kind >= 0; --Kind)
			{
				if (TopCount[Kind] == 0 || ClampInt(static_cast<int>(Data.Evidence[Kind].Source), 0, SourceCount - 1) != Source)
				{
					continue;
				}
				const int Taking = KindTakes[Kind][Left];
				for (int Nth = 0; Nth < Taking; ++Nth)
				{
					Taken[Top[Kind][Nth]] = true;
					++Chosen;
				}
				Left -= Taking;
			}
		}
		// Places left over go to the next strongest, which can't make it weaker.
		while (Chosen < Room)
		{
			int Best = -1;
			for (int Index = 0; Index < Count; ++Index)
			{
				if (!Taken[Index] && Weight[Index] > 0.f && (Best < 0 || Weight[Index] > Weight[Best]))
				{
					Best = Index;
				}
			}
			if (Best < 0)
			{
				break;
			}
			Taken[Best] = true;
			++Chosen;
		}
		// Written strongest first, as the ruling screen lists them.
		int Written = 0;
		bool bWritten[MaxItems] = {};
		while (Written < Chosen)
		{
			int Best = -1;
			for (int Index = 0; Index < Count; ++Index)
			{
				if (Taken[Index] && !bWritten[Index] && (Best < 0 || Weight[Index] > Weight[Best]))
				{
					Best = Index;
				}
			}
			bWritten[Best] = true;
			OutItems[Written++] = Case.Items[Best].Id;
		}
		return Written;
	}

	FRuling JudgeWarrant(const FCase& Case, const FData& Data, EWarrant Type, const int* ItemIds, int Count, FLink Place)
	{
		FRuling Ruling;
		Ruling.Type = Type;
		Ruling.Place = Place;
		Ruling.Result = ERuling::Denied;
		Ruling.Reason = EReason::TooWeak;
		const int TypeIndex = static_cast<int>(Type);
		if (!Enabled(Data) || TypeIndex < 0 || TypeIndex >= WarrantCount || !Data.Warrants[TypeIndex].bActive)
		{
			return Ruling;
		}
		const FWarrantRow& Row = Data.Warrants[TypeIndex];
		Ruling.Needed = LineStrength(Row.NeedsLine, Data);
		Ruling.MinSources = Row.MinSources;
		if (Row.bNamesPlace && (Place.Kind != ELinkKind::Place || !IsTied(Case, Place)))
		{
			Ruling.Reason = EReason::NoPlaceNamed;
			return Ruling;
		}

		float Fresh[EvidenceCount] = {};
		float Full[EvidenceCount] = {};
		float WithTainted[EvidenceCount] = {};
		const int Listed = ItemIds == nullptr ? 0 : ClampInt(Count, 0, ClampInt(Row.MaxItems, 0, MaxAffidavitItems));
		for (int Index = 0; Index < Listed; ++Index)
		{
			// An item listed twice counts once.
			bool bRepeat = false;
			for (int Earlier = 0; Earlier < Index && !bRepeat; ++Earlier)
			{
				bRepeat = ItemIds[Earlier] == ItemIds[Index];
			}
			const FItem* Item = bRepeat ? nullptr : FindItem(Case, ItemIds[Index]);
			float Weight = 0.f;
			if (Item != nullptr)
			{
				// A kind that doesn't exist, as a damaged save could hold, has no weight and no place in the lists.
				const int Kind = KindIndex(Item->Kind);
				const bool bKnown = Kind >= 0 && Kind < EvidenceCount;
				const float Place01 = AffidavitWeight(Case, Row, Type, Place, *Item);
				const float Counted = ItemValue(Case, Data, *Item, LiveView(Case), false);
				const float AsIfIn = ItemValue(Case, Data, *Item, LiveView(Case), true);
				Weight = Counted * Place01;
				if (bKnown)
				{
					Fresh[Kind] += Weight;
					Full[Kind] += Place01 > 0.f ? Counted : 0.f;
					WithTainted[Kind] += AsIfIn * Place01;
				}
			}
			Ruling.Items[Index] = ItemIds[Index];
			Ruling.Kinds[Index] = Item != nullptr ? Item->Kind : NoEvidence;
			Ruling.Weights[Index] = Weight;
		}
		Ruling.ItemCount = Listed;

		const FBreakdown Split = Aggregate(Data, Fresh);
		Ruling.Strength = Split.Total;
		Ruling.Sources = Split.Sources;
		if (Split.Total >= Ruling.Needed && Split.Sources >= Row.MinSources)
		{
			Ruling.Result = ERuling::Approved;
			Ruling.Reason = EReason::None;
			return Ruling;
		}
		const FBreakdown IfUntainted = Aggregate(Data, WithTainted);
		const FBreakdown IfFresh = Aggregate(Data, Full);
		if (IfUntainted.Total >= Ruling.Needed && IfUntainted.Sources >= Row.MinSources && IfUntainted.Total > Split.Total)
		{
			Ruling.Reason = EReason::Tainted;
		}
		else if (Split.Total >= Ruling.Needed)
		{
			Ruling.Reason = EReason::NotCorroborated;
		}
		else if (IfFresh.Total >= Ruling.Needed && IfFresh.Sources >= Row.MinSources)
		{
			Ruling.Reason = EReason::Stale;
		}
		else
		{
			Ruling.Reason = EReason::TooWeak;
		}
		Ruling.Result = Split.Total >= Clamp(Row.ComeBackShare, 0.f, 1.f) * Ruling.Needed && Ruling.Reason != EReason::Tainted
			? ERuling::ComeBackWithMore : ERuling::Denied;
		return Ruling;
	}

	FRuling RequestWarrant(FCase& Case, const FData& Data, EWarrant Type, const int* ItemIds, int Count, FLink Place)
	{
		const FRuling Ruling = JudgeWarrant(Case, Data, Type, ItemIds, Count, Place);
		if (!Enabled(Data))
		{
			return Ruling;
		}
		if (Ruling.Result == ERuling::Approved)
		{
			FWarrant& Warrant = Case.Warrant;
			Warrant = FWarrant{};
			Warrant.bActive = true;
			Warrant.Type = Type;
			Warrant.Place = Place;
			Warrant.ApprovedAtMinute = Case.Minute;
			Warrant.ServeAtMinute = NextHourMinute(Case.Minute, Data.Rules.ServeHour);
			const int TypeIndex = static_cast<int>(Type);
			Warrant.ExpiresAtMinute = Warrant.ServeAtMinute + DaysToMinutes(ClampInt(Data.Warrants[TypeIndex].ValidDays, 1, 60));
			Case.bHasApproved = true;
			Case.LastApproved = Ruling;
		}
		else
		{
			Case.NextWarrantAtMinute = Case.Minute + DaysToMinutes(ClampInt(Data.Rules.RetryWarrantDays, 0, 60));
		}
		return Ruling;
	}

	FSearchResult ResolveSearch(FCase& Case, const FData& Data, const FSearch& Search)
	{
		FSearchResult Result;
		if (!Enabled(Data))
		{
			return Result;
		}
		// The server checks the reason the officer gave (L24): a warrant must be
		// the active search warrant for this place, and only a warrant, consent or
		// plain view can open a door.
		EBasis Basis = Search.Basis;
		if (Basis == EBasis::Warrant)
		{
			FWarrant& Warrant = Case.Warrant;
			if (Warrant.bActive && Warrant.Type == EWarrant::Search && SameLink(Warrant.Place, Search.Place)
				&& Case.Minute <= Warrant.ExpiresAtMinute)
			{
				Warrant = FWarrant{};
				Result.bUsedWarrant = true;
				Case.bSearchedSinceOpen = true;
			}
			else
			{
				Basis = EBasis::NoBasis;
			}
		}
		else if (Basis != EBasis::Consent && Basis != EBasis::PlainView)
		{
			Basis = EBasis::NoBasis;
		}

		FNewItem Record = OneLink(EEvidence::SearchRecord, Search.Place, Case.Minute);
		Record.Strength = RowOf(Data, EEvidence::SearchRecord).Strength;
		Record.Basis = Basis;
		Result.SearchItem = AddItem(Case, Data, Record);
		Result.Caught = ECaught::Raid;

		const auto Find = [&](EEvidence Kind, float Grams, std::int64_t Cents)
		{
			FNewItem Found = OneLink(Kind, Search.Place, Case.Minute);
			Found.Strength = RowOf(Data, Kind).Strength;
			Found.Grams = Grams;
			Found.Cents = Cents;
			Found.Basis = Basis;
			Found.LedBy = Result.SearchItem;
			const int Id = AddItem(Case, Data, Found);
			if (Id != 0 && Result.FoundCount < MaxFindings)
			{
				Result.Found[Result.FoundCount++] = Id;
			}
		};
		const float Grams = Clamp(Search.ProductGrams, 0.f, 1000000.f);
		if (Grams > 0.f)
		{
			Find(EEvidence::ProductSeized, Grams, 0);
		}
		if (Search.bGrowFound)
		{
			Find(EEvidence::GrowSeized, 0.f, 0);
		}
		if (Search.bPackagingFound)
		{
			Find(EEvidence::PackagingSeized, 0.f, 0);
		}
		if (Search.CashCents > 0)
		{
			Find(EEvidence::CashSeized, 0.f, Search.CashCents);
		}
		if (Search.bPhoneFound)
		{
			Find(EEvidence::PhoneSeized, 0.f, 0);
		}
		if (Search.bNotebookFound)
		{
			Find(EEvidence::NotebookSeized, 0.f, 0);
		}

		if (Result.bUsedWarrant && Result.SearchItem != 0 && Result.FoundCount > 0)
		{
			// The active warrant was the last one a judge signed, so its ruling is the latest one.
			Case.SearchCount = SearchCountOf(Case);
			if (Case.SearchCount >= MaxSearches)
			{
				for (int Index = 1; Index < MaxSearches; ++Index)
				{
					Case.Searches[Index - 1] = Case.Searches[Index];
				}
				Case.SearchCount = MaxSearches - 1;
			}
			Case.Searches[Case.SearchCount++] = FSearchMade{ Result.SearchItem, Case.LastApproved };
		}
		if (Basis == EBasis::NoBasis)
		{
			ExcludeWithFruit(Case, Result.SearchItem, EExclusion::NoBasis);
			Result.bThrownOut = true;
		}
		else if (Result.FoundCount == 0)
		{
			// Nothing there: the tips look wrong, and the detective has to start again.
			Result.bEmpty = true;
			const float Keep = 1.f - Clamp(Data.Rules.EmptySearchCutPercent, 0.f, 100.f) / 100.f;
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				FItem& Item = Case.Items[Index];
				if (!Item.bWithCourt && Item.CaseNumber == Case.CaseNumber)
				{
					Item.Strength *= Keep;
				}
			}
			const std::int64_t Wait = Case.Minute + DaysToMinutes(ClampInt(Data.Rules.RetryWarrantDays, 0, 60));
			Case.NextWarrantAtMinute = Wait > Case.NextWarrantAtMinute ? Wait : Case.NextWarrantAtMinute;
		}
		Result.bCanArrest = CanCharge(Case, Data);
		return Result;
	}

	EChallenge ChallengeItem(FCase& Case, const FData& Data, int ItemId)
	{
		FItem* Item = FindItemMutable(Case, ItemId);
		if (Item == nullptr || !Enabled(Data))
		{
			return EChallenge::NoSuchItem;
		}
		if (Item->Excluded != EExclusion::None)
		{
			return EChallenge::AlreadyOut;
		}
		if (Item->Custody == ECustody::Gap)
		{
			ExcludeWithFruit(Case, ItemId, EExclusion::CustodyGap);
			return EChallenge::ThrownOut;
		}
		return EChallenge::Stands;
	}

	FArrestReport Arrest(FCase& Case, const FData& Data)
	{
		FArrestReport Report = BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt);
		// No charge, no arrest: with nothing to charge anybody with, they walk and the
		// police keep the file, so an arrest never empties it for free.
		Report.bHeld = Report.bHeld && Report.ChargeCount > 0;
		if (Enabled(Data))
		{
			Report.Caught = Report.bHeld ? ECaught::Bail : ECaught::Warning;
		}
		Report.bByWarrant = Case.bHasApproved;
		if (Case.bHasApproved)
		{
			Report.Warrant = Case.LastApproved;
		}
		if (!Report.bHeld)
		{
			return Report;
		}
		// The case goes to court as it stands: each item keeps what it counts for
		// now (with the lab's result assumed), and stops counting for a new case.
		const int Count = ItemCountOf(Case);
		for (int Index = 0; Index < Count; ++Index)
		{
			FItem& Item = Case.Items[Index];
			if (Item.bWithCourt || Item.CaseNumber != Case.CaseNumber)
			{
				continue;
			}
			Item.Strength = ItemValue(Case, Data, Item, LiveView(Case), true, true);
			Item.bWithCourt = true;
			++Report.ItemsToCourt;
		}
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			Report.FadedAway[Kind] = Case.FadedAway[Kind];
			Case.FadedAway[Kind] = 0;
		}
		++Case.Arrests;
		++Case.CaseNumber;
		Case.State = ECaseState::Leads;
		Case.OpenedAtMinute = 0;
		Case.ColdReviews = 0;
		Case.Warrant = FWarrant{};
		Case.NextWarrantAtMinute = 0;
		Case.bHasApproved = false;
		Case.LastApproved = FRuling{};
		Case.bSearchedSinceOpen = false;
		return Report;
	}

	ECaught AfterBailHearing(const FArrestReport& Report, bool bBailPosted)
	{
		if (Report.Caught != ECaught::Bail)
		{
			return Report.Caught;
		}
		return bBailPosted ? ECaught::Bail : ECaught::Jail;
	}

	FArrestReport CourtReview(const FCase& Case, const FData& Data, int CaseNumber, float StandsAt)
	{
		return BuildReport(Case, Data, FView{ true, CaseNumber }, StandsAt > 0.f ? StandsAt : Data.Rules.ProbableCauseAt);
	}

	float FlatNoLine(const FData& Data)
	{
		const FWarrantRow& Row = Data.Warrants[static_cast<int>(EWarrant::Search)];
		return Data.Rules.ProbableCauseAt * (Row.bActive ? Clamp(Row.ComeBackShare, 0.f, 1.f) : 1.f);
	}

	namespace
	{
		// A search of this case in court that still stands, by its place in the list. -1 for its item
		// when it belongs to another case, was thrown out already, or has left the file.
		int StandingSearch(const FCase& Case, int CaseNumber, int Search)
		{
			const int Count = ItemCountOf(Case);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FItem& Item = Case.Items[Index];
				if (Item.Id == Case.Searches[Search].Item)
				{
					return Item.CaseNumber == CaseNumber && Item.bWithCourt && Item.Excluded == EExclusion::None ? Index : -1;
				}
			}
			return -1;
		}

		// What a warrant's affidavit is worth in court, by kind. An item thrown out counts for nothing.
		// One that has faded from the file still counts for what the judge gave it when signing.
		void AffidavitNow(const FCase& Case, const FRuling& Ruling, const bool (&bOut)[MaxItems], float (&ByKind)[EvidenceCount], const FData& Data)
		{
			const int Listed = ClampInt(Ruling.ItemCount, 0, MaxAffidavitItems);
			const int Count = ItemCountOf(Case);
			for (int Entry = 0; Entry < Listed; ++Entry)
			{
				int Kind = KindIndex(Ruling.Kinds[Entry]);
				bool bCounts = true;
				for (int Index = 0; Index < Count; ++Index)
				{
					if (Case.Items[Index].Id == Ruling.Items[Entry])
					{
						bCounts = !bOut[Index] && Case.Items[Index].Excluded == EExclusion::None;
						Kind = KindIndex(Case.Items[Index].Kind);
						break;
					}
				}
				if (bCounts && Kind >= 0 && Kind < EvidenceCount && Data.Evidence[Kind].bActive)
				{
					ByKind[Kind] += Clamp(Ruling.Weights[Entry], 0.f, 1000.f);
				}
			}
		}

		// What an argument leaves of a kind: it counts up to its cap first, then Keeps takes its share.
		float ArguedFactor(const FEvidenceRow& Row, float Sum, float Keeps)
		{
			const float Share = Clamp(Keeps, 0.f, 1.f);
			if (!(Share < 1.f))
			{
				return 1.f;
			}
			const float Cap = Clamp(Row.MaxStrength, 0.f, 1000.f);
			return Share * (Sum > Cap ? Cap / Sum : 1.f);
		}

		FCourtRuling Weigh(const FCase& Case, const FData& Data, int CaseNumber, const float (&Keeps)[EvidenceCount], float (&Factor)[EvidenceCount])
		{
			FCourtRuling Ruling;
			const FView View{ true, CaseNumber };
			Ruling.Before = Score(Case, Data, View);
			Ruling.After = Ruling.Before;
			const int Count = ItemCountOf(Case);
			float Sum[EvidenceCount] = {};
			for (int Index = 0; Index < Count; ++Index)
			{
				const int Kind = KindIndex(Case.Items[Index].Kind);
				if (Kind >= 0 && Kind < EvidenceCount)
				{
					Sum[Kind] += ItemValue(Case, Data, Case.Items[Index], View, false);
				}
			}
			for (int Kind = 0; Kind < EvidenceCount; ++Kind)
			{
				Factor[Kind] = ArguedFactor(Data.Evidence[Kind], Sum[Kind], Keeps[Kind]);
			}

			// The searches. One that falls can take away what the next warrant was built on, so
			// they're looked at again until no more fall.
			bool bOut[MaxItems] = {};
			bool bFell[MaxSearches] = {};
			const FWarrantRow& Row = Data.Warrants[static_cast<int>(EWarrant::Search)];
			bool bChanged = Enabled(Data);
			while (bChanged)
			{
				bChanged = false;
				for (int Search = 0; Search < SearchCountOf(Case); ++Search)
				{
					const int At = bFell[Search] ? -1 : StandingSearch(Case, CaseNumber, Search);
					if (At < 0)
					{
						continue;
					}
					const FRuling& Signed = Case.Searches[Search].Ruling;
					float ByKind[EvidenceCount] = {};
					AffidavitNow(Case, Signed, bOut, ByKind, Data);
					for (int Kind = 0; Kind < EvidenceCount; ++Kind)
					{
						ByKind[Kind] *= ArguedFactor(Data.Evidence[Kind], ByKind[Kind], Keeps[Kind]);
					}
					if (!(Aggregate(Data, ByKind).Total < Clamp(Row.ComeBackShare, 0.f, 1.f) * Signed.Needed))
					{
						continue;
					}
					bFell[Search] = true;
					bChanged = true;
					Ruling.Fell[Ruling.FellCount++] = Case.Searches[Search].Item;
					bOut[At] = true;
					for (bool bMore = true; bMore;)
					{
						bMore = false;
						for (int Index = 0; Index < Count; ++Index)
						{
							const bool bLed = Case.Items[Index].LedBy > 0 && Case.Items[Index].bWithCourt && Case.Items[Index].CaseNumber == CaseNumber;
							for (int Parent = 0; bLed && !bOut[Index] && Parent < Count; ++Parent)
							{
								if (bOut[Parent] && Case.Items[Parent].Id == Case.Items[Index].LedBy)
								{
									bOut[Index] = true;
									bMore = true;
								}
							}
						}
					}
				}
			}

			float Left[EvidenceCount] = {};
			for (int Index = 0; Index < Count; ++Index)
			{
				const int Kind = KindIndex(Case.Items[Index].Kind);
				if (!bOut[Index] && Kind >= 0 && Kind < EvidenceCount)
				{
					Left[Kind] += ItemValue(Case, Data, Case.Items[Index], View, false) * Factor[Kind];
				}
			}
			Ruling.After = Aggregate(Data, Left);
			return Ruling;
		}
	}

	FCourtFile CourtFile(const FCase& Case, const FData& Data, int CaseNumber)
	{
		FCourtFile File;
		File.Split = Score(Case, Data, FView{ true, CaseNumber });
		float Warrants[EvidenceCount] = {};
		const bool bOut[MaxItems] = {};
		for (int Search = 0; Enabled(Data) && Search < SearchCountOf(Case); ++Search)
		{
			if (StandingSearch(Case, CaseNumber, Search) >= 0)
			{
				AffidavitNow(Case, Case.Searches[Search].Ruling, bOut, Warrants, Data);
			}
		}
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			File.bInFile[Kind] = File.Split.ByKind[Kind] > 0.f || Warrants[Kind] > 0.f;
		}
		return File;
	}

	FCourtRuling WeighArguments(const FCase& Case, const FData& Data, int CaseNumber, const float (&Keeps)[EvidenceCount])
	{
		float Factor[EvidenceCount] = {};
		return Weigh(Case, Data, CaseNumber, Keeps, Factor);
	}

	FCourtRuling RuleOnArguments(FCase& Case, const FData& Data, int CaseNumber, const float (&Keeps)[EvidenceCount])
	{
		float Factor[EvidenceCount] = {};
		const FCourtRuling Ruling = Weigh(Case, Data, CaseNumber, Keeps, Factor);
		if (!Enabled(Data))
		{
			return Ruling;
		}
		const int Count = ItemCountOf(Case);
		for (int Index = 0; Index < Count; ++Index)
		{
			FItem& Item = Case.Items[Index];
			const int Kind = KindIndex(Item.Kind);
			if (Item.bWithCourt && Item.CaseNumber == CaseNumber && Kind >= 0 && Kind < EvidenceCount)
			{
				Item.Strength *= Factor[Kind];
			}
		}
		for (int Fell = 0; Fell < Ruling.FellCount; ++Fell)
		{
			ExcludeWithFruit(Case, Ruling.Fell[Fell], EExclusion::WarrantFell);
		}
		return Ruling;
	}

	int JoinCourtCases(FCase& Case, int From, int Into)
	{
		int Moved = 0;
		const int Count = ItemCountOf(Case);
		for (int Index = 0; From != Into && Index < Count; ++Index)
		{
			FItem& Item = Case.Items[Index];
			if (Item.bWithCourt && Item.CaseNumber == From)
			{
				Item.CaseNumber = Into;
				++Moved;
			}
		}
		return Moved;
	}

	int CloseCourtCase(FCase& Case, int CaseNumber)
	{
		int Kept = 0;
		const int Searches = SearchCountOf(Case);
		for (int Search = 0; Search < Searches; ++Search)
		{
			const FItem* Item = FindItem(Case, Case.Searches[Search].Item);
			if (Item != nullptr && !(Item->bWithCourt && Item->CaseNumber == CaseNumber))
			{
				Case.Searches[Kept++] = Case.Searches[Search];
			}
		}
		for (int Search = Kept; Search < Searches; ++Search)
		{
			Case.Searches[Search] = FSearchMade{};
		}
		Case.SearchCount = Kept;
		int Closed = 0;
		for (int Index = ItemCountOf(Case) - 1; Index >= 0; --Index)
		{
			if (Case.Items[Index].bWithCourt && Case.Items[Index].CaseNumber == CaseNumber)
			{
				RemoveItemAt(Case, Index);
				++Closed;
			}
		}
		return Closed;
	}

	int Discovery(const FCase& Case, const FData& Data, int CaseNumber, FDiscoveryLine* Out, int MaxCount)
	{
		if (Out == nullptr)
		{
			return 0;
		}
		int Written = 0;
		int Informants = 0;
		const int Count = ItemCountOf(Case);
		for (int Index = 0; Index < Count && Written < MaxCount; ++Index)
		{
			const FItem& Item = Case.Items[Index];
			if (Item.CaseNumber != CaseNumber)
			{
				continue;
			}
			const FEvidenceRow& Row = RowOf(Data, Item.Kind);
			FDiscoveryLine& Line = Out[Written++];
			Line = FDiscoveryLine{};
			Line.Item = Item.Id;
			Line.Kind = Item.Kind;
			Line.Source = Row.Source;
			Line.From = Item.From;
			Line.FeedIndex = Item.FeedIndex;
			Line.Day = DayOf(Item.AddedAtMinute);
			Line.Reports = Item.Reports;
			Line.StrengthNow = ItemStrengthNow(Case, Data, Item);
			Line.Grams = Item.Grams;
			Line.Cents = Item.Cents;
			Line.Basis = Item.Basis;
			Line.Custody = Item.Custody;
			Line.Excluded = Item.Excluded;
			Line.LedBy = Item.LedBy;
			Line.Informant = Row.Source == ESource::Informant ? ++Informants : 0;
			Line.bConfirmed = Item.bConfirmed;
			Line.bAwaitingLab = AwaitingLab(Case, Data, Item);
		}
		return Written;
	}
}
