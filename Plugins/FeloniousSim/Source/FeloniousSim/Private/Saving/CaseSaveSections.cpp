// The case file in the save. See CaseSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/CaseSaveSections.h"

#include "FieldList.h"

#include <algorithm>

namespace SaveSim
{
	// A save can hold this much. Raising a size is fine; lowering one would make saves with
	// more in them fail to load.
	static_assert(CaseSim::MaxItems >= 256 && CaseSim::MaxTies >= 32 && CaseSim::MaxLinks >= 3 && CaseSim::MaxAffidavitItems >= 8,
		"lowering one of the case file's sizes breaks saves that hold more");

	namespace
	{
		using namespace CaseSim;

		template <typename TFields, typename TLink>
		void LinkFields(TFields& Fields, TLink& Link)
		{
			auto& [Kind, Id] = Link;
			Fields.Named(1, Kind, LinkKindNames);
			Fields.Bits(2, Id);
		}

		// The heat event, money signal or crew signal an item came from, by name: which list it
		// is in depends on the feed.
		template <typename TFields>
		void FeedSourceFields(TFields& Fields, std::uint16_t Tag, EFeed From, int& Index)
		{
			const auto Among = [&Fields, Tag, &Index](const auto& Names)
			{
				const std::vector<std::string> List(std::begin(Names), std::end(Names));
				Fields.Row(Tag, Index, List);
			};
			switch (From)
			{
			case EFeed::Heat: Among(HeatSim::EventNames); break;
			case EFeed::Money: Among(MoneySignalNames); break;
			case EFeed::Crew: Among(CrewSignalNames); break;
			case EFeed::Police: case EFeed::Count: break; // came from no feed
			}
		}

		template <typename TFields, typename TItem>
		void ItemFields(TFields& Fields, TItem& Item)
		{
			auto& [Id, CaseNumber, Kind, From, FeedIndex, Strength, Grams, Cents, AddedAtMinute, LastAtMinute, Reports, Links, LinkCount, Basis,
				Custody, Excluded, LedBy, bConfirmed, bWithCourt] = Item;
			Fields.Count(1, Id);
			Fields.Count(2, CaseNumber);
			Fields.Named(3, Kind, EvidenceNames);
			Fields.Named(4, From, FeedNames);
			int Source = FeedIndex;
			FeedSourceFields(Fields, 5, From, Source);
			if constexpr (TFields::bReading)
			{
				FeedIndex = Source;
			}
			Fields.Amount(6, Strength);
			Fields.Amount(7, Grams);
			Fields.Cents(8, Cents);
			Fields.Minute(9, AddedAtMinute);
			Fields.Minute(10, LastAtMinute);
			Fields.Count(11, Reports);
			Fields.List(12, Links, LinkCount, [](auto& Inner, auto& Link) { LinkFields(Inner, Link); });
			Fields.Named(13, Basis, BasisNames);
			Fields.Named(14, Custody, CustodyNames);
			Fields.Named(15, Excluded, ExclusionNames);
			Fields.Count(16, LedBy);
			Fields.Bool(17, bConfirmed);
			Fields.Bool(18, bWithCourt);
			Fields.Check(Id > 0 && LedBy < Id); // nothing leads to itself, however long the chain
		}

		// One line of an affidavit: the ruling keeps its items and their weights side by side.
		struct FAffidavitLine
		{
			int Item = 0;
			float Weight = 0.f;
		};

		template <typename TFields, typename TRuling>
		void RulingFields(TFields& Fields, TRuling& Ruling)
		{
			auto& [Type, Result, Reason, Strength, Needed, Sources, MinSources, Place, Items, Weights, ItemCount] = Ruling;
			Fields.Named(1, Type, WarrantNames);
			Fields.Named(2, Result, RulingNames);
			Fields.Named(3, Reason, ReasonNames);
			Fields.Amount(4, Strength);
			Fields.Amount(5, Needed);
			Fields.Count(6, Sources);
			Fields.Count(7, MinSources);
			Fields.Object(8, [&Ruling](auto& Inner) { LinkFields(Inner, Ruling.Place); });

			FAffidavitLine Lines[MaxAffidavitItems] = {};
			int Used = std::clamp(ItemCount, 0, MaxAffidavitItems);
			for (int Index = 0; Index < Used; ++Index)
			{
				Lines[Index] = { Items[Index], Weights[Index] };
			}
			Fields.List(9, Lines, Used, [](auto& Inner, auto& Line)
			{
				Inner.Count(1, Line.Item);
				Inner.Amount(2, Line.Weight);
			});
			if constexpr (TFields::bReading)
			{
				ItemCount = Used;
				for (int Index = 0; Index < Used; ++Index)
				{
					Items[Index] = Lines[Index].Item;
					Weights[Index] = Lines[Index].Weight;
				}
			}
		}

		template <typename TFields, typename TWarrant>
		void WarrantFields(TFields& Fields, TWarrant& Warrant)
		{
			auto& [bActive, Type, Place, ApprovedAtMinute, ServeAtMinute, ExpiresAtMinute, bServed] = Warrant;
			Fields.Bool(1, bActive);
			Fields.Named(2, Type, WarrantNames);
			Fields.Object(3, [&Warrant](auto& Inner) { LinkFields(Inner, Warrant.Place); });
			Fields.Minute(4, ApprovedAtMinute);
			Fields.Minute(5, ServeAtMinute);
			Fields.Minute(6, ExpiresAtMinute);
			Fields.Bool(7, bServed);
		}

		template <typename TFields, typename TCase>
		void CaseFields(TFields& Fields, TCase& Case)
		{
			auto& [Minute, RandomState, State, CaseNumber, OpenedAtMinute, ColdReviews, Items, ItemCount, NextItemId, FadedAway, Suspect, Tied,
				TiedCount, Warrant, NextWarrantAtMinute, bHasApproved, LastApproved, bSearchedSinceOpen, Arrests, HeatSeen] = Case;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, RandomState);
			Fields.Named(3, State, CaseStateNames);
			Fields.Count(4, CaseNumber);
			Fields.Minute(5, OpenedAtMinute);
			Fields.Count(6, ColdReviews);
			Fields.List(7, Items, ItemCount, [](auto& Inner, auto& Item) { ItemFields(Inner, Item); });
			Fields.Count(8, NextItemId);
			Fields.NamedAmounts(9, FadedAway, EvidenceNames);
			Fields.Object(10, [&Case](auto& Inner) { LinkFields(Inner, Case.Suspect); });
			Fields.List(11, Tied, TiedCount, [](auto& Inner, auto& Link) { LinkFields(Inner, Link); });
			Fields.Object(12, [&Case](auto& Inner) { WarrantFields(Inner, Case.Warrant); });
			Fields.Minute(13, NextWarrantAtMinute);
			Fields.Bool(14, bHasApproved);
			Fields.Object(15, [&Case](auto& Inner) { RulingFields(Inner, Case.LastApproved); });
			Fields.Bool(16, bSearchedSinceOpen);
			Fields.Count(17, Arrests);
			Fields.NamedAmounts(18, HeatSeen, HeatSim::EventNames);
			if constexpr (TFields::bReading)
			{
				// Items sit in the order police got them, each with a higher number than the last,
				// and a new one never takes the number of one that is still on file.
				int Newest = 0;
				for (int Index = 0; Index < ItemCount; ++Index)
				{
					Fields.Check(Items[Index].Id > Newest);
					Newest = Items[Index].Id;
				}
				NextItemId = std::max(NextItemId, Newest + 1);
			}
		}
	}

	FSection WriteCase(const CaseSim::FCase& Case)
	{
		return WriteSectionWith(CaseVersion, Case, [](auto& Fields, auto& Model) { CaseFields(Fields, Model); });
	}

	bool ReadCase(const FSection& Section, CaseSim::FCase& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, CaseVersion, "case file", Out, OutProblem, [](auto& Fields, auto& Model) { CaseFields(Fields, Model); });
	}
}
