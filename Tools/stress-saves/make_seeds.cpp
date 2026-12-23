// Seeds for the fuzzers: the fixtures, and saves taken along a simulated run of each preset.
#include "exercise.h"

using namespace Stress;

int main(int, char** Args)
{
	const std::string Out = Args[1];
	const FTables& T = Tables();
	int Count = 0;
	const auto Keep = [&](const FSections& Sections) { WriteWhole(Out + "/seed" + std::to_string(Count++), SaveSim::EncodeSnapshot(Sections, 1)); };

	for (const bool bRemembering : { false, true })
	{
		const EconomySim::FSetup& Setup = bRemembering ? T.Remembering.Setup : T.VersionOne.Setup;
		for (std::uint32_t Seed = 1; Seed <= 4; ++Seed)
		{
			FRng Rng(Seed * 7919u);
			EconomySim::FEvents Events;
			EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, 480, Seed, Events);
			SaveSim::FPlantSave Pot;
			Pot.bHasPlant = true;
			Pot.StrainRow = "ShortNotice";
			Pot.RulesRow = "VersionOne";
			Pot.Plant = PlantSim::NewPlant(T.Plants.RulesRow(Pot.RulesRow));
			Pot.LampLightOutput = 1.f;
			Pot.LampBestDistanceCm = 60.f;
			Pot.LampBurnDistanceCm = 25.f;
			Pot.LampHeightAboveSoilCm = 90.f;
			Pot.bLampOn = true;
			SaveSim::FGrowRoomSave Closet{ "Demo", PlantSim::NewGrowRoom(T.RoomRules, T.GrowProblems) };
			SaveSim::FBatchSave Tray;
			SaveSim::FHeatSave Home;
			Home.RulesRow = "Demo";
			Home.Heat = HeatSim::NewHeat(T.Heat.Data, Seed);
			SaveSim::FPlayerSave Player;
			SaveSim::FScaleSave Scale;
			Scale.Random = CraftSim::SeededRandom(Seed);
			SaveSim::FBagsSave Shelf;
			SaveSim::FSuppliesSave Supplies;
			Supplies.Seeds["ShortNotice"] = 2;
			Supplies.Items["Baggies_100"] = 97;
			for (int Hour = 0; Hour < 24 * 16; ++Hour)
			{
				EconomySim::AdvanceTo(Economy, Setup, 480 + (Hour + 1) * 60, Events);
				const std::vector<EconomySim::FOrder> Open = Economy.Orders;
				for (const EconomySim::FOrder& Order : Open)
				{
					EconomySim::AnswerOrder(Economy, Setup, Order.Id, true, Events);
					if (Pick(Rng, 3) != 0)
					{
						EconomySim::FBag Bag;
						Bag.Safety = Pick(Rng, 3) == 0 ? 30.f : 100.f;
						Bag.Grams = Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams + 0.1f * static_cast<float>(Pick(Rng, 5));
						if (EconomySim::OfferBag(Economy, Setup, Order.Id, Bag, Events) == EconomySim::EOfferResult::Sold)
						{
							HeatSim::RecordSale(Home.Heat, T.Heat.Data, false);
							HeatSim::RecordVisitor(Home.Heat, T.Heat.Data, false);
						}
						if (Pick(Rng, 2) == 0) { EconomySim::AnswerHaggle(Economy, Setup, Order.Id, EconomySim::EHaggleAnswer::MeetInMiddle, Events); }
					}
				}
				HeatSim::FHourConditions Conditions;
				Conditions.SmellInHallway = Pot.bHasPlant ? 1.f : 0.f;
				Conditions.NoiseDb = 50.f;
				HeatSim::AdvanceGameHour(Home.Heat, T.Heat.Data, Conditions);
				if (Pot.bHasPlant)
				{
					const PlantSim::FRules& Rules = T.Plants.RulesRow(Pot.RulesRow);
					const PlantSim::FStrain& Strain = T.Plants.Strain(Pot.StrainRow);
					if (Pot.Plant.Water < 0.35f) { PlantSim::Water(Pot.Plant, Rules, 0.8f); }
					if (bRemembering) // the later runs grow in a closet with air, mold and pests
					{
						PlantSim::FRoomGear Gear;
						Gear.LampWatts = 75.f;
						Gear.bLampOn = true;
						PlantSim::FRoomPot InRoom;
						InRoom.Plant = &Pot.Plant;
						InRoom.Troubles = &Pot.Troubles;
						InRoom.Strain = &Strain;
						InRoom.Light = PlantSim::LightAtCanopy({ 1.f, 60.f, 25.f }, true, 60.f);
						PlantSim::AdvanceGrowRoom(Closet.Room, &InRoom, 1, Gear, Rules, T.RoomRules, T.GrowProblems);
						if (Hour == 100) { PlantSim::UseRemedy(T.Rooms.Remedy("StickyTraps"), Closet.Room, &Pot.Plant, &Pot.Troubles, T.RoomRules, T.GrowProblems); }
					}
					else
					{
						PlantSim::AdvanceGameHour(Pot.Plant, Strain, Rules, PlantSim::LightAtCanopy({ 1.f, 60.f, 25.f }, true, 60.f));
					}
					if (Pot.Plant.Stage == PlantSim::EStage::Ripe)
					{
						Tray.RulesRow = Pot.RulesRow;
						Tray.bHasBatch = PlantSim::Harvest(Pot.Plant, Strain, Rules, 0.9f, Tray.Batch);
						Pot.bHasPlant = false;
						Pot.Plant = PlantSim::FPlant();
						Pot.Troubles = PlantSim::FPlantTroubles();
					}
				}
				else if (Tray.bHasBatch)
				{
					PlantSim::AdvanceBatchGameHour(Tray.Batch, T.Plants.RulesRow(Tray.RulesRow), 1.f);
					CraftSim::AddToPan(Scale.Pan, Tray.Batch, T.CraftRules, CraftSim::EGrab::Pinch, Scale.Random);
					GearSim::UseOn(Scale.Gear, T.ScaleWear, EconomySim::DayOf(Economy.Minute));
					if (Hour % 5 == 0)
					{
						SaveSim::FBagSave Sealed;
						Sealed.ProductKey = "Product1";
						Sealed.PackagingRow = "Baggies_100";
						if (CraftSim::SealBag(Scale.Pan, Tray.Batch, T.Plants.RulesRow(Tray.RulesRow), T.WeighStep, 3.5f, T.ScaleStep, T.SmellCut, Sealed.Bag, GearSim::ScaleDrift(Scale.Gear, T.ScaleWear))) { Shelf.Bags.push_back(Sealed); }
					}
				}
				if (Pick(Rng, 3) == 0) { PracticeSomething(Player.Skills, T.Skills.Data, Economy.Minute, Rng); CraftSomething(Player.Notebook, Rng); }
				if (Hour % 29 == 0 || Hour == 24 * 16 - 1)
				{
					FSections All;
					All[{ SaveSim::Section::RunInfo, "" }] = SaveSim::WriteRunInfo({ bRemembering ? "FullDemo" : "VersionOne", "build 12" });
					All[{ SaveSim::Section::Clock, "" }] = SaveSim::WriteClock({ Economy.Minute });
					All[{ SaveSim::Section::Plant, "Pot1" }] = SaveSim::WritePlant(Pot);
					All[{ SaveSim::Section::Batch, "Tray1" }] = SaveSim::WriteBatch(Tray);
					if (bRemembering) { All[{ SaveSim::Section::GrowRoom, SaveSim::DemoGrowRoomSaveKey }] = SaveSim::WriteGrowRoom(Closet); }
					All[{ SaveSim::Section::Product, "Product1" }] = SaveSim::WriteProduct({ "Hallway Haze", "ShortNotice" });
					All[{ SaveSim::Section::Supplies, "" }] = SaveSim::WriteSupplies(Supplies);
					All[{ SaveSim::Section::Bags, "Shelf" }] = SaveSim::WriteBags(Shelf);
					All[{ SaveSim::Section::Scale, "Scale" }] = SaveSim::WriteScale(Scale);
					const SaveSim::FEconomySave Money = SaveSim::WriteEconomy(Economy, Setup);
					FSections Selling;
					for (const SaveSim::FChange& Change : SaveSim::EconomyChanges(Money)) { All[Change.Id] = Change.Section; Selling[Change.Id] = Change.Section; }
					All[{ SaveSim::Section::Heat, "Home" }] = SaveSim::WriteHeat(Home, T.Heat.LevelNames);
					All[{ SaveSim::Section::Player, SaveSim::SoloPlayerSaveKey }] = SaveSim::WritePlayer(Player, T.Skills.Data);
					Keep(All);
					// Small seeds, so the fuzzer can spend its time on one thing.
					Keep(Selling);
					for (const auto& [Id, Section] : All)
					{
						if (Id.Type < 30 || Id.Type > 33) { Keep({ { Id, Section } }); }
					}
				}
			}
		}
	}
	// The systems after version one, along a run of the scripts the save tests play, and one
	// example of everything they can hold.
	{
		using namespace SaveSim;
		const auto One = [&](std::uint16_t Type, const char* Key, const FSection& Section) { Keep({ { { Type, Key }, Section } }); };
		const auto Along = [&](std::uint16_t Type, const char* Key, auto Model, int Steps, auto&& Step, auto&& Write)
		{
			std::string Log;
			for (int Number = 1; Number <= Steps; ++Number)
			{
				Log.clear();
				Step(Model, Number, Log);
				if (Number % (Steps / 12) == 0) { One(Type, Key, Write(Model)); }
			}
		};
		const auto Bank = [](const LaunderingSim::FMoney& In) { return WriteBank(In, SimTest::PlayBank::Tables()); };
		const auto Crew = [](const CrewSim::FCrew& In) { return WriteCrew(In, SimTest::PlayCrew::Names()); };
		const auto Road = [](const RoadSim::FRoad& In) { return WriteRoad(In, SimTest::PlayRoad::Names()); };
		const auto Rivals = [](const RivalSim::FRivals& In) { return WriteRivals(In, SimTest::PlayRivals::Names()); };
		const auto Property = [](const PropertySim::FProperty& In) { return WriteProperty(In, SimTest::PlayProperty::Names()); };
		const auto Deputy = [](const DeputySim::FHour& In) { return WriteDeputy(In, SimTest::PlayDeputy::Names()); };
#define SIM_SEEDS(System) \
		Along(SimTest::SaveSystem::System::Kind, SimTest::SaveSystem::System::Key, SimTest::SaveSystem::System::Start(), 600, \
			&SimTest::SaveSystem::System::Step, &SimTest::SaveSystem::System::Write); \
		One(SimTest::SaveSystem::System::Kind, SimTest::SaveSystem::System::Key, SimTest::SaveSystem::System::Write(SimTest::SaveSystem::System::Example()));
		SIM_SAVE_SYSTEMS(SIM_SEEDS) // the systems with files of their own
#undef SIM_SEEDS
		Along(Section::Plant, "Pot1", SimTest::PlayPot::NewPot("ShortNotice"), 1800, &SimTest::PlayPot::Step, &WritePlant);
		Along(Section::Gear, DemoHomeSaveKey, FHomeGearSave(), 240, &SimTest::PlayGear::Step, &WriteHomeGear);
		Along(Section::Stash, FloorStashSaveKey, FStashSave(), 240, &SimTest::PlayStash::Step, &WriteStash);
		Along(Section::PreRolls, "Tray1", PreRollSim::FPile(), 240, &SimTest::PlayPreRolls::Step, &WritePreRolls);
		Along(Section::Day, "", FDaySave(), 600, &SimTest::PlayDay::Step, &WriteDay);
		Along(Section::Phone, "", PhoneSim::FLog(), 600, &SimTest::PlayPhone::Step, &WritePhone);
		Along(Section::Bricks, "", SimTest::PlayJar::FJar(), 600, &SimTest::PlayJar::Step, [](const SimTest::PlayJar::FJar& In) { return WriteBricks(In.Bricks); });
		Along(Section::Bank, SoloPlayerSaveKey, SimTest::PlayBank::Start(), 600, &SimTest::PlayBank::Step, Bank);
		Along(Section::Case, SoloPlayerSaveKey, SimTest::PlayCase::Start(), 1200, &SimTest::PlayCase::Step, &WriteCase);
		Along(Section::Crew, "", CrewSim::NewCrew(SimTest::PlayCrew::Tables(), 77, 420), 600, &SimTest::PlayCrew::Step, Crew);
		Along(Section::Road, "", RoadSim::NewRoad(SimTest::PlayRoad::Tables(), 11, 420), 1200, &SimTest::PlayRoad::Step, Road);
		const auto Arrest = [](const SimTest::PlayCustody::FArrest& In) { return WriteCustody(In.Custody, SimTest::PlayCustody::Names()); };
		Along(Section::Custody, SoloPlayerSaveKey, SimTest::PlayCustody::Start(), 1200, &SimTest::PlayCustody::Step, Arrest);
		Along(Section::Rivals, "", RivalSim::NewRivals(SimTest::PlayRivals::Tables(), 23, 420), 1200, &SimTest::PlayRivals::Step, Rivals);
		Along(Section::Property, "", SimTest::PlayProperty::Start(), 1200, &SimTest::PlayProperty::Step, Property);
		const auto Fronts = [](const SimTest::PlayFronts::FBusiness& In) { return WriteFronts(In.Fronts, SimTest::PlayFronts::Names()); };
		Along(Section::Fronts, SoloPlayerSaveKey, SimTest::PlayFronts::Start(), 1200, &SimTest::PlayFronts::Step, Fronts);
		Along(Section::Deputy, "", SimTest::PlayDeputy::Start(), 1200, &SimTest::PlayDeputy::Step, Deputy);
		namespace Sample = SimTest::SaveSample;
		One(Section::Plant, "Pot1", WritePlant(Sample::Pot()));
		One(Section::GrowRoom, DemoGrowRoomSaveKey, WriteGrowRoom(Sample::Closet()));
		One(Section::Player, SoloPlayerSaveKey, WritePlayer(Sample::Player(), Tables().Skills.Data));
		One(Section::Gear, DemoHomeSaveKey, WriteHomeGear(Sample::Gear()));
		One(Section::Stash, FloorStashSaveKey, WriteStash(Sample::Stash()));
		One(Section::PreRolls, "Tray1", WritePreRolls(Sample::PreRolls()));
		One(Section::Day, "", WriteDay(Sample::Day()));
		One(Section::Phone, "", WritePhone(Sample::Phone()));
		One(Section::Bricks, "", WriteBricks(Sample::Bricks()));
		One(Section::Bank, SoloPlayerSaveKey, Bank(Sample::Bank()));
		One(Section::Case, SoloPlayerSaveKey, WriteCase(Sample::Case()));
		One(Section::Crew, "", Crew(Sample::Crew()));
		One(Section::Custody, SoloPlayerSaveKey, WriteCustody(Sample::Custody(), SimTest::PlayCustody::Names()));
		One(Section::Road, "", Road(Sample::Road()));
		One(Section::Rivals, "", Rivals(Sample::Rivals()));
		One(Section::Property, "", Property(Sample::Property()));
		One(Section::Fronts, SoloPlayerSaveKey, Fronts(SimTest::PlayFronts::With(Sample::Fronts())));
		One(Section::Deputy, "", Deputy(Sample::Deputy()));
	}
	std::printf("%d seeds\n", Count);
	return 0;
}
