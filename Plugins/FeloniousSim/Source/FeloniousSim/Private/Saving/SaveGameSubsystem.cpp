// The game's save. See SaveGameSubsystem.h.

#include "Saving/SaveGameSubsystem.h"

#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "Growing/PlantDataRows.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Saving/SaveSections.h"

namespace
{
	// The save files, through Unreal's file system. Every write is flushed all the
	// way to the disk before it counts, so a power cut can't undo it.
	class FUnrealSaveStorage final : public SaveSim::IStorage
	{
	public:
		explicit FUnrealSaveStorage(FString InFolder)
			: Folder(MoveTemp(InFolder))
		{
			Files().CreateDirectoryTree(*Folder);
		}

		virtual bool Exists(const std::string& Name) override
		{
			return Files().FileExists(*PathOf(Name));
		}

		virtual bool Read(const std::string& Name, SaveSim::FBytes& Out) override
		{
			const FString Path = PathOf(Name);
			if (!Files().FileExists(*Path))
			{
				return false;
			}
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *Path))
			{
				return false;
			}
			Out.assign(Bytes.GetData(), Bytes.GetData() + Bytes.Num());
			return true;
		}

		virtual bool Write(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			return WriteFile(Name, Bytes, false);
		}

		virtual bool Append(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			return WriteFile(Name, Bytes, true);
		}

		virtual bool Rename(const std::string& From, const std::string& To) override
		{
			const FString FromPath = PathOf(From);
			const FString ToPath = PathOf(To);
			if (Files().MoveFile(*ToPath, *FromPath))
			{
				return true;
			}
			// Unreal's page for MoveFile says it won't replace an existing file, though on Linux
			// the system's own rename does. When it refuses, delete the old file first. The save
			// store only does this when another good copy of the save exists, so it stays safe.
			if (Files().FileExists(*ToPath) && Files().DeleteFile(*ToPath))
			{
				return Files().MoveFile(*ToPath, *FromPath);
			}
			return false;
		}

		virtual bool Remove(const std::string& Name) override
		{
			const FString Path = PathOf(Name);
			return !Files().FileExists(*Path) || Files().DeleteFile(*Path);
		}

	private:
		static IPlatformFile& Files()
		{
			return FPlatformFileManager::Get().GetPlatformFile();
		}

		FString PathOf(const std::string& Name) const
		{
			return FPaths::Combine(Folder, FString(UTF8_TO_TCHAR(Name.c_str())));
		}

		bool WriteFile(const std::string& Name, const SaveSim::FBytes& Bytes, bool bAppend)
		{
			TUniquePtr<IFileHandle> File(Files().OpenWrite(*PathOf(Name), bAppend, false));
			if (!File)
			{
				return false;
			}
			const bool bWritten = Bytes.empty() || File->Write(Bytes.data(), static_cast<int64>(Bytes.size()));
			// A full flush asks the operating system to put the bytes on the disk itself.
			return bWritten && File->Flush(true);
		}

		FString Folder;
	};

	std::string ToUtf8(const FString& Text)
	{
		return std::string(TCHAR_TO_UTF8(*Text));
	}

	// The game's version, from Project Settings > Project > Description. FApp::GetBuildVersion
	// describes the engine's build instead, so it only fills in when the project has no version.
	FString GameVersion()
	{
		FString Version;
		if (GConfig && GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni) && !Version.IsEmpty())
		{
			return Version;
		}
		return FApp::GetBuildVersion();
	}
}

USaveGameSubsystem* USaveGameSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<USaveGameSubsystem>() : nullptr;
}

FString USaveGameSubsystem::GetSaveFolder()
{
	// Unreal should set this for as long as it runs an automated test.
	const FString Name = GIsAutomationTesting ? TEXT("FeloniousTests") : TEXT("Felonious");
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), Name);
}

void USaveGameSubsystem::Deinitialize()
{
	// Everything is already on disk; a last tidy-up makes the next start quicker. Only a copy
	// that opened the save tidies it (a client never does), and not once another copy of the
	// game has opened it since (the store then refuses).
	if (Store && Store->CanWrite())
	{
		Store->Compact();
	}
	Store.Reset();
	Storage.Reset();
	Super::Deinitialize();
}

bool USaveGameSubsystem::MayUseSave() const
{
	// Asked on every call, not only when the save opens: in co-op a guest's game can load its
	// own solo run and later join someone else's game as a client.
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (World == nullptr || World->GetNetMode() == NM_Client)
	{
		return false;
	}
#if WITH_EDITOR
	// A level made for a test starts fresh every time. Pressing Play in one by hand isn't an
	// automated test to Unreal, so without this it would write into the run being played.
	if (World->GetMapName().Contains(TEXT("L_Test_")))
	{
		return false;
	}
#endif
	return true;
}

void USaveGameSubsystem::EnsureLoaded()
{
	// A client or a test level never opens the save, so it can never add to it, tidy it or delete it.
	if (bLoadAttempted || !MayUseSave())
	{
		return;
	}
	bLoadAttempted = true;

	OpenFolder = GetSaveFolder();
	Storage = MakeUnique<FUnrealSaveStorage>(OpenFolder);
	Store = MakeUnique<SaveSim::FSaveStore>(*Storage, "Run");
	LoadReport = Store->Load(&SaveSim::CheckVersions);

	for (const std::string& Note : LoadReport.Notes)
	{
		UE_LOG(LogFeloniousSim, Warning, TEXT("Save: %s"), UTF8_TO_TCHAR(Note.c_str()));
	}
	if (!LoadReport.Problem.empty())
	{
		ShowProblem(UTF8_TO_TCHAR(LoadReport.Problem.c_str()));
		return;
	}
	UE_LOG(LogFeloniousSim, Log, TEXT("Save: %s from %s, %d changes from the journal."),
		LoadReport.bFoundSave ? TEXT("loaded") : TEXT("started a new save"), *OpenFolder, LoadReport.JournalRecordsApplied);

	// Note which build saved last, for bug reports. The run's rules stay as they were.
	SaveSim::FRunInfoSave Info;
	std::string Problem;
	if (const SaveSim::FSection* Saved = Store->Find(SaveSim::Section::RunInfo, ""))
	{
		SaveSim::ReadRunInfo(*Saved, Info, Problem);
	}
	Info.SavedByBuild = ToUtf8(GameVersion());
	Store->Put(SaveSim::Section::RunInfo, "", SaveSim::WriteRunInfo(Info));
}

void USaveGameSubsystem::ReportIfOpenedElsewhere()
{
	if (!Store || !Store->OpenedElsewhere() || bReportedOpenedElsewhere)
	{
		return;
	}
	bReportedOpenedElsewhere = true;
	ShowProblem(TEXT("Another copy of the game opened this save, so this copy stopped saving to keep from writing over it. Keep playing in the other copy."));
}

void USaveGameSubsystem::ShowProblem(const FString& Message) const
{
	UE_LOG(LogFeloniousSim, Error, TEXT("Save: %s"), *Message);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 15.f, FColor::Red, FString::Printf(TEXT("Save: %s"), *Message));
	}
}

bool USaveGameSubsystem::SaveNow()
{
	EnsureLoaded();
	if (!MayUseSave() || !Store || !Store->CanWrite())
	{
		return false;
	}
	if (!Store->Compact())
	{
		if (Store->OpenedElsewhere())
		{
			ReportIfOpenedElsewhere();
		}
		else
		{
			ShowProblem(TEXT("The game couldn't write its save. Check that the disk isn't full."));
		}
		return false;
	}
	return true;
}

bool USaveGameSubsystem::RunHasEnded() const
{
	// A level opened since then is another UWorld, and so is a new run that saves as usual.
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	return World != nullptr && EndedInWorld.Get() == World;
}

bool USaveGameSubsystem::DeleteSave()
{
	if (!ClearSave())
	{
		return false;
	}
	// The level plays on until the next one opens: the till counts its minute, the pot its hour.
	// Saved now, that would put the deleted run's money and plant back into the new run.
	const UGameInstance* GameInstance = GetGameInstance();
	EndedInWorld = GameInstance ? GameInstance->GetWorld() : nullptr;
	bSaidRunEnded = false;
	return true;
}

bool USaveGameSubsystem::ClearSave()
{
	EnsureLoaded();
	if (!MayUseSave() || !Store)
	{
		return false;
	}
	// Changes waiting in an open save action belong to the old run, not to the new one.
	PendingChanges.clear();
	const bool bDeleted = Store->DeleteSave();
	if (!bDeleted && Store->OpenedElsewhere())
	{
		ReportIfOpenedElsewhere();
		return false;
	}
	LoadReport = SaveSim::FLoadReport();
	if (bDeleted)
	{
		LoadReport.bLoaded = true;
		LoadReport.bCanWrite = true;
	}
	return bDeleted;
}

bool USaveGameSubsystem::HasLoadedSave()
{
	EnsureLoaded();
	return MayUseSave() && LoadReport.bLoaded && LoadReport.bFoundSave;
}

bool USaveGameSubsystem::CanSave()
{
	EnsureLoaded();
	return MayUseSave() && !RunHasEnded() && Store && Store->CanWrite();
}

FName USaveGameSubsystem::GetProblemRow()
{
	EnsureLoaded();
	return MayUseSave() && Store ? FName(UTF8_TO_TCHAR(SaveSim::ProblemRow(Store->Problem()))) : NAME_None;
}

const SaveSim::FSection* USaveGameSubsystem::FindSection(uint16 Type, const FString& Key)
{
	EnsureLoaded();
	if (!MayUseSave() || !Store || !LoadReport.bLoaded)
	{
		return nullptr;
	}
	return Store->Find(Type, ToUtf8(Key));
}

bool USaveGameSubsystem::WriteSection(uint16 Type, const FString& Key, SaveSim::FSection Section)
{
	std::vector<SaveSim::FChange> Changes(1);
	Changes[0].Id = SaveSim::FSectionId{ Type, ToUtf8(Key) };
	Changes[0].Section = MoveTemp(Section);
	return Commit(MoveTemp(Changes));
}

bool USaveGameSubsystem::RemoveSection(uint16 Type, const FString& Key)
{
	std::vector<SaveSim::FChange> Changes(1);
	Changes[0].Id = SaveSim::FSectionId{ Type, ToUtf8(Key) };
	Changes[0].bRemove = true;
	return Commit(MoveTemp(Changes));
}

bool USaveGameSubsystem::Commit(std::vector<SaveSim::FChange> Changes)
{
	EnsureLoaded();
	if (!MayUseSave() || !Store || !Store->CanWrite())
	{
		return false;
	}
	if (RunHasEnded())
	{
		if (!bSaidRunEnded)
		{
			bSaidRunEnded = true;
			UE_LOG(LogFeloniousSim, Log, TEXT("Save: the save was deleted, so this level saves nothing more. Saving starts again when a level opens."));
		}
		return false;
	}
	if (ActionDepth > 0)
	{
		for (SaveSim::FChange& Change : Changes)
		{
			PendingChanges.push_back(MoveTemp(Change));
		}
		return true;
	}
	WatchForManyWrites();
	if (!Store->Apply(MoveTemp(Changes)))
	{
		if (Store->OpenedElsewhere())
		{
			ReportIfOpenedElsewhere();
		}
		else
		{
			UE_LOG(LogFeloniousSim, Warning, TEXT("Save: a change couldn't be written; the next change will try again with a full save."));
		}
		return false;
	}
	return true;
}

void USaveGameSubsystem::WatchForManyWrites()
{
	// Each write here waits for the disk. One or a few are nothing, but 200 pots saving one by
	// one is a hitch, so the log says once that they should share a save action.
	constexpr int32 TooMany = 20;
	if (WriteFrame != GFrameCounter)
	{
		WriteFrame = GFrameCounter;
		WritesThisFrame = 0;
	}
	if (++WritesThisFrame > TooMany && !bSaidManyWrites)
	{
		bSaidManyWrites = true;
		UE_LOG(LogFeloniousSim, Warning, TEXT("Save: more than %d separate saves in one frame, and each waits for the disk. Put an FSaveActionScope around whatever does them (see SaveGameSubsystem.h)."), TooMany);
	}
}

FSaveActionScope::FSaveActionScope(USaveGameSubsystem* InSave)
	: Save(InSave)
{
	if (InSave)
	{
		++InSave->ActionDepth;
	}
}

FSaveActionScope::~FSaveActionScope()
{
	USaveGameSubsystem* Subsystem = Save.Get();
	if (Subsystem == nullptr)
	{
		return;
	}
	if (--Subsystem->ActionDepth == 0 && !Subsystem->PendingChanges.empty())
	{
		std::vector<SaveSim::FChange> Changes = MoveTemp(Subsystem->PendingChanges);
		Subsystem->PendingChanges.clear();
		Subsystem->Commit(MoveTemp(Changes));
	}
}
