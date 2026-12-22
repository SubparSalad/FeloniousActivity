// A stand-in for Unreal's Misc/Paths.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class FPaths
{
public:
	template <typename... PathTypes>
		requires (sizeof...(PathTypes) >= 2 && (std::is_convertible_v<const std::decay_t<PathTypes>&, FString> && ...))
	static FString Combine(PathTypes&&... InPaths);

	static const FString& ProjectSavedDir();
	static FString ProjectDir();
	static FString ProjectConfigDir();
	static FString ProjectContentDir();
	static FString GetBaseFilename(const FString& InPath, bool bRemovePath = true);
	static bool FileExists(const FString& InPath);
};
