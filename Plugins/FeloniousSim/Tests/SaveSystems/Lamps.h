// The lamps on the save lists: their struct, an example and a script (section 15).

#pragma once

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "Saving/LampSaveSections.h"
#include "Saving/SaveSections.h"

#include <string>

SAVE_FIELDS(SaveSim::FLampSave, GearRow, SpotRow, HeightCm, bOn)
SAVE_FIELDS(SaveSim::FLampsSave, Lamps)

namespace SimTest::SaveSystem
{
	struct Lamps
	{
		using FSave = SaveSim::FLampsSave;
		static constexpr const char* Name = "lamps"; // its ranges: Fixtures/SaveRanges/lamps.txt
		static constexpr std::uint16_t Kind = SaveSim::Section::Lamps;
		static constexpr const char* Key = "";

		static FSave Example()
		{
			return { { { "Lamp_GC75", "ClosetHook_PairLeft", 45.f, true }, { "Lamp_GC75", "ClosetHook_PairRight", 80.f, false } } };
		}

		static FSave Start() { return { { { "Lamp_GC75", "ClosetHook_One", 80.f, true } } }; }

		// A lamp is bought, moved up or down, or switched.
		static void Step(FSave& Save, int Number, std::string& Log)
		{
			FScriptDice Dice(Number);
			if (Save.Lamps.size() < 2 && Dice.Below(4) == 0)
			{
				Save.Lamps[0].SpotRow = "ClosetHook_PairLeft";
				Save.Lamps.push_back({ "Lamp_GC75", "ClosetHook_PairRight", Save.Lamps[0].HeightCm, true });
			}
			SaveSim::FLampSave& Lamp = Save.Lamps[static_cast<std::size_t>(Dice.Below(static_cast<int>(Save.Lamps.size())))];
			if (Dice.Below(2) == 0)
			{
				Lamp.HeightCm = static_cast<float>(25 + 5 * Dice.Below(24));
			}
			else
			{
				Lamp.bOn = !Lamp.bOn;
			}
			Log += Lamp.SpotRow + " " + std::to_string(static_cast<int>(Lamp.HeightCm)) + (Lamp.bOn ? " on;" : " off;");
		}

		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WriteLamps(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadLamps(Saved, Out, Problem); }
	};
}
