// A stand-in for Unreal's Modules/ModuleManager.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class IModuleInterface
{
public:
	virtual ~IModuleInterface();
	virtual void StartupModule();
	virtual void ShutdownModule();
};

class FDefaultModuleImpl : public IModuleInterface
{
};

class FDefaultGameModuleImpl : public FDefaultModuleImpl
{
};

// The name must match the module's folder and Build.cs exactly.
#define IMPLEMENT_MODULE(ModuleImplClass, ModuleName) \
	static_assert(std::is_base_of_v<IModuleInterface, ModuleImplClass>, "IMPLEMENT_MODULE needs a module class"); \
	extern "C" IModuleInterface* InitializeModuleStandIn_##ModuleName(); \
	extern "C" IModuleInterface* InitializeModuleStandIn_##ModuleName() { return new ModuleImplClass(); }

#define IMPLEMENT_GAME_MODULE(ModuleImplClass, ModuleName) IMPLEMENT_MODULE(ModuleImplClass, ModuleName)
#define IMPLEMENT_PRIMARY_GAME_MODULE(ModuleImplClass, ModuleName, GameName) IMPLEMENT_MODULE(ModuleImplClass, ModuleName)
