// Fills the line picker (Story/LinePicker.h) from the DT_Barks table, for whoever speaks its lines:
// the phone, and the people at the door.

#pragma once

#include "CoreMinimal.h"
#include "Story/LinePicker.h"

class UDataTable;
struct FGameRulesRow;

/** The rows of DT_Barks that this Game Rules row plays. */
FELONIOUSSIM_API StorySim::FLineBook MakeBarkBook(const UDataTable& Barks, const FGameRulesRow& Rules);
