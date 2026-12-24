// Shared by the save stress tools (README.md): the data tables, a tree view of saved fields, and structure-aware mutation.
#pragma once

#include "CraftData.h"
#include "EconomyData.h"
#include "GearData.h"
#include "GrowRoomData.h"
#include "HaggleData.h"
#include "HeatData.h"
#include "PhonePlays.h"
#include "PlantData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "SaveTestStorage.h"
#include "SkillData.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeNotebook.h"
#include "Economy/EconomyModel.h"
#include "Economy/RegularsModel.h"
#include "Gear/GearModel.h"
#include "Growing/GrowProblems.h"
#include "Growing/PlantModel.h"
#include "Heat/HeatModel.h"
#include "Progression/SkillModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace Stress
{
	using SaveSim::FBytes;
	using SaveSim::FSection;
	using SaveSim::FSectionId;
	using SaveSim::FSections;

	inline std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	struct FTables
	{
		SimTest::FPlantData Plants = SimTest::LoadPlantData(Root() + "/Data/Growing");
		SimTest::FGrowRoomData Rooms = SimTest::LoadGrowRoomData(Root() + "/Data/Growing");
		PlantSim::FRoomRules RoomRules = PlantSim::PlayedRoomRules(Rooms.Room("Demo"), 4);
		PlantSim::FProblemRules GrowProblems = PlantSim::PlayedProblems(Rooms.Troubles, 4);
		SimTest::FEconomyData VersionOne = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
		SimTest::FEconomyData Remembering = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne", 3);
		SimTest::FCraftData Craft = SimTest::LoadCraftData(Root() + "/Data");
		SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
		SimTest::FSkillDataLoad Skills = SimTest::LoadSkillData(Root() + "/Data", "Hardcore", { 0, SkillSim::ERelease::Later }); // the row whose skills rust
		CraftSim::FRules CraftRules = Craft.RulesRow("VersionOne");
		CraftSim::FRules NotebookRules = CraftSim::NotebookInVersion(Craft.RulesFor("Demo", "Demo"), 4);
		CraftSim::FStep WeighStep = Craft.Recipe("Bag_Zip").Steps[0];
		float ScaleStep = SimTest::FCraftData::Number(Craft.Equipment, "Scale_Pocket", "EffectAmount");
		float SmellCut = SimTest::FCraftData::Number(Craft.Equipment, "Baggies_100", "SmellReductionPercent");
		SimTest::FGearData Gear = SimTest::LoadGearData(Root() + "/Data");
		GearSim::FWear ScaleWear = Gear.In("Scale_Pocket", 6); // in a version where scales drift

		FTables()
		{
			for (const auto* List : { &Plants.Problems, &Rooms.Problems, &VersionOne.Problems, &Remembering.Problems, &Craft.Problems, &Heat.Problems, &Skills.Problems, &Gear.Problems })
			{
				for (const std::string& Problem : *List)
				{
					std::fprintf(stderr, "TABLES: %s\n", Problem.c_str());
				}
				if (!List->empty())
				{
					std::abort();
				}
			}
			for (const std::string& Problem : SimTest::SaveTables().Problems)
			{
				std::fprintf(stderr, "TABLES: %s\n", Problem.c_str());
				std::abort();
			}
			if (!Remembering.Setup.Trust.bEnabled)
			{
				std::fprintf(stderr, "TABLES: regulars' memory isn't on\n");
				std::abort();
			}
			// With haggling on, which the demo's tables aren't yet, so its values get damaged too.
			Remembering.Setup.Haggle = SimTest::LoadHaggleData(Root() + "/Data", 3).Data;
			Remembering.Setup.Rules.bDiscountTries = true;
		}
	};

	inline const FTables& Tables()
	{
		static const FTables Loaded;
		return Loaded;
	}

	// ---- A saved section as a tree of fields ----

	struct FNode
	{
		std::uint16_t Tag = 0;
		std::uint8_t Type = 0;
		FBytes Raw;               // for anything but a whole object
		std::vector<FNode> Kids;  // for a whole object
		bool bObject = false;
	};

	inline bool ParseTree(const std::uint8_t* Data, std::size_t Size, std::vector<FNode>& Out, int Depth = 0)
	{
		std::size_t At = 0;
		while (At < Size)
		{
			if (Size - At < 7)
			{
				return false;
			}
			FNode Node;
			Node.Tag = static_cast<std::uint16_t>(Data[At] | (Data[At + 1] << 8));
			Node.Type = Data[At + 2];
			const std::uint32_t Length = static_cast<std::uint32_t>(Data[At + 3]) | (static_cast<std::uint32_t>(Data[At + 4]) << 8)
				| (static_cast<std::uint32_t>(Data[At + 5]) << 16) | (static_cast<std::uint32_t>(Data[At + 6]) << 24);
			At += 7;
			if (Length > Size - At)
			{
				return false;
			}
			if (Node.Type == 7 && Depth < 6 && ParseTree(Data + At, Length, Node.Kids, Depth + 1))
			{
				Node.bObject = true;
			}
			else
			{
				Node.Kids.clear();
				Node.Raw.assign(Data + At, Data + At + Length);
			}
			At += Length;
			Out.push_back(std::move(Node));
		}
		return true;
	}

	inline void PutTree(FBytes& Out, const std::vector<FNode>& Nodes)
	{
		for (const FNode& Node : Nodes)
		{
			FBytes Body;
			if (Node.bObject)
			{
				PutTree(Body, Node.Kids);
			}
			const FBytes& Bytes = Node.bObject ? Body : Node.Raw;
			const std::uint32_t Length = static_cast<std::uint32_t>(Bytes.size());
			for (std::uint8_t Byte : { static_cast<std::uint8_t>(Node.Tag), static_cast<std::uint8_t>(Node.Tag >> 8), Node.Type,
					static_cast<std::uint8_t>(Length), static_cast<std::uint8_t>(Length >> 8), static_cast<std::uint8_t>(Length >> 16), static_cast<std::uint8_t>(Length >> 24) })
			{
				Out.push_back(Byte);
			}
			Out.insert(Out.end(), Bytes.begin(), Bytes.end());
		}
	}

	struct FPlace
	{
		std::vector<FNode>* List;
		std::size_t Index;
	};

	inline void CollectPlaces(std::vector<FNode>& Nodes, std::vector<FPlace>& Out)
	{
		for (std::size_t Index = 0; Index < Nodes.size(); ++Index)
		{
			Out.push_back({ &Nodes, Index });
			CollectPlaces(Nodes[Index].Kids, Out);
		}
	}

	using FRng = std::minstd_rand;

	inline std::uint32_t Pick(FRng& Rng, std::uint32_t Count)
	{
		return Count == 0 ? 0 : static_cast<std::uint32_t>(Rng()) % Count;
	}

	template <typename T>
	FBytes Raw(T Value)
	{
		FBytes Out(sizeof(T));
		std::memcpy(Out.data(), &Value, sizeof(T));
		return Out;
	}

	inline std::int64_t AwkwardWhole(FRng& Rng, int Bits)
	{
		static const std::int64_t Values[] = { 0, 1, -1, 2, 3, 4, 5, 6, 7, 23, 24, 25, 60, 100, 1439, 1440, 10080, 511, 512, 513, 1000000, 1000000000,
			INT_MAX - 1, INT_MAX, static_cast<std::int64_t>(INT_MAX) + 1, INT_MIN, static_cast<std::int64_t>(INT_MAX) * 1440, static_cast<std::int64_t>(INT_MAX) * 1440 - 1,
			static_cast<std::int64_t>(INT_MAX) * 1440 + 1440, static_cast<std::int64_t>(UINT_MAX) * 1440, 0xFFFFFFFFll, 0x100000000ll,
			LLONG_MAX / 2, LLONG_MAX - 1440, LLONG_MAX - 1, LLONG_MAX, LLONG_MIN, LLONG_MIN + 1, 100000000000000ll, 1000000000000000ll };
		const std::int64_t Value = Values[Pick(Rng, sizeof(Values) / sizeof(Values[0]))];
		return Bits == 32 ? static_cast<std::int32_t>(std::clamp<std::int64_t>(Value, INT_MIN, INT_MAX)) : Value;
	}

	inline double AwkwardReal(FRng& Rng, bool bFloat)
	{
		static const double Values[] = { 0.0, -0.0, 1.0, -1.0, 0.5, 2.0, 100.0, 100.1, -100.0, 1e-45, 1e-38, 1e-30, 1e-10, 1e6, 1e9, 1e10, 1e18, 1e19, 1e30, 3.4e38, -3.4e38,
			1.7e308, -1.7e308, 4.9e-324, HUGE_VAL, -HUGE_VAL, NAN, 0.99999994, 1.0000001, 23.0, 24.0, 28.0, 3.5 };
		double Value = Values[Pick(Rng, sizeof(Values) / sizeof(Values[0]))];
		if (bFloat && std::isfinite(Value))
		{
			Value = std::clamp<double>(Value, -FLT_MAX, FLT_MAX);
		}
		return Value;
	}

	inline std::string AwkwardText(FRng& Rng)
	{
		static const std::vector<std::string> Values = []
		{
			std::vector<std::string> Out = { "", "?", "Home", "Eighth", "Gram", "Rent", "VersionOne", "FullDemo", "Demo", "ShortNotice", "SaleAtDoor", "SmellLeak", "FairWeight", "LightBag",
				"WarningEnding", "PatrolSlowsDown", std::string(300, 'x'), std::string("\0\xff\xfe", 3) };
			for (const EconomySim::FCustomer& Customer : Tables().Remembering.Setup.Customers) { Out.push_back(Customer.Name); }
			for (const EconomySim::FPackageSize& Size : Tables().Remembering.Setup.PackageSizes) { Out.push_back(Size.Name); }
			for (const char* Name : HeatSim::EventNames) { Out.push_back(Name); }
			for (const std::string& Name : Tables().Heat.LevelNames) { Out.push_back(Name); }
			for (int Index = 0; Index < PlantSim::ProblemCount; ++Index) { Out.push_back(PlantSim::ProblemName(static_cast<PlantSim::EProblem>(Index))); }
			for (const char* Name : SkillSim::SkillNames) { Out.push_back(Name); }
			for (const SkillSim::FSource& Source : Tables().Skills.Data.Sources) { Out.push_back(Source.Name); }
			// The names the later systems are saved by.
			const SimTest::FSaveTables& Later = SimTest::SaveTables();
			for (const std::string& Name : Later.Crew.HireNames) { Out.push_back(Name); }
			for (const std::string& Name : Later.RoadNames.Vehicles) { Out.push_back(Name); }
			const SaveSim::FCustodyNames& Arrest = Later.CustodyNames;
			for (const std::vector<std::string>* Rows : { &Arrest.Calls, &Arrest.Routes, &Arrest.Work, &Arrest.Lawyers, &Arrest.Ladder, &Arrest.Events })
			{
				Out.insert(Out.end(), Rows->begin(), Rows->end());
			}
			for (const LaunderingSim::FFrontType& Front : Later.Money.Setup.FrontTypes) { Out.push_back(Front.Name); }
			for (const auto& [Row, Wear] : SimTest::PlayGear::WearRows().Wear) { Out.push_back(Row); }
			for (const char* Name : CaseSim::EvidenceNames) { Out.push_back(Name); }
			for (const char* Name : CrewSim::RoleNames) { Out.push_back(Name); }
			for (const char* Name : CrewSim::StatusNames) { Out.push_back(Name); }
			for (const char* Name : RoadSim::ReasonNames) { Out.push_back(Name); }
			for (const char* Name : RoadSim::DeliveryNames) { Out.push_back(Name); }
			for (const char* Name : RoadSim::StepNames) { Out.push_back(Name); }
			for (const std::string& Name : Later.RivalNames.Blocks) { Out.push_back(Name); }
			for (const char* Name : RivalSim::StepNames) { Out.push_back(Name); }
			for (const char* Name : RivalSim::MoveNames) { Out.push_back(Name); }
			for (const char* Name : RivalSim::LevelNames) { Out.push_back(Name); }
			for (const std::string& Name : Later.Property.PlaceNames) { Out.push_back(Name); }
			for (const char* Name : PropertySim::HoldNames) { Out.push_back(Name); }
			for (const char* Name : PropertySim::RoomNames) { Out.push_back(Name); }
			for (const std::vector<std::string>* List : { &Later.FrontNames.Faults, &Later.FrontNames.Finds, &Later.FrontNames.News, &Later.FrontNames.Questions, &Later.FrontNames.Upgrades })
			{
				Out.insert(Out.end(), List->begin(), List->end());
			}
			for (const char* Name : FrontSim::WordsNames) { Out.push_back(Name); }
			for (const char* Name : FrontSim::VisitStepNames) { Out.push_back(Name); }
			for (const char* Name : FrontSim::AnsweredNames) { Out.push_back(Name); }
			for (const std::vector<std::string>* Rows : { &Later.DeputyNames.Leads, &Later.DeputyNames.Hides }) { Out.insert(Out.end(), Rows->begin(), Rows->end()); }
			for (const char* Name : DeputySim::PhaseNames) { Out.push_back(Name); }
			for (const char* Name : DeputySim::EndingNames) { Out.push_back(Name); }
			for (const char* Name : DeputySim::FindNames) { Out.push_back(Name); }
			for (int Event = 0; Event < EconomySim::TrustEventCount; ++Event) { Out.push_back(EconomySim::TrustEventName(static_cast<EconomySim::ETrustEvent>(Event))); }
			return Out;
		}();
		return Values[Pick(Rng, static_cast<std::uint32_t>(Values.size()))];
	}

	inline void SetAwkward(FNode& Node, FRng& Rng)
	{
		Node.Kids.clear();
		Node.bObject = false;
		switch (Node.Type)
		{
		case 1: Node.Raw = { static_cast<std::uint8_t>(Pick(Rng, 3)) }; break;
		case 2: Node.Raw = Raw(static_cast<std::int32_t>(AwkwardWhole(Rng, 32))); break;
		case 3: case 4: Node.Raw = Raw(AwkwardWhole(Rng, 64)); break;
		case 5: Node.Raw = Raw(static_cast<float>(AwkwardReal(Rng, true))); break;
		case 9: Node.Raw = Raw(AwkwardReal(Rng, false)); break;
		case 6: { const std::string Text = AwkwardText(Rng); Node.Raw.assign(Text.begin(), Text.end()); break; }
		case 8:
			if (Node.Raw.size() >= 4)
			{
				const std::size_t At = Pick(Rng, static_cast<std::uint32_t>(Node.Raw.size() / 4)) * 4;
				const FBytes One = Raw(static_cast<float>(AwkwardReal(Rng, true)));
				std::copy(One.begin(), One.end(), Node.Raw.begin() + static_cast<std::ptrdiff_t>(At));
			}
			break;
		default: Node.Raw = { 1, 2, 3 }; break;
		}
	}

	// A value number to put on a damaged value. Mostly the low ones, which every object has used
	// from the start; the rest from the blocks the save plan gives to new values
	// (docs/proposals/save-plan.md, "Value numbers").
	inline std::uint16_t AwkwardTag(FRng& Rng)
	{
		switch (Pick(Rng, 8))
		{
		case 0: return 100; // a list's place in a fixed row
		case 1: return static_cast<std::uint16_t>(150 + Pick(Rng, 50)); // 150 to 199, one value that fixes a bug
		case 2: return static_cast<std::uint16_t>(200 + Pick(Rng, 340)); // 200 to 539, the features' blocks and the pool
		case 3: return static_cast<std::uint16_t>(200 + 20 * Pick(Rng, 17)); // 200, 220 and so on: a block's first number
		default: return static_cast<std::uint16_t>(Pick(Rng, 36));
		}
	}

	// One change to a tree of fields.
	inline void MutateTree(std::vector<FNode>& Tree, FRng& Rng)
	{
		std::vector<FPlace> Places;
		CollectPlaces(Tree, Places);
		if (Places.empty())
		{
			FNode Node;
			Node.Tag = AwkwardTag(Rng);
			Node.Type = static_cast<std::uint8_t>(1 + Pick(Rng, 9));
			SetAwkward(Node, Rng);
			Tree.push_back(Node);
			return;
		}
		const FPlace Place = Places[Pick(Rng, static_cast<std::uint32_t>(Places.size()))];
		std::vector<FNode>& List = *Place.List;
		FNode& Node = List[Place.Index];
		switch (Pick(Rng, 14))
		{
		case 0: case 1: case 2: case 3: case 4:
			if (!Node.bObject)
			{
				SetAwkward(Node, Rng);
				break;
			}
			[[fallthrough]];
		case 5: // copy a value from another field of the same type
		{
			const FPlace Other = Places[Pick(Rng, static_cast<std::uint32_t>(Places.size()))];
			const FNode& From = (*Other.List)[Other.Index];
			if (From.Type == Node.Type && &From != &Node)
			{
				const FNode Copy = From;
				Node.Raw = Copy.Raw;
				Node.Kids = Copy.Kids;
				Node.bObject = Copy.bObject;
			}
			break;
		}
		case 6: // nudge a number by a little
			if (!Node.bObject && !Node.Raw.empty())
			{
				Node.Raw[Pick(Rng, static_cast<std::uint32_t>(Node.Raw.size()))] ^= static_cast<std::uint8_t>(1u << Pick(Rng, 8));
			}
			break;
		case 7: List.erase(List.begin() + static_cast<std::ptrdiff_t>(Place.Index)); break;
		case 8:
		{
			static const int Times[] = { 1, 1, 1, 2, 5, 30, 600 };
			const FNode Copy = Node;
			const int Count = Copy.Kids.size() > 20 ? 1 : Times[Pick(Rng, 7)];
			List.insert(List.begin() + static_cast<std::ptrdiff_t>(Place.Index), static_cast<std::size_t>(Count), Copy);
			break;
		}
		case 9: Node.Type = static_cast<std::uint8_t>(Pick(Rng, 12)); break;
		case 10: Node.Tag = AwkwardTag(Rng); break;
		case 11:
		{
			const std::size_t Other = Pick(Rng, static_cast<std::uint32_t>(List.size()));
			std::swap(List[Place.Index], List[Other]);
			break;
		}
		case 12: // a nested object whose bytes are cut or junk
			if (Node.bObject)
			{
				FBytes Body;
				PutTree(Body, Node.Kids);
				Node.bObject = false;
				Node.Kids.clear();
				Body.resize(Body.empty() ? 0 : Pick(Rng, static_cast<std::uint32_t>(Body.size())));
				Node.Raw = Body;
			}
			else
			{
				Node.Raw.resize(Pick(Rng, 12));
			}
			break;
		default:
		{
			FNode New;
			New.Tag = AwkwardTag(Rng);
			New.Type = static_cast<std::uint8_t>(1 + Pick(Rng, 9));
			SetAwkward(New, Rng);
			List.insert(List.begin() + static_cast<std::ptrdiff_t>(Place.Index), New);
			break;
		}
		}
	}

	inline void MutateSections(FSections& Sections, FRng& Rng)
	{
		if (Sections.empty())
		{
			return;
		}
		auto At = Sections.begin();
		std::advance(At, Pick(Rng, static_cast<std::uint32_t>(Sections.size())));
		const std::uint32_t What = Pick(Rng, 40);
		if (What == 0)
		{
			Sections.erase(At);
			return;
		}
		if (What == 1)
		{
			At->second.Version = static_cast<std::uint16_t>(Pick(Rng, 3));
			return;
		}
		if (What == 2) // another section's bytes under this one's type
		{
			auto Other = Sections.begin();
			std::advance(Other, Pick(Rng, static_cast<std::uint32_t>(Sections.size())));
			At->second.Payload = Other->second.Payload;
			return;
		}
		std::vector<FNode> Tree;
		if (!ParseTree(At->second.Payload.data(), At->second.Payload.size(), Tree))
		{
			if (!At->second.Payload.empty())
			{
				At->second.Payload[Pick(Rng, static_cast<std::uint32_t>(At->second.Payload.size()))] ^= static_cast<std::uint8_t>(1 + Pick(Rng, 255));
			}
			return;
		}
		const std::uint32_t Times = 1 + Pick(Rng, 4);
		for (std::uint32_t Index = 0; Index < Times; ++Index)
		{
			MutateTree(Tree, Rng);
		}
		FBytes Out;
		PutTree(Out, Tree);
		if (Out.size() < 200000)
		{
			At->second.Payload = Out;
		}
	}

	inline std::uint64_t HashOf(const std::uint8_t* Data, std::size_t Size)
	{
		std::uint64_t Hash = 1469598103934665603ull;
		for (std::size_t Index = 0; Index < Size; ++Index)
		{
			Hash = (Hash ^ Data[Index]) * 1099511628211ull;
		}
		return Hash;
	}

	inline FBytes ReadWhole(const std::string& Path)
	{
		std::ifstream In(Path, std::ios::binary);
		return FBytes((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
	}

	inline void WriteWhole(const std::string& Path, const FBytes& Bytes)
	{
		std::ofstream Out(Path, std::ios::binary);
		Out.write(reinterpret_cast<const char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size()));
	}

	// A finding: the first input for each kind is kept in $STRESS_OUT, and the count goes on.
	inline void Finding(const std::string& Key, const std::string& Detail, const std::uint8_t* Data, std::size_t Size)
	{
		static std::map<std::string, int> Seen;
		if (Seen[Key]++ != 0)
		{
			return;
		}
		const char* Folder = std::getenv("STRESS_OUT");
		const std::string Name = std::string(Folder ? Folder : ".") + "/" + Key;
		std::ifstream Before(Name + ".bin");
		if (!Before)
		{
			std::fprintf(stderr, "FINDING %s: %s\n", Key.c_str(), Detail.c_str());
			WriteWhole(Name + ".bin", FBytes(Data, Data + Size));
			std::ofstream(Name + ".txt") << Detail << "\n";
		}
	}
}
