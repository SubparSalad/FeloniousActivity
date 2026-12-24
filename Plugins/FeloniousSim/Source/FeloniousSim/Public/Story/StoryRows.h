// The row types of the story tables: DT_Characters (everyone who speaks), DT_Barks (the
// lines they say, picked at random by speaker and situation) and DT_StoryScenes (scripted
// conversations that play once). How the tables are written and what the columns mean is
// in Data/Story/README.md.
//
// The CSV sources are in Data/Story at the top of the repository, and Tools/story.py
// builds and checks them. Import them in the Content Browser (Import, pick the CSV,
// choose the row type below) into Content/FeloniousActivity/Data/Story, and use Reimport
// after editing a CSV. Version one needs DT_Characters and DT_Barks in build week 13,
// for the name screen's lines, and DT_StoryScenes in build week 18.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.
//
// A cell that may be empty is an FString here, even when it holds a row's name or a
// number: the story tables leave such cells blank instead of writing None or 0, and a
// blank cell only imports cleanly into text. StoryRowName turns one into a name.
//
// Every line a player reads is FText, so it can be translated (docs/translation/README.md).
// The {Tokens} in a line are filled with Format Text, never by replacing letters.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "StoryRows.generated.h"

/** Where a line shows or sounds. */
UENUM(BlueprintType)
enum class EStoryChannel : uint8
{
	/** A text message on the phone. */
	Text,
	Call,
	Voicemail,
	Radio,
	/** Said at the front door, with a caption. */
	Door,
	/** Something written that the player picks up and reads. */
	Note,
	/** What Ash notices when looking at something. */
	Inspect,
	Thought,
	Goal,
	/** A question a screen asks, such as the name screen's. */
	Prompt,
	/** A line of the end-of-day summary. */
	Summary,
	Ending
};

/** One row of DT_Characters: somebody who speaks. The row name is what Speaker columns hold. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FStoryCharacterRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The name on screen. Empty for the narrator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FText DisplayName;

	/** How the phone shows them, before and after the player knows who they are. Empty if they never text or call. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FText ContactName;

	/** Who they are in the story. For writers, never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Role;

	/** Age in years as a whole number, 18 or more: everyone in the game is an adult. Empty for the narrator, who has none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FString Age;

	/** Demo version that adds them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Version = 1;

	/** How they talk. For writers, never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Voice;
};

/** One row of DT_Barks: one line somebody can say in a situation. The game picks at random among the rows with the same Speaker, Situation and Channel, except Personal and PersonalRare_ ones, which are said once each. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FBarkRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Row in DT_Characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName Speaker;

	/** What is going on when it's said, such as Order or NamePrompt. The code asks for a line by this word. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName Situation;

	/** Where it shows or sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	EStoryChannel Channel = EStoryChannel::Text;

	/** The words, with {Tokens} from Data/Story/Tokens.csv for the game to fill in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line", meta = (MultiLine = "true"))
	FText Line;

	/** Demo version that adds the line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice plays the row whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** For writers, never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Note;
};

/** One row of DT_StoryScenes: one line of a scripted conversation that plays once, and where it goes next. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FStorySceneRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The scene this line belongs to. Every row of a scene has the same word here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FName Scene;

	/** Where it shows or sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	EStoryChannel Channel = EStoryChannel::Text;

	/** Row in DT_Characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName Speaker;

	/** The words, with {Tokens} from Data/Story/Tokens.csv for the game to fill in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line", meta = (MultiLine = "true"))
	FText Line;

	/** The row that follows when there are no choices. Empty ends the scene, or the line has choices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Next")
	FString Next;

	/** What the player can answer first. Empty when the line has no choices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FText Choice1;

	/** The row that follows the first answer, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FString Choice1Next;

	/** The second answer, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FText Choice2;

	/** The row that follows the second answer, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FString Choice2Next;

	/** The third answer, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FText Choice3;

	/** The row that follows the third answer, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choices")
	FString Choice3Next;

	/** The game event this line sends when it's shown: a Gameplay Tag's name, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Events")
	FString Event;

	/** On a scene's first row: the day of the run it starts on, as a whole number. Empty for any day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FString Day;

	/** On a scene's first row: the game event that starts it, a Gameplay Tag's name, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FString StartsOn;

	/** On a scene's first row: an event that must have happened first, a Gameplay Tag's name, or empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FString OnlyIf;

	/** Demo version that adds the line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Version = 1;

	/** For writers, never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Note;
};

/** The row or event a story cell names, or None when the cell is empty. For Next, Choice1Next to Choice3Next, Event, StartsOn and OnlyIf. */
inline FName StoryRowName(const FString& Cell)
{
	return Cell.IsEmpty() ? FName() : FName(*Cell);
}
