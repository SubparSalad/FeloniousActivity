// A stand-in for Unreal's Sound/SoundGroups.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

// Only the group our code names, and the ones before it.
enum ESoundGroup
{
	SOUNDGROUP_Default,
	SOUNDGROUP_Effects,
	SOUNDGROUP_UI,
	SOUNDGROUP_Music,
	SOUNDGROUP_Voice,
};
