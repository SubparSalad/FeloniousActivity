#!/usr/bin/env python3
"""Loads every data table with the game's own loaders, and says what they refuse.

Tools/check-data.py knows columns, values and links. The loaders in
Plugins/FeloniousSim/Tests/*Data.h, and the models' ValidateData and
ValidateSetup behind them, know rules that it doesn't. This builds a small
program that calls them all on Data/, so a table the game would refuse is
refused here too, without building and running every test.

The program is kept under Saved/, and built again only when a source file
changes. Without a C++ compiler there is nothing to build it with, so the
check is skipped with a note.

Usage: python3 Tools/check-loaders.py
"""

import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIM = ROOT / "Plugins/FeloniousSim"

PROGRAM = r"""
#include "CaseData.h"
#include "CashData.h"
#include "CraftData.h"
#include "CrewData.h"
#include "CustodyData.h"
#include "DeputyData.h"
#include "EconomyData.h"
#include "FrontData.h"
#include "GearData.h"
#include "GeneticsData.h"
#include "GrowRoomData.h"
#include "HallwayData.h"
#include "HeatData.h"
#include "LaunderingData.h"
#include "NerveData.h"
#include "PlantData.h"
#include "PreRollData.h"
#include "PropertyData.h"
#include "RecipeLearningData.h"
#include "RivalData.h"
#include "RoadData.h"
#include "SkillData.h"
#include "StashData.h"

#include <cstdio>
#include <set>

namespace
{
	std::set<std::string> Seen;

	// Several presets read the same tables, so each problem is printed once, with who found it first.
	void Say(const std::string& Loader, const std::vector<std::string>& Problems)
	{
		for (const std::string& Problem : Problems)
		{
			// Known and waited for: the electric bill isn't in the selling model yet. WholeGameTests
			// lets the same line through.
			if (Problem.find("bills by the unit") != std::string::npos)
			{
				continue;
			}
			if (Seen.insert(Problem).second)
			{
				std::printf("%s  [%s]\n", Problem.c_str(), Loader.c_str());
				std::fflush(stdout);
			}
		}
	}

	// The names in a table's first column.
	std::vector<std::string> Rows(const std::string& Path)
	{
		std::vector<std::string> Names;
		for (const std::vector<std::string>& Row : SimTest::ReadCsv(Path).Rows)
		{
			if (!Row.empty())
			{
				Names.push_back(Row[0]);
			}
		}
		return Names;
	}
}

int main(int, char** Arguments)
{
	using namespace SimTest;
	const std::string Data = Arguments[1];

	const FPlantData Plants = LoadPlantData(Data + "/Growing");
	Say("plants", Plants.Problems);
	Say("genetics", LoadGeneticsData(Data, Plants).Problems);
	Say("grow room", LoadGrowRoomData(Data + "/Growing").Problems);
	Say("crafting", LoadCraftData(Data).Problems);
	Say("recipes", LoadLearningData(Data).Problems);
	Say("gear", LoadGearData(Data).Problems);
	std::vector<std::string> Carryover;
	LoadCarryover(Data, Carryover);
	Say("skills carried over", Carryover);

	const std::vector<std::string> Presets = Rows(Data + "/Core/DT_GameRules.csv");
	if (Presets.empty())
	{
		Say("presets", { "Core/DT_GameRules.csv has no rows" });
	}
	for (const std::string& Preset : Presets)
	{
		const auto Of = [&Preset](const char* Loader) { return std::string(Loader) + ", " + Preset; };
		Say(Of("economy"), LoadEconomyData(Data, Preset).Problems);
		const FHallwayData Hallway = LoadHallwayData(Data, Preset);
		Say(Of("hallway"), Hallway.Problems);
		Say(Of("hallway rules"), HallwaySim::ValidateSetup(Hallway.Setup));
		const FLaunderingData Money = LoadLaunderingData(Data, Preset);
		Say(Of("money"), Money.Problems);
		Say(Of("fronts"), LoadFrontDataForPreset(Data, Preset, Money).Problems);
		Say(Of("heat"), LoadHeatData(Data, Preset).Problems);
		Say(Of("case"), LoadCaseDataForPreset(Data, Preset).Problems);
		Say(Of("crew"), LoadCrewDataForPreset(Data, Preset).Problems);
		Say(Of("road"), LoadRoadDataForPreset(Data, Preset).Problems);
		Say(Of("property"), LoadPropertyDataForPreset(Data, Preset).Problems);
		Say(Of("rivals"), LoadRivalDataForPreset(Data, Preset).Problems);
		Say(Of("skills"), LoadSkillDataForPreset(Data, Preset).Problems);
		Say(Of("stash"), LoadStashData(Data, Preset).Problems);
		Say(Of("nerve"), LoadNerveData(Data, Preset).Problems);
		Say(Of("cash"), LoadCashData(Data, Preset).Problems);
		Say(Of("pre-rolls"), LoadPreRollData(Data, Preset).Problems);
	}
	// Custody and the deputy are picked by their own rules row, not by a preset.
	for (const std::string& Row : Rows(Data + "/Custody/DT_CustodyRules.csv"))
	{
		Say("custody, " + Row, LoadCustodyData(Data, Row).Problems);
	}
	for (const std::string& Row : Rows(Data + "/Deputy/DT_DeputyRules.csv"))
	{
		Say("deputy, " + Row, LoadDeputyData(Data, Row).Problems);
	}
	return Seen.empty() ? 0 : 1;
}
"""

FLAGS = ["-std=c++20", "-O0", "-ffp-contract=off", "-w"]


def build(compiler):
    """The path of the checking program, building it first if its sources changed."""
    found = subprocess.run(
        ["bash", "-c", 'source "$1/Tools/sim-files.sh" && sim_models "$1"', "bash", str(ROOT)],
        check=True, capture_output=True, text=True).stdout.split()
    models = [SIM / "Source/FeloniousSim/Private" / f"{name}.cpp" for name in found]

    headers = sorted((SIM / "Source/FeloniousSim/Public").rglob("*.h")) + sorted((SIM / "Tests").glob("*.h"))
    version = subprocess.run([compiler, "--version"], capture_output=True, text=True).stdout
    key = hashlib.sha256("\0".join([compiler, version, *FLAGS, PROGRAM]).encode())
    for path in models + headers:
        key.update(str(path.relative_to(ROOT)).encode() + b"\0" + path.read_bytes() + b"\0")

    cache = ROOT / "Saved/CheckLoaders"
    program = cache / key.hexdigest()[:16]
    if program.exists():
        return program

    print("  Building the game's table loaders (only when their sources change)...", flush=True)
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=cache) as folder:
        main = Path(folder) / "main.cpp"
        main.write_text(PROGRAM)
        includes = ["-I", str(SIM / "Source/FeloniousSim/Public"), "-I", str(SIM / "Tests")]
        sources = [main, *models]
        objects = [Path(folder) / f"{number}.o" for number in range(len(sources))]

        def compile_one(source, target):
            return subprocess.run([compiler, *FLAGS, *includes, "-c", str(source), "-o", str(target)],
                                  capture_output=True, text=True)

        with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 1) as pool:
            results = list(pool.map(compile_one, sources, objects))
        linked = Path(folder) / "check-loaders"
        if all(result.returncode == 0 for result in results):
            results.append(subprocess.run([compiler, *map(str, objects), "-o", str(linked)],
                                          capture_output=True, text=True))
        failed = [result.stderr for result in results if result.returncode != 0]
        if failed:
            print(failed[0], file=sys.stderr)
            sys.exit("The table loaders didn't build (the compiler's message is above).")
        for old in cache.iterdir():
            if old.is_file():
                old.unlink()
        linked.replace(program)
    return program


def main():
    wanted = os.environ.get("CXX")
    candidates = [wanted] if wanted else ["c++", "g++", "clang++"]
    compiler = next((path for path in map(shutil.which, candidates) if path), None)
    if compiler is None:
        print("  - No C++ compiler, so the game's own table loaders weren't run (on CachyOS: sudo pacman -S --needed base-devel).")
        return 0

    result = subprocess.run([str(build(compiler)), str(ROOT / "Data")], capture_output=True, text=True)
    if result.returncode == 0:
        print("  ✓ The game's own loaders take every table.")
        return 0
    print("The game's own loaders refuse these tables:")
    for line in result.stdout.splitlines():
        print(f"  ✗ {line}")
    if result.returncode != 1:
        print(f"  ✗ A loader crashed (exit {result.returncode}) before it could say why. Run bash Tools/test-sim.sh.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
