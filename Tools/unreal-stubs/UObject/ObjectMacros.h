// A stand-in for the reflection side of Unreal: the UCLASS family of macros and the
// few classes behind them. See CoreMinimal.h in this folder.
//
// In a real build the Unreal Header Tool reads every UCLASS, USTRUCT and UENUM and
// writes a file called Something.generated.h. Here Tools/check-unreal.py plays that
// part: it reads the same headers, checks the header tool's rules, and writes a small
// generated.h of its own.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"

// ---- The macros ----

// The header tool reads what is inside the brackets. The compiler never sees it.
#define UCLASS(...)
#define USTRUCT(...)
#define UENUM(...)
#define UINTERFACE(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define UMETA(...)
#define UPARAM(...)

// GENERATED_BODY() turns into a macro named after the file and the line it is on, and
// the generated.h defines that macro. Without the right generated.h, this line fails.
#define BODY_MACRO_COMBINE_INNER(A, B, C, D) A##B##C##D
#define BODY_MACRO_COMBINE(A, B, C, D) BODY_MACRO_COMBINE_INNER(A, B, C, D)
#define GENERATED_BODY(...) BODY_MACRO_COMBINE(CURRENT_FILE_ID, _, __LINE__, _GENERATED_BODY)

// ---- The classes behind them ----

class UClass;
class UWorld;

class UObjectBase
{
public:
	virtual ~UObjectBase();
	FName GetFName() const;
	UClass* GetClass() const;

private:
	UClass* ClassPrivate;
	FName NamePrivate;
	UObject* OuterPrivate;
};

class UObject : public UObjectBase
{
public:
	enum class ENetFields_Private : uint16 { NETFIELD_REP_START = 0, NETFIELD_REP_END = 0 };

	UObject();
	virtual ~UObject() override;
	static UClass* StaticClass();

	FString GetName() const;
	FString GetPathName(const UObject* StopOuter = nullptr) const;
	UObject* GetOuter() const;
	virtual UWorld* GetWorld() const;
	virtual void PostInitProperties();
	virtual void PostLoad();
	virtual void BeginDestroy();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const;
	bool IsA(const UClass* SomeBase) const;
	void MarkAsGarbage();
};

class UField : public UObject
{
};

class UStruct : public UField
{
public:
	bool IsChildOf(const UStruct* SomeBase) const;
	template <class T>
	bool IsChildOf() const;
};

class UScriptStruct : public UStruct
{
};

class UClass : public UStruct
{
};

class UEnum : public UField
{
public:
	FString GetNameStringByValue(int64 InValue) const;
	FName GetNameByValue(int64 InValue) const;
	int64 GetValueByName(FName InName) const;
	int64 GetValueByNameString(const FString& SearchString) const;
	int32 GetIndexByName(const FName InName) const;
	int32 NumEnums() const;
};

// Each UENUM's generated.h adds its own version of this one, so using it on a plain enum is a mistake.
template <typename EnumType>
UEnum* StaticEnum() = delete;

bool IsValid(const UObject* Test);

FString GetNameSafe(const UObject* Object);
FString GetPathNameSafe(const UObject* Object);

template <typename To, typename From>
To* Cast(From* Src);

template <class T>
T* NewObject(UObject* Outer = nullptr);

// The class's own first object, whose values are the defaults.
template <class T>
const T* GetDefault();

template <typename T>
T* LoadObject(UObject* Outer, const TCHAR* Name);

// How classes and tables hold on to other objects. In a UPROPERTY use this, not a bare pointer.
template <typename T>
struct TObjectPtr
{
	TObjectPtr();
	TObjectPtr(std::nullptr_t);
	template <typename Other>
		requires std::is_convertible_v<Other*, T*>
	TObjectPtr(Other* Object);

	T* Get() const;
	operator T*() const;
	T* operator->() const;
	T& operator*() const;
};

template <typename T>
class TSubclassOf
{
public:
	TSubclassOf();
	TSubclassOf(UClass* From);
	UClass* Get() const;
	UClass* operator*() const;
	UClass* operator->() const;
	operator UClass*() const;
};

template <typename T>
struct TSoftObjectPtr
{
	TSoftObjectPtr();
	T* Get() const;
	T* LoadSynchronous() const;
	bool IsNull() const;
	bool IsValid() const;
	FString ToString() const;
};

// ---- Delegates (the red event nodes in Blueprints) ----

// Broadcast takes the arguments by value or const reference, exactly as declared.
#define UNREAL_STAND_IN_MULTICAST(DelegateName, ...) \
	class DelegateName \
	{ \
	public: \
		void Broadcast(__VA_ARGS__) const; \
		bool IsBound() const; \
		void Clear(); \
		template <typename UserClass> \
		void __Internal_AddDynamic(UserClass* InUserObject, void (UserClass::*InMethodPtr)(__VA_ARGS__), FName InFunctionName); \
		template <typename UserClass> \
		void __Internal_RemoveDynamic(UserClass* InUserObject, void (UserClass::*InMethodPtr)(__VA_ARGS__), FName InFunctionName); \
	};

// How C++ listens to one, as a Blueprint's red event node does. The function has to be a UFUNCTION
// that takes exactly what the delegate sends.
#define AddDynamic(UserObject, FuncName) __Internal_AddDynamic(UserObject, FuncName, FName(TEXT(#FuncName)))
#define RemoveDynamic(UserObject, FuncName) __Internal_RemoveDynamic(UserObject, FuncName, FName(TEXT(#FuncName)))

#define DECLARE_DYNAMIC_MULTICAST_DELEGATE(DelegateName) UNREAL_STAND_IN_MULTICAST(DelegateName)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(DelegateName, Param1Type, Param1Name) \
	UNREAL_STAND_IN_MULTICAST(DelegateName, Param1Type Param1Name)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(DelegateName, Param1Type, Param1Name, Param2Type, Param2Name) \
	UNREAL_STAND_IN_MULTICAST(DelegateName, Param1Type Param1Name, Param2Type Param2Name)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(DelegateName, Param1Type, Param1Name, Param2Type, Param2Name, Param3Type, Param3Name) \
	UNREAL_STAND_IN_MULTICAST(DelegateName, Param1Type Param1Name, Param2Type Param2Name, Param3Type Param3Name)

// ---- Used by the generated files that Tools/check-unreal.py writes ----

struct FVTableHelper
{
};

namespace UnrealStandIn
{
	// Refers to a function, so a function that is declared but never written shows up.
	template <typename T>
	void Keep(T Function);
}
