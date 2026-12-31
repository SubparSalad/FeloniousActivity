// Reads what plays when for the tests: Data/Audio/DT_Soundscape.csv and DT_SoundRules.csv,
// Data/UI/DT_SoundCaptions.csv and the time to hide from Data/Heat/DT_HeatRules.csv, the same
// files Unreal will import. The preset's DemoVersion decides which rows play.

#pragma once

#include "HeatData.h" // the cell readers
#include "PlantData.h"

#include "Audio/SoundscapeModel.h"
#include "Audio/SoundscapeModelColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FSoundDataLoad
	{
		AudioSim::FSetup Setup;
		std::vector<std::string> Problems;
	};

	// Where Word is in Words, or 0 with the problem noted.
	inline int SoundWord(const std::string& Word, const std::vector<std::string>& Words, const std::string& Where,
		std::vector<std::string>& Problems)
	{
		for (size_t Index = 0; Index < Words.size(); ++Index)
		{
			if (Words[Index] == Word)
			{
				return static_cast<int>(Index);
			}
		}
		Problems.push_back(Where + ": '" + Word + "' isn't a word the game knows");
		return 0;
	}

	// Preset is a row of DT_GameRules. PlayAsVersion, when above 0, plays it as that demo
	// version instead of its own.
	inline FSoundDataLoad LoadSoundData(const std::string& DataFolder, const std::string& Preset, int PlayAsVersion = 0)
	{
		FSoundDataLoad Load;
		AudioSim::FSetup& Setup = Load.Setup;
		std::vector<std::string>& Problems = Load.Problems;

		const auto Read = [&DataFolder, &Problems](const std::string& File)
		{
			FCsvTable Table = ReadCsv(DataFolder + "/" + File);
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			return Table;
		};

		const FCsvTable Game = Read("Core/DT_GameRules.csv");
		Setup.DemoVersion = PlayAsVersion;
		for (const std::vector<std::string>& Row : Game.Rows)
		{
			if (Setup.DemoVersion <= 0 && !Row.empty() && Row[0] == Preset)
			{
				Setup.DemoVersion = WholeCell(Game, Row, "DemoVersion", "DT_GameRules.csv row " + Preset, Problems);
			}
		}

		const FCsvTable Sounds = Read("Audio/DT_Soundscape.csv");
		for (const std::vector<std::string>& Row : Sounds.Rows)
		{
			const std::string Where = "DT_Soundscape.csv row " + Row[0];
			const auto Text = [&Sounds, &Row](const char* Column) { return Cell(Sounds, Row, Column); };
			const auto Event = [&Text](const char* Column) { return Text(Column) == "None" ? std::string() : Text(Column); };
			const auto Number = [&Sounds, &Row, &Where, &Problems](const char* Column)
			{
				float Value = 0.f;
				NumberCell(Sounds, Row, Column, Value, Where, Problems);
				return Value;
			};
			AudioSim::FSound Sound;
			Sound.Name = Row[0];
			Sound.Version = static_cast<int>(Number("Version"));
			Sound.Kind = static_cast<AudioSim::EKind>(SoundWord(Text("Kind"), { "Loop", "Spot", "Cue" }, Where, Problems));
			Sound.Group = static_cast<AudioSim::EGroup>(SoundWord(Text("SoundGroup"), { "Music", "Background", "Effects", "Cues", "Voices" }, Where, Problems));
			Sound.Asset = Text("Sound");
			Sound.Takes = static_cast<int>(Number("Takes"));
			Sound.Place = Text("Place");
			Sound.FromHour = Number("FromHour");
			Sound.ToHour = Number("ToHour");
			Sound.Weather = static_cast<AudioSim::EWeather>(SoundWord(Text("Weather"), { "Any", "Dry", "Rain", "Storm" }, Where, Problems));
			Sound.MinTension = static_cast<int>(Number("MinTension"));
			Sound.MaxTension = static_cast<int>(Number("MaxTension"));
			Sound.StartsOn = Event("StartsOn");
			Sound.HushedBy = Event("HushedBy");
			Sound.HushSeconds = Number("HushSeconds");
			Sound.MinGapSeconds = Number("MinGapSeconds");
			Sound.MaxGapSeconds = Number("MaxGapSeconds");
			Sound.FadeSeconds = Number("FadeSeconds");
			Sound.Volume = Number("Volume");
			Sound.bNeedsPower = Text("bNeedsPower") == "True";
			Sound.bUpClose = Text("bUpClose") == "True";
			Setup.Sounds.push_back(Sound);
		}

		const FCsvTable Captions = Read("UI/DT_SoundCaptions.csv");
		for (const std::vector<std::string>& Row : Captions.Rows)
		{
			Setup.Captions.push_back({ Row[0], WholeCell(Captions, Row, "Version", "DT_SoundCaptions.csv row " + Row[0], Problems),
				Cell(Captions, Row, "Caption"), Cell(Captions, Row, "Sound") });
		}

		const FCsvTable Rules = Read("Audio/DT_SoundRules.csv");
		const std::vector<std::string> RulesText(std::begin(AudioSim::RulesTextColumns), std::end(AudioSim::RulesTextColumns));
		CheckHeader(Rules, RulesText, AudioSim::RulesNumberColumns, "DT_SoundRules.csv", Problems);
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			if (Row[0] == "Demo")
			{
				ReadNumbers(Rules, Row, AudioSim::RulesNumberColumns, Setup.Rules, "DT_SoundRules.csv row Demo", Problems);
			}
		}

		const FCsvTable Heat = Read("Heat/DT_HeatRules.csv");
		for (const std::vector<std::string>& Row : Heat.Rows)
		{
			if (Row[0] == "Demo")
			{
				NumberCell(Heat, Row, "KnockHideSeconds", Setup.Rules.KnockHideSeconds, "DT_HeatRules.csv row Demo", Problems);
			}
		}

		AudioSim::ValidateRules(Setup.Rules, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("DT_SoundRules.csv: ") + Column + " " + Problem);
		});
		return Load;
	}
}
