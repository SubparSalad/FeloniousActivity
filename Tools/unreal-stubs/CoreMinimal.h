// A stand-in for Unreal's CoreMinimal.h, used only by Tools/check-unreal.py.
//
// This is NOT Unreal's code and the game never builds against it. It declares the
// small part of Unreal that Plugins/FeloniousSim uses, with the same names,
// parameter types and rules as Unreal Engine 5.9 on Linux, so a compiler can check
// the plugin's Unreal-facing files without the engine. Nothing here has a body:
// the files are only checked, never linked or run.
//
// When the check says a name is missing from these files, that is the moment to
// look the call up in Epic's API reference, add it here exactly as Epic declares
// it. README.md in this folder says how, and what this check cannot see.
// Module: Core

#pragma once

#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>

// ---- Build switches, as an editor build on Linux sets them ----

#define UE_BUILD_DEVELOPMENT 1
#define UE_BUILD_SHIPPING 0
#define UE_EDITOR 1
#define WITH_EDITOR 1
#define WITH_EDITORONLY_DATA 1
#define PLATFORM_LINUX 1
#define PLATFORM_WINDOWS 0
#define DO_CHECK 1
#define WITH_PUSH_MODEL 1
#define UE_WITH_IRIS 0

// ---- Number and character types (Linux) ----

// Unreal's own integer types. On Linux int64 is "long long", which is a different
// type from std::int64_t ("long") even though both are 64 bits wide: a reference
// or pointer to one will not accept the other.
using uint8 = unsigned char;
using uint16 = unsigned short int;
using uint32 = unsigned int;
using uint64 = unsigned long long;
using int8 = signed char;
using int16 = signed short int;
using int32 = signed int;
using int64 = signed long long;

using ANSICHAR = char;
using WIDECHAR = char16_t; // on Linux Unreal's wide character is 16 bits, not wchar_t
using TCHAR = WIDECHAR;
using UTF8CHAR = char8_t;
using UCS2CHAR = char16_t;
using UTF16CHAR = char16_t;
using UTF32CHAR = char32_t;
using SIZE_T = unsigned long;
using SSIZE_T = long;
using PTRINT = long;
using UPTRINT = unsigned long;

enum { INDEX_NONE = -1 };
enum EForceInit { ForceInit, ForceInitToZero };
enum ENoInit { NoInit };
enum EInPlace { InPlace };

// ---- Macros Unreal defines for every file it builds ----
// Unreal puts its shared header in front of every .cpp of a module, so these names
// are taken in the plain C++ model files too. A model that names a function or a
// variable "check" or "PI" builds in the tests and breaks in Unreal.

#define TEXT_PASTE(x) u ## x
#define TEXT(x) TEXT_PASTE(x)

#define FORCEINLINE inline __attribute__((always_inline))
#define FORCENOINLINE __attribute__((noinline))
#define CONSTEXPR constexpr
#define RESTRICT __restrict
#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#define ABSTRACT
#define CDECL
#define STDCALL
#define VARARGS
#define DLLEXPORT __attribute__((visibility("default")))
#define DLLIMPORT __attribute__((visibility("default")))
#define UE_DEPRECATED(Version, Message) [[deprecated(Message)]]
#define UE_NODISCARD [[nodiscard]]
#define UE_LIFETIMEBOUND [[clang::lifetimebound]]
#define UE_ARRAY_COUNT(Array) (sizeof(Array) / sizeof((Array)[0]))
#define PURE_VIRTUAL(Func, ...) = 0;
#define STUBBED(x)

#define UE_PI (3.1415926535897932f)
#define UE_SMALL_NUMBER (1.e-8f)
#define UE_KINDA_SMALL_NUMBER (1.e-4f)
#define UE_BIG_NUMBER (3.4e+38f)
#define UE_EULERS_NUMBER (2.71828182845904523536f)
#define UE_DELTA (0.00001f)
// The older names without UE_ in front are still defined in 5.9.
#define PI UE_PI
#define SMALL_NUMBER UE_SMALL_NUMBER
#define KINDA_SMALL_NUMBER UE_KINDA_SMALL_NUMBER
#define BIG_NUMBER UE_BIG_NUMBER
#define EULERS_NUMBER UE_EULERS_NUMBER
#define DELTA UE_DELTA
#define INV_PI (0.31830988618f)
#define HALF_PI (1.57079632679f)
#define TWO_PI (6.28318530717f)
#define MAX_FLT (3.402823466e+38F)
#define MIN_int32 ((int32)0x80000000)
#define MAX_int32 ((int32)0x7fffffff)
#define MAX_uint32 ((uint32)0xffffffff)
#define MIN_int64 ((int64)0x8000000000000000)
#define MAX_int64 ((int64)0x7fffffffffffffff)
#define MAX_uint8 ((uint8)0xff)
#define MAX_uint16 ((uint16)0xffff)

namespace UnrealStandIn
{
	void Checked(bool bCondition);
	bool Ensured(bool bCondition);
}

#define check(expr) ::UnrealStandIn::Checked(static_cast<bool>(expr))
#define checkSlow(expr) ::UnrealStandIn::Checked(static_cast<bool>(expr))
#define verify(expr) ::UnrealStandIn::Checked(static_cast<bool>(expr))
#define ensure(expr) ::UnrealStandIn::Ensured(static_cast<bool>(expr))
#define ensureAlways(expr) ::UnrealStandIn::Ensured(static_cast<bool>(expr))
#define checkNoEntry() ::UnrealStandIn::Checked(false)
#define checkNoReentry()
#define checkNoRecursion()
#define unimplemented() ::UnrealStandIn::Checked(false)

// ---- Moving ----

// Unreal's MoveTemp refuses what std::move silently accepts: something that is
// already temporary, and something const (which would be copied, not moved).
template <typename T>
constexpr std::remove_reference_t<T>&& MoveTemp(T&& Obj) noexcept
{
	static_assert(std::is_lvalue_reference_v<T>, "MoveTemp called on an rvalue");
	static_assert(!std::is_const_v<std::remove_reference_t<T>>, "MoveTemp called on a const object");
	return static_cast<std::remove_reference_t<T>&&>(Obj);
}

template <typename T>
constexpr T&& Forward(std::remove_reference_t<T>& Obj) noexcept
{
	return static_cast<T&&>(Obj);
}

// ---- Format strings ----
// FString::Printf and UE_LOG check their format text against their arguments when
// the code is compiled. This stand-in is at least as strict as Unreal: each wrong
// pairing below stops the check, with the name of the rule in the compiler's message.

namespace UE::Core::Private::FormatCheck
{
	// These are never defined. Calling one while checking a format is the error.
	void Error_PercentS_needs_a_TCHAR_pointer_put_a_star_before_an_FString_or_wrap_text_in_UTF8_TO_TCHAR();
	void Error_PercentHS_needs_a_char_pointer();
	void Error_PercentD_needs_a_whole_number_of_32_bits_or_fewer_use_lld_for_int64();
	void Error_PercentLLD_needs_a_64_bit_whole_number();
	void Error_PercentF_needs_a_float_or_double();
	void Error_PercentC_needs_one_character();
	void Error_PercentP_needs_a_pointer();
	void Error_PercentL_alone_means_different_sizes_on_Linux_and_Windows_use_d_or_lld();
	void Error_this_format_letter_is_not_one_the_stand_in_knows_check_Epic_docs_before_using_it();
	void Error_the_format_ends_in_the_middle_of_a_percent_code();
	void Error_more_percent_codes_than_arguments();
	void Error_more_arguments_than_percent_codes();
	void Error_an_argument_is_an_object_not_a_number_or_pointer_put_a_star_before_an_FString();

	enum class EKind { TextPointer, CharPointer, OtherPointer, Small, Wide, Floating, Character, Object };

	template <typename T>
	constexpr EKind KindOf()
	{
		using U = std::remove_cv_t<T>;
		if (std::is_pointer_v<U>)
		{
			using P = std::remove_cv_t<std::remove_pointer_t<U>>;
			return std::is_same_v<P, TCHAR> ? EKind::TextPointer : (std::is_same_v<P, char> || std::is_same_v<P, char8_t>) ? EKind::CharPointer : EKind::OtherPointer;
		}
		if (std::is_null_pointer_v<U>)
		{
			return EKind::OtherPointer;
		}
		if (std::is_same_v<U, TCHAR>)
		{
			return EKind::Character;
		}
		if (std::is_floating_point_v<U>)
		{
			return EKind::Floating;
		}
		if (std::is_integral_v<U> || std::is_enum_v<U>)
		{
			return sizeof(U) > 4 ? EKind::Wide : EKind::Small;
		}
		return EKind::Object;
	}

	template <typename... ArgTypes>
	constexpr void Check(const TCHAR* Format, std::size_t Length)
	{
		const EKind Kinds[] = { KindOf<ArgTypes>()..., EKind::Object };
		const std::size_t Count = sizeof...(ArgTypes);
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			if (Kinds[Index] == EKind::Object)
			{
				Error_an_argument_is_an_object_not_a_number_or_pointer_put_a_star_before_an_FString();
			}
		}

		std::size_t Arg = 0;
		std::size_t At = 0;
		const auto Next = [&]() -> EKind
		{
			if (Arg >= Count)
			{
				Error_more_percent_codes_than_arguments();
				return EKind::Object;
			}
			return Kinds[Arg++];
		};
		while (At < Length && Format[At] != 0)
		{
			if (Format[At++] != u'%')
			{
				continue;
			}
			if (Format[At] == u'%')
			{
				++At;
				continue;
			}
			while (Format[At] == u'-' || Format[At] == u'+' || Format[At] == u' ' || Format[At] == u'#' || Format[At] == u'0')
			{
				++At;
			}
			// Width and precision: digits, or * which takes a whole number from the arguments.
			for (int Part = 0; Part < 2; ++Part)
			{
				if (Part == 1)
				{
					if (Format[At] != u'.')
					{
						break;
					}
					++At;
				}
				if (Format[At] == u'*')
				{
					if (Next() != EKind::Small)
					{
						Error_PercentD_needs_a_whole_number_of_32_bits_or_fewer_use_lld_for_int64();
					}
					++At;
				}
				while (Format[At] >= u'0' && Format[At] <= u'9')
				{
					++At;
				}
			}
			int Longs = 0;
			bool bShort = false;
			if (Format[At] == u'h')
			{
				bShort = true;
				++At;
				if (Format[At] == u'h')
				{
					++At;
				}
			}
			while (Format[At] == u'l')
			{
				++Longs;
				++At;
			}
			if (Format[At] == u'I' && Format[At + 1] == u'6' && Format[At + 2] == u'4')
			{
				Longs = 2;
				At += 3;
			}
			const TCHAR Letter = Format[At];
			if (Letter == 0)
			{
				Error_the_format_ends_in_the_middle_of_a_percent_code();
				return;
			}
			++At;
			if (Letter == u'd' || Letter == u'i' || Letter == u'u' || Letter == u'x' || Letter == u'X' || Letter == u'o')
			{
				const EKind Kind = Next();
				if (Longs == 1)
				{
					Error_PercentL_alone_means_different_sizes_on_Linux_and_Windows_use_d_or_lld();
				}
				else if (Longs >= 2 && Kind != EKind::Wide)
				{
					Error_PercentLLD_needs_a_64_bit_whole_number();
				}
				else if (Longs == 0 && Kind != EKind::Small && Kind != EKind::Character)
				{
					Error_PercentD_needs_a_whole_number_of_32_bits_or_fewer_use_lld_for_int64();
				}
			}
			else if (Letter == u'f' || Letter == u'F' || Letter == u'e' || Letter == u'E' || Letter == u'g' || Letter == u'G')
			{
				if (Next() != EKind::Floating)
				{
					Error_PercentF_needs_a_float_or_double();
				}
			}
			else if (Letter == u's')
			{
				const EKind Kind = Next();
				if (bShort)
				{
					if (Kind != EKind::CharPointer)
					{
						Error_PercentHS_needs_a_char_pointer();
					}
				}
				else if (Kind != EKind::TextPointer)
				{
					Error_PercentS_needs_a_TCHAR_pointer_put_a_star_before_an_FString_or_wrap_text_in_UTF8_TO_TCHAR();
				}
			}
			else if (Letter == u'c')
			{
				const EKind Kind = Next();
				if (Kind != EKind::Character && Kind != EKind::Small)
				{
					Error_PercentC_needs_one_character();
				}
			}
			else if (Letter == u'p')
			{
				const EKind Kind = Next();
				if (Kind != EKind::OtherPointer && Kind != EKind::TextPointer && Kind != EKind::CharPointer)
				{
					Error_PercentP_needs_a_pointer();
				}
			}
			else
			{
				Error_this_format_letter_is_not_one_the_stand_in_knows_check_Epic_docs_before_using_it();
			}
		}
		if (Arg < Count)
		{
			Error_more_arguments_than_percent_codes();
		}
	}
}

namespace UE::Core
{
	// The format text of a Printf or a log line. It only accepts text written in
	// place with TEXT("..."), as Unreal does, and checks it against the arguments.
	template <typename... ArgTypes>
	struct TCheckedFormatString
	{
		template <std::size_t Length>
		consteval TCheckedFormatString(const TCHAR (&InFormat)[Length])
			: Format(InFormat)
		{
			Private::FormatCheck::Check<ArgTypes...>(InFormat, Length);
		}

		const TCHAR* Format;
	};
}

// ---- Text ----

// Whether a search tells upper case from lower case.
enum class ESearchCase : uint8
{
	CaseSensitive,
	IgnoreCase,
};

class FString;
class FName;

class FString
{
public:
	FString();
	FString(const FString&);
	FString(FString&&) noexcept;
	FString& operator=(const FString&);
	FString& operator=(FString&&) noexcept;
	~FString();

	// Unreal makes text from all of these without being asked.
	FString(const TCHAR* Str);
	FString(const ANSICHAR* Str);
	FString(const UTF8CHAR* Str);

	FString& operator=(const TCHAR* Str);

	// The characters, for %s. They belong to the FString: keeping the pointer after a
	// temporary FString is gone is a classic crash, and clang reports it.
	const TCHAR* operator*() const UE_LIFETIMEBOUND;

	bool IsEmpty() const;
	bool IsNumeric() const;
	int32 Len() const;
	void Reset(int32 NewReservedSize = 0);
	void Empty();

	FString& operator+=(const FString& Str);
	FString& operator+=(const TCHAR* Str);
	FString& Append(const FString& Str);
	FString& Append(const TCHAR* Str);

	bool Contains(const TCHAR* SubStr) const;
	bool Contains(const FString& SubStr) const;
	// Unlike ==, this one tells upper case from lower case.
	bool Equals(const FString& Other) const;
	// The same, with a choice of whether upper and lower case count as different.
	bool Equals(const TCHAR* Other, ESearchCase SearchCase) const;
	bool StartsWith(const TCHAR* Prefix) const;
	bool Split(const FString& InS, FString* LeftS, FString* RightS) const;
	bool RemoveFromEnd(const TCHAR* InSuffix);
	template <class RangeType>
	[[nodiscard]] static FString Join(const RangeType& Range, const TCHAR* Separator);
	bool EndsWith(const TCHAR* Suffix) const;
	FString ToLower() const&;
	FString ToUpper() const&;
	FString Replace(const TCHAR* From, const TCHAR* To) const&;

	template <typename... Types>
	[[nodiscard]] static FString Printf(UE::Core::TCheckedFormatString<std::type_identity_t<Types>...> Fmt, Types... Args);

	static FString FromInt(int32 Num);
	static FString SanitizeFloat(double InFloat, const int32 InMinFractionalDigits = 1);
};

// Comparing two FStrings ignores upper and lower case.
bool operator==(const FString& Lhs, const FString& Rhs);
bool operator==(const FString& Lhs, const TCHAR* Rhs);
bool operator==(const TCHAR* Lhs, const FString& Rhs);
bool operator!=(const FString& Lhs, const FString& Rhs);
bool operator!=(const FString& Lhs, const TCHAR* Rhs);
bool operator!=(const TCHAR* Lhs, const FString& Rhs);
FString operator+(const FString& Lhs, const FString& Rhs);
FString operator+(const FString& Lhs, const TCHAR* Rhs);
FString operator+(const TCHAR* Lhs, const FString& Rhs);
// Joins two parts of a path, with a / between them.
FString operator/(const FString& Lhs, const TCHAR* Rhs);
FString operator/(const FString& Lhs, const FString& Rhs);

enum class EName : uint32 { None = 0 };
inline constexpr EName NAME_None = EName::None;
enum EFindName { FNAME_Find, FNAME_Add };

// A name. Comparing two names ignores upper and lower case, and in a packaged game
// ToString can hand the name back in different capitals than it was typed with.
class FName
{
public:
	FName();
	FName(EName Name);
	FName(const TCHAR* Name, EFindName FindType = FNAME_Add);
	FName(const ANSICHAR* Name, EFindName FindType = FNAME_Add);
	FName(const UTF8CHAR* Name, EFindName FindType = FNAME_Add);
	FName(const FString& Name, EFindName FindType = FNAME_Add);

	FString ToString() const;
	void ToString(FString& Out) const;
	bool IsNone() const;
	bool IsValid() const;
	int32 GetNumber() const;

	bool operator==(FName Other) const;
	bool operator!=(FName Other) const;
	bool operator==(EName Other) const;
	bool operator!=(EName Other) const;
};

enum class ETextGender : uint8 { Masculine, Feminine, Neuter };

class FText
{
public:
	FText();
	FText(const FText&);
	FText(FText&&) noexcept;
	FText& operator=(const FText&);
	FText& operator=(FText&&) noexcept;
	~FText();

	static const FText& GetEmpty();
	static FText FromString(const FString& String);
	static FText FromString(FString&& String);
	static FText FromName(const FName& Val);
	static FText AsNumber(int32 Val);
	static FText AsNumber(float Val);

	const FString& ToString() const;
	bool IsEmpty() const;
};

// Text with a key of its own, for translating.
FText UnrealStandInLocText(const TCHAR* Namespace, const TCHAR* Key, const TCHAR* Text);
#define NSLOCTEXT(InNamespace, InKey, InTextLiteral) ::UnrealStandInLocText(TEXT(InNamespace), TEXT(InKey), TEXT(InTextLiteral))

// Turning text from one encoding into another. Each macro makes a helper that only
// lives until the end of the statement, so use the result at once (pass it to a
// function, or build a std::string or FString from it) and never keep the pointer.
class FUTF8ToTCHAR
{
public:
	explicit FUTF8ToTCHAR(const ANSICHAR* Source);
	explicit FUTF8ToTCHAR(const UTF8CHAR* Source);
	~FUTF8ToTCHAR();
	const TCHAR* Get() const UE_LIFETIMEBOUND;
	int32 Length() const;
};

class FTCHARToUTF8
{
public:
	explicit FTCHARToUTF8(const TCHAR* Source);
	~FTCHARToUTF8();
	const ANSICHAR* Get() const UE_LIFETIMEBOUND;
	int32 Length() const;
};

#define UTF8_TO_TCHAR(str) (const_cast<TCHAR*>(::FUTF8ToTCHAR(str).Get()))
#define TCHAR_TO_UTF8(str) (const_cast<ANSICHAR*>(::FTCHARToUTF8(str).Get()))

// ---- Containers ----

template <typename KeyType, typename ValueType>
struct TPair
{
	TPair() = default;
	template <typename KeyArg, typename ValueArg>
		requires std::is_constructible_v<KeyType, KeyArg&&> && std::is_constructible_v<ValueType, ValueArg&&>
	TPair(KeyArg&& InKey, ValueArg&& InValue);

	KeyType Key;
	ValueType Value;
};

template <typename ElementType>
class TArray
{
public:
	using SizeType = int32;

	TArray();
	TArray(std::initializer_list<ElementType> InitList);
	TArray(const ElementType* Ptr, int32 Count);
	TArray(const TArray&);
	TArray(TArray&&) noexcept;
	TArray& operator=(const TArray&);
	TArray& operator=(TArray&&) noexcept;
	~TArray();

	SizeType Num() const;
	bool IsEmpty() const;
	bool IsValidIndex(SizeType Index) const;
	ElementType* GetData() UE_LIFETIMEBOUND;
	const ElementType* GetData() const UE_LIFETIMEBOUND;

	ElementType& operator[](SizeType Index) UE_LIFETIMEBOUND;
	const ElementType& operator[](SizeType Index) const UE_LIFETIMEBOUND;
	ElementType& Last(SizeType IndexFromTheEnd = 0) UE_LIFETIMEBOUND;
	const ElementType& Last(SizeType IndexFromTheEnd = 0) const UE_LIFETIMEBOUND;

	SizeType Add(const ElementType& Item);
	SizeType Add(ElementType&& Item);
	SizeType AddUnique(const ElementType& Item);
	ElementType& AddDefaulted_GetRef() UE_LIFETIMEBOUND;
	SizeType AddDefaulted();
	template <typename... ArgsType>
		requires std::is_constructible_v<ElementType, ArgsType&&...>
	SizeType Emplace(ArgsType&&... Args);
	template <typename... ArgsType>
		requires std::is_constructible_v<ElementType, ArgsType&&...>
	ElementType& Emplace_GetRef(ArgsType&&... Args) UE_LIFETIMEBOUND;
	void Append(const TArray& Source);
	void Append(TArray&& Source);
	void Append(const ElementType* Ptr, SizeType Count);

	void Reserve(SizeType Number);
	void Reset(SizeType NewSize = 0);
	void Empty(SizeType Slack = 0);
	void SetNum(SizeType NewNum);
	void RemoveAt(SizeType Index);
	SizeType Remove(const ElementType& Item);

	bool Contains(const ElementType& Item) const;
	SizeType Find(const ElementType& Item) const;
	bool Find(const ElementType& Item, SizeType& Index) const;
	template <typename KeyType>
		requires requires(const ElementType& Element, const KeyType& Key) { { Element == Key } -> std::convertible_to<bool>; }
	SizeType IndexOfByKey(const KeyType& Key) const;
	template <typename Predicate>
		requires std::is_invocable_r_v<bool, Predicate, const ElementType&>
	SizeType IndexOfByPredicate(Predicate Pred) const { (void)Pred; return 0; }
	template <typename Predicate>
		requires std::is_invocable_r_v<bool, Predicate, const ElementType&>
	bool ContainsByPredicate(Predicate Pred) const { (void)Pred; return false; }
	template <typename Predicate>
		requires std::is_invocable_r_v<bool, Predicate, const ElementType&>
	TArray FilterByPredicate(Predicate Pred) const { (void)Pred; return TArray(); }

	ElementType* begin();
	const ElementType* begin() const;
	ElementType* end();
	const ElementType* end() const;
};

template <typename KeyType, typename ValueType>
class TMap
{
public:
	using ElementType = TPair<KeyType, ValueType>;

	template <typename Element>
	class TIteratorStandIn
	{
	public:
		Element& operator*() const;
		Element* operator->() const;
		TIteratorStandIn& operator++();
		bool operator!=(const TIteratorStandIn& Other) const;
	};

	TMap();
	TMap(const TMap&);
	TMap(TMap&&) noexcept;
	TMap& operator=(const TMap&);
	TMap& operator=(TMap&&) noexcept;
	~TMap();

	int32 Num() const;
	bool IsEmpty() const;
	bool Contains(const KeyType& Key) const;

	ValueType* Find(const KeyType& Key) UE_LIFETIMEBOUND;
	const ValueType* Find(const KeyType& Key) const UE_LIFETIMEBOUND;
	ValueType FindRef(const KeyType& Key) const;
	ValueType& FindOrAdd(const KeyType& Key) UE_LIFETIMEBOUND;
	ValueType& FindChecked(const KeyType& Key) UE_LIFETIMEBOUND;
	const ValueType& FindChecked(const KeyType& Key) const UE_LIFETIMEBOUND;

	ValueType& Add(const KeyType& InKey, const ValueType& InValue) UE_LIFETIMEBOUND;
	ValueType& Add(const KeyType& InKey, ValueType&& InValue) UE_LIFETIMEBOUND;
	ValueType& Add(KeyType&& InKey, const ValueType& InValue) UE_LIFETIMEBOUND;
	ValueType& Add(KeyType&& InKey, ValueType&& InValue) UE_LIFETIMEBOUND;
	ValueType& Add(const KeyType& InKey) UE_LIFETIMEBOUND;
	int32 Remove(const KeyType& InKey);
	void Empty(int32 ExpectedNumElements = 0);
	void Reset();

	TIteratorStandIn<ElementType> begin();
	TIteratorStandIn<const ElementType> begin() const;
	TIteratorStandIn<ElementType> end();
	TIteratorStandIn<const ElementType> end() const;
};

// Shared by count. The object goes when the last of them does.
template <typename T>
class TSharedRef
{
public:
	T* operator->() const;
	T& operator*() const;
};

template <typename T>
class TSharedPtr
{
public:
	TSharedPtr();
	TSharedPtr(std::nullptr_t);
	TSharedPtr(const TSharedRef<T>& InRef);
	T* operator->() const;
	T& operator*() const;
	TSharedRef<T> ToSharedRef() const;
	explicit operator bool() const;
};

template <typename T, typename... TArguments>
TSharedRef<T> MakeShared(TArguments&&... Arguments);

template <typename T>
class TUniquePtr
{
public:
	TUniquePtr();
	TUniquePtr(std::nullptr_t);
	explicit TUniquePtr(T* InPtr);
	template <typename Other>
		requires std::is_convertible_v<Other*, T*>
	TUniquePtr(TUniquePtr<Other>&& InOther);
	TUniquePtr(TUniquePtr&&) noexcept;
	TUniquePtr& operator=(TUniquePtr&&) noexcept;
	template <typename Other>
		requires std::is_convertible_v<Other*, T*>
	TUniquePtr& operator=(TUniquePtr<Other>&& InOther);
	TUniquePtr& operator=(std::nullptr_t);
	TUniquePtr(const TUniquePtr&) = delete;
	TUniquePtr& operator=(const TUniquePtr&) = delete;
	~TUniquePtr();

	bool IsValid() const;
	explicit operator bool() const;
	bool operator!() const;
	T* operator->() const;
	T& operator*() const;
	T* Get() const;
	T* Release();
	void Reset(T* InPtr = nullptr);
};

template <typename T, typename... ArgTypes>
	requires std::is_constructible_v<T, ArgTypes&&...>
TUniquePtr<T> MakeUnique(ArgTypes&&... Args);

// A pointer to a UObject that becomes null by itself when the object is destroyed.
class UObject;


template <typename T = UObject>
struct TWeakObjectPtr
{
	TWeakObjectPtr();
	TWeakObjectPtr(std::nullptr_t);
	template <typename Other>
		requires std::is_convertible_v<Other*, T*> && std::is_convertible_v<Other*, const UObject*>
	TWeakObjectPtr(Other* Object);

	T* Get() const;
	bool IsValid() const;
	bool IsStale() const;
	void Reset();
	T* operator->() const;
	T& operator*() const;
	explicit operator bool() const;
	bool operator==(const TWeakObjectPtr& Other) const;
	bool operator==(const T* Other) const;
};

// ---- Math and time ----

// Misc/CString.h. Only the calls the plugin makes.
struct FPlatformTime
{
	static uint64 Cycles64();
	static double Seconds();
};

struct FCString
{
	static const TCHAR* Stristr(const TCHAR* Str, const TCHAR* Find);
	static int32 Atoi(const TCHAR* String);
	static float Atof(const TCHAR* String);
	static double Atod(const TCHAR* String);
};

// Misc/OutputDevice.h, which CoreMinimal only declares.
class FOutputDevice;

struct FColor
{
	static const FColor White;
	static const FColor Black;
	static const FColor Red;
	static const FColor Green;
	static const FColor Blue;
	static const FColor Yellow;
	static const FColor Cyan;
	static const FColor Magenta;
	static const FColor Orange;
};

// Two whole numbers, such as a screen's width and height.
struct FIntPoint
{
	int32 X;
	int32 Y;
	FIntPoint();
	FIntPoint(int32 InX, int32 InY);
	bool operator==(const FIntPoint& Other) const;
	bool operator!=(const FIntPoint& Other) const;
};

struct FVector2D
{
	double X;
	double Y;
	FVector2D(double InX, double InY);
};

extern bool GIsEditor;

struct FMath
{
	// Both arguments must be the same type (float and double may be mixed). Unreal
	// also lets some whole-number sizes mix; the stand-in does not, so say which type
	// you mean: FMath::Max<int64>(0, Cash).
	[[nodiscard]] static bool IsNearlyEqual(float A, float B, float ErrorTolerance = 1.e-8f);
	template <typename T>
	[[nodiscard]] static constexpr T Max(const T A, const T B);
	template <typename T>
	[[nodiscard]] static constexpr T Min(const T A, const T B);
	template <typename T>
	[[nodiscard]] static constexpr T Clamp(const T X, const T MinValue, const T MaxValue);
	[[nodiscard]] static constexpr double Max(const float A, const double B);
	[[nodiscard]] static constexpr double Max(const double A, const float B);
	[[nodiscard]] static constexpr double Min(const float A, const double B);
	[[nodiscard]] static constexpr double Min(const double A, const float B);
	template <typename T>
	[[nodiscard]] static constexpr T Abs(const T A);

	[[nodiscard]] static bool IsFinite(float A);
	[[nodiscard]] static bool IsFinite(double A);
	[[nodiscard]] static bool IsNaN(float A);
	[[nodiscard]] static bool IsNaN(double A);

	[[nodiscard]] static int32 RoundToInt32(float F);
	[[nodiscard]] static int32 RoundToInt32(double F);
	[[nodiscard]] static int64 RoundToInt64(double F);
	[[nodiscard]] static int32 RoundToInt(float F);
		[[nodiscard]] static float RoundToFloat(float F);
	[[nodiscard]] static int64 RoundToInt(double F);
	[[nodiscard]] static int32 FloorToInt32(float F);
	[[nodiscard]] static int32 FloorToInt32(double F);
	[[nodiscard]] static int32 CeilToInt32(float F);
	[[nodiscard]] static int32 CeilToInt32(double F);
	[[nodiscard]] static int32 TruncToInt32(float F);
	[[nodiscard]] static int32 TruncToInt32(double F);
};

// ---- Logging ----

namespace ELogVerbosity
{
	enum Type : uint8 { NoLogging = 0, Fatal, Error, Warning, Display, Log, Verbose, VeryVerbose, All = VeryVerbose };
}

struct FLogCategoryBase
{
};

namespace UnrealStandIn
{
	template <typename... Types>
	void Log(const FLogCategoryBase& Category, ELogVerbosity::Type Verbosity, UE::Core::TCheckedFormatString<std::type_identity_t<Types>...> Format, Types... Args);
}

#define DECLARE_LOG_CATEGORY_EXTERN(CategoryName, DefaultVerbosity, CompileTimeVerbosity) \
	extern struct FLogCategory##CategoryName : public FLogCategoryBase \
	{ \
		FLogCategory##CategoryName(); \
		static constexpr ELogVerbosity::Type DefaultVerbosityStandIn = ELogVerbosity::DefaultVerbosity; \
		static constexpr ELogVerbosity::Type CompileTimeVerbosityStandIn = ELogVerbosity::CompileTimeVerbosity; \
	} CategoryName;

#define DEFINE_LOG_CATEGORY(CategoryName) FLogCategory##CategoryName CategoryName;

#define DEFINE_LOG_CATEGORY_STATIC(CategoryName, DefaultVerbosity, CompileTimeVerbosity) \
	static struct FLogCategory##CategoryName : public FLogCategoryBase \
	{ \
		FLogCategory##CategoryName(); \
		static constexpr ELogVerbosity::Type DefaultVerbosityStandIn = ELogVerbosity::DefaultVerbosity; \
		static constexpr ELogVerbosity::Type CompileTimeVerbosityStandIn = ELogVerbosity::CompileTimeVerbosity; \
	} CategoryName;

#define UE_LOG(CategoryName, Verbosity, Format, ...) \
	::UnrealStandIn::Log(CategoryName, ::ELogVerbosity::Verbosity, Format __VA_OPT__(,) __VA_ARGS__)

#define UE_CLOG(Condition, CategoryName, Verbosity, Format, ...) \
	do { if (Condition) { ::UnrealStandIn::Log(CategoryName, ::ELogVerbosity::Verbosity, Format __VA_OPT__(,) __VA_ARGS__); } } while (false)

// ---- Ready-made delegates ----

// The engine's multicast delegate with no arguments, from Delegates/Delegate.h, which CoreMinimal brings in.
class FSimpleMulticastDelegate
{
public:
	void Broadcast() const;
	template <typename UserClass>
	void AddUObject(UserClass* InUserObject, void (UserClass::*InMethodPtr)());
	template <typename FunctorType>
	void AddLambda(FunctorType&& InFunctor) { (void)InFunctor; }
};

// The engine's multicast delegate that hands one value on, such as DECLARE_MULTICAST_DELEGATE_OneParam makes.
template <typename Signature>
class TMulticastDelegate;

template <typename ParamType>
class TMulticastDelegate<void(ParamType)>
{
public:
	void Broadcast(ParamType InParam) const;
	template <typename UserClass>
	void AddUObject(UserClass* InUserObject, void (UserClass::*InMethodPtr)(ParamType));
};

#define DECLARE_MULTICAST_DELEGATE_OneParam(DelegateName, ParamType) using DelegateName = TMulticastDelegate<void(ParamType)>;

// ---- Globals ----

extern FString GGameIni;
extern FString GEngineIni;
