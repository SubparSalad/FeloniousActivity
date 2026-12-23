// The game's save, kept for as long as the game runs.
//
// There is one save in version one, stored in Saved/SaveGames/Felonious/ as Run.fasave
// (with its journal and backup beside it). The first thing that asks for the save
// loads it. After that, each part of the game writes its own section whenever it
// changes (the pot every in-game hour, the jar on every sale), so a crash loses
// seconds, not a day. Sleeping calls Save Now, which tidies everything into one file.
//
// Only the server saves. This subsystem exists on every player's machine, so on a
// client (a guest in co-op, or the second window of the editor's two-player test)
// it never opens the save: every function returns false or nothing there. A screen
// on a guest's machine can't open the host's save, write over it or delete it, and
// in co-op a guest's own solo run is safe. The save store also stops writing if
// another copy of the game opens the same save (see SaveStore.h).
//
// While Unreal runs an automated test, the save is in a folder of its own,
// Saved/SaveGames/FeloniousTests/, so a test can start a run, break it and delete it
// without touching the one you're playing. In the editor, a level whose name starts with
// L_Test_ has no save at all: it starts fresh every time, however it's started.
//
// The file format and its safety rules live in plain C++ (SaveStore.h and
// SaveSections.h), where the automated tests check them without the engine.

#pragma once

#include "CoreMinimal.h"
#include "Saving/SaveStore.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include <vector>
#include "SaveGameSubsystem.generated.h"

class UWorld;

UCLASS()
class FELONIOUSSIM_API USaveGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The save subsystem for whatever world the object is in, or null. */
	static USaveGameSubsystem* Get(const UObject* WorldContextObject);

	virtual void Deinitialize() override;

	/** The folder a save opened now would use: the player's own, or the tests' own while Unreal runs an automated test. */
	static FString GetSaveFolder();

	/** The folder of the save that is open, which stays the same until the game closes. Empty before the first use. */
	const FString& GetOpenFolder() const { return OpenFolder; }

	/**
	 * Tidies the save into one fresh file and empties the journal. Call when the player
	 * sleeps. Everything is already saved as it changes, so this is housekeeping, not a
	 * requirement. Returns false if the save couldn't be written, and on a client.
	 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveNow();

	/**
	 * Deletes the save, for a new run, and ends the run being played: the level that is open
	 * saves nothing more, so what it still does (a fade, the rest of the frame, a customer
	 * walking off) can't bring the deleted run back. Open the level again afterwards; saving
	 * starts again with it. False, and nothing deleted, on a client.
	 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DeleteSave();

	/** Whether a save from an earlier session was found when the game started. Always false on a client. */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool HasLoadedSave();

	/** Whether changes are being saved. False when the save couldn't be read, so it is never overwritten, and on a client. */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool CanSave();

	/**
	 * What to tell the player when the save is in trouble: the name of a row of DT_ScreenText,
	 * such as Save_Damaged. None when all is well, and on a client. It clears once saving works
	 * again, so ask each time a menu opens.
	 */
	UFUNCTION(BlueprintPure, Category = "Save")
	FName GetProblemRow();

	// For C++ parts of the game (see SaveSections.h for the section types).

	/** A saved section, or null if the save has none (a fresh run, or a new object). */
	const SaveSim::FSection* FindSection(uint16 Type, const FString& Key);

	/** Saves a section. Cheap when nothing changed. */
	bool WriteSection(uint16 Type, const FString& Key, SaveSim::FSection Section);

	/** Deletes a section, such as a bag that was sold. */
	bool RemoveSection(uint16 Type, const FString& Key);

	/**
	 * Empties the save and goes on saving in the level that is open. For automated tests, which
	 * clear what the test before left behind. The game calls Delete Save, never this: a level
	 * that plays on after it writes the old run straight back.
	 */
	bool ClearSave();

private:
	friend class FSaveActionScope;

	/** Whether this copy of the game has the save: the server's, and not in a level made for a test. */
	bool MayUseSave() const;
	/** Whether Delete Save ended the run of the level that is still open. */
	bool RunHasEnded() const;
	void EnsureLoaded();
	void ShowProblem(const FString& Message) const;
	void ReportIfOpenedElsewhere();
	bool Commit(std::vector<SaveSim::FChange> Changes);
	void WatchForManyWrites();

	TUniquePtr<SaveSim::IStorage> Storage;
	TUniquePtr<SaveSim::FSaveStore> Store;
	SaveSim::FLoadReport LoadReport;
	FString OpenFolder;
	bool bLoadAttempted = false;
	bool bReportedOpenedElsewhere = false;

	// The level Delete Save was called in. Nothing is saved while it is still the one open.
	TWeakObjectPtr<UWorld> EndedInWorld;
	bool bSaidRunEnded = false;

	// Changes held back while a save action is open (see FSaveActionScope).
	int32 ActionDepth = 0;
	std::vector<SaveSim::FChange> PendingChanges;

	// Counts the writes of one frame, to say when they should be one save action.
	uint64 WriteFrame = 0;
	int32 WritesThisFrame = 0;
	bool bSaidManyWrites = false;
};

/**
 * Saves every change made while it exists as one action: after a crash, either all
 * of them are in the save or none are. Put one at the top of anything that changes
 * two things at once, such as a harvest (the pot empties, the tray fills) or a sale
 * (cash in, bag out), so a crash at the wrong moment can never keep both:
 *
 *     FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
 *
 * It also saves time: every write to the disk is waited for, so the game clock puts one
 * around each in-game hour, and 200 pots cost one write instead of 200.
 *
 * While it is open, Find Section still returns what was saved before it.
 */
class FELONIOUSSIM_API FSaveActionScope
{
public:
	explicit FSaveActionScope(USaveGameSubsystem* InSave);
	~FSaveActionScope();

	FSaveActionScope(const FSaveActionScope&) = delete;
	FSaveActionScope& operator=(const FSaveActionScope&) = delete;

private:
	TWeakObjectPtr<USaveGameSubsystem> Save;
};
