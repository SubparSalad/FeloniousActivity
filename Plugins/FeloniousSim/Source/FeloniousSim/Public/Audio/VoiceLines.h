// Which sound file holds the voice for a spoken line, in plain C++. The mapping is this naming
// rule, so a new recording needs no table row: <voice folder>/<Speaker>/<Line>.wav, where Speaker
// and Line are the story tables' Speaker and Name (Dusty/Dusty_BudGood_01.wav). A line with no
// file is silent. Playing it is Audio/VoiceLineSubsystem.h. No Unreal headers.

#pragma once

#include <string>
#include <string_view>

namespace VoiceSim
{
	// Only letters, digits and _, as the story tables' names are: nothing else can name a file.
	inline bool IsName(std::string_view Name)
	{
		for (const char C : Name)
		{
			if (!((C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') || C == '_'))
			{
				return false;
			}
		}
		return !Name.empty();
	}

	// The file under the voice folder, or empty when either name can't be one.
	inline std::string FileOf(std::string_view Speaker, std::string_view Line)
	{
		if (!IsName(Speaker) || !IsName(Line))
		{
			return std::string();
		}
		return std::string(Speaker) + "/" + std::string(Line) + ".wav";
	}

	// Dusty_BudGood_01 gives Dusty. For typing a line by its name; the game passes the row's
	// Speaker, as some scene rows (Tut_MoveIn_01) don't start with it.
	inline std::string_view SpeakerOf(std::string_view Line)
	{
		return Line.substr(0, Line.find('_'));
	}
}
