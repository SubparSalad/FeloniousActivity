// Val, who buys the extra, in the save. See BulkBuyerSaveSections.h.
//
// The field numbers are written into save files: never change or reuse a number.
//
// If the line with brackets fails to compile, a value was added to her: name it there, then
// save it with a new number.

#include "Saving/BulkBuyerSaveSections.h"

#include "FieldList.h"
#include "Saving/SaveSections.h"

namespace SaveSim
{
	namespace
	{
		template <typename TFields, typename TBuyer>
		void BuyerFields(TFields& Fields, TBuyer& Buyer)
		{
			auto& [Phase, TextMinute, VisitMinute, LeaveMinute, LastGrams, LastDay, RandomState] = Buyer;
			Fields.Must(1);
			Fields.Must(2);
			Fields.Must(3);
			Fields.Must(7); // without her stream a reload would roll her again
			int Where = static_cast<int>(Phase);
			Fields.Whole(1, Where, 0, static_cast<int>(BulkBuyerSim::EPhase::AtDoor));
			if constexpr (TFields::bReading)
			{
				Phase = static_cast<BulkBuyerSim::EPhase>(Where);
			}
			Fields.Minute(2, TextMinute);
			Fields.Minute(3, VisitMinute);
			Fields.Minute(4, LeaveMinute);
			Fields.Amount(5, LastGrams);
			Fields.Count(6, LastDay);
			Fields.Bits(7, RandomState);
		}
	}

	FSection WriteBulkBuyer(const BulkBuyerSim::FBuyer& Buyer)
	{
		return WriteSectionWith(BulkBuyerVersion, Buyer, [](auto& Fields, auto& Model) { BuyerFields(Fields, Model); });
	}

	bool ReadBulkBuyer(const FSection& Section, BulkBuyerSim::FBuyer& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, BulkBuyerVersion, "cheap buyer", Out, OutProblem, [](auto& Fields, auto& Model) { BuyerFields(Fields, Model); });
	}

	bool LoadBulkBuyer(const FSections& Sections, const BulkBuyerSim::FData& Data, const EconomySim::FRules& GameRules, std::uint64_t Seed,
		std::int64_t Now, BulkBuyerSim::FBuyer& Out, std::string& OutProblem)
	{
		const auto Found = Sections.find({ Section::BulkBuyer, "" });
		if (Found != Sections.end())
		{
			return ReadBulkBuyer(Found->second, Out, OutProblem);
		}
		Out = BulkBuyerSim::NewBuyer(Data, GameRules, Seed, Now);
		return true;
	}

	void KeepBulkBuyer(FSections& Sections, const BulkBuyerSim::FData& Data, const BulkBuyerSim::FBuyer& Buyer)
	{
		if (Data.bEnabled)
		{
			Sections[{ Section::BulkBuyer, "" }] = WriteBulkBuyer(Buyer);
		}
	}
}
