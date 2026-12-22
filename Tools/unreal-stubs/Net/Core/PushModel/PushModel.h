// A stand-in for Unreal's Net/Core/PushModel/PushModel.h. See CoreMinimal.h in this folder.
// Module: NetCore

#pragma once

#include "CoreMinimal.h"

namespace UnrealStandIn
{
	void MarkDirty(const UObject* Object, int32 RepIndex);
}

#define MARK_PROPERTY_DIRTY_FROM_NAME(ClassName, PropertyName, Object) \
	::UnrealStandIn::MarkDirty(Object, static_cast<int32>(ClassName::ENetFields_Private::PropertyName))
