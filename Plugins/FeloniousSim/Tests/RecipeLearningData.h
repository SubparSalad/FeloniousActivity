// Reads Data/Crafting/DT_RecipeLearning.csv for the tests, the same file Unreal imports.

#pragma once

#include "EconomyData.h"
#include "PlantData.h"

#include "Crafting/RecipeLearning.h"

#include <string>
#include <vector>

namespace SimTest
{
	struct FLearningData
	{
		CraftSim::FLessons Rows; // every row, whatever its version
		std::vector<std::string> Problems;

		CraftSim::FLessons In(int DemoVersion) const { return CraftSim::LessonsInVersion(Rows, DemoVersion); }
	};

	inline FLearningData LoadLearningData(const std::string& DataFolder)
	{
		FLearningData Data;
		const FTableReader Table = OpenTable(DataFolder, "Crafting/DT_RecipeLearning.csv", Data.Problems);
		const auto Word = [&Table](const std::vector<std::string>& Row, const char* Column)
		{
			const std::string Cell = Table.Text(Row, Column);
			return Cell == "None" ? std::string() : Cell;
		};
		for (const std::vector<std::string>& Row : Table.Table.Rows)
		{
			CraftSim::FLesson Lesson;
			Lesson.Name = Row[0];
			Lesson.Version = Table.Whole(Row, "Version");
			Lesson.Recipe = Word(Row, "Recipe");
			Lesson.Event = Word(Row, "Event");
			Lesson.Teacher = Word(Row, "Teacher");
			const std::string From = Table.Text(Row, "LearnedFrom");
			bool bFound = false;
			for (int Index = 0; Index < static_cast<int>(CraftSim::ELearnedFrom::Count); ++Index)
			{
				if (From == CraftSim::LearnedFromNames[Index])
				{
					Lesson.From = static_cast<CraftSim::ELearnedFrom>(Index);
					bFound = true;
				}
			}
			if (!bFound)
			{
				Data.Problems.push_back(Table.FileName + " row " + Row[0] + ": LearnedFrom '" + From + "' isn't one the model knows");
			}
			Data.Rows.push_back(Lesson);
		}
		for (const std::string& Problem : CraftSim::ValidateLessons(Data.Rows))
		{
			Data.Problems.push_back(Table.FileName + ": " + Problem);
		}
		return Data;
	}
}
