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
	 * Deletes the save, for a new run, and ends the run being played: whatever was already
	 * playing saves nothing more (see Get Run Number), so what the open level still does (a
	 * fade, the rest of the frame, a customer walking off) can't bring the deleted run back.
	 * Open the level again afterwards: what begins play there is the new run, and saves.
	 * False, and nothing deleted, on a client.
	 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DeleteSave();

	/**
	 * Whether the save holds a run right now: what the title screen's Continue goes by. A save
	 * that was only ever opened, or was deleted for a new run that hasn't saved anything yet,
	 * holds none. One begun in this session counts as soon as its first part is saved, so a
	 * trip back to the title offers it: ask each time the title opens. False too for a save the
	 * game couldn't open (Get Problem Row says why), and always on a client.
	 */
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

	/**
	 * Which run the save holds now: a number that goes up every time Delete Save is called.
	 * Whatever saves takes it once, at Begin Play, just before it reads the save, and hands it
	 * to Write Section and Remove Section. A write that carries an older number is refused,
	 * because its writer belongs to a run that was deleted. That is what keeps a level that
	 * plays on after Delete Save (a fade, the rest of the frame, a game state carried through
	 * seamless travel) from putting the old run back into the new run's save. Something that
	 * lives on into the next level takes the number again when it reads the save there.
	 */
	int32 GetRunNumber() const { return RunNumber; }

	/** How many writes from before the last Delete Save were refused since. For "fa.Look" and tests. */
	int32 GetOldRunWritesRefused() const { return OldRunWritesRefused; }

	/**
	 * The kind of each section in the save that this version of the game doesn't know, one entry per
	 * section. They came from a newer version: the game keeps them as they are and writes them back.
	 * Empty before the save is loaded. For "fa.Look".
	 */
	TArray<int32> GetUnknownSectionKinds() const;

	/** Saves a section, for whoever read the save in run FromRun (see Get Run Number). Cheap when nothing changed. */
	bool WriteSection(uint16 Type, const FString& Key, SaveSim::FSection Section, int32 FromRun);

	/** Deletes a section, such as a bag that was sold. FromRun as for Write Section. */
	bool RemoveSection(uint16 Type, const FString& Key, int32 FromRun);

private:
	friend class FSaveActionScope;

	/** Whether this copy of the game has the save: the server's, and not in a level made for a test. */
	bool MayUseSave() const;
	/** Whether a write may go into the save: its writer read the run the save holds now. */
	bool IsThisRun(int32 FromRun);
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

	// Goes up with every Delete Save (see Get Run Number), and how many writes from runs before
	// it were refused since the last one.
	int32 RunNumber = 0;
	int32 OldRunWritesRefused = 0;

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
