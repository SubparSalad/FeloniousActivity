// Copies the refused names table into the plain C++ name check.

#include "Naming/NamingRows.h"

#include "Core/PresetRows.h"

#include <string>
#include <utility>
#include <vector>

namespace
{
	bool HasRowType(const UDataTable* Table, const UScriptStruct* RowType)
	{
		return Table != nullptr && Table->GetRowStruct() != nullptr && Table->GetRowStruct()->IsChildOf(RowType);
	}
}

bool BuildRefusedNames(const UDataTable* RefusedNamesTable, int32 DemoVersion, NameSim::FRefusedList& OutList, TArray<FString>& OutProblems)
{
	const int32 ProblemsBefore = OutProblems.Num();
	OutList = NameSim::FRefusedList{};
	if (!HasRowType(RefusedNamesTable, FRefusedNameRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_RefusedNames is missing or isn't a Refused Name Row table"));
		return false;
	}

	std::vector<NameSim::FRefused> Rows;
	for (const TPair<FName, uint8*>& Pair : RefusedNamesTable->GetRowMap())
	{
		const FRefusedNameRow& Row = *reinterpret_cast<const FRefusedNameRow*>(Pair.Value);
		if (!PresetRows::InPlay(Row.Version, DemoVersion))
		{
			continue;
		}
		NameSim::FRefused Refused;
		Refused.RowName = TCHAR_TO_UTF8(*Pair.Key.ToString());
		Refused.Words = TCHAR_TO_UTF8(*Row.Refused);
		Refused.Match = Row.Match == ERefusedNameMatch::Contains ? NameSim::EMatch::Contains : NameSim::EMatch::Whole;
		Rows.push_back(std::move(Refused));
	}

	// A row the check turns down is left out, so one bad row can't refuse every name.
	const NameSim::FRefusedList All = NameSim::MakeList(std::move(Rows));
	std::vector<std::string> Bad;
	NameSim::ValidateList(All, [&OutProblems, &Bad](const char* RowName, const char* Problem)
	{
		OutProblems.Add(FString::Printf(TEXT("DT_RefusedNames row %s %s"), UTF8_TO_TCHAR(RowName), UTF8_TO_TCHAR(Problem)));
		Bad.emplace_back(RowName);
	});
	for (const NameSim::FRefused& Row : All.Rows)
	{
		bool bBad = false;
		for (const std::string& Name : Bad)
		{
			bBad = bBad || Name == Row.RowName;
		}
		if (!bBad)
		{
			OutList.Rows.push_back(Row);
		}
	}
	return OutProblems.Num() == ProblemsBefore;
}

NameSim::EVerdict CheckProductName(const FString& Typed, const NameSim::FRefusedList& List, int32 MaxCharacters, FString& OutName)
{
	const NameSim::FChecked Checked = NameSim::Check(TCHAR_TO_UTF8(*Typed), List, MaxCharacters);
	if (Checked.Verdict == NameSim::EVerdict::Accepted)
	{
		OutName = UTF8_TO_TCHAR(Checked.Name.c_str());
	}
	return Checked.Verdict;
}
