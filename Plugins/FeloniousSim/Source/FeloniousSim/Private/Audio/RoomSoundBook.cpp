#include "Audio/RoomSoundBook.h"

#include "Audio/SoundscapeRow.h"
#include "Audio/SoundTakes.h"
#include "Audio/WaveFile.h"
#include "CoreGlobals.h"
#include "Engine/DataTable.h"
#include "Sound/SoundWaveProcedural.h"

namespace RoomSoundRules
{
	const FString Context(TEXT("RoomSounds"));

	std::string Text(const FName& Name)
	{
		return Name.IsNone() ? std::string() : std::string(TCHAR_TO_UTF8(*Name.ToString()));
	}

	FString Unreal(std::string_view From)
	{
		return UTF8_TO_TCHAR(std::string(From).c_str());
	}

	// The last word of /Game/Folder/SW_Snip.SW_Snip.
	std::string AssetOf(const TSoftObjectPtr<USoundBase>& Sound)
	{
		const std::string Path = TCHAR_TO_UTF8(*Sound.ToString());
		return Path.substr(Path.find_last_of("./") + 1);
	}

	AudioSim::FSound SoundOf(const FName& Name, const FSoundscapeRow& Row)
	{
		AudioSim::FSound Sound;
		Sound.Name = Text(Name);
		Sound.Version = Row.Version;
		Sound.Kind = static_cast<AudioSim::EKind>(Row.Kind);
		Sound.Group = static_cast<AudioSim::EGroup>(Row.SoundGroup);
		Sound.Asset = AssetOf(Row.Sound);
		Sound.Takes = Row.Takes;
		Sound.Place = Text(Row.Place);
		Sound.FromHour = Row.FromHour;
		Sound.ToHour = Row.ToHour;
		Sound.Weather = static_cast<AudioSim::EWeather>(Row.Weather);
		Sound.MinTension = Row.MinTension;
		Sound.MaxTension = Row.MaxTension;
		Sound.StartsOn = Text(Row.StartsOn);
		Sound.HushedBy = Text(Row.HushedBy);
		Sound.HushSeconds = Row.HushSeconds;
		Sound.MinGapSeconds = Row.MinGapSeconds;
		Sound.MaxGapSeconds = Row.MaxGapSeconds;
		Sound.FadeSeconds = Row.FadeSeconds;
		Sound.Volume = Row.Volume;
		Sound.bNeedsPower = Row.bNeedsPower;
		Sound.bUpClose = Row.bUpClose;
		return Sound;
	}

	// The police knock's numbers wait for heat, in version 2: its hiding time is in DT_HeatRules.
	AudioSim::FRules RulesOf(const FSoundRulesRow& Row)
	{
		AudioSim::FRules Rules;
		Rules.LampHumOpenTimes = Row.LampHumOpenTimes;
		Rules.HallwayOpenTimes = Row.HallwayOpenTimes;
		Rules.HushFadeSeconds = Row.HushFadeSeconds;
		Rules.CaptionSeconds = Row.CaptionSeconds;
		Rules.CaptionLines = Row.CaptionLines;
		Rules.DuckTo = Row.DuckTo;
		Rules.DuckInSeconds = Row.DuckInSeconds;
		Rules.DuckOutSeconds = Row.DuckOutSeconds;
		Rules.BackgroundNearCm = Row.BackgroundNearCm;
		Rules.BackgroundFadeCm = Row.BackgroundFadeCm;
		Rules.HandNearCm = Row.HandNearCm;
		Rules.HandFadeCm = Row.HandFadeCm;
		return Rules;
	}

}

using RoomSoundRules::Unreal;

URoomSoundSet* URoomSoundSet::Load()
{
	// Data is always in packaged builds (Config/DefaultGame.ini), and this holds on to every sound and class.
	return LoadObject<URoomSoundSet>(nullptr, TEXT("/Game/FeloniousActivity/Data/DA_RoomSounds.DA_RoomSounds"));
}

USoundClass* URoomSoundSet::ClassOf(EVolumeSlider Group) const
{
	const TObjectPtr<USoundClass>* Class = Classes.Find(Group);
	return Class ? Class->Get() : nullptr;
}

bool URoomSoundBook::SetUp(const UDataTable* Background, const UDataTable* Rules, UDataTable* InHands, URoomSoundSet* InSet, int32 DemoVersion, uint32 Seed)
{
	RulesTable = Rules;
	Hands = InHands;
	Set = InSet;
	if (!Background || !Hands || !Set || !GetRules())
	{
		return false;
	}
	AudioSim::FSetup Setup;
	Setup.Rules = RoomSoundRules::RulesOf(*GetRules());
	Setup.DemoVersion = DemoVersion;
	for (const TPair<FName, uint8*>& Pair : Background->GetRowMap())
	{
		Setup.Sounds.push_back(RoomSoundRules::SoundOf(Pair.Key, *reinterpret_cast<const FSoundscapeRow*>(Pair.Value)));
	}
	Random = CraftSim::SeededRandom(Seed);
	Scape = MakeUnique<AudioSim::FSoundscape>(MoveTemp(Setup), Seed);
	return true;
}

const FSoundRulesRow* URoomSoundBook::GetRules() const
{
	return RulesTable ? RulesTable->FindRow<FSoundRulesRow>(TEXT("Demo"), RoomSoundRules::Context) : nullptr;
}

void URoomSoundBook::SetRecordings(const FString& Folder, const TArray<FString>& Names)
{
	RecordingsFolder = Folder;
	Recordings.clear();
	for (const FString& Name : Names)
	{
		Recordings.push_back(TCHAR_TO_UTF8(*Name));
	}
	if (!Scape)
	{
		return;
	}
	// The loops are read now, while the level loads anyway: the neighbor's record is long, and at 18:00 you would feel it.
	for (const AudioSim::FSound& Sound : Scape->Setup().Sounds)
	{
		if (Sound.Kind == AudioSim::EKind::Loop && Sound.Version <= Scape->Setup().DemoVersion)
		{
			for (const std::string& Take : AudioSim::RecordingsFor(Sound.Asset, Recordings))
			{
				SamplesOf(Unreal(Take));
			}
		}
	}
}

TSharedPtr<WaveFile::FSamples> URoomSoundBook::SamplesOf(const FString& Recording)
{
	TSharedPtr<WaveFile::FSamples>& Kept = Samples.FindOrAdd(Recording);
	if (!Kept)
	{
		FString Problem;
		Kept = WaveFile::Read(RecordingsFolder / *(Recording + TEXT(".wav")), Problem);
		if (!Kept)
		{
			UE_LOG(LogTemp, Warning, TEXT("RoomSounds: %s"), *Problem);
		}
	}
	return Kept;
}

void URoomSoundBook::Step(const FSoundRoom& Room, double Now, TArray<FRoomSound>& OutLoops, TArray<FRoomSound>& OutPlays)
{
	if (!Scape)
	{
		return;
	}
	AudioSim::FMoment Moment;
	Moment.Hour = Room.Hour;
	Moment.bClosetOpen = Room.bClosetOpen;
	Moment.bFrontDoorOpen = Room.bFrontDoorOpen;
	Moment.bCallerAtDoor = Room.bCallerAtDoor;
	Moment.bQuiet = Room.bQuiet;
	std::vector<AudioSim::FLoopState> Loops;
	std::vector<AudioSim::FPlay> Plays;
	Scape->Step(Moment, Now, Loops, Plays);

	const auto Describe = [this](int Index, int Take, float Volume)
	{
		const AudioSim::FSound& Sound = Scape->Setup().Sounds[static_cast<size_t>(Index)];
		FRoomSound Out;
		Out.Row = FName(Unreal(Sound.Name));
		Out.Place = FName(Unreal(Sound.Place));
		Out.File = Unreal(AudioSim::FileOfTake(Sound.Asset, Sound.Takes, Take));
		Out.Volume = Volume;
		Out.bUpClose = Sound.bUpClose;
		Out.Group = static_cast<EVolumeSlider>(Sound.Group);
		return Out;
	};
	for (const AudioSim::FLoopState& Loop : Loops)
	{
		// A whole piece of music is listed too, to be stopped. The first ones come in version two.
		if (Scape->Setup().Sounds[static_cast<size_t>(Loop.Sound)].Kind == AudioSim::EKind::Loop)
		{
			OutLoops.Add(Describe(Loop.Sound, 1, Loop.Volume));
			OutLoops.Last().FadeSeconds = Loop.FadeSeconds;
		}
	}
	for (const AudioSim::FPlay& Play : Plays)
	{
		OutPlays.Add(Describe(Play.Sound, Play.Take, Play.Volume));
	}
}

bool URoomSoundBook::Hand(FName Row, FRoomSound& Out)
{
	const FHandSoundRow* Settings = Hands ? Hands->FindRow<FHandSoundRow>(Row, RoomSoundRules::Context, false) : nullptr;
	if (!Settings || !Scape || Settings->Version > Scape->Setup().DemoVersion)
	{
		return false;
	}
	const int32* Before = LastTake.Find(Row);
	const int32 Take = AudioSim::PickTake(Settings->Takes, Before ? *Before : -1, Random);
	LastTake.Add(Row, Take);
	Out.Row = Row;
	Out.File = Unreal(AudioSim::FileOfTake(RoomSoundRules::AssetOf(Settings->Sound), Settings->Takes, Take + 1));
	Out.Volume = Settings->Volume;
	Out.Group = Settings->SoundGroup;
	Out.bUpClose = !Out.IsCue(); // a buzz or a knock is news, so it carries through the whole room
	return true;
}

FRoomSound URoomSoundBook::HandOf(const USoundBase& Sound)
{
	const std::string File = TCHAR_TO_UTF8(*Sound.GetName());
	const std::string_view Plain = AudioSim::WithoutTake(File);
	FRoomSound Out;
	Out.Volume = 1.f;
	Out.bUpClose = true;
	Hand(FName(Unreal(Plain.substr(0, 3) == "SW_" ? Plain.substr(3) : Plain)), Out);
	Out.Row = Out.Row.IsNone() ? FName(Unreal(Plain)) : Out.Row;
	Out.File = Unreal(File); // the thing chose its take already
	return Out;
}

FFoundSound URoomSoundBook::Find(const FRoomSound& Sound, USoundBase* Made, bool bLoop)
{
	FFoundSound Found;
	Found.File = Sound.File;
	const std::string Name = TCHAR_TO_UTF8(*Sound.File);
	const std::vector<std::string> Takes = AudioSim::RecordingsFor(Name, Recordings);
	if (!Takes.empty())
	{
		const FName Key(Unreal(AudioSim::WithoutTake(Name)));
		const int32* Before = LastTake.Find(Key);
		const int32 Take = AudioSim::PickTake(static_cast<int>(Takes.size()), Before ? *Before : -1, Random);
		LastTake.Add(Key, Take);
		const FString Recording = Unreal(Takes[static_cast<size_t>(Take)]);
		if (const TSharedPtr<WaveFile::FSamples> Kept = SamplesOf(Recording))
		{
			Found.File = Recording;
			Found.Seconds = bLoop ? Kept->Seconds : Kept->Seconds - Kept->Begins;
			Found.bRecording = true;
			Found.Sound = bLoop ? WaveFile::Loop(this, Kept.ToSharedRef(), CraftSim::NextUnit(Random)) : WaveFile::Once(this, Kept.ToSharedRef(), Kept->Begins);
			Found.Sound->SoundClassObject = Set ? Set->ClassOf(Sound.Group) : nullptr; // an imported one has its own
			return Found;
		}
	}
	const TObjectPtr<USoundBase>* Imported = Set ? Set->Sounds.Find(FName(Sound.File)) : nullptr;
	Found.Sound = Made ? Made : Imported ? Imported->Get() : nullptr;
	Found.Seconds = Found.Sound ? Found.Sound->Duration : 0.f; // GetDuration() says a loop is endless
	return Found;
}
