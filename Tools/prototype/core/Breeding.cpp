// Breeding on the page, steps P1 and P2 of docs/proposals/your-own-cross.md: seeds that take
// their chances, the close look at the joints, and pulling a male. The rules are the
// simulation's (Growing/StrainGenetics.h and CrossBook.h); this is what a player does with them.
//
// Nothing here tells a plant's sex before it has started to flower (rule 2).

#include "Game.h"

#include <algorithm>

namespace Proto
{
	bool FGame::HasLooseSeeds() const
	{
		return std::any_of(R.Seeds.begin(), R.Seeds.end(), [this](const auto& Each)
		{
			const FSeedKind* Kind = W.KindOfSeed(Each.first);
			return Kind != nullptr && Kind->bMixed;
		});
	}

	bool FGame::JointShows() const
	{
		const FRunPot& InPot = R.ThePot();
		return HasLooseSeeds() && InPot.bPlanted && InPot.Genes.bHasGenome && InPot.Plant.Stage >= PlantSim::EStage::Flowering
			&& InPot.Plant.Stage != PlantSim::EStage::Dead;
	}

	bool FGame::IsMalePlant() const
	{
		return JointShows() && PlantSim::IsMale(R.ThePot().Genes);
	}

	PlantSim::FPlantGenes FGame::LooseSeed(const FSeedKind& Kind)
	{
		const PlantSim::FStrainLine& Line = W.Genetics.Line(Kind.Row);
		PlantSim::FPlantGenes Genes = PlantSim::TakeLooseSeed(R.Book, Kind.Row, Line, *W.GeneticsRules, R.Seed);
		// The Sandbox may ask for one sex: the seeds that aren't it are thrown out, which half are.
		for (int Tries = 0; !R.WantedSex.empty() && PlantSim::IsMale(Genes) != (R.WantedSex == "male") && Tries < 64; ++Tries)
		{
			Genes = PlantSim::TakeLooseSeed(R.Book, Kind.Row, Line, *W.GeneticsRules, R.Seed);
		}
		R.WantedSex.clear();
		return Genes;
	}

	void FGame::GiveLooseSeeds()
	{
		if (R.Stickers.bCounts)
		{
			Refuse("NotSandbox");
			return;
		}
		if (HasLooseSeeds() || std::none_of(W.SeedKinds.begin(), W.SeedKinds.end(), [](const FSeedKind& Kind) { return Kind.bMixed; }))
		{
			Refuse("NoBreeding");
			return;
		}
		for (const FSeedKind& Kind : W.SeedKinds)
		{
			if (Kind.bMixed)
			{
				// Bag seed is what came free; a regular packet is a few seeds.
				R.Seeds[Kind.Row] = static_cast<std::int32_t>(W.Tune(Kind.Row == "Bagseed" ? "BreedingBagSeeds" : "BreedingRegularSeeds"));
			}
		}
		TextScene("Plumber_JarSeeds_01");
		Saved();
	}

	bool FGame::Texted(const char* Row) const
	{
		const auto Has = [Row](const FMessage& Message) { return Message.Said.Row == Row; };
		return std::any_of(R.Texts.begin(), R.Texts.end(), Has) || std::any_of(R.OnTheWay.begin(), R.OnTheWay.end(), Has);
	}

	// A line with choices has no next one: the scene goes on by what the player does, not by an answer.
	void FGame::TextScene(const std::string& Row)
	{
		std::size_t Steps = 0;
		for (const FSceneRow* Line = W.SceneRow(Row); Line != nullptr && Steps < W.Scenes.size(); Line = W.SceneRow(Line->Next), ++Steps)
		{
			FMessage Message;
			Message.Contact = Line->Speaker;
			Message.Said = Fill(Line->Name, Line->Line, FMention());
			Message.Minute = Now();
			Deliver(Message, false);
		}
	}

	void FGame::LookAtJoint()
	{
		if (!R.ThePot().bPlanted || !JointShows())
		{
			Refuse(R.ThePot().bPlanted ? "NotFlowering" : "NothingPlanted");
			return;
		}
		if (R.ThePot().bJointSeen)
		{
			return;
		}
		R.ThePot().bJointSeen = true;
		// What he says about a male gives the answer away, so it waits for the look. Once a run.
		if (IsMalePlant() && !Texted("Plumber_Male_02"))
		{
			TextScene("Plumber_Male_02");
		}
		Saved();
	}

	void FGame::PullMale()
	{
		if (!IsMalePlant())
		{
			Refuse(R.ThePot().bPlanted ? "NotAMale" : "NothingPlanted");
			return;
		}
		StopPouring();
		FRunPot& InPot = R.ThePot();
		InPot.bPlanted = false;
		InPot.bJointSeen = false;
		R.bCapfulInCan = false;
		InPot.Plant = PlantSim::FPlant();
		InPot.Genes = PlantSim::FPlantGenes();
		InPot.Line = PlantSim::FPlantLine();
		Log(SessionSim::PotCleared(InPot.Key));
		if (Texted("Plumber_Male_02") && !Texted("Plumber_Male_04") && !Texted("Plumber_Male_05"))
		{
			TextScene("Plumber_Male_04");
		}
		Saved();
	}

	void FGame::MaleAfterHour()
	{
		// He opened and is still in the pot: that was the other answer.
		if (IsMalePlant() && R.ThePot().bJointSeen && R.ThePot().Plant.FlowerProgress >= W.GeneticsRules->PollenFromFlowerProgress
			&& Texted("Plumber_Male_02") && !Texted("Plumber_Male_04") && !Texted("Plumber_Male_05"))
		{
			TextScene("Plumber_Male_05");
		}
	}
}
