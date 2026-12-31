// A stand-in for Unreal's GenericPlatform/GenericWindow.h. See CoreMinimal.h in this folder.
// Module: ApplicationCore

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

namespace EWindowMode
{
	enum Type : int
	{
		Fullscreen,
		WindowedFullscreen,
		Windowed,
		NumWindowModes
	};
}
