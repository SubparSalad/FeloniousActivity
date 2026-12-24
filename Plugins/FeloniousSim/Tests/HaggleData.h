// Reads the numbers for haggling for the tests: Data/Economy/DT_HaggleReasons.csv, the Demo
// row of DT_HaggleRules.csv and five columns of DT_Customers.csv, the same files Unreal will
// import. Reasons and customers come in when their Version is at or below the demo's, as the
// game will do it.

#pragma once

#include "CaseData.h" // the True and False reader
#include "HeatData.h" // the other cell readers
#include "PlantData.h"

#include "Economy/Haggle.h"
#include "Economy/HaggleColumns.h"

#include <cstddef>
#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FHaggleDataLoad
	{
		HaggleSim::FData Data;
		std::vector<std::string> Problems;

		const HaggleSim::FReason* Reason(const std::string& Name) const
		{
			for (const HaggleSim::FReason& Row : Data.Reasons)
			{
				if (Row.Name == Name)
				{
					return &Row;
				}
			}
			return nullptr;
		}

		// Somebody who does nothing at all when there is no such row, so a test fails instead of crashing.
		HaggleSim::FPerson Person(const std::string& Name) const
		{
			for (const HaggleSim::FPerson& Row : Data.People)
			{
				if (Row.Name == Name)
				{
					return Row;
				}
			}
			return {};
		}
	};

	inline FHaggleDataLoad LoadHaggleData(const std::string& DataFolder, int DemoVersion)
	{
		FHaggleDataLoad Load;
		std::vector<std::string>& Problems = Load.Problems;
		const auto Open = [&DataFolder, &Problems](const std::string& File)
		{
			FCsvTable Table = ReadCsv(DataFolder + "/Economy/" + File);
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			return Table;
		};
		// One of a table's words, as the enum the model uses.
		const auto WordCell = [&Problems](const auto& Words, const FCsvTable& Table, const std::vector<std::string>& Row,
			const std::string& Column, const std::string& Where)
		{
			const std::string Text = Cell(Table, Row, Column);
			for (const auto& Word : Words)
			{
				if (Text == Word.Word)
				{
					return Word.Value;
				}
			}
			Problems.push_back(Where + ": " + Column + " has a word the rules don't know: '" + Text + "'");
			return Words[0].Value;
		};

		const FCsvTable Rules = Open("DT_HaggleRules.csv");
		CheckHeader(Rules, std::vector<std::string>(std::begin(HaggleSim::RulesTextColumns), std::end(HaggleSim::RulesTextColumns)),
			HaggleSim::RulesNumberColumns, "DT_HaggleRules.csv", Problems);
		bool bHasRules = false;
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			if (!Row.empty() && Row[0] == "Demo")
			{
				ReadNumbers(Rules, Row, HaggleSim::RulesNumberColumns, Load.Data.Rules, "DT_HaggleRules.csv row Demo", Problems);
				bHasRules = true;
			}
		}
		if (!bHasRules)
		{
			Problems.push_back("DT_HaggleRules.csv has no row Demo");
		}

		const FCsvTable Reasons = Open("DT_HaggleReasons.csv");
		CheckHeader(Reasons, std::vector<std::string>(std::begin(HaggleSim::ReasonTextColumns), std::end(HaggleSim::ReasonTextColumns)),
			HaggleSim::ReasonNumberColumns, "DT_HaggleReasons.csv", Problems);
		for (const std::vector<std::string>& Row : Reasons.Rows)
		{
			const std::string Where = "DT_HaggleReasons.csv row " + (Row.empty() ? std::string("?") : Row[0]);
			if (Row.empty() || WholeCell(Reasons, Row, "Version", Where, Problems) > DemoVersion)
			{
				continue;
			}
			HaggleSim::FReason Reason;
			Reason.Name = Row[0];
			Reason.Where = WordCell(HaggleSim::WhereWords, Reasons, Row, "Where", Where);
			Reason.TrueWhen = WordCell(HaggleSim::TrueWhenWords, Reasons, Row, "TrueWhen", Where);
			Reason.Offer = WordCell(HaggleSim::OfferWords, Reasons, Row, "Offer", Where);
			Reason.bCanBluff = CaseBoolCell(Reasons, Row, "bCanBluff", Where, Problems);
			ReadNumbers(Reasons, Row, HaggleSim::ReasonNumberColumns, Reason, Where, Problems);
			Load.Data.Reasons.push_back(Reason);
		}

		const FCsvTable Customers = Open("DT_Customers.csv");
		for (const std::vector<std::string>& Row : Customers.Rows)
		{
			const std::string Where = "DT_Customers.csv row " + (Row.empty() ? std::string("?") : Row[0]);
			if (Row.empty() || WholeCell(Customers, Row, "Version", Where, Problems) > DemoVersion)
			{
				continue;
			}
			HaggleSim::FPerson Person;
			Person.Name = Row[0];
			Person.bNeverHaggles = CaseBoolCell(Customers, Row, "bNeverHaggles", Where, Problems);
			ReadNumbers(Customers, Row, HaggleSim::PersonNumberColumns, Person, Where, Problems);
			Load.Data.People.push_back(Person);
		}

		HaggleSim::ValidateData(Load.Data, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("the haggling's ") + Column + " " + Problem);
		});
		return Load;
	}
}
