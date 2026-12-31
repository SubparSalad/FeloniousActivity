#include "Story/BarkBook.h"

#include "Core/GameRulesRow.h"
#include "Engine/DataTable.h"
#include "Story/StoryRows.h"

#include <string>
#include <vector>

namespace
{
	std::string Plain(const FString& Text)
	{
		return std::string(TCHAR_TO_UTF8(*Text));
	}
}

StorySim::FLineBook MakeBarkBook(const UDataTable& Barks, const FGameRulesRow& Rules)
{
	static const FString Context(TEXT("MakeBarkBook"));
	std::vector<StorySim::FLine> All;
	for (const FName& Name : Barks.GetRowNames())
	{
		const FBarkRow* Row = Barks.FindRow<FBarkRow>(Name, Context);
		if (Row == nullptr)
		{
			continue;
		}
		StorySim::FLine Line;
		Line.Row = Plain(Name.ToString());
		Line.Speaker = Plain(Row->Speaker.ToString());
		Line.Situation = Plain(Row->Situation.ToString());
		Line.Channel = Plain(StaticEnum<EStoryChannel>()->GetNameStringByValue(static_cast<int64>(Row->Channel)));
		Line.Text = Plain(Row->Line.ToString());
		Line.Version = Row->Version;
		Line.Slice = Plain(Row->Slice);
		All.push_back(MoveTemp(Line));
	}
	return StorySim::FLineBook(All, Rules.DemoVersion, Plain(Rules.Slices));
}
