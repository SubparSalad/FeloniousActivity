#!/usr/bin/env python3
"""Checks the C++ that talks to Unreal, without needing Unreal.

The plugin's Unreal-facing files can only be built by Unreal itself, which takes a
PC with the engine on it. This catches the common mistakes before that:

  1. The rules of the Unreal Header Tool, which reads every UCLASS, USTRUCT, UENUM,
     UPROPERTY and UFUNCTION before the compiler starts: the generated.h include,
     GENERATED_BODY, name prefixes, specifier spelling, types a Blueprint can use,
     replication, function parameters that share a name with a property, two types
     that share a name.
  2. How the module is put together: the .uplugin, the Build.cs, and that every
     Unreal header comes from a module the Build.cs lists.
  3. The code itself, compiled against small stand-in headers for the part of Unreal
     the plugin uses (Tools/unreal-stubs/), with the compiler version, the standard
     library and the strictness of Unreal 5.9 on Linux. Unreal's macros are in place
     for the plain model files too, because Unreal builds those the same way. It also
     finds functions that are declared and used but never written, and ones a module
     calls that another module keeps to itself.

The row structs in Data/row-structs.md, which are pasted into the game later, get the
same checks.

It can't replace the real build. Tools/unreal-stubs/README.md lists what it can't see.

Usage (works in fish and bash):
  python3 Tools/check-unreal.py              everything (needs clang++ 18 or newer)
  python3 Tools/check-unreal.py --rules      parts 1 and 2 only (needs only Python)
  python3 Tools/check-unreal.py --self-test  plant mistakes and make sure each is caught
  python3 Tools/check-unreal.py --with-self-test  everything and the self-test in one go, which compiles less

Tools/check-repo.sh runs the rules. GitHub runs all of it on every pull request and on main.
Only the Python standard library is used.
"""

import argparse
import bisect
import functools
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# ---- What the header tool knows ----

SPECIFIERS = {
    "UCLASS": """Abstract AdvancedClassDisplay AutoCollapseCategories AutoExpandCategories Blueprintable BlueprintType
        ClassGroup CollapseCategories Config Const ConversionRoot DefaultConfig DefaultToInstanced DependsOn Deprecated
        DisplayName DontAutoCollapseCategories DontCollapseCategories EditInlineNew Experimental HideCategories
        HideDropdown HideFunctions Intrinsic meta MinimalAPI NonTransient NotBlueprintable NotBlueprintType NotPlaceable
        PerObjectConfig Placeable ShowCategories ShowFunctions Transient Within""",
    "USTRUCT": "Atomic BlueprintType DisplayName HasDefaults HasNoOpConstructor Immutable IsAlwaysAccessible IsCoreType meta NoExport",
    "UENUM": "BlueprintType DisplayName Flags meta NotBlueprintType",
    "UPROPERTY": """AdvancedDisplay AssetRegistrySearchable BlueprintAssignable BlueprintAuthorityOnly BlueprintCallable
        BlueprintGetter BlueprintReadOnly BlueprintReadWrite BlueprintSetter Category Config DisplayName DuplicateTransient
        EditAnywhere EditDefaultsOnly EditFixedSize EditInstanceOnly Export FieldNotify Getter GlobalConfig Instanced
        Interp meta NoClear NonPIEDuplicateTransient NonTransactional NotReplicated Replicated ReplicatedUsing SaveGame
        Setter SimpleDisplay SkipSerialization TextExportTransient Transient VisibleAnywhere VisibleDefaultsOnly
        VisibleInstanceOnly""",
    "UFUNCTION": """BlueprintAuthorityOnly BlueprintCallable BlueprintCosmetic BlueprintGetter BlueprintImplementableEvent
        BlueprintInternalUseOnly BlueprintNativeEvent BlueprintPure BlueprintSetter CallInEditor Category Client
        CustomThunk DisplayName Exec FieldNotify meta NetMulticast Reliable SealedEvent Server Unreliable WithValidation""",
}
SPECIFIERS = {macro: {name.lower() for name in names.split()} for macro, names in SPECIFIERS.items()}

EDIT_SPECIFIERS = {"editanywhere", "editdefaultsonly", "editinstanceonly", "visibleanywhere", "visibledefaultsonly", "visibleinstanceonly"}
NUMBER_META = {"clampmin": "ClampMin", "clampmax": "ClampMax", "uimin": "UIMin", "uimax": "UIMax", "delta": "Delta"}
BOOL_META = {"multiline": "MultiLine", "allowprivateaccess": "AllowPrivateAccess"}

NUMBERS = {"bool", "uint8", "int8", "int16", "uint16", "int32", "uint32", "int64", "uint64", "float", "double"}
BLUEPRINT_NUMBERS = {"bool", "uint8", "int32", "int64", "float", "double"}
CONTAINERS = {"TArray", "TSet", "TMap", "TObjectPtr", "TSubclassOf", "TSoftObjectPtr", "TSoftClassPtr", "TWeakObjectPtr", "TOptional"}
# Unreal's own types that a property or function here may use. Add one when it is needed.
UNREAL_TYPES = {
    "FName", "FString", "FText", "FVector", "FVector2D", "FRotator", "FTransform", "FColor", "FLinearColor", "FGuid",
    "FDateTime", "FTimespan", "FDataTableRowHandle", "FTableRowBase", "FTimerHandle", "FGameplayTag", "FGameplayTagContainer",
    "FHitResult", "FSoftObjectPath", "FKey", "ETextGender",
    "UGameUserSettings", "USoundMix", "UBoxComponent", "UInstancedStaticMeshComponent", "UTextRenderComponent", "UMaterialInstanceDynamic",
    "UObject", "UDataTable", "UDataAsset", "UPrimaryDataAsset", "UTexture2D", "UStaticMesh", "USkeletalMesh", "USoundAttenuation", "USoundBase", "USoundClass", "UAudioComponent", "UMaterialInterface", "UCurveFloat",
    "UActorComponent", "USceneComponent", "UStaticMeshComponent", "UUserWidget", "UWorld", "UGameInstance",
    "UGameInstanceSubsystem", "AActor", "APawn", "ACharacter", "APlayerController", "APlayerState",
    "UCameraComponent", "UAbilitySystemComponent", "UInputAction", "UInputMappingContext", "ALight", "FVector_NetQuantize", "ADirectionalLight", "ARectLight",
    "ASkyLight",
}

# Type names Unreal or its own plugins already use, that a game like this one could easily
# pick too. The header tool ignores capitals and the first letter, and stops on a match.
TAKEN_NAMES = {
    "EWeekDay": "Unreal's Celestial Vault plugin", "ESoundGroup": "Unreal's sound settings", "EDayOfWeek": "Unreal's dates",
    "EMonthOfYear": "Unreal's dates", "USaveGame": "Unreal's saves", "UGameUserSettings": "Unreal's settings",
    "UGameInstance": "Unreal", "UWorldSettings": "Unreal", "AWorldSettings": "Unreal", "APlayerState": "Unreal",
    "AGameState": "Unreal", "AGameMode": "Unreal", "AHUD": "Unreal", "APawn": "Unreal", "ACharacter": "Unreal",
    "UAttributeSet": "Unreal's ability system", "UGameplayAbility": "Unreal's ability system", "UGameplayEffect": "Unreal's ability system",
    "FGameplayTag": "Unreal's tags", "FKey": "Unreal's input", "UInputAction": "Unreal's input", "FInputActionValue": "Unreal's input",
    "FHitResult": "Unreal", "FEvent": "Unreal", "FColor": "Unreal", "FVector": "Unreal", "FTransform": "Unreal", "FBox": "Unreal",
    "UWidget": "Unreal's screens", "UButton": "Unreal's screens", "UImage": "Unreal's screens", "UBorder": "Unreal's screens",
    "UPanelWidget": "Unreal's screens", "USlider": "Unreal's screens", "UDataTable": "Unreal", "UCurveTable": "Unreal",
    "ALight": "Unreal", "ACameraActor": "Unreal", "UCameraComponent": "Unreal", "UDoor": "a common sample name",
}

# Properties Unreal's own base classes already have. A UFUNCTION parameter can't share a name with one.
BASE_PROPERTIES = {
    "UActorComponent": """PrimaryComponentTick ComponentTags AssetUserData UCSSerializationIndex bNetAddressable
        bReplicateUsingRegisteredSubObjectList bReplicates bAutoActivate bIsActive bEditableWhenInherited
        bCanEverAffectNavigation bIsEditorOnly CreationMethod OnComponentActivated OnComponentDeactivated""",
    "AActor": """PrimaryActorTick Owner Instigator Children RootComponent Role RemoteRole NetUpdateFrequency
        NetPriority CustomTimeDilation InitialLifeSpan Tags Layers AttachmentReplication ReplicatedMovement bHidden bReplicates
        bAlwaysRelevant bCanBeDamaged InputPriority SpawnCollisionHandlingMethod OnDestroyed OnEndPlay""",
}
BASE_PROPERTIES = {name: {each.lower() for each in names.split()} for name, names in BASE_PROPERTIES.items()}


# ---- Reading C++ ----

@dataclass
class Member:
    kind: str           # "property" or "function"
    line: int
    access: str
    specs: dict         # specifier name in small letters -> its value, or None
    meta: dict          # the same for what is inside meta = (...)
    type: str
    name: str
    initialised: bool = False
    params: list = field(default_factory=list)   # (type, name) pairs
    is_static: bool = False
    is_const: bool = False


@dataclass
class Reflected:
    kind: str           # "class", "struct" or "enum"
    name: str
    line: int
    base: str
    specs: dict
    meta: dict
    api: str
    header: "Source" = None
    body_line: int = 0          # the line GENERATED_BODY() is on, 0 if there is none
    underlying: str = ""        # enums: what follows the colon
    is_enum_class: bool = False
    members: list = field(default_factory=list)
    has_constructor: bool = False
    bare_body: str = ""


class Source:
    """One C++ file: its text, the same text without comments, and its Unreal types."""

    def __init__(self, shown, include, module, text, first_line=1):
        self.shown = shown              # how messages name it
        self.include = include          # how other files include it
        self.module = module
        self.text = text
        self.first_line = first_line    # where the text starts inside a page such as row-structs.md
        self.code = blank(text, keep_strings=True)
        self.bare = blank(text, keep_strings=False)
        self.newlines = [match.start() for match in re.finditer("\n", text)]
        self.includes = [(match.group(1), self.line(match.start()))
                         for match in re.finditer(r'^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', self.code, re.M)]
        self.types = []
        self.delegates = {}

    def line(self, at):
        return bisect.bisect_left(self.newlines, at) + self.first_line

    @property
    def leaf(self):
        return self.include.rsplit("/", 1)[-1]


@functools.lru_cache(maxsize=None)     # the self-test reads the same files once per planted mistake
def blank(text, keep_strings):
    """The text with comments (and, if asked, the insides of strings) turned into spaces."""
    out = list(text)
    at = 0
    while at < len(text):
        two = text[at:at + 2]
        if two == "//":
            end = text.find("\n", at)
            end = len(text) if end < 0 else end
        elif two == "/*":
            end = text.find("*/", at + 2)
            end = len(text) if end < 0 else end + 2
        elif text[at] in "\"'" and not (text[at] == "'" and at and text[at - 1].isalnum()):
            end = at + 1
            while end < len(text) and text[end] != text[at] and text[end] != "\n":
                end += 2 if text[end] == "\\" else 1
            if not keep_strings:
                for each in range(at + 1, min(end, len(text))):
                    out[each] = " "
            at = end + 1
            continue
        else:
            at += 1
            continue
        for each in range(at, end):
            if text[each] != "\n":
                out[each] = " "
        at = end
    return "".join(out)


def closing(bare, at):
    """Where the bracket that opens at this place closes."""
    pairs = {"(": ")", "{": "}", "[": "]"}
    depth = 0
    for each in range(at, len(bare)):
        if bare[each] == bare[at]:
            depth += 1
        elif bare[each] == pairs[bare[at]]:
            depth -= 1
            if depth == 0:
                return each
    return len(bare) - 1


def split_commas(text, bare):
    """Splits at the commas that aren't inside brackets. Returns (text, bare) pairs."""
    parts, depth, start = [], 0, 0
    for at, char in enumerate(bare):
        if char in "([{<":
            depth += 1
        elif char in ")]}>":
            depth -= 1
        elif char == "," and depth == 0:
            parts.append((text[start:at], bare[start:at]))
            start = at + 1
    parts.append((text[start:], bare[start:]))
    return [(one.strip(), two) for one, two in parts if one.strip()]


def read_specifiers(text, bare):
    specs, meta = {}, {}
    for part, part_bare in split_commas(text, bare):
        name, equals, value = part.partition("=")
        name, value = name.strip().lower(), value.strip()
        if name == "meta" and value.startswith("("):
            inside = value[1:-1]
            for each, _ in split_commas(inside, blank(inside, keep_strings=False)):
                key, has_value, setting = each.partition("=")
                meta[key.strip().lower()] = setting.strip() if has_value else None
        else:
            specs[name] = value if equals else None
    return specs, meta


TYPE_MACRO = re.compile(r"^[ \t]*(UCLASS|USTRUCT|UENUM)[ \t]*\(", re.M)
MEMBER = re.compile(r"\b(UPROPERTY|UFUNCTION|GENERATED_BODY|GENERATED_UCLASS_BODY|GENERATED_USTRUCT_BODY)\s*\(|\b(public|protected|private)\s*:(?!:)|[{(]")
DELEGATE = re.compile(r"^[ \t]*DECLARE_DYNAMIC_(MULTICAST_)?DELEGATE\w*\s*\(\s*(?:\w+\s*,\s*)?(F\w+)", re.M)
CLASS_HEAD = re.compile(r"\s*(class|struct)\s+(?:(\w+_API)\s+)?(\w+)\s*(?:final\s*)?(?::\s*public\s+(\w+)[^{]*)?\{")
ENUM_HEAD = re.compile(r"\s*enum\s+(class\s+)?(\w+)\s*(?::\s*([\w:]+))?\s*\{")


def read_types(source, problem):
    for match in DELEGATE.finditer(source.bare):
        source.delegates[match.group(2)] = "multicast" if match.group(1) else "single"
    for match in TYPE_MACRO.finditer(source.bare):
        macro = match.group(1)
        opens = match.end() - 1
        closes = closing(source.bare, opens)
        specs, meta = read_specifiers(source.code[opens + 1:closes], source.bare[opens + 1:closes])
        line = source.line(match.start())
        rest = closes + 1
        if macro == "UENUM":
            head = ENUM_HEAD.match(source.bare, rest)
            if not head:
                problem(source, line, "UENUM(...) must be right above an enum, such as: enum class EName : uint8")
                continue
            source.types.append(Reflected("enum", head.group(2), line, "", specs, meta, "", source,
                                          underlying=head.group(3) or "", is_enum_class=bool(head.group(1))))
            continue
        head = CLASS_HEAD.match(source.bare, rest)
        if not head:
            problem(source, line, f"{macro}(...) must be right above a {'class' if macro == 'UCLASS' else 'struct'}.")
            continue
        found = Reflected(head.group(1), head.group(3), line, head.group(4) or "", specs, meta, head.group(2) or "", source)
        if (macro == "UCLASS") != (found.kind == "class"):
            problem(source, line, f"{found.name}: UCLASS goes above a class and USTRUCT above a struct.")
        body_opens = head.end() - 1
        body_closes = closing(source.bare, body_opens)
        found.bare_body = source.bare[body_opens + 1:body_closes]
        found.has_constructor = bool(re.search(rf"(?<![~\w]){found.name}\s*\(", found.bare_body))
        read_members(source, found, body_opens + 1, body_closes, problem)
        source.types.append(found)


def read_members(source, found, start, end, problem):
    access = "public" if found.kind == "struct" else "private"
    at = start
    while True:
        match = MEMBER.search(source.bare, at, end)
        if not match:
            return
        if match.group(2):
            access = match.group(2)
            at = match.end()
            continue
        if not match.group(1):      # a function's body or brackets: nothing to read in there
            at = closing(source.bare, match.start()) + 1
            continue
        line = source.line(match.start())
        opens = match.end() - 1
        closes = closing(source.bare, opens)
        if match.group(1).startswith("GENERATED"):
            found.body_line = found.body_line or line
            at = closes + 1
            continue
        specs, meta = read_specifiers(source.code[opens + 1:closes], source.bare[opens + 1:closes])
        # The declaration runs to the first ; or, for a function with its body in the header, the first {
        finish, depth = closes + 1, 0
        while finish < end:
            char = source.bare[finish]
            if char == "(":
                finish = closing(source.bare, finish)
            elif char == "{" and match.group(1) == "UFUNCTION":
                break
            elif char == "{":
                finish = closing(source.bare, finish)
            elif char == ";":
                break
            finish += 1
        text = " ".join(source.bare[closes + 1:finish].split())
        member = (read_property if match.group(1) == "UPROPERTY" else read_function)(text, line, access, specs, meta)
        if member is None:
            problem(source, line, f"{found.name}: couldn't read what this {match.group(1)} is above: {text[:60]}")
        else:
            found.members.append(member)
        at = closing(source.bare, finish) + 1 if finish < end and source.bare[finish] == "{" else finish + 1


def read_property(text, line, access, specs, meta):
    match = re.match(r"(?:mutable\s+)?(.*?[\w>*&])\s*\b(\w+)\s*(?:\[[^\]]*\])?\s*(?::\s*1)?\s*(=.*|\{.*\})?$", text)
    if not match:
        return None
    return Member("property", line, access, specs, meta, match.group(1).strip(), match.group(2), bool(match.group(3)))


def read_function(text, line, access, specs, meta):
    match = re.match(r"((?:\w+_API\s+|virtual\s+|static\s+|inline\s+|FORCEINLINE\s+)*)(.*?[\w>*&])\s*\b(\w+)\s*\((.*)\)\s*(.*)$", text)
    if not match:
        return None
    params = []
    if match.group(4).strip() not in ("", "void"):
        for each, _ in split_commas(match.group(4), match.group(4)):
            each = re.sub(r"UPARAM\s*\([^)]*\)\s*", "", each.partition("=")[0]).strip()
            named = re.match(r"(.*[\w>]\s*[*&]*|.*[*&])\s*\b(\w+)$", each)
            params.append((named.group(1).strip(), named.group(2)) if named and named.group(1).strip() not in ("const", "class", "struct", "enum") else (each, ""))
    return Member("function", line, access, specs, meta, match.group(2).strip(), match.group(3), params=params,
                  is_static="static" in match.group(1), is_const=bool(re.match(r"const\b", match.group(5))))


# ---- Part 1: the header tool's rules ----

def names_in(type_text):
    return [name for name in re.findall(r"[A-Za-z_]\w*(?:::\w+)*", type_text) if name not in ("const", "class", "struct", "enum")]


class Checker:
    def __init__(self, root):
        self.root = root
        self.problems = []
        self.modules = {}       # module name -> its folder
        self.headers = []       # headers with Unreal types in them
        self.others = []        # every other C++ file
        self.pasted = []        # the code in Data/row-structs.md

    def problem(self, source, line, text):
        where = source.shown if isinstance(source, Source) else str(source)
        self.problems.append(f"{where}:{line}: {text}" if line else f"{where}: {text}")

    def read(self):
        for build in sorted([*self.root.glob("Plugins/*/Source/*/*.Build.cs"), *self.root.glob("Source/*/*.Build.cs")]):
            self.modules[build.name.removesuffix(".Build.cs")] = build.parent
        for module, folder in self.modules.items():
            for path in sorted([*folder.rglob("*.h"), *folder.rglob("*.cpp")]):
                inside = path.relative_to(folder)
                include = "/".join(inside.parts[1:]) if inside.parts[0] in ("Public", "Private", "Classes") else inside.as_posix()
                self.add(Source(path.relative_to(self.root).as_posix(), include, module, path.read_text(encoding="utf-8")))
        self.read_pasted()
        for source in [*self.headers, *self.pasted]:
            read_types(source, self.problem)

    def add(self, source):
        reflected = source.include.endswith(".h") and re.search(r"^[ \t]*(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(", source.bare, re.M)
        (self.headers if reflected else self.others).append(source)

    def read_pasted(self):
        """The headers written out in Data/row-structs.md, each under a heading with its file name."""
        page = self.root / "Data/row-structs.md"
        if not page.exists():
            return
        text = page.read_text(encoding="utf-8")
        for heading in re.finditer(r"^## (\S+\.h)$", text, re.M):
            section_end = text.find("\n## ", heading.end())
            opens = text.find("```cpp\n", heading.end(), section_end if section_end > 0 else len(text))
            if opens < 0:
                continue
            start = opens + len("```cpp\n")
            code = text[start:text.find("\n```", start) + 1]
            self.pasted.append(Source("Data/row-structs.md", heading.group(1), "FeloniousActivity", code, text.count("\n", 0, start) + 1))

    def check_rules(self):
        sources = [*self.headers, *self.pasted]
        self.enums = {each.name: each for source in sources for each in source.types if each.kind == "enum"}
        self.structs = {each.name: each for source in sources for each in source.types if each.kind == "struct"}
        self.classes = {each.name: each for source in sources for each in source.types if each.kind == "class"}
        self.delegates = {name: kind for source in sources for name, kind in source.delegates.items()}
        for source in sources:
            self.check_header(source)
            for found in source.types:
                self.check_type(source, found)
        self.check_names(sources)
        for source in self.others:
            self.check_code(source)
        self.check_modules()

    def check_header(self, source):
        wanted = source.leaf.removesuffix(".h") + ".generated.h"
        generated = [(name, line) for name, line in source.includes if name.endswith(".generated.h")]
        if [name for name, _ in generated] != [wanted]:
            self.problem(source, generated[0][1] if generated else source.first_line,
                         f"a header with Unreal types must include \"{wanted}\", named after itself, exactly once.")
        elif source.includes[-1][0] != wanted:
            self.problem(source, source.includes[-1][1], f"\"{wanted}\" must be the last #include; move this one above it.")
        if not re.search(r"^#pragma once", source.bare, re.M):
            self.problem(source, source.first_line, "a header must start with #pragma once.")
        inside = []
        for number, text in enumerate(source.bare.split("\n"), source.first_line):
            condition = re.match(r"\s*#\s*(if|ifdef|ifndef)\b\s*(.*)", text)
            if condition:
                inside.append(condition.group(2).strip())
            elif re.match(r"\s*#\s*endif", text) and inside:
                inside.pop()
            elif re.match(r"\s*U(CLASS|STRUCT|ENUM|PROPERTY|FUNCTION)\s*\(", text) and any(each != "WITH_EDITORONLY_DATA" for each in inside):
                self.problem(source, number, f"the header tool doesn't allow Unreal types or properties inside #if {inside[-1]}.")

    def check_specifiers(self, source, line, macro, what, specs, meta):
        for name in specs:
            if name not in SPECIFIERS[macro]:
                self.problem(source, line, f"{what}: \"{name}\" isn't a {macro} setting Unreal knows. Check the spelling, or put it inside meta = (...).")
        for name, value in meta.items():
            if name in NUMBER_META and not re.fullmatch(r'"[-+]?\d+(\.\d+)?"', value or ""):
                self.problem(source, line, f"{what}: write {NUMBER_META[name]} as a number in quotes, such as {NUMBER_META[name]} = \"0\", not {value}.")
            if name in BOOL_META and value not in (None, "true", "false", '"true"', '"false"'):
                self.problem(source, line, f"{what}: {BOOL_META[name]} must be true or false.")

    def check_type(self, source, found):
        macro = {"class": "UCLASS", "struct": "USTRUCT", "enum": "UENUM"}[found.kind]
        self.check_specifiers(source, found.line, macro, found.name, found.specs, found.meta)
        if found.kind == "enum":
            if not found.name.startswith("E"):
                self.problem(source, found.line, f"{found.name}: an enum's name starts with E.")
            if not found.is_enum_class or found.underlying != "uint8":
                self.problem(source, found.line, f"{found.name}: write it as \"enum class {found.name} : uint8\"; Blueprints can use no other kind.")
            return
        if not found.body_line:
            self.problem(source, found.line, f"{found.name}: GENERATED_BODY() is missing. It goes first inside the brackets.")
        letter = "F" if found.kind == "struct" else "A" if self.is_actor(found) else "U"
        if not re.match(rf"{letter}[A-Z]", found.name):
            self.problem(source, found.line, f"{found.name}: the name must start with {letter}.")
        if found.api and found.api != f"{source.module.upper()}_API":
            self.problem(source, found.line, f"{found.name}: {found.api} belongs to another module; this one's is {source.module.upper()}_API.")
        properties = [each for each in found.members if each.kind == "property"]
        functions = [each for each in found.members if each.kind == "function"]
        for each in properties:
            self.check_property(source, found, each, functions)
        for each in functions:
            self.check_function(source, found, each, functions, properties)
        replicated = [each for each in properties if "replicated" in each.specs or "replicatedusing" in each.specs]
        if replicated and found.kind == "class":
            self.check_replication(source, found, replicated)

    def is_actor(self, found):
        base = found.base
        while base in self.classes:
            base = self.classes[base].base
        return base.startswith("A")

    def check_property(self, source, found, each, functions):
        what = f"{found.name}::{each.name}"
        self.check_specifiers(source, each.line, "UPROPERTY", what, each.specs, each.meta)
        if len(EDIT_SPECIFIERS & set(each.specs)) > 1:
            self.problem(source, each.line, f"{what}: pick one of the Edit... and Visible... settings, not two.")
        in_blueprints = {"blueprintreadonly", "blueprintreadwrite"} & set(each.specs)
        if len(in_blueprints) > 1:
            self.problem(source, each.line, f"{what}: BlueprintReadOnly and BlueprintReadWrite can't both be set.")
        if in_blueprints and each.access == "private" and "allowprivateaccess" not in each.meta:
            self.problem(source, each.line, f"{what}: a property Blueprints can read can't be private. Move it under protected: or public:.")
        self.check_value_type(source, each.line, what, each.type, bool(in_blueprints), found)
        if "blueprintassignable" in each.specs and self.delegates.get(each.type) != "multicast":
            self.problem(source, each.line, f"{what}: BlueprintAssignable is only for multicast delegates, and {each.type} isn't one declared here.")
        plain = each.type in NUMBERS or each.type in self.enums or each.type.endswith("*")
        if plain and not each.initialised and (found.kind == "struct" or each.type in NUMBERS):
            self.problem(source, each.line, f"{what}: give it a starting value, such as = 0. Without one it starts as whatever was in memory, and Unreal logs an error for a struct.")
        notify = each.specs.get("replicatedusing")
        if notify and notify not in {function.name for function in functions}:
            self.problem(source, each.line, f"{what}: ReplicatedUsing = {notify} needs a UFUNCTION called {notify} in the same class.")

    def check_value_type(self, source, line, what, type_text, in_blueprints, found):
        if "std::" in type_text:
            self.problem(source, line, f"{what}: Unreal can't use {type_text}. Use its own types here (FString, TArray, TMap).")
            return
        if type_text.endswith("&"):
            self.problem(source, line, f"{what}: a property can't be a reference.")
            return
        for name in names_in(type_text):
            known = (name in NUMBERS or name in CONTAINERS or name in UNREAL_TYPES or name in self.enums or name in self.structs
                     or name in self.classes or name in self.delegates)
            if not known:
                self.problem(source, line, f"{what}: {name} isn't a type the header tool can use here. It needs a USTRUCT, UENUM or UCLASS, or Unreal's own type (add that to UNREAL_TYPES in Tools/check-unreal.py).")
            elif in_blueprints and name in NUMBERS - BLUEPRINT_NUMBERS:
                self.problem(source, line, f"{what}: Blueprints can't use {name}. Use int32 or int64.")
            elif in_blueprints and (name in self.enums or name in self.structs):
                if "blueprinttype" not in (self.enums.get(name) or self.structs[name]).specs:
                    self.problem(source, line, f"{what}: {name} needs BlueprintType in its own brackets before a Blueprint can use it.")
            elif (name in self.classes or re.match(r"[UA][A-Z]", name)) and not re.search(rf"{name}\s*(\*|>)", type_text):
                self.problem(source, line, f"{what}: an object is held by pointer: TObjectPtr<{name}>.")

    def check_function(self, source, found, each, functions, properties):
        what = f"{found.name}::{each.name}"
        if found.kind == "struct":
            self.problem(source, each.line, f"{what}: a USTRUCT can't have a UFUNCTION. Take the UFUNCTION line off, or move the function to a class.")
            return
        self.check_specifiers(source, each.line, "UFUNCTION", what, each.specs, each.meta)
        if sum(other.name == each.name for other in functions) > 1 and [other for other in functions if other.name == each.name][0] is not each:
            self.problem(source, each.line, f"{what}: two UFUNCTIONs can't share a name.")
        exposed = {"blueprintcallable", "blueprintpure", "blueprintimplementableevent", "blueprintnativeevent"} & set(each.specs)
        if each.type != "void":
            self.check_value_type(source, each.line, f"{what}'s result", re.sub(r"^const\s+|\s*&$", "", each.type), bool(exposed), found)
        taken = {member.name.lower() for member in properties}
        base = found.base
        while base in self.classes:
            taken |= {member.name.lower() for member in self.classes[base].members if member.kind == "property"}
            base = self.classes[base].base
        taken |= BASE_PROPERTIES.get(base, set())
        for type_text, name in each.params:
            if not name:
                self.problem(source, each.line, f"{what}: every parameter needs a name ({type_text}).")
                continue
            if name.lower() in taken:
                self.problem(source, each.line, f"{what}: the parameter {name} has the same name as a property of the class, which the header tool refuses. Call it In{name}.")
            self.check_value_type(source, each.line, f"{what}'s {name}", re.sub(r"\s*&$", "", type_text), bool(exposed), found)
        rpc = {"server", "client", "netmulticast"} & set(each.specs)
        if rpc:
            if each.type != "void":
                self.problem(source, each.line, f"{what}: a function sent over the network can't return anything.")
            if len({"reliable", "unreliable"} & set(each.specs)) != 1:
                self.problem(source, each.line, f"{what}: a function sent over the network needs Reliable or Unreliable.")
            for type_text, name in each.params:
                if type_text.endswith("&") and not type_text.startswith("const"):
                    self.problem(source, each.line, f"{what}: {name} must be const, because nothing comes back over the network.")
        if rpc or "blueprintnativeevent" in each.specs:
            code = self.code_of(found)
            if code is not None and not re.search(rf"\b{found.name}::{each.name}_Implementation\s*\(", code):
                self.problem(source, each.line, f"{what}: write its code as {found.name}::{each.name}_Implementation in the .cpp.")
            if code is not None and re.search(rf"\b{found.name}::{each.name}\s*\([^;{{]*\)\s*(const\s*)?\{{", code):
                self.problem(source, each.line, f"{what}: Unreal writes this function itself. Yours goes in {each.name}_Implementation.")

    def code_of(self, found):
        """The .cpp text of the class's module, or None for code that is only written out in a page."""
        if found.header in self.pasted:
            return None
        return "\n".join(source.bare for source in self.others if source.module == found.header.module and source.include.endswith(".cpp"))

    def check_replication(self, source, found, replicated):
        if not re.search(r"\bGetLifetimeReplicatedProps\s*\(", found.bare_body):
            self.problem(source, found.line, f"{found.name}: a class with replicated properties must declare GetLifetimeReplicatedProps.")
        code = self.code_of(found)
        for each in replicated:
            if code is not None and not re.search(rf"\bDOREPLIFETIME\w*\s*\(\s*{found.name}\s*,\s*{each.name}\b", code):
                self.problem(source, each.line, f"{found.name}::{each.name}: list it in GetLifetimeReplicatedProps with DOREPLIFETIME, or it is never sent to players.")

    def check_names(self, sources):
        seen, files = {}, {}
        taken = {name[1:].lower() if name[0] != "E" else name.lower(): (name, whose) for name, whose in TAKEN_NAMES.items()}
        for source in sources:
            key = source.leaf.lower()
            if key in files:
                self.problem(source, source.first_line, f"two headers with Unreal types are called {source.leaf} (the other is {files[key]}). The header tool needs every one to be different.")
            files[key] = source.shown if source not in self.pasted else source.include
            for found in source.types:
                plain = found.name.lower() if found.kind == "enum" else found.name[1:].lower()
                if plain in seen:
                    self.problem(source, found.line, f"{found.name}: {seen[plain]} already has this name. The header tool ignores capitals and the first letter.")
                seen.setdefault(plain, f"{found.name} in {source.shown}")
                if plain in taken:
                    self.problem(source, found.line, f"{found.name}: too close to {taken[plain][0]}, which {taken[plain][1]} already uses. The header tool ignores capitals. Pick another name.")

    # ---- Part 2: the code files and the module ----

    def check_code(self, source):
        if source.include.endswith(".cpp") and source.includes:
            own = source.leaf.removesuffix(".cpp") + ".h"
            owns = [other.include for other in [*self.headers, *self.others] if other.leaf == own and other.module == source.module]
            if owns and source.includes[0][0] not in (*owns, own):
                self.problem(source, source.includes[0][1], f"the first #include must be the file's own header, \"{owns[0]}\". Unreal's build checks this.")
        if self.uses_unreal(source):
            for match in re.finditer(r"\busing\s+namespace\s+(\w+(?:::\w+)*)", source.bare):
                self.problem(source, source.line(match.start()),
                             f"\"using namespace {match.group(1)}\" beside Unreal's code: Unreal has thousands of global names, and one match stops the build with \"reference is ambiguous\". Write {match.group(1)}:: in front instead.")

    def uses_unreal(self, source):
        """Whether the file sees Unreal's headers, straight or through one of ours."""
        ours = {each.include: each for each in [*self.headers, *self.others] if each.module == source.module}
        waiting, seen = [source], set()
        while waiting:
            each = waiting.pop()
            if each in self.headers:
                return True
            for name, _ in each.includes:
                if name in ours and name not in seen:
                    seen.add(name)
                    waiting.append(ours[name])
                elif name not in ours and (self.stubs() / name).exists():
                    return True
        return False

    def stubs(self):
        return self.root / "Tools/unreal-stubs"

    def check_modules(self):
        for descriptor in sorted(self.root.glob("Plugins/*/*.uplugin")):
            shown = descriptor.relative_to(self.root).as_posix()
            try:
                plugin = json.loads(descriptor.read_text(encoding="utf-8"))
            except json.JSONDecodeError as error:
                self.problem(shown, error.lineno, f"isn't valid JSON: {error.msg}.")
                continue
            for module in plugin.get("Modules", []):
                name = module.get("Name", "")
                if self.modules.get(name, Path()) != descriptor.parent / "Source" / name:
                    self.problem(shown, 0, f"lists the module {name}, but Source/{name}/{name}.Build.cs isn't there.")
        shared = {source.include: source.module for source in [*self.headers, *self.others]}     # header -> which of our modules has it
        for name, folder in self.modules.items():
            build = folder / f"{name}.Build.cs"
            shown = build.relative_to(self.root).as_posix()
            rules = blank(build.read_text(encoding="utf-8"), keep_strings=True)
            if not re.search(rf"public\s+class\s+{name}\s*:\s*ModuleRules", rules) or not re.search(rf"public\s+{name}\s*\(\s*ReadOnlyTargetRules", rules):
                self.problem(shown, 0, f"the class and its constructor must both be called {name}, like the file.")
            code = [source for source in self.others if source.module == name and source.include.endswith(".cpp")]
            starts = [source.shown for source in code if re.search(rf"\bIMPLEMENT_(?:PRIMARY_GAME_|GAME_)?MODULE\s*\(\s*\w+\s*,\s*{name}\b", source.bare)]
            if code and len(starts) != 1:
                self.problem(shown, 0, f"exactly one .cpp must say IMPLEMENT_MODULE(..., {name}); {len(starts)} do.")
            listed = set(re.findall(r'"(\w+)"', rules))
            own = {source.include for source in [*self.headers, *self.others] if source.module == name}
            missing = defaultdict(list)
            for source in [*self.headers, *self.others]:
                if source.module != name:
                    continue
                for include, line in source.includes:
                    if include not in own and shared.get(include, name) not in listed | {name}:
                        missing[shared[include]].append(f"{source.shown}:{line} includes {include}")
                    stub = self.stubs() / include
                    if stub.exists():
                        home = re.search(r"^// Module: (\w+)", stub.read_text(encoding="utf-8"), re.M)
                        if home and home.group(1) not in listed:
                            missing[home.group(1)].append(f"{source.shown}:{line} includes {include}")
            for module, users in missing.items():
                self.problem(shown, 0, f"add \"{module}\" to the module names: {users[0]}.")


# ---- Part 3: compiling against the stand-ins ----

# What Unreal's build gives clang on Linux, as far as Epic's documents and forum answers say:
# all warnings on and treated as errors, hidden names (-Wshadow) and undefined #if names
# (-Wundef) included, no exceptions and no run-time type information.
FLAGS = ["-std=c++20", "-Wall", "-Werror", "-Wshadow", "-Wundef", "-Wdelete-non-virtual-dtor", "-Wenum-conversion",
         "-fno-exceptions", "-fno-rtti", "-fvisibility=hidden", "-ferror-limit=10",
         # The stand-ins have no code behind them, so these two would complain about every one.
         "-Wno-undefined-inline", "-Wno-undefined-internal"]


def generated_header(source):
    """What the header tool would write for this header, cut down to what a compiler checks."""
    stem = source.leaf.removesuffix(".h")
    file_id = f"FID_{stem}_h"
    lines = [f"// Written by Tools/check-unreal.py in place of Unreal's own {stem}.generated.h.", "#include \"UObject/ObjectMacros.h\"",
             f"#ifdef {stem.upper()}_generated_h", f"#error \"{stem}.generated.h already included, missing '#pragma once' in {stem}.h\"", "#endif",
             f"#define {stem.upper()}_generated_h"]
    for found in source.types:
        if found.kind == "enum":
            lines += [f"enum class {found.name} : uint8;", f"template <> UEnum* StaticEnum<{found.name}>();"]
            continue
        lines.append(f"{found.kind} {found.name};")
        # Line numbers inside a page count from the top of the page, so take the page's start off again.
        macro = f"#define {file_id}_{found.body_line - source.first_line + 1}_GENERATED_BODY"
        if found.kind == "struct":
            body = ["static UScriptStruct* StaticStruct();", f"typedef {found.base} Super;" if found.base else ""]
        else:
            replicated = [each.name for each in found.members if {"replicated", "replicatedusing"} & set(each.specs)]
            fields = [f"{name} = NETFIELD_REP_START + {index}" for index, name in enumerate(replicated)]
            last = f"NETFIELD_REP_START + {len(replicated) - 1}" if replicated else "static_cast<uint16>(Super::ENetFields_Private::NETFIELD_REP_END)"
            start = "static_cast<uint16>(static_cast<int32>(Super::ENetFields_Private::NETFIELD_REP_END) + 1)"
            body = ["public:", f"typedef {found.base} Super;", f"typedef {found.name} ThisClass;", "static UClass* StaticClass();",
                    f"virtual ~{found.name}();", f"{found.name}(const {found.name}&) = delete;", f"{found.name}& operator=(const {found.name}&) = delete;",
                    "" if found.has_constructor else f"{found.name}();",
                    f"enum class ENetFields_Private : uint16 {{ NETFIELD_REP_START = {start}, {', '.join([*fields, 'NETFIELD_REP_END = ' + last])} }};",
                    "static void KeepStandIn();"]
            for each in found.members:
                if each.kind == "function" and network_or_event(each) and not re.search(rf"\b{each.name}_Implementation\s*\(", found.bare_body):
                    body.append(f"virtual {each.type} {each.name}_Implementation({parameters(each)}){' const' if each.is_const else ''};")
            body.append("private:")
        lines.append(f"{macro} {' '.join(part for part in body if part)}")
    lines += ["#undef CURRENT_FILE_ID", f"#define CURRENT_FILE_ID {file_id}", ""]
    return "\n".join(lines)


def network_or_event(member):
    return bool({"server", "client", "netmulticast", "blueprintnativeevent"} & set(member.specs))


def parameters(member):
    return ", ".join(f"{type_text} {name}" for type_text, name in member.params)


def generated_code(source):
    """What the header tool would write beside the module: it uses every struct and function once."""
    lines = [f"#include \"{source.include}\"", ""]
    for found in source.types:
        if found.kind == "enum":
            lines.append(f"template <> UEnum* StaticEnum<{found.name}>() {{ return nullptr; }}")
        elif found.kind == "struct":
            lines += [f"UScriptStruct* {found.name}::StaticStruct() {{ return nullptr; }}",
                      f"void KeepStandIn_{found.name}();",
                      f"void KeepStandIn_{found.name}() {{ {found.name} One; {found.name} Two(One); One = Two; }}"]
        else:
            name = found.name
            lines += [f"UClass* {name}::StaticClass() {{ return nullptr; }}", f"{name}::~{name}() {{}}"]
            if not found.has_constructor:
                lines.append(f"{name}::{name}() {{}}")
            keep = []
            for each in found.members:
                if each.kind != "function":
                    continue
                written = f"{each.name}_Implementation" if network_or_event(each) else each.name
                if "blueprintimplementableevent" not in each.specs:
                    keep.append(f"::UnrealStandIn::Keep(&{name}::{written});")
                if network_or_event(each) or "blueprintimplementableevent" in each.specs:
                    result = "" if each.type == "void" else " return {};"
                    unused = " ".join(f"(void){param};" for _, param in each.params)
                    lines.append(f"{each.type} {name}::{each.name}({parameters(each)}){' const' if each.is_const else ''} {{ {unused}{result} }}")
            lines.append(f"void {name}::KeepStandIn() {{ {' '.join(keep)} }}")
    return "\n".join([*lines, ""])


def find_compiler():
    for name in [os.environ.get("CXX", ""), "clang++-20", "clang++-21", "clang++-19", "clang++-18", "clang++"]:
        if name and shutil.which(name):
            version = subprocess.run([name, "--version"], capture_output=True, text=True).stdout
            major = re.search(r"clang version (\d+)", version)
            if major and int(major.group(1)) >= 18:
                return name, version.splitlines()[0]
    return None, ""


def owner_of(symbol):
    """The class, namespace or plain function a linker name belongs to: UDataTable for "FRow* UDataTable::FindRow<FRow>(FName)"."""
    symbol = symbol.replace("(anonymous namespace)", "anonymous")
    depth, start = 0, 0
    for at, char in enumerate(symbol):
        if char == "(" and depth == 0:
            symbol = symbol[:at]
            break
        depth += (char in "<(") - (char in ">)")
        # "TObjectPtr<T>::operator T*" has a space in its own name.
        if char == " " and depth == 0 and not symbol[:at].endswith("::operator"):
            start = at + 1
    return re.match(r"[*&]*(\w*)", symbol[start:]).group(1)


class Compiler:
    def __init__(self, checker, folder):
        self.checker = checker
        self.folder = folder
        self.command, self.version = find_compiler()
        self.library = []
        self.precompiled = {}   # module name -> CoreMinimal.h compiled ahead with that module's settings
        self.made = {}          # (module, compiled file's name, shown name) -> the object, for each file that compiled
        self.kept = {}          # the same from a run over unchanged code, to use instead of compiling again

    def ready(self):
        if self.command is None:
            return False
        test = subprocess.run([self.command, "-stdlib=libc++", "-fsyntax-only", "-x", "c++", "-"], input="#include <string>\n", capture_output=True, text=True)
        # Unreal brings its own copy of libc++. Without it here, the system's library does most of the job.
        self.library = ["-stdlib=libc++"] if test.returncode == 0 else []
        return True

    def run(self, only=None):
        """Compiles every file, or those whose name is in only. Returns how many."""
        checker = self.checker
        jobs = []
        written = self.folder / "Generated"
        for source in [*checker.headers, *checker.pasted]:
            folder = written / source.module
            folder.mkdir(parents=True, exist_ok=True)
            stem = source.leaf.removesuffix(".h")
            (folder / f"{stem}.generated.h").write_text(generated_header(source), encoding="utf-8")
            (folder / f"{stem}.gen.cpp").write_text(generated_code(source), encoding="utf-8")
            if source in checker.pasted:
                target = self.folder / "Pasted" / source.include
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_text(source.text, encoding="utf-8")
            # The game's own module can use all of Unreal, far more than the stand-ins hold, so only plugins are
            # compiled. Its pasted structs are plain data and still are.
            if source in checker.pasted or checker.modules[source.module].is_relative_to(checker.root / "Plugins"):
                jobs.append((source.module, folder / f"{stem}.gen.cpp", source.shown, {source.shown, source.include}))
        for source in checker.others:
            if source.include.endswith(".cpp") and checker.modules[source.module].is_relative_to(checker.root / "Plugins"):
                jobs.append((source.module, checker.root / source.shown, source.shown, {source.shown}))
        jobs = [job for job in jobs if only is None or job[3] & only]
        keys = [(job[0], job[1].name, job[2]) for job in jobs]
        new = {key: job for key, job in zip(keys, jobs) if key not in self.kept}
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
            # Worth it only for a module with more than a couple of files to compile.
            list(pool.map(self.precompile, [module for module, files in Counter(key[0] for key in new).items() if files > 2]))
            compiled = dict(zip(new, pool.map(self.compile, new.values())))
        objects = [self.kept[key] if key in self.kept else compiled[key] for key in keys]
        self.made = {key: each for key, each in zip(keys, objects) if each}
        if only is None and all(objects):
            built = [(job[0], each) for job, each in zip(jobs, objects) if job[0] in checker.modules]
            self.check_written([each for _, each in built])
            self.check_shared(built)
        return len(jobs)

    def arguments(self, module):
        """The compiler and its settings for one module's files."""
        root = self.checker.root
        includes = ["-I", str(self.folder / "Generated" / module), "-isystem", str(root / "Tools/unreal-stubs")]
        for name, folder in self.checker.modules.items():
            includes += ["-I", str(folder / "Public"), *(["-I", str(folder / "Private")] if name == module else []), "-I", str(self.folder / "Generated" / name)]
        includes += ["-I", str(self.folder / "Pasted")]
        exports = [f"-D{name.upper()}_API=__attribute__((visibility(\"default\")))" for name in {*self.checker.modules, "FeloniousActivity"}]
        return [self.command, *FLAGS, *self.library, *exports, *includes]

    def precompile(self, module):
        """Compiles CoreMinimal.h, which every file is made to start with, once instead of once per file.
        Nothing else may go in: a header that a file didn't include itself would hide that its #include is missing."""
        folder = self.folder / "Precompiled"
        folder.mkdir(parents=True, exist_ok=True)
        empty, made = folder / f"{module}.h", folder / f"{module}.pch"
        empty.write_text("", encoding="utf-8")
        command = [*self.arguments(module), "-include", "CoreMinimal.h", "-x", "c++-header", str(empty), "-o", str(made)]
        # If it fails, each file reads CoreMinimal.h itself and reports what is wrong there.
        if subprocess.run(command, capture_output=True, cwd=self.checker.root).returncode == 0:
            self.precompiled[module] = made

    def compile(self, job):
        module, path, shown, _ = job
        root = self.checker.root
        made = self.folder / "Objects" / module / f"{path.stem}-{abs(hash(str(path)))}.o"
        made.parent.mkdir(parents=True, exist_ok=True)

        def clang(*first):
            return subprocess.run([*self.arguments(module), *first, "-c", str(path), "-o", str(made)], capture_output=True, text=True, cwd=root)

        ahead = self.precompiled.get(module)
        result = clang("-include-pch", str(ahead)) if ahead else None
        if result is None or result.returncode != 0:
            # The precompiled header is only there for speed. Whatever fails with it is compiled again the plain way, and
            # that is what gets reported: clang 18 with a newer libc++ calls good code wrong when the header is precompiled.
            result = clang("-include", "CoreMinimal.h")
            if ahead and result.returncode == 0:
                self.precompiled.pop(module, None)
        if result.returncode == 0:
            return made
        text = result.stderr.replace(str(root) + "/", "").replace(str(self.folder / "Pasted") + "/", "Data/row-structs.md, ")
        missing = re.search(r"fatal error: '([^']+)' file not found", text)
        if missing:
            text += f"  If {missing.group(1)} is one of Unreal's headers, add a stand-in for it to Tools/unreal-stubs/ (its README says how).\n"
        self.checker.problems.append(f"{shown} doesn't compile:\n" + "\n".join("      " + each for each in text.strip().splitlines()[:40]))
        return None

    def check_written(self, objects):
        """Finds our own functions that some file calls and no file contains: the linker's \"undefined symbol\"."""
        nm = shutil.which("nm") or shutil.which("llvm-nm-20") or shutil.which("llvm-nm")
        if not nm:
            return
        wanted, there = defaultdict(set), set()
        # One nm for every object: starting it once per file took far longer than the reading. -A puts the file on each line.
        listing = subprocess.run([nm, "-C", "-A", *map(str, objects)], capture_output=True, text=True).stdout
        for path, kind, name in re.findall(r"^(.+?\.o):(?: ?[0-9a-f]+)?\s+([A-Za-z]) (.+)$", listing, re.M):
            if kind == "U":
                wanted[name].add(Path(path).name.rsplit("-", 1)[0])
            else:
                there.add(name)
        ours = {found.name for source in self.checker.headers for found in source.types}
        for source in [*self.checker.headers, *self.checker.others]:
            ours |= set(re.findall(r"\bnamespace\s+(\w+)\s*\{", source.bare))
            ours |= set(re.findall(r"^\w+_API\s+[\w:<>*& ]+?\b(\w+)\s*\(", source.bare, re.M))
            ours |= set(re.findall(r"^class\s+\w+_API\s+(\w+)", source.bare, re.M))
        for name in sorted(set(wanted) - there):
            if owner_of(name) in ours:
                self.checker.problems.append(f"{name} is used (by {', '.join(sorted(wanted[name]))}) but no .cpp contains it. Unreal's linker would say \"undefined symbol\".")

    def check_shared(self, built):
        """Finds functions one module calls in another that the other keeps to itself. In the editor
        every module is a library of its own, and only what is marked with ..._API can be reached."""
        readelf = shutil.which("readelf") or shutil.which("llvm-readelf-20") or shutil.which("llvm-readelf")
        if not readelf:
            print("  - Skipped: whether one module calls what another keeps to itself. It needs readelf (sudo pacman -S binutils).")
            return
        wanted, kept = defaultdict(set), defaultdict(set)     # name -> the (module, file) pairs that call it; the modules that keep it
        there = defaultdict(set)                              # module -> every name it holds itself
        for module, each in built:
            listing = subprocess.run([readelf, "-sW", str(each)], capture_output=True, text=True).stdout
            for seen, place, name in re.findall(r"^\s*\d+: \S+\s+\S+\s+\S+\s+(?:GLOBAL|WEAK)\s+(\w+)\s+(\w+)\s+(\S+)$", listing, re.M):
                if place == "UND":
                    wanted[name].add((module, each.name.rsplit("-", 1)[0]))
                else:
                    there[module].add(name)
                    if seen == "HIDDEN":
                        kept[name].add(module)
        for name in sorted(set(wanted) & set(kept)):
            files = sorted(file for module, file in wanted[name] if name not in there[module])
            if files:
                filt = shutil.which("c++filt") or shutil.which("llvm-cxxfilt")
                shown = subprocess.run([filt, name], capture_output=True, text=True).stdout.strip() if filt else name
                owner = sorted(kept[name])[0]
                self.checker.problems.append(f"{shown} is used by {', '.join(files)}, but {owner} keeps it to itself. Unreal's linker would say \"undefined symbol\". "
                                             f"Put {owner.upper()}_API in front of it, or use something that already has it.")


# ---- Planted mistakes ----

SIM = "Plugins/FeloniousSim/Source/FeloniousSim"
TESTS = "Plugins/FeloniousSim/Source/FeloniousSimTests"
NEVER_WRITTEN = "no .cpp contains it"
KEPT_PRIVATE = "keeps it to itself"
# (what the mistake is, the file (in SIM unless it says otherwise), the text to change, what to change it to, words the report must contain)
PLANTED = [
    ("the generated.h include left out", "Public/Heat/HeatDataRows.h", '#include "HeatDataRows.generated.h"\n', "", "must include \"HeatDataRows.generated.h\""),
    ("an include below the generated.h", "Public/Growing/ProductBatchComponent.h", '#include "ProductBatchComponent.generated.h"\n', '#include "ProductBatchComponent.generated.h"\n#include "Engine/World.h"\n', "must be the last #include"),
    ("GENERATED_BODY left out", "Public/Heat/HeatDataRows.h", "struct FELONIOUSSIM_API FHeatLevelRow : public FTableRowBase\n{\n\tGENERATED_BODY()\n", "struct FELONIOUSSIM_API FHeatLevelRow : public FTableRowBase\n{\n", "GENERATED_BODY() is missing"),
    ("a struct without its F", "Public/Heat/HeatDataRows.h", "FHeatRulesRow :", "HeatRulesRow :", "must start with F"),
    ("an enum a Blueprint can't use", "Public/Growing/PlantDataRows.h", "enum class EPlantStage : uint8", "enum class EPlantStage : int32", "enum class EPlantStage : uint8"),
    ("a misspelled setting", "Public/Growing/PlantGrowthComponent.h", "BlueprintAuthorityOnly, Category = \"Plant\")\n\tvoid AddFeed", "BlueprintAuthOnly, Category = \"Plant\")\n\tvoid AddFeed", "isn't a UFUNCTION setting"),
    ("a parameter that hides a property", "Public/Growing/PlantGrowthComponent.h", "void AddFeed(float Amount)", "void AddFeed(float Look)", "same name as a property"),
    ("a parameter that hides a property of Unreal's", "Public/Growing/PlantGrowthComponent.h", "void AddFeed(float Amount)", "void AddFeed(float ComponentTags)", "same name as a property"),
    ("a standard library type in a UPROPERTY", "Public/Growing/PlantGrowthComponent.h", "\tFString SaveId;", "\tstd::string SaveId;", "Unreal can't use std::string"),
    ("a number type Blueprints don't have", "Public/Growing/PlantGrowthComponent.h", "void AdvanceGameHours(int32 Hours = 1)", "void AdvanceGameHours(uint32 Hours = 1)", "Blueprints can't use uint32"),
    ("a private property shown to Blueprints", "Public/Growing/PlantGrowthComponent.h", "protected:\n", "private:\n", "can't be private"),
    ("a notify function that isn't there", "Public/Growing/PlantGrowthComponent.h", "ReplicatedUsing = OnRep_Look", "ReplicatedUsing = OnRep_Plant", "needs a UFUNCTION called OnRep_Plant"),
    ("a replicated property that is never sent", "Private/Growing/ProductBatchComponent.cpp", "\tDOREPLIFETIME_WITH_PARAMS_FAST(UProductBatchComponent, View, Params);\n", "", "never sent to players"),
    ("a network function without Reliable", "Public/Economy/EconomyComponent.h", "NetMulticast, Reliable", "NetMulticast", "needs Reliable or Unreliable"),
    ("a network function written under the wrong name", "Private/Economy/EconomyComponent.cpp", "::MulticastEvents_Implementation(", "::MulticastEvents(", "MulticastEvents_Implementation"),
    ("two types with one name", "Public/Heat/HeatDataRows.h", "FHeatRulesRow :", "FCaseRulesRow :", "already has this name"),
    ("a name Unreal already uses", "Public/Growing/PlantDataRows.h", "enum class EProductGrade : uint8", "enum class ESoundGroup : uint8", "Pick another name"),
    ("a number setting without quotes", "Public/Economy/EconomyDataRows.h", 'ClampMin = "18"', "ClampMin = 18", "as a number in quotes"),
    ("a struct value with no starting value", "Public/Heat/HeatDataRows.h", "float HeatAdded = 0.f;", "float HeatAdded;", "give it a starting value"),
    ("using namespace beside Unreal", "Private/Heat/HeatDataRows.cpp", "\tconst int32 ProblemsBefore", "\tusing namespace HeatSim;\n\tconst int32 ProblemsBefore", "reference is ambiguous"),
    ("a module missing from the Build.cs", "FeloniousSim.Build.cs", '"NetCore",', "", 'add "NetCore"'),
    ("one of our own modules missing from the Build.cs", f"{TESTS}/FeloniousSimTests.Build.cs", '\t\t\t"FeloniousSim",\n', "", 'add "FeloniousSim"'),
    ("the wrong header first", "Private/Saving/SaveGameSubsystem.cpp", '#include "Saving/SaveGameSubsystem.h"\n\n#include "CoreGlobals.h"\n', '#include "CoreGlobals.h"\n#include "Saving/SaveGameSubsystem.h"\n', "must be the file's own header"),
    # From here on only the compiler can tell.
    ("an FString printed without its star", "Private/Growing/PlantGrowthComponent.cpp", 'TEXT("%s: %s"), *GetPathNameSafe(this), *Message)', 'TEXT("%s: %s"), *GetPathNameSafe(this), Message)', "put_a_star_before_an_FString"),
    ("a 64-bit number printed with %d", "Private/Economy/EconomyComponent.cpp", "EconomySim::DayOf(Memory.Minute), UTF8", "Memory.Minute, UTF8", "use_lld_for_int64"),
    ("UTF8_TO_TCHAR left out", "Private/Saving/SaveGameSubsystem.cpp", 'TEXT("Save: %s"), UTF8_TO_TCHAR(Note.c_str())', 'TEXT("Save: %s"), Note.c_str()', "wrap_text_in_UTF8_TO_TCHAR"),
    ("an argument missing from a message", "Private/Heat/HeatDataRows.cpp", 'TEXT("DT_HeatRules has no row %s"), *RulesRowName.ToString()', 'TEXT("DT_HeatRules has no row %s")', "more_percent_codes_than_arguments"),
    ("a local name that hides a member", "Private/Economy/EconomyComponent.cpp", "* MoneySection = Save->", "* Bills = Save->", "shadows"),
    ("two number types in FMath::Max", "Private/Economy/EconomyComponent.cpp", "FMath::Max<int64>(0, Cash)", "FMath::Max(0, Cash)", "call to 'Max' is ambiguous"),
    ("a forgotten include", "Private/Growing/PlantGrowthComponent.cpp", '#include "TimerManager.h"\n', "", "FTimerManager"),
    ("a model name that is one of Unreal's macros", "Private/Heat/HeatModel.cpp", "\tint DayOf(std::int64_t Minute)", "\tint check(int Value, int Other) { return Value + Other; }\n\tint DayOf(std::int64_t Minute)", "check"),
    # The last two need every file, because the function could be in any of them.
    ("a function that was never written", "Private/Heat/HeatModel.cpp", "\tint DayOf(std::int64_t Minute)", "\tint DayOfRun(std::int64_t Minute)", NEVER_WRITTEN),
    ("a function another module keeps to itself", f"{TESTS}/Private/Tests/TestRoom.cpp", "\t\tMoveLamp(Plant, Plant.GetLampStartNotch(StarterLamp()));", "\t\tif (PlantSim::IsUsableLamp(PlantSim::FLamp(), 80.f)) { MoveLamp(Plant, 11); }", KEPT_PRIVATE),
]


def self_test(kept=None):
    """Copies the code, breaks one thing in each copy, and makes sure every one is reported.
    kept: the objects of the code as it is, when it was compiled just before."""
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
        def copy_code(to):
            copy = Path(folder) / to
            for part in ["Plugins/FeloniousSim/Source", "Tools/unreal-stubs"]:
                shutil.copytree(ROOT / part, copy / part)
            shutil.copy(ROOT / "Plugins/FeloniousSim/FeloniousSim.uplugin", copy / "Plugins/FeloniousSim/FeloniousSim.uplugin")
            return copy

        # The two plants that only show when the whole program is put together each change one .cpp. No file includes a .cpp,
        # so every other object is the same as without the mistake: compile the code as it is once, and hand them the rest.
        if kept is None:
            unchanged = pool.submit(lambda: check(copy_code("unchanged"), Path(folder) / "unchanged-work")[1]).result
        else:
            unchanged = lambda: kept

        def plant(numbered):
            number, (what, name, old, new, expected) = numbered
            copy = copy_code(f"copy{number}")
            name = name if name.startswith("Plugins/") else f"{SIM}/{name}"
            path = copy / name
            text = path.read_text(encoding="utf-8")
            if old not in text:
                return f"Planting \"{what}\" needs this text in {name}, which has changed: {old.strip()[:70]}"
            path.write_text(text.replace(old, new, 1), encoding="utf-8")
            only, rest = {name}, None
            if expected in (NEVER_WRITTEN, KEPT_PRIVATE):
                only = None
                if name.endswith(".cpp"):
                    rest = {key: each for key, each in unchanged().items() if key[2] != name}
            problems = check(copy, Path(folder) / f"work{number}", only, rest)[0]
            if any(expected in problem for problem in problems):
                return None
            return f"Not caught: {what} ({name}). It should have said: {expected}"

        missed = [each for each in pool.map(plant, enumerate(PLANTED)) if each]
    for each in missed:
        print(f"  ✗ {each}")
    if missed:
        print(f"\n{len(missed)} of {len(PLANTED)} planted mistakes got through.")
        return 1
    print(f"  ✓ All {len(PLANTED)} planted mistakes were caught.")
    return 0


def check(root, work, only=None, kept=None):
    """The rules first; the compiler only when they pass, because it would repeat them in worse words.
    Returns the problems and the objects the compiler made (kept: ones to use as they are)."""
    checker = Checker(root)
    checker.read()
    checker.check_rules()
    compiler = Compiler(checker, work)
    compiler.kept = kept or {}
    if not checker.problems and compiler.ready():
        compiler.run(only)
    return checker.problems, compiler.made


def main():
    parser = argparse.ArgumentParser(description="Checks the Unreal-facing C++ without Unreal.")
    what = parser.add_mutually_exclusive_group()
    what.add_argument("--rules", action="store_true", help="only the header tool's rules, which need no compiler")
    what.add_argument("--self-test", action="store_true", help="plant mistakes and make sure each is caught")
    what.add_argument("--with-self-test", action="store_true", help="everything, then the self-test, which reuses what was just compiled")
    options = parser.parse_args()
    if options.self_test:
        if find_compiler()[0] is None:
            print("  ✗ The self-test needs clang++ 18 or newer.")
            return 1
        return self_test()

    checker = Checker(ROOT)
    checker.read()
    checker.check_rules()
    types = sum(len(source.types) for source in [*checker.headers, *checker.pasted])
    done = f"{types} Unreal types in {len(checker.headers) + len(checker.pasted)} headers follow the header tool's rules"
    with tempfile.TemporaryDirectory() as work:
        if not options.rules and not checker.problems:
            compiler = Compiler(checker, Path(work))
            if not compiler.ready():
                print("  ✗ No clang++ 18 or newer found. Install it (on CachyOS: sudo pacman -S clang) or use --rules.")
                return 1
            print(f"Compiling with {compiler.version}{'' if compiler.library else ' (without libc++, so a little less like Unreal)'}...")
            count = compiler.run()
            done += f", and {count} files compile against the stand-in headers"
        if checker.problems:
            for each in checker.problems:
                print(f"  ✗ {each}")
            print(f"\nFound {len(checker.problems)} problem(s) that could stop Unreal's build.")
            return 1
        print(f"  ✓ Unreal code: {done}.")
        # The objects are still there, so the self-test needn't compile the code as it is a second time.
        return self_test(compiler.made) if options.with_self_test else 0


if __name__ == "__main__":
    sys.exit(main())
