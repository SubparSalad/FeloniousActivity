// The Unreal side of naming a product: the row type of DT_RefusedNames, and the step
// that copies the table into the plain C++ name check (ProductName.h).
//
// The CSV source is Data/Core/DT_RefusedNames.csv at the top of the repository. Import
// it in the Content Browser (Import, pick the CSV, choose Refused Name Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Version one
// needs it in build week 13.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. Only the server reads this table: a client never checks a name itself.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Naming/ProductName.h"
#include "NamingRows.generated.h"

/** How a refused name is compared with what the player typed. The same as NameSim::EMatch. */
UENUM(BlueprintType)
enum class ERefusedNameMatch : uint8
{
	/** Only the whole name, for a brand that is also an everyday word. */
	Whole,
	/** As whole words anywhere in the name, for a made-up word nobody types by accident. */
	Contains
};

/** Why a name is refused. */
UENUM(BlueprintType)
enum class ERefusedNameKind : uint8
{
	/** A real brand. The game's world is invented, and its labels stay that way. */
	Brand,
	/** A name the game uses itself, such as the stash jar's. */
	Own
};

/** One row of DT_RefusedNames: a name no player may give their product. The row name starts with its Kind, such as Own_PlumbersChoice. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FRefusedNameRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The name. Capitals, accents, spaces, hyphens and apostrophes don't count when it is compared. Never shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	FString Refused;

	/** Whole refuses only this name by itself. Contains refuses any name with these words in it, and needs at least 6 letters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	ERefusedNameMatch Match = ERefusedNameMatch::Whole;

	/** Brand or Own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	ERefusedNameKind Kind = ERefusedNameKind::Brand;

	/** Demo version that adds the row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Version = 1;

	/** Why it's on the list. Never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Notes;
};

/**
 * Copies DT_RefusedNames into the name check's list, leaving out rows from a demo version
 * later than DemoVersion (the game rules row's DemoVersion). Returns false, with a line per
 * problem in OutProblems, if the table is missing, has the wrong row type, or holds a row
 * NameSim::ValidateList turns down. The list is still filled with the rows that are sound.
 */
FELONIOUSSIM_API bool BuildRefusedNames(const UDataTable* RefusedNamesTable, int32 DemoVersion, NameSim::FRefusedList& OutList,
	TArray<FString>& OutProblems);

/**
 * The server's check of a name a player typed, for the component that owns the product's
 * name. MaxCharacters is the length limit, which the caller reads from the game rules. OutName is the name to keep, and is
 * only filled when the answer is Accepted.
 */
FELONIOUSSIM_API NameSim::EVerdict CheckProductName(const FString& Typed, const NameSim::FRefusedList& List, int32 MaxCharacters, FString& OutName);
