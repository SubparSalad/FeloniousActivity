// The row type of DT_ScreenText: the small words on the screens that nobody says out loud.
// Where each one shows and how long it may be is in docs/ui/screen-text.md.
//
// The CSV source is Data/UI/DT_ScreenText.csv at the top of the repository. Import it in
// the Content Browser (Import, pick the CSV, choose Screen Text Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Version one
// needs it in build week 11.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ScreenTextRow.generated.h"

/** Where a piece of screen text shows. */
UENUM(BlueprintType)
enum class EScreenTextKind : uint8
{
	/** The look-at prompt: what the key does. */
	Verb,
	/** Greyed, beside or in place of the verb: why the key does nothing right now. */
	Reason,
	/** The prompt's second line, until that player has done it once. A row ending in _Pad is for a gamepad, one ending in _Press for Hold to use: Press on and off. */
	Hint,
	/** A word or line one screen shows and code picks or fills in. */
	Screen,
	/** One of these, picked at random, while the studio loads. */
	Tip
};

/** One row of DT_ScreenText: a word or a short line on a screen that nobody says out loud. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FScreenTextRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Where it shows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	EScreenTextKind Kind = EScreenTextKind::Screen;

	/** What the player reads. Words in {braces} are filled in with Format Text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	FText Text;

	/** Where it comes up, for whoever builds or translates it. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
