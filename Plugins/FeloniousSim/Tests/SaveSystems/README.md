# Save systems with files of their own

A new kind of save section gets one file here, such as `PhoneTexts.h`, instead of lines at the end of the save lists, where two branches would collide. Nothing else has to name it: the tests, the [stress tools](../../../../Tools/stress-saves/README.md) and `Tools/check-saves.py` find every file here. The file and the struct in it have the same name, and each function has its body in the struct.

```cpp
#pragma once

#include "SaveCoverageLists.h"
#include "SavePlays.h" // FScriptDice and Put, for the script
#include "Saving/PhoneTextSaveSections.h"

// And NOT_SAVED for its other structs. Each starts its line, or Tools/check-saves.py misses it.
SAVE_FIELDS(SaveSim::FPhoneTextsSave, Texts)

namespace SimTest::SaveSystem
{
	struct PhoneTexts
	{
		using FSave = SaveSim::FPhoneTextsSave;
		static constexpr const char* Name = "phone texts"; // its ranges: Fixtures/SaveRanges/phone-texts.txt
		static constexpr std::uint16_t Kind = SaveSim::Section::PhoneTexts;
		static constexpr const char* Key = ""; // the section's key in a save

		static FSave Example(); // one of everything, every list with entries, as in SaveSamples.h
		static FSave Start();   // where the script starts
		static void Step(FSave& Save, int Number, std::string& Log); // one step of a script, as in SavePlays.h
		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WritePhoneTexts(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadPhoneTexts(Saved, Out, Problem); }
	};
}
```

The system's own save test includes `"SaveSystems/PhoneTexts.h"` and plays `Step` with `DiffersAfterReloads`, as step 5 of [Adding something to the save](../../Saving.md#adding-something-to-the-save) says.
