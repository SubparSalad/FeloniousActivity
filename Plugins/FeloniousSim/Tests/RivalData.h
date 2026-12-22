// Reads the first rival crew's numbers for the tests: eight tables in Data/Rivals, the
// same files Unreal will import, for one row of DT_TurfRules, plus what each block's
// customers spend (Data/World/DT_Blocks) and how long an in-game day takes. Rows from a
// later release than the rules row's are left out, as the game will do, and so is a
// deal or a move only a later release can use.
//
// Every step, move, level and standing is matched to a name in RivalModel.h, so a typo in
// a table, or a new row for this release that the code doesn't know, fails the tests
// instead of quietly doing nothing in the game.

#pragma once

#include "CrewData.h" // the cell readers and the releases' names
#include "Rivals/RivalModel.h"

#include <string>
#include <vector>

namespace SimTest
{
	struct FRivalDataLoad
	{
		RivalSim::FData Data;
		std::string RulesRow;                // the DT_TurfRules row, or None
		std::string CrewName;                // the crew's DT_RivalCrews row
		std::vector<std::string> BlockNames; // DT_Blocks row names, by index into Data.Blocks
		std::vector<std::string> Problems;

		int BlockRow(const std::string& Name) const
		{
			for (size_t Index = 0; Index < BlockNames.size(); ++Index)
			{
				if (BlockNames[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	// RulesRow: the row of DT_TurfRules to play, such as Stage3. RealMinutesPerDay is how
	// long an in-game day takes (48 is the full game's, DT_Pacing's RealPace).
	inline FRivalDataLoad LoadRivalData(const std::string& DataFolder, const std::string& RulesRow, float RealMinutesPerDay = 48.f)
	{
		using namespace CrewDataDetail; // Read, FindRow and CentsCell
		using namespace RivalSim;
		FRivalDataLoad Load;
		Load.RulesRow = RulesRow;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable RulesTable = Read(DataFolder, "Rivals/DT_TurfRules.csv", Problems);
		const std::vector<std::string>* Found = FindRow(RulesTable, RulesRow);
		if (Found == nullptr)
		{
			Problems.push_back("DT_TurfRules.csv has no row " + RulesRow);
			return Load;
		}
		const std::string RulesWhere = "DT_TurfRules.csv row " + RulesRow;
		// "Later" is a release here and not in the case file's tables: after all the others.
		const auto ReleaseCell = [&Problems](const FCsvTable& Table, const std::vector<std::string>& Row, const char* Column, const std::string& Where)
		{
			return Cell(Table, Row, Column) == "Later" ? CaseSim::ReleaseCount
				: CaseNameCell(Table, Row, Column, CaseSim::ReleaseNames, CaseSim::ReleaseCount, "a release", Where, Problems, CaseSim::ReleaseCount);
		};
		const int Release = ReleaseCell(RulesTable, *Found, "Release", RulesWhere);
		const auto InUse = [Release](int RowRelease) { return RowRelease <= Release; };
		const auto Percent = [&Problems](const FCsvTable& Table, const std::vector<std::string>& Row, const char* Column, const std::string& Where)
		{
			float Value = 0.f;
			NumberCell(Table, Row, Column, Value, Where, Problems);
			return Value / 100.f;
		};
		FRules& Rules = Data.Rules;
		Rules.bEnabled = true;
		const auto Whole = [&](const char* Column) { return WholeCell(RulesTable, *Found, Column, RulesWhere, Problems); };
		const auto Number = [&](const char* Column, float& Out) { NumberCell(RulesTable, *Found, Column, Out, RulesWhere, Problems); };
		Rules.SalesWindowDays = Whole("SalesWindowDays");
		if (Cell(RulesTable, *Found, "FadeClock") != "InGame")
		{
			Problems.push_back(RulesWhere + ": the model only plays turf that fades on in-game days so far");
		}
		Rules.ShopAroundPerDay = Percent(RulesTable, *Found, "ShopAroundPercentPerDay", RulesWhere);
		Number("PricePower", Rules.PricePower);
		Number("ReliabilityPower", Rules.ReliabilityPower);
		Rules.ReachStart = Percent(RulesTable, *Found, "ReachStartPercent", RulesWhere);
		Rules.ReachDays = Whole("ReachDays");
		Number("StartingReliability", Rules.StartingReliability);
		Rules.RememberedVisits = Whole("RememberedVisits");
		Number("LoyalTrust", Rules.LoyalTrust);
		Rules.StrikesToLeave = Whole("StrikesToLeave");
		Rules.StrikeDays = Whole("StrikeDays");
		Rules.AwayDays = Whole("AwayDays");
		Rules.SecondChanceDays = Whole("SecondChanceDays");
		Rules.RespectShare = Percent(RulesTable, *Found, "RespectSharePercent", RulesWhere);
		Number("ToleratedSharePercent", Rules.ToleratedPercent);
		Number("ToleranceRisePointsPerWeek", Rules.ToleranceRisePerWeek);
		Number("GrudgePerPointPerDay", Rules.GrudgePerPointPerDay);
		Number("GrudgeFadePerDay", Rules.GrudgeFadePerDay);
		Number("RespectFadePerWeek", Rules.RespectFadePerWeek);
		Number("StepDownGrudge", Rules.StepDownGrudge);
		Rules.DecisionHour = Whole("DecisionHour");
		Rules.HostileMovesPerWeek = Whole("HostileMovesPerWeek");
		Rules.PlayersPerExtraMove = Whole("PlayersPerExtraMove");
		Rules.WarningSignDays = Whole("WarningSignDays");
		Rules.QuietMinutes = static_cast<FMinute>(std::llround(static_cast<double>(Whole("QuietMinutesAfterLoading")) * MinutesPerDay
			/ static_cast<double>(RealMinutesPerDay)));
		Number("SignatureTimes", Rules.SignatureTimes);
		Rules.FoldAfterBrokeDays = Whole("FoldAfterBrokeDays");

		const FCsvTable Steps = Read(DataFolder, "Rivals/DT_RivalSteps.csv", Problems);
		int LastStep = -1;
		for (const std::vector<std::string>& Row : Steps.Rows)
		{
			const std::string Where = "DT_RivalSteps.csv row " + Row[0];
			if (!InUse(ReleaseCell(Steps, Row, "Release", Where)))
			{
				continue;
			}
			const int Step = CaseSim::FindName(StepNames, StepCount, Row[0].c_str());
			if (Step < 0 || WholeCell(Steps, Row, "Order", Where, Problems) != Step)
			{
				Problems.push_back(Where + ": the rival model has no such step in this place");
				continue;
			}
			LastStep = std::max(LastStep, Step);
			FStepRow& Out = Data.Steps[Step];
			NumberCell(Steps, Row, "MinGrudge", Out.MinGrudge, Where, Problems);
			Out.MinDaysOnStepBefore = WholeCell(Steps, Row, "MinDaysOnStepBefore", Where, Problems);
			Out.bHostile = CaseBoolCell(Steps, Row, "bHostile", Where, Problems);
			Out.bActive = true;
		}
		// A step this release doesn't have yet counts as the last one it does.
		const auto StepCell = [&](const FCsvTable& Table, const std::vector<std::string>& Row, const char* Column, const std::string& Where)
		{
			const std::string Name = Cell(Table, Row, Column);
			if (FindRow(Steps, Name) == nullptr)
			{
				Problems.push_back(Where + ": " + Column + " " + Name + " is not a row of DT_RivalSteps");
			}
			const int Step = CaseSim::FindName(StepNames, StepCount, Name.c_str());
			return static_cast<EStep>(Step >= 0 ? Step : std::max(0, LastStep));
		};

		const FCsvTable Standing = Read(DataFolder, "Rivals/DT_RivalStanding.csv", Problems);
		for (const std::vector<std::string>& Row : Standing.Rows)
		{
			const std::string Where = "DT_RivalStanding.csv row " + Row[0];
			if (!InUse(ReleaseCell(Standing, Row, "Release", Where)))
			{
				continue;
			}
			const int Index = CaseSim::FindName(StandingNames, StandingCount, Row[0].c_str());
			if (Index < 0)
			{
				Problems.push_back(Where + ": the rival model doesn't know this one");
				continue;
			}
			FStandingRow& Out = Data.Standing[Index];
			NumberCell(Standing, Row, "GrudgeChange", Out.Grudge, Where, Problems);
			NumberCell(Standing, Row, "RespectChange", Out.Respect, Where, Problems);
			Out.EveryDays = WholeCell(Standing, Row, "EveryDays", Where, Problems);
			Out.bActive = true;
		}

		const FCsvTable Moves = Read(DataFolder, "Rivals/DT_RivalMoves.csv", Problems);
		for (const std::vector<std::string>& Row : Moves.Rows)
		{
			const std::string Where = "DT_RivalMoves.csv row " + Row[0];
			if (!InUse(ReleaseCell(Moves, Row, "Release", Where)))
			{
				continue;
			}
			const int Index = CaseSim::FindName(MoveNames, MoveCount, Row[0].c_str());
			if (Index < 0)
			{
				Problems.push_back(Where + ": the rival model has no move by this name");
				continue;
			}
			FMoveRow& Out = Data.Moves[Index];
			const std::string Who = Cell(Moves, Row, "Who");
			Out.bCrewCan = Who == "Rival" || Who == "Both";
			Out.bYouCan = Who == "Player" || Who == "Both";
			Out.MinStep = StepCell(Moves, Row, "MinStep", Where);
			Out.Cost = CentsCell(Moves, Row, "CostUSD", Where, Problems);
			Out.LastsDays = WholeCell(Moves, Row, "LastsDays", Where, Problems);
			Out.CooldownDays = WholeCell(Moves, Row, "CooldownDays", Where, Problems);
			Out.ReliabilityChange = Percent(Moves, Row, "ReliabilityChangePercent", Where);
			Out.ShareTaken = Percent(Moves, Row, "SharePointsTaken", Where);
			NumberCell(Moves, Row, "TraceChance", Out.TraceChance, Where, Problems);
			const std::string Traced = Cell(Moves, Row, "StandingIfTraced");
			if (Traced != "None")
			{
				const int What = CaseSim::FindName(StandingNames, StandingCount, Traced.c_str());
				Out.IfTraced = What >= 0 ? static_cast<EStanding>(What) : EStanding::Count;
				if (What < 0)
				{
					Problems.push_back(Where + ": the rival model doesn't know StandingIfTraced " + Traced);
				}
			}
			for (const char* const Later : { "PriceChangePercent", "DemandChangePercent", "VictimLosesPercent", "BlockHeat" })
			{
				float Value = 0.f;
				NumberCell(Moves, Row, Later, Value, Where, Problems);
				if (Value > 0.f || Value < 0.f)
				{
					Problems.push_back(Where + ": the rival model doesn't use " + Later + " yet");
				}
			}
			Out.bActive = true;
		}

		const FCsvTable Deals = Read(DataFolder, "Rivals/DT_RivalDeals.csv", Problems);
		for (const std::vector<std::string>& Row : Deals.Rows)
		{
			const std::string Where = "DT_RivalDeals.csv row " + Row[0];
			if (!InUse(ReleaseCell(Deals, Row, "Release", Where)))
			{
				continue;
			}
			if (Row[0] != "KeepYourSide" || CaseBoolCell(Deals, Row, "bPaysCrewTax", Where, Problems))
			{
				Problems.push_back(Where + ": the rival model only has the deal to keep to your side so far, with no tax");
				continue;
			}
			FDealRow& Out = Data.Deal;
			Out.FromStep = StepCell(Deals, Row, "FromStep", Where);
			NumberCell(Deals, Row, "MinRespect", Out.MinRespect, Where, Problems);
			NumberCell(Deals, Row, "MaxGrudge", Out.MaxGrudge, Where, Problems);
			NumberCell(Deals, Row, "ShareCapPercent", Out.CapPercent, Where, Problems);
			NumberCell(Deals, Row, "ShareCapSlackPercent", Out.SlackPercent, Where, Problems);
			Out.OverDays = WholeCell(Deals, Row, "OverCapDays", Where, Problems);
			Out.Upfront = CentsCell(Deals, Row, "UpfrontUSD", Where, Problems);
			Out.LastsDays = WholeCell(Deals, Row, "LastsDays", Where, Problems);
			NumberCell(Deals, Row, "GrudgeAtSigning", Out.GrudgeAtSigning, Where, Problems);
			NumberCell(Deals, Row, "GrudgePerDay", Out.GrudgePerDay, Where, Problems);
			NumberCell(Deals, Row, "RespectPerWeek", Out.RespectPerWeek, Where, Problems);
			NumberCell(Deals, Row, "BreakGrudge", Out.BreakGrudge, Where, Problems);
			NumberCell(Deals, Row, "BreakRespect", Out.BreakRespect, Where, Problems);
			Out.bNeedsSecondKey = CaseBoolCell(Deals, Row, "bNeedsSecondKey", Where, Problems);
			Out.bActive = true;
		}

		const FCsvTable Levels = Read(DataFolder, "Rivals/DT_TurfLevels.csv", Problems);
		for (const std::vector<std::string>& Row : Levels.Rows)
		{
			const std::string Where = "DT_TurfLevels.csv row " + Row[0];
			if (!InUse(ReleaseCell(Levels, Row, "Release", Where)))
			{
				continue;
			}
			const int Index = CaseSim::FindName(LevelNames, LevelCount, Row[0].c_str());
			if (Index < 0)
			{
				Problems.push_back(Where + ": the rival model has no level by this name");
				continue;
			}
			FLevelRow& Out = Data.Levels[Index];
			NumberCell(Levels, Row, "MinSharePercent", Out.MinPercent, Where, Problems);
			Out.NewcomersFirst = Percent(Levels, Row, "NewCustomersFirstPercent", Where);
			Out.PatrolShare = Percent(Levels, Row, "PatrolSharePercent", Where);
			Out.bActive = true;
		}

		const FCsvTable Crews = Read(DataFolder, "Rivals/DT_RivalCrews.csv", Problems);
		for (const std::vector<std::string>& Row : Crews.Rows)
		{
			const std::string Where = "DT_RivalCrews.csv row " + Row[0];
			if (!InUse(ReleaseCell(Crews, Row, "Release", Where)))
			{
				continue;
			}
			if (!Load.CrewName.empty() || !CaseBoolCell(Crews, Row, "bSellsProduct", Where, Problems))
			{
				Problems.push_back(Where + ": the rival model plays one crew that sells product so far");
				continue;
			}
			Load.CrewName = Row[0];
			FCrewRow& Out = Data.Crew;
			const int Signature = CaseSim::FindName(MoveNames, MoveCount, Cell(Crews, Row, "SignatureMove").c_str());
			Out.Signature = Signature >= 0 ? static_cast<EMove>(Signature) : EMove::Count;
			Out.MaxStep = StepCell(Crews, Row, "MaxStep", Where);
			NumberCell(Crews, Row, "PriceFactor", Out.PriceFactor, Where, Problems);
			NumberCell(Crews, Row, "Reliability", Out.Reliability, Where, Problems);
			Out.StartingCash = CentsCell(Crews, Row, "StartingCashUSD", Where, Problems);
			Out.Margin = Percent(Crews, Row, "MarginPercent", Where);
			Out.FixedCostPerWeek = CentsCell(Crews, Row, "FixedCostPerWeekUSD", Where, Problems);
			Out.Tribute = Percent(Crews, Row, "TributePercent", Where);
			NumberCell(Crews, Row, "GrudgeScale", Out.GrudgeScale, Where, Problems);
			NumberCell(Crews, Row, "Boldness", Out.Boldness, Where, Problems);
			NumberCell(Crews, Row, "KeepsWord", Out.KeepsWord, Where, Problems);
			Out.bActive = true;
		}

		const FCsvTable Town = Read(DataFolder, "World/DT_Blocks.csv", Problems);
		const FCsvTable Held = Read(DataFolder, "Rivals/DT_RivalBlocks.csv", Problems);
		for (const std::vector<std::string>& Row : Held.Rows)
		{
			const std::string Where = "DT_RivalBlocks.csv row " + Row[0];
			if (Cell(Held, Row, "Crew") != Load.CrewName || !InUse(ReleaseCell(Held, Row, "Release", Where)))
			{
				continue;
			}
			const std::string Name = Cell(Held, Row, "Block");
			const std::vector<std::string>* Block = FindRow(Town, Name);
			if (Block == nullptr || Data.BlockCount >= MaxBlocks)
			{
				Problems.push_back(Where + ": " + Name + " is not a row of DT_Blocks, or one more than the rival model allows");
				continue;
			}
			const std::string BlockWhere = "DT_Blocks.csv row " + Name;
			FBlockRow& Out = Data.Blocks[Data.BlockCount++];
			Load.BlockNames.push_back(Name);
			float CustomerShare = 0.f;
			NumberCell(Town, *Block, "CustomerShare", CustomerShare, BlockWhere, Problems);
			Out.Buyers = static_cast<float>(WholeCell(Town, *Block, "Residents", BlockWhere, Problems)) * CustomerShare;
			const FCents Each = CentsCell(Town, *Block, "SpendPerCustomerUSD", BlockWhere, Problems);
			Out.DemandPerWeek = static_cast<FCents>(std::llround(static_cast<double>(Out.Buyers) * static_cast<double>(Each)));
			Out.StartShare = Percent(Held, Row, "StartSharePercent", Where);
			Out.bHome = CaseBoolCell(Held, Row, "bHome", Where, Problems);
			Out.bWalkable = InUse(ReleaseCell(Town, *Block, "WalkRelease", BlockWhere));
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The rivals for one DT_GameRules preset, such as FullDemo, the way the game will switch
	// them: the DT_TurfRules row the preset's RivalRules column names, or none for None.
	inline FRivalDataLoad LoadRivalDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		FRivalDataLoad Load;
		const FCsvTable Game = CrewDataDetail::Read(DataFolder, "Core/DT_GameRules.csv", Load.Problems);
		const std::vector<std::string>* Row = CrewDataDetail::FindRow(Game, Preset);
		if (Row == nullptr)
		{
			Load.Problems.push_back("DT_GameRules.csv has no row " + Preset);
			return Load;
		}
		Load.RulesRow = Cell(Game, *Row, "RivalRules");
		if (Load.RulesRow.empty())
		{
			Load.Problems.push_back("DT_GameRules.csv has no RivalRules column");
		}
		else if (Load.RulesRow != "None")
		{
			float RealMinutes = 0.f;
			NumberCell(Game, *Row, "RealMinutesPerGameDay", RealMinutes, "DT_GameRules.csv row " + Preset, Load.Problems);
			return LoadRivalData(DataFolder, Load.RulesRow, RealMinutes);
		}
		return Load;
	}
}
