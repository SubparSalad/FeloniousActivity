#include "UI/PlayerSettings.h"

#include "Core/GameRulesRow.h"
#include "Debug/DebugRoom.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Growing/PlantDataRows.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Saving/SaveGameSubsystem.h"
#include "UI/SettingsRows.h"
#include "UObject/UObjectGlobals.h"

namespace PlayerSettingsParts
{
	const TCHAR* const Native = TEXT("Native");

	// Every setting the game acts on, and where. Add a row to DT_Settings and it has to be added here too, once
	// something follows it.
	const TCHAR* const Handled[] = {
		TEXT("LookSpeed"), TEXT("InvertLook"), TEXT("FieldOfView"),           // FeloniousCharacter.cpp
		TEXT("CameraMovement"), TEXT("HoldToUse"),                            // ScaleUserComponent.cpp
		TEXT("InteractionHints"),                                             // FeloniousHUD.cpp
		TEXT("MasterVolume"), TEXT("CuesVolume"), TEXT("EffectsVolume"),      // SettingsInWorld.cpp
		TEXT("BackgroundVolume"), TEXT("MusicVolume"), TEXT("Brightness"),
		TEXT("WindowMode"), TEXT("Resolution"), TEXT("FrameLimit"),           // HandToPc below
		TEXT("VSync"), TEXT("RenderScale"),
		TEXT("SoundCaptions"), TEXT("CaptionBackground"), TEXT("CaptionTime"), // Captions.cpp
		TEXT("TextSize"),                                                     // everything that writes
	};

	// Rows of later versions that the rules in SettingsModel.cpp already ask about.
	const TCHAR* const Later[] = { TEXT("CaptionSize"), TEXT("VoicesVolume") };

	std::string Plain(const FString& Text) { return std::string(TCHAR_TO_UTF8(*Text)); }

	// A packaged game can hand a name back in other capitals than the table's, and the rules tell capitals apart. So
	// the names they ask about are spelled as they are here.
	std::string Plain(FName Name)
	{
		for (const TCHAR* Known : Handled)
		{
			if (Name == FName(Known))
			{
				return Plain(FString(Known));
			}
		}
		for (const TCHAR* Known : Later)
		{
			if (Name == FName(Known))
			{
				return Plain(FString(Known));
			}
		}
		return Plain(Name.ToString());
	}

	FString Unreal(const std::string& Text) { return FString(UTF8_TO_TCHAR(Text.c_str())); }

	FString Written(const FIntPoint& Size) { return FString::Printf(TEXT("%dx%d"), Size.X, Size.Y); }

	bool ReadSize(const FString& Text, FIntPoint& Out)
	{
		FString Wide;
		FString High;
		if (!Text.Split(TEXT("x"), &Wide, &High) || !Wide.IsNumeric() || !High.IsNumeric())
		{
			return false;
		}
		Out = FIntPoint(FCString::Atoi(*Wide), FCString::Atoi(*High));
		return Out.X > 0 && Out.Y > 0;
	}

	const UDataTable* Load(const TCHAR* Name)
	{
		return LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
	}
}

UPlayerSettings* UPlayerSettings::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UPlayerSettings>() : nullptr;
}

const UPlayerSettings& UPlayerSettings::Of(const UObject* WorldContextObject)
{
	const UPlayerSettings* Mine = Get(WorldContextObject);
	return Mine ? *Mine : *GetDefault<UPlayerSettings>();
}

const UPlayerSettings& UPlayerSettings::OnScreen()
{
	return Of(GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr);
}

void UPlayerSettings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const bool bForTests = USaveGameSubsystem::GetSaveFolder().EndsWith(TEXT("Tests"));
	const UDataTable* RulesTable = PlayerSettingsParts::Load(TEXT("DT_GameRules"));
	const FGameRulesRow* Rules = RulesTable ? RulesTable->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("PlayerSettings")) : nullptr;
	// The tests leave the window alone, unless the window is what they test (Tools/window-test.sh).
	const bool bStandIn = GIsEditor || (bForTests && !FParse::Param(FCommandLine::Get(), TEXT("RealWindow")));
	Open(PlayerSettingsParts::Load(TEXT("DT_Settings")), PlayerSettingsParts::Load(TEXT("DT_SettingOptions")), Rules ? Rules->DemoVersion : 1,
		bForTests ? TEXT("SettingsTests") : TEXT("Settings"), bStandIn ? NewObject<UGameUserSettings>(this) : nullptr);
}

void UPlayerSettings::Deinitialize()
{
	Undo(); // a window nobody said yes to
	if (Writing.IsValid())
	{
		Write();
	}
	Super::Deinitialize();
}

void UPlayerSettings::Open(const UDataTable* Settings, const UDataTable* Options, int32 DemoVersion, const FString& SaveSlot, UGameUserSettings* StandIn)
{
	Slot = SaveSlot;
	Pc = StandIn ? StandIn : UGameUserSettings::GetGameUserSettings();
	Trial = SettingsSim::FTrial();
	HintsSeen.clear();
	HandedToPc.clear();
	Fill(Settings, Options, DemoVersion);
	if (Setup.Settings.empty())
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("Settings: DT_Settings is missing or empty, so every setting stays at its normal"));
	}
	for (const FName Forgotten : NotHandled())
	{
		const FString Warning = FString::Printf(TEXT("Settings: nothing in the game follows %s, a row of DT_Settings"), *Forgotten.ToString());
		UE_LOG(LogFeloniousSim, Error, TEXT("%s"), *Warning);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 15.f, FColor::Red, Warning);
		}
	}

	SettingsSim::FValues Saved;
	const USettingsSave* File = Cast<USettingsSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (File)
	{
		for (const TPair<FString, FString>& Each : File->Values)
		{
			Saved[PlayerSettingsParts::Plain(Each.Key)] = PlayerSettingsParts::Plain(Each.Value);
		}
		for (const TPair<FString, int32>& Each : File->HintsSeen)
		{
			HintsSeen[PlayerSettingsParts::Plain(Each.Key)] = Each.Value;
		}
	}
	const bool bDamaged = !File && UGameplayStatics::DoesSaveGameExist(Slot, 0);
	if (bDamaged)
	{
		// Unreal keeps the window settings in a file of its own, and those are still good.
		UE_LOG(LogFeloniousSim, Warning, TEXT("Settings: %s.sav could not be read, so they start afresh. The old file is kept as %s-damaged.sav"), *Slot, *Slot);
		TArray<uint8> Bytes;
		if (UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0))
		{
			UGameplayStatics::SaveDataToSlot(Bytes, Slot + TEXT("-damaged"), 0);
		}
	}
	if (File || bDamaged)
	{
		HandedToPc = ReadFromPc();
	}
	Values = SettingsSim::Load(Setup, Saved, HandedToPc);
	if (!Setup.Settings.empty())
	{
		HandToPc(); // on the first start on this PC that is everything, at the table's normals
		WriteSoon();
	}
	OnChanged.Broadcast();
}

void UPlayerSettings::Fill(const UDataTable* Settings, const UDataTable* Options, int32 DemoVersion)
{
	Setup = SettingsSim::FSetup();
	Setup.DemoVersion = DemoVersion;
	Words.Reset();
	OptionWords.Reset();
	for (const FName Name : Settings ? Settings->GetRowNames() : TArray<FName>())
	{
		if (const FSettingRow* Found = Settings->FindRow<FSettingRow>(Name, TEXT("PlayerSettings")))
		{
			const FSettingRow& Row = *Found;
			SettingsSim::FSetting Each;
			Each.Name = PlayerSettingsParts::Plain(Name);
			Each.Version = Row.Version;
			Each.Tab = static_cast<SettingsSim::ETab>(Row.Tab);
			Each.Kind = static_cast<SettingsSim::EKind>(Row.Kind);
			// Through text, so that 0.1 is 0.1 and not the float nearest to it.
			Each.Min = FCString::Atod(*FString::SanitizeFloat(Row.MinValue));
			Each.Max = FCString::Atod(*FString::SanitizeFloat(Row.MaxValue));
			Each.Step = FCString::Atod(*FString::SanitizeFloat(Row.Step));
			Each.Default = PlayerSettingsParts::Plain(Row.DefaultValue);
			Each.Unit = static_cast<SettingsSim::EUnit>(Row.Unit);
			Each.Store = static_cast<SettingsSim::EStore>(Row.Store);
			Setup.Settings.push_back(Each);
			Words.Add(Name, { Row.DisplayName, Row.Help });
		}
	}
	for (const FName Name : Options ? Options->GetRowNames() : TArray<FName>())
	{
		if (const FSettingOptionRow* Found = Options->FindRow<FSettingOptionRow>(Name, TEXT("PlayerSettings")))
		{
			const FSettingOptionRow& Row = *Found;
			Setup.Options.push_back({ PlayerSettingsParts::Plain(Row.Setting), PlayerSettingsParts::Plain(Row.Value), Row.Version });
			OptionWords.Add(Row.Setting.ToString() / Row.Value, Row.DisplayName);
		}
	}
}

TArray<FName> UPlayerSettings::NotHandled() const
{
	TArray<FName> Forgotten;
	for (const SettingsSim::FSetting& Each : Setup.Settings)
	{
		const FString Name = PlayerSettingsParts::Unreal(Each.Name);
		bool bFound = Each.Version > Setup.DemoVersion;
		for (const TCHAR* Known : PlayerSettingsParts::Handled)
		{
			bFound = bFound || Name == Known;
		}
		if (!bFound)
		{
			Forgotten.Add(*Name);
		}
	}
	return Forgotten;
}

// --- What the settings mean ---

FVector2D UPlayerSettings::LookScale() const
{
	const double Speed = SettingsSim::IsShown(Setup, "LookSpeed") ? SettingsSim::GetNumber(Setup, Values, "LookSpeed") : 1.0;
	return FVector2D(Speed, SettingsSim::IsOn(Setup, Values, "InvertLook") ? -Speed : Speed);
}

float UPlayerSettings::FieldOfView() const
{
	return SettingsSim::IsShown(Setup, "FieldOfView") ? static_cast<float>(SettingsSim::GetNumber(Setup, Values, "FieldOfView")) : 90.f;
}

float UPlayerSettings::CameraBlendSeconds(float FullSeconds) const
{
	return static_cast<float>(SettingsSim::CameraBlendSeconds(Setup, Values, FullSeconds));
}

bool UPlayerSettings::PressesInsteadOfHolds() const
{
	return SettingsSim::Get(Setup, Values, "HoldToUse") == "Toggle";
}

SettingsSim::EHoldResult UPlayerSettings::Press(SettingsSim::FHold& Hold, const TCHAR* Target, SettingsSim::EHoldKind Kind) const
{
	return SettingsSim::Press(Setup, Values, Hold, PlayerSettingsParts::Plain(FString(Target)), Kind, FPlatformTime::Seconds());
}

bool UPlayerSettings::IsArmed(const SettingsSim::FHold& Hold) const
{
	return SettingsSim::IsArmed(Hold, FPlatformTime::Seconds());
}

float UPlayerSettings::Volume(SettingsSim::EVolume Group) const
{
	return static_cast<float>(SettingsSim::Volume(Setup, Values, Group));
}

float UPlayerSettings::Brightness() const
{
	return SettingsSim::IsShown(Setup, "Brightness") ? static_cast<float>(SettingsSim::GetNumber(Setup, Values, "Brightness") / 100.0) : 1.f;
}

float UPlayerSettings::TextPixels(SettingsSim::ETextRole Role) const
{
	return static_cast<float>(SettingsSim::TextPixels(Setup, Values, Role));
}

float UPlayerSettings::TextScale() const
{
	return TextPixels(SettingsSim::ETextRole::Body) / static_cast<float>(Setup.Tuning.BodyPixels);
}

bool UPlayerSettings::ShowsSoundCaptions() const
{
	return SettingsSim::ShowsCaption(Setup, Values, false);
}

float UPlayerSettings::CaptionSeconds(const FString& Said, bool bSpeech) const
{
	return static_cast<float>(SettingsSim::CaptionSeconds(Setup, Values, PlayerSettingsParts::Plain(Said), bSpeech));
}

float UPlayerSettings::CaptionBoxOpacity() const
{
	return static_cast<float>(SettingsSim::CaptionBoxOpacity(Setup, Values));
}

bool UPlayerSettings::ShowsHint(const FString& Action) const
{
	return SettingsSim::ShowsHint(Setup, Values, HintsSeen, PlayerSettingsParts::Plain(Action));
}

void UPlayerSettings::ForgetHints()
{
	HintsSeen.clear();
	WriteSoon();
}

void UPlayerSettings::CountUse(const FString& Action)
{
	const SettingsSim::FHintsSeen Before = HintsSeen;
	SettingsSim::CountUse(Setup, HintsSeen, PlayerSettingsParts::Plain(Action));
	if (HintsSeen != Before)
	{
		WriteSoon();
	}
}

// --- For the settings screen ---

TArray<FName> UPlayerSettings::RowsOf(SettingsSim::ETab Tab) const
{
	TArray<FName> Rows;
	for (const SettingsSim::FSetting& Each : Setup.Settings)
	{
		if (Each.Tab == Tab && Each.Version <= Setup.DemoVersion)
		{
			Rows.Add(*PlayerSettingsParts::Unreal(Each.Name));
		}
	}
	return Rows;
}

const SettingsSim::FSetting* UPlayerSettings::Find(FName Name) const
{
	return SettingsSim::Find(Setup, PlayerSettingsParts::Plain(Name));
}

FText UPlayerSettings::NameOf(FName Name) const
{
	const FWords* Found = Words.Find(Name);
	return Found ? Found->Name : FText::GetEmpty();
}

FText UPlayerSettings::HelpOf(FName Name) const
{
	const FWords* Found = Words.Find(Name);
	return Found ? Found->Help : FText::GetEmpty();
}

FString UPlayerSettings::ValueOf(FName Name) const
{
	return PlayerSettingsParts::Unreal(SettingsSim::Get(Setup, Values, PlayerSettingsParts::Plain(Name)));
}

double UPlayerSettings::NumberOf(FName Name) const
{
	return SettingsSim::GetNumber(Setup, Values, PlayerSettingsParts::Plain(Name));
}

FText UPlayerSettings::ValueText(FName Name) const
{
	const SettingsSim::FSetting* Row = Find(Name);
	const FString Value = ValueOf(Name);
	if (!Row)
	{
		return FText::GetEmpty();
	}
	switch (Row->Kind)
	{
	case SettingsSim::EKind::Slider:
		return FText::FromString(PlayerSettingsParts::Unreal(SettingsSim::NumberText(Setup, Values, Row->Name)));
	case SettingsSim::EKind::Switch:
		return Value == TEXT("True") ? NSLOCTEXT("Felonious", "SettingOn", "On") : NSLOCTEXT("Felonious", "SettingOff", "Off");
	case SettingsSim::EKind::ChoiceFromPC:
	{
		FIntPoint Size;
		return PlayerSettingsParts::ReadSize(Value, Size)
			? FText::FromString(FString::Printf(TEXT("%d \u00d7 %d"), Size.X, Size.Y))
			: NSLOCTEXT("Felonious", "SettingNative", "Your screen's own");
	}
	default:
	{
		const FText* Said = OptionWords.Find(Name.ToString() / Value);
		return Said ? *Said : FText::FromString(Value);
	}
	}
}

bool UPlayerSettings::IsEnabled(FName Name) const
{
	return SettingsSim::IsEnabled(Setup, Values, PlayerSettingsParts::Plain(Name));
}

bool UPlayerSettings::Nudge(FName Name, int32 Direction)
{
	const SettingsSim::FSetting* Row = Find(Name);
	if (Row && Row->Kind == SettingsSim::EKind::ChoiceFromPC)
	{
		return NudgeResolution(Direction);
	}
	NoteDraggedWindow();
	const SettingsSim::FValues Before = Values;
	if (!SettingsSim::Nudge(Setup, Values, Trial, PlayerSettingsParts::Plain(Name), Direction, FPlatformTime::Seconds()))
	{
		return false;
	}
	if (Values != Before)
	{
		Changed();
	}
	return true;
}

bool UPlayerSettings::Change(FName Name, const FString& Value)
{
	NoteDraggedWindow();
	const SettingsSim::FValues Before = Values;
	if (!SettingsSim::Change(Setup, Values, Trial, PlayerSettingsParts::Plain(Name), PlayerSettingsParts::Plain(Value), FPlatformTime::Seconds()))
	{
		return false;
	}
	if (Values != Before)
	{
		Changed();
	}
	return true;
}

void UPlayerSettings::ResetTab(SettingsSim::ETab Tab)
{
	SettingsSim::ResetTab(Setup, Values, Trial, Tab);
	Changed();
}

int32 UPlayerSettings::SecondsToAnswer() const
{
	return Trial.bActive ? FMath::Max(1, FMath::CeilToInt32(Trial.UndoAt - FPlatformTime::Seconds())) : 0;
}

void UPlayerSettings::Keep()
{
	if (Trial.bActive)
	{
		SettingsSim::Keep(Trial);
		Changed();
	}
}

void UPlayerSettings::Undo()
{
	if (Trial.bActive)
	{
		SettingsSim::Undo(Values, Trial);
		Changed();
	}
}

void UPlayerSettings::TickQuestion()
{
	if (SettingsSim::Tick(Values, Trial, FPlatformTime::Seconds()))
	{
		Changed();
	}
}

void UPlayerSettings::Changed()
{
	HandToPc();
	WriteSoon();
	OnChanged.Broadcast();
}

void UPlayerSettings::WriteSoon()
{
	// A slider changes many times a second while it's dragged. The files are written twice a second at most.
	if (!Writing.IsValid())
	{
		Writing = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			Write();
			return false;
		}), 0.5f);
	}
}

void UPlayerSettings::Write()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Writing);
	Writing.Reset();
	Save();
	if (OwnsWindow())
	{
		Pc->ApplyNonResolutionSettings(); // Unreal skips part of it while it's still starting
		if (!Trial.bActive) // a window that might turn out black is only written down once they say yes
		{
			Pc->ConfirmVideoMode();
			Pc->SaveSettings();
		}
	}
}

void UPlayerSettings::Save()
{
	USettingsSave* File = NewObject<USettingsSave>();
	for (const auto& Each : SettingsSim::ForSettingsSave(Setup, Values))
	{
		File->Values.Add(PlayerSettingsParts::Unreal(Each.first), PlayerSettingsParts::Unreal(Each.second));
	}
	for (const auto& Each : HintsSeen)
	{
		File->HintsSeen.Add(PlayerSettingsParts::Unreal(Each.first), Each.second);
	}
	if (!UGameplayStatics::SaveGameToSlot(File, Slot, 0))
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("Settings: could not write %s.sav, so they last only until the game closes"), *Slot);
	}
}

// --- The window ---

bool UPlayerSettings::OwnsWindow() const
{
	return Pc && Pc == UGameUserSettings::GetGameUserSettings();
}

void UPlayerSettings::HandToPc()
{
	if (!Pc || !SettingsSim::IsShown(Setup, "WindowMode"))
	{
		return;
	}
	SettingsSim::FValues Wanted;
	for (const char* Name : { "WindowMode", "Resolution", "FrameLimit", "VSync", "RenderScale" })
	{
		Wanted[Name] = SettingsSim::Get(Setup, Values, Name);
	}
	if (Wanted == HandedToPc)
	{
		return;
	}
	// Compared with what was asked for last, never with the window as it is: a player may have dragged its edge.
	const bool bNewWindow = Wanted["WindowMode"] != HandedToPc["WindowMode"] || Wanted["Resolution"] != HandedToPc["Resolution"];
	HandedToPc = Wanted;
	if (bNewWindow)
	{
		const std::string Mode = Wanted["WindowMode"];
		const EWindowMode::Type Window = Mode == "Fullscreen" ? EWindowMode::Fullscreen
			: Mode == "Windowed" ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen;
		FIntPoint Size = Pc->GetDesktopResolution();
		if (Window != EWindowMode::WindowedFullscreen)
		{
			PlayerSettingsParts::ReadSize(ValueOf(TEXT("Resolution")), Size);
		}
		Pc->SetFullscreenMode(Window);
		if (Size.X > 0 && Size.Y > 0)
		{
			Pc->SetScreenResolution(Size);
		}
	}
	Pc->SetFrameRateLimit(static_cast<float>(SettingsSim::GetNumber(Setup, Values, "FrameLimit")));
	Pc->SetVSyncEnabled(SettingsSim::IsOn(Setup, Values, "VSync"));
	Pc->SetResolutionScaleValueEx(static_cast<float>(SettingsSim::GetNumber(Setup, Values, "RenderScale")));
	if (!OwnsWindow())
	{
		return;
	}
	if (bNewWindow)
	{
		Pc->ApplyResolutionSettings(true); // a size asked for on the command line still wins
	}
	Pc->ApplyNonResolutionSettings();
}

SettingsSim::FValues UPlayerSettings::ReadFromPc() const
{
	SettingsSim::FValues Found;
	if (!Pc)
	{
		return Found;
	}
	const EWindowMode::Type Window = Pc->GetFullscreenMode();
	Found["WindowMode"] = Window == EWindowMode::Fullscreen ? "Fullscreen" : Window == EWindowMode::Windowed ? "Windowed" : "Borderless";
	const FIntPoint Size = Pc->GetScreenResolution();
	const bool bNative = Window == EWindowMode::WindowedFullscreen || Size.X <= 0 || Size == Pc->GetDesktopResolution();
	Found["Resolution"] = PlayerSettingsParts::Plain(bNative ? FString(PlayerSettingsParts::Native) : PlayerSettingsParts::Written(Size));
	Found["FrameLimit"] = PlayerSettingsParts::Plain(FString::FromInt(FMath::RoundToInt32(Pc->GetFrameRateLimit())));
	Found["VSync"] = Pc->IsVSyncEnabled() ? "True" : "False";
	float Share = 0.f;
	float Scale = 0.f;
	float Least = 0.f;
	float Most = 0.f;
	Pc->GetResolutionScaleInformationEx(Share, Scale, Least, Most);
	if (Scale > 0.f) // 0 is "let Unreal pick"
	{
		Found["RenderScale"] = PlayerSettingsParts::Plain(FString::FromInt(FMath::RoundToInt32(Scale)));
	}
	return Found;
}

void UPlayerSettings::NoteDraggedWindow()
{
	// A player may have dragged the window's edge. "Change back" has to go back to that size.
	if (Pc && !Trial.bActive && HandedToPc["WindowMode"] == "Windowed" && Pc->GetScreenResolution().X > 0)
	{
		const std::string Now = ReadFromPc()["Resolution"];
		Values["Resolution"] = Now;
		HandedToPc["Resolution"] = Now;
	}
}

TArray<FString> UPlayerSettings::Resolutions() const
{
	TArray<FIntPoint> Sizes;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
	if (Sizes.IsEmpty() || Pc->GetFullscreenMode() == EWindowMode::Windowed)
	{
		// Vulkan on Linux names no sizes at all, and a window wants ones that leave room for the taskbar.
		Sizes.Reset();
		UKismetSystemLibrary::GetConvenientWindowedResolutions(Sizes);
	}
	TArray<FString> Offered = { PlayerSettingsParts::Native };
	for (const FIntPoint& Size : Sizes)
	{
		if (Size != Pc->GetDesktopResolution())
		{
			Offered.AddUnique(PlayerSettingsParts::Written(Size));
		}
	}
	return Offered;
}

bool UPlayerSettings::NudgeResolution(int32 Direction)
{
	static const FName Resolution(TEXT("Resolution"));
	const TArray<FString> Offered = Resolutions();
	// One the list doesn't have counts as the screen's own.
	const int32 Now = FMath::Max(0, Offered.Find(ValueOf(Resolution)));
	return Change(Resolution, Offered[(Now + (Direction > 0 ? 1 : -1) + Offered.Num()) % Offered.Num()]);
}

TArray<FString> UPlayerSettings::Describe() const
{
	TArray<FString> Lines;
	for (const SettingsSim::FSetting& Each : Setup.Settings)
	{
		if (Each.Version <= Setup.DemoVersion)
		{
			const FString Name = PlayerSettingsParts::Unreal(Each.Name);
			const FString Value = ValueOf(*Name);
			Lines.Add(FString::Printf(TEXT("%s: %s%s"), *Name, *Value, Value == PlayerSettingsParts::Unreal(Each.Default) ? TEXT("") : TEXT(" (changed)")));
		}
	}
	int32 Learned = 0;
	for (const auto& Each : HintsSeen)
	{
		Learned += Each.second >= Setup.Tuning.HintLearnedAfter ? 1 : 0;
	}
	Lines.Add(FString::Printf(TEXT("Actions learned, whose hints \"First time only\" hides: %d. Saved in %s.sav"), Learned, *Slot));
	return Lines;
}

#if FA_WITH_DEBUG_ROOM
namespace PlayerSettingsDebug
{
	// What fa.Look says: only what this player has changed, so that it stays short.
	void Look(UWorld& World, TArray<FString>& Lines)
	{
		const UPlayerSettings* Mine = UPlayerSettings::Get(&World);
		if (!Mine)
		{
			return;
		}
		TArray<FString> Changed = Mine->Describe().FilterByPredicate([](const FString& Line) { return Line.EndsWith(TEXT("(changed)")); });
		for (FString& Line : Changed)
		{
			Line.RemoveFromEnd(TEXT(" (changed)"));
		}
		Lines.Add(FString::Printf(TEXT("Settings of this PC: %s"), Changed.IsEmpty() ? TEXT("all at their normal") : *FString::Join(Changed, TEXT(", "))));
	}

	void List(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UPlayerSettings* Mine = UPlayerSettings::Get(&World);
		if (Mine && Args.Num() == 1 && Args[0].Equals(TEXT("ForgetHints"), ESearchCase::IgnoreCase))
		{
			Mine->ForgetHints();
			FeloniousDebug::Say(Out, TEXT("Every action counts as new again, so \"First time only\" shows its hint."));
			return;
		}
		if (Mine && Args.Num() == 2 && !Mine->Change(*Args[0], Args[1]))
		{
			FeloniousDebug::Say(Out, FString::Printf(TEXT("%s can't be %s. Type fa.Settings for the names and what they are at."), *Args[0], *Args[1]));
			return;
		}
		for (const FString& Line : Mine ? Mine->Describe() : TArray<FString>())
		{
			FeloniousDebug::Say(Out, Line);
		}
	}

	const FeloniousDebug::FCommand SettingsCommand(TEXT("fa.Settings"),
		TEXT("Lists every setting on this PC and what it is at. With a name and a value, changes one: fa.Settings TextSize 160. fa.Settings ForgetHints brings back the hints of \"First time only\""), &List);

	const bool bReadout = [] { FeloniousDebug::AddReadout(&Look); return true; }();
}
#endif
