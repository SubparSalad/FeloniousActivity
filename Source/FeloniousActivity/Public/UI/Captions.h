// The words of what is said out loud, at the bottom of the screen: who speaks, then what they say. With "Sound
// captions" on, the sounds that matter too, as words. Each player's own game keeps its own. The rules are in docs/demo/settings-and-accessibility.md, "Captions".

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Captions.generated.h"

class AHUD;
class UCanvas;
class UDataTable;

struct FCaption
{
	FText Speaker;
	FText Words;
	bool bSound = false; // not said by anybody
	double Until = 0.0; // in the world's seconds
};

UCLASS()
class FELONIOUSACTIVITY_API UCaptionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Shows a line for as long as it takes to read. Leave the speaker empty for a line nobody says. */
	void Show(const FText& Speaker, const FText& Words);

	/** Shows the words of a sound, a row of DT_SoundCaptions, if this player wants them. Quiet about a sound without a row. */
	void ShowSound(FName Row);

	/** The lines on screen now, oldest first. Never more than two. */
	const TArray<FCaption>& GetShown();

	/** How long a line stays: a second, and one more for every 15 characters, times this PC's "Caption time". */
	static float SecondsFor(const FText& Words);

	/** The line in pieces of at most this many characters, broken between words. */
	static TArray<FString> Wrap(const FString& Words, int32 Widest);

	/** Draws them over whatever the screen shows. */
	static void Draw(AHUD& Screen, UCanvas& Canvas, bool bNewestOnly = false);

private:
	double Now() const;
	void Add(FCaption&& Caption, float Seconds);

	TArray<FCaption> Shown;

	UPROPERTY(Transient)
	TObjectPtr<const UDataTable> Sounds;
};
