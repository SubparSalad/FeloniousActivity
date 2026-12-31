// Plays the room: the building, the street and the neighbor's record behind everything, and the sounds of your own hands.
// What to play comes from the plugin's Audio/RoomSoundBook.h, and the design is docs/audio/README.md.
//
// It sits on the game state, so every PC has one, and each PC plays its own: sound is only a look, and nothing here is sent.
// A thing asks for its sound where the change shows on every PC, such as in an OnRep function: RoomSounds::Play(this, "Snip", ...).

#pragma once

#include "CoreMinimal.h"
#include "Audio/RoomSoundBook.h"
#include "Components/ActorComponent.h"
#include "RoomSoundsComponent.generated.h"

class AStudioDoor;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class FELONIOUSACTIVITY_API URoomSoundsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URoomSoundsComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** The one in this world, or null before the game state is here. */
	static URoomSoundsComponent* Find(const UObject* WorldContext);

	/** A row of DT_HandSounds. False when this version has no such row. */
	bool PlayHand(FName Row, const FVector& Where);
	/** A sound a thing carries itself. */
	void PlayWave(USoundBase* Wave, const FVector& Where);
	/** True from two seconds after the player on this PC is in the room. Before that no hand is heard. */
	bool IsSettled() const;
	/** How many sounds weren't heard because of that. */
	int32 GetHeldBack() const { return HeldBack; }
	/** Looks at the hour and the doors now, instead of within a second. */
	void Step();

	/** Something that played, for tests and fa.Sounds, which can't listen. */
	struct FHeard
	{
		FName Row;
		FString File;
		float Volume = 0.f;
		bool bRecording = false;
	};
	/** The last ones, newest last. */
	const TArray<FHeard>& GetHeard() const { return Heard; }
	int32 TimesHeard(FName Row) const { return Counts.FindRef(Row); }
	/** The loops that run now, and how loud each is before any ducking. */
	const TMap<FName, float>& GetRunning() const { return Asked; }
	/** What wanted to play and couldn't, and why. */
	const TMap<FName, FString>& GetProblems() const { return Problems; }
	bool IsDucked() const { return bDucked; }
	const URoomSoundBook* GetBook() const { return Book; }
	/** The loops that really have a voice, by their row. Empty without a sound card. */
	const TMap<FName, TObjectPtr<UAudioComponent>>& GetLoops() const { return Running; }

private:
	FSoundRoom Room() const;
	void SetLoop(const FRoomSound& Loop);
	void PlaySpot(const FRoomSound& Spot);
	/** A sound of somebody's hands, once the room has settled. */
	void PlayAt(const FRoomSound& Sound, USoundBase* Made, const FVector& Where);
	void Duck(float Seconds);
	void EndDuck();
	/** Where a sound comes from. Null for both ears, and false while its place isn't in the world. */
	bool FindPlace(const FRoomSound& Sound, AActor*& OutPlace);
	void Note(const FRoomSound& Sound, const FFoundSound& Found);
	void StopLater(UAudioComponent* Playing, const FFoundSound& Found);

	UPROPERTY(Transient)
	TObjectPtr<URoomSoundBook> Book;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> BackgroundReach;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> HandReach;

	/** The loops that run, by their row. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UAudioComponent>> Running;

	TMap<FName, float> Asked; // the volume each loop was last told
	TSet<FName> Ducking;      // the loops that drop under a cue
	TArray<FHeard> Heard;
	TMap<FName, int32> Counts;
	TMap<FName, FString> Problems;
	mutable TWeakObjectPtr<const AStudioDoor> Closet;
	mutable TWeakObjectPtr<const AStudioDoor> FrontDoor;
	FTimerHandle StepTimer;
	FTimerHandle DuckTimer;
	bool bDucked = false;
	int32 HeldBack = 0;
	double QuietUntil = -1.0; // in this PC's seconds; below 0 until the player is in the room
};

/** What the room's things call. Each does nothing on a dedicated server, or before the game state is here. */
namespace RoomSounds
{
	/** A row of DT_HandSounds, from Where. */
	FELONIOUSACTIVITY_API void Play(const UObject* WorldContext, FName Row, const FVector& Where);

	/** PickUp or PutDown for this thing: its own row, PickUp_WateringCan, or the plain one when it has none. */
	FELONIOUSACTIVITY_API void PlayFor(const AActor& Thing, const TCHAR* Row);

	/** In place of UGameplayStatics::PlaySoundAtLocation, so recordings and the table's volume reach it. */
	FELONIOUSACTIVITY_API void PlayWave(const UObject* WorldContext, USoundBase* Wave, const FVector& Where);
}
