// Saving what the regulars remember. See RegularsSave.h.
//
// Field numbers are written into save files: never change or reuse one. A field
// that is no longer needed keeps its number, commented as retired.

#include "Saving/RegularsSave.h"

#include "RowNames.h"
#include "SaveLimits.h"

#include <algorithm>
#include <cmath>

namespace SaveSim
{
	namespace
	{
		namespace RegularsField
		{
			constexpr std::uint16_t RandomState = 1;
			constexpr std::uint16_t Regular = 2; // one object per regular
		}

		// Inside each regular.
		namespace RegularField
		{
			constexpr std::uint16_t CustomerRow = 1;
			constexpr std::uint16_t Trust = 2;
			constexpr std::uint16_t Memory = 3; // one object per memory, oldest first
			constexpr std::uint16_t HasBought = 4;
			constexpr std::uint16_t LastPaidPerGram = 5;
			constexpr std::uint16_t LastGrade = 6;
			constexpr std::uint16_t Owed = 7;
			constexpr std::uint16_t AskedCreditThisWeek = 8;
			constexpr std::uint16_t Introduced = 9;
			constexpr std::uint16_t IntroducedDay = 10;
			constexpr std::uint16_t SickMinute = 11;
			constexpr std::uint16_t WellDay = 12;
			constexpr std::uint16_t SampleMinute = 13;
			constexpr std::uint16_t SampleGrade = 14;
			constexpr std::uint16_t Elsewhere = 15; // stage 3 and later: left out while they buy from you
		}

		// Inside each memory.
		namespace MemoryField
		{
			constexpr std::uint16_t Event = 1; // the DT_TrustEvents row name
			constexpr std::uint16_t Minute = 2;
			constexpr std::uint16_t Strength = 3;
			constexpr std::uint16_t Detail = 4;
			constexpr std::uint16_t LastSaidInTextDay = 5;
			constexpr std::uint16_t LastSaidAtDoorDay = 6;
		}

		constexpr std::int32_t HighestGrade = static_cast<std::int32_t>(PlantSim::EGrade::Exotic);
	}

	FSection WriteRegulars(const FRegularsSave& Regulars)
	{
		FFieldWriter Out;
		Out.WriteUInt64(RegularsField::RandomState, Regulars.RandomState);
		for (const FRegularSave& Saved : Regulars.Regulars)
		{
			const EconomySim::FRegular& Regular = Saved.Regular;
			Out.WriteObjectWith(RegularsField::Regular, [&](FFieldWriter& One)
			{
				One.WriteString(RegularField::CustomerRow, Saved.CustomerRow);
				One.WriteDouble(RegularField::Trust, Regular.Trust);
				for (const EconomySim::FMemory& Memory : Regular.Memories)
				{
					One.WriteObjectWith(RegularField::Memory, [&Memory](FFieldWriter& Item)
					{
						Item.WriteString(MemoryField::Event, EconomySim::TrustEventName(Memory.Event));
						Item.WriteInt64(MemoryField::Minute, Memory.Minute);
						Item.WriteDouble(MemoryField::Strength, Memory.Strength);
						Item.WriteFloat(MemoryField::Detail, Memory.Detail);
						Item.WriteInt32(MemoryField::LastSaidInTextDay, Memory.LastSaidInTextDay);
						Item.WriteInt32(MemoryField::LastSaidAtDoorDay, Memory.LastSaidAtDoorDay);
					});
				}
				One.WriteBool(RegularField::HasBought, Regular.bHasBought);
				One.WriteDouble(RegularField::LastPaidPerGram, Regular.LastPaidPerGram);
				One.WriteInt32(RegularField::LastGrade, static_cast<std::int32_t>(Regular.LastGrade));
				One.WriteInt64(RegularField::Owed, Regular.Owed);
				One.WriteBool(RegularField::AskedCreditThisWeek, Regular.bAskedCreditThisWeek);
				One.WriteBool(RegularField::Introduced, Regular.bIntroduced);
				One.WriteInt32(RegularField::IntroducedDay, Regular.IntroducedDay);
				One.WriteInt64(RegularField::SickMinute, Regular.SickMinute);
				One.WriteInt32(RegularField::WellDay, Regular.WellDay);
				One.WriteInt64(RegularField::SampleMinute, Regular.SampleMinute);
				One.WriteInt32(RegularField::SampleGrade, static_cast<std::int32_t>(Regular.SampleGrade));
				if (Regular.bElsewhere)
				{
					One.WriteBool(RegularField::Elsewhere, true);
				}
			});
		}
		FSection Section;
		Section.Version = RegularsVersion;
		Section.Payload = Out.TakeBytes();
		return Section;
	}

	bool ReadRegulars(const FSection& Section, FRegularsSave& Out, std::string& OutProblem)
	{
		if (Section.Version > RegularsVersion)
		{
			OutProblem = "The regulars were saved by a newer version of the game.";
			return false;
		}
		const FFieldReader In(Section.Payload);
		if (Section.Version == 0 || !In.IsValid())
		{
			OutProblem = "The regulars in the save are damaged.";
			return false;
		}
		const std::string Damaged = "The regulars in the save are damaged.";

		FRegularsSave Read;
		if (!In.ReadUInt64(RegularsField::RandomState, Read.RandomState)) // every save has it
		{
			OutProblem = Damaged;
			return false;
		}
		for (const FFieldReader& One : In.ReadObjects(RegularsField::Regular))
		{
			FRegularSave Saved;
			EconomySim::FRegular& Regular = Saved.Regular;
			if (!One.IsValid() || !One.ReadString(RegularField::CustomerRow, Saved.CustomerRow) || Saved.CustomerRow.empty())
			{
				OutProblem = Damaged;
				return false;
			}
			One.ReadDouble(RegularField::Trust, Regular.Trust);
			One.ReadBool(RegularField::HasBought, Regular.bHasBought);
			One.ReadDouble(RegularField::LastPaidPerGram, Regular.LastPaidPerGram);
			std::int32_t Grade = static_cast<std::int32_t>(Regular.LastGrade);
			One.ReadInt32(RegularField::LastGrade, Grade);
			One.ReadInt64(RegularField::Owed, Regular.Owed);
			One.ReadBool(RegularField::AskedCreditThisWeek, Regular.bAskedCreditThisWeek);
			One.ReadBool(RegularField::Introduced, Regular.bIntroduced);
			One.ReadInt32(RegularField::IntroducedDay, Regular.IntroducedDay);
			One.ReadInt64(RegularField::SickMinute, Regular.SickMinute);
			One.ReadInt32(RegularField::WellDay, Regular.WellDay);
			One.ReadInt64(RegularField::SampleMinute, Regular.SampleMinute);
			std::int32_t SampleGrade = static_cast<std::int32_t>(Regular.SampleGrade);
			One.ReadInt32(RegularField::SampleGrade, SampleGrade);
			One.ReadBool(RegularField::Elsewhere, Regular.bElsewhere);
			if (!std::isfinite(Regular.Trust) || Regular.Trust < 0.0 || Regular.Trust > 100.0
				|| !Limits::IsCentsNumber(Regular.LastPaidPerGram)
				|| Grade < 0 || Grade > HighestGrade || !Limits::IsCents(Regular.Owed) || !Limits::IsDay(Regular.IntroducedDay)
				|| !Limits::IsMinute(Regular.SickMinute) || !Limits::IsDay(Regular.WellDay)
				|| !Limits::IsMinute(Regular.SampleMinute) || SampleGrade < 0 || SampleGrade > HighestGrade)
			{
				OutProblem = Damaged;
				return false;
			}
			Regular.LastGrade = static_cast<PlantSim::EGrade>(Grade);
			Regular.SampleGrade = static_cast<PlantSim::EGrade>(SampleGrade);

			for (const FFieldReader& Item : One.ReadObjects(RegularField::Memory))
			{
				std::string EventName;
				EconomySim::FMemory Memory;
				if (!Item.IsValid() || !Item.ReadString(MemoryField::Event, EventName))
				{
					OutProblem = Damaged;
					return false;
				}
				Item.ReadInt64(MemoryField::Minute, Memory.Minute);
				Item.ReadDouble(MemoryField::Strength, Memory.Strength);
				Item.ReadFloat(MemoryField::Detail, Memory.Detail);
				Item.ReadInt32(MemoryField::LastSaidInTextDay, Memory.LastSaidInTextDay);
				Item.ReadInt32(MemoryField::LastSaidAtDoorDay, Memory.LastSaidAtDoorDay);
				// What a memory is about can be a price or a debt, in cents.
				const bool bDetail = Limits::IsNumber(Memory.Detail) || Limits::IsCentsNumber(Memory.Detail);
				if (!Limits::IsAmount(Memory.Strength) || !bDetail || !Limits::IsMinute(Memory.Minute)
					|| !Limits::IsDay(Memory.LastSaidInTextDay) || !Limits::IsDay(Memory.LastSaidAtDoorDay))
				{
					OutProblem = Damaged;
					return false;
				}
				if (EconomySim::FindTrustEvent(EventName, Memory.Event))
				{
					Regular.Memories.push_back(Memory); // a memory of an event the game no longer has is dropped
				}
			}
			Read.Regulars.push_back(Saved);
		}
		Out = Read;
		return true;
	}

	FRegularsSave CaptureRegulars(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup)
	{
		FRegularsSave Out;
		Out.RandomState = Economy.RegularsRandomState;
		const size_t Count = std::min(Setup.Customers.size(), Economy.Regulars.size());
		for (size_t Index = 0; Index < Count; ++Index)
		{
			FRegularSave Saved;
			Saved.CustomerRow = Setup.Customers[Index].Name;
			Saved.Regular = Economy.Regulars[Index];
			Out.Regulars.push_back(Saved);
		}
		return Out;
	}

	int RestoreRegulars(const FRegularsSave& Saved, const EconomySim::FSetup& Setup, EconomySim::FEconomy& Economy)
	{
		Economy.RegularsRandomState = Saved.RandomState;
		int Unknown = 0;
		for (const FRegularSave& One : Saved.Regulars)
		{
			bool bFound = false;
			for (size_t Index = 0; Index < Setup.Customers.size() && Index < Economy.Regulars.size(); ++Index)
			{
				if (SameRowName(Setup.Customers[Index].Name, One.CustomerRow))
				{
					Economy.Regulars[Index] = One.Regular;
					bFound = true;
				}
			}
			Unknown += bFound ? 0 : 1;
		}
		return Unknown;
	}
}
