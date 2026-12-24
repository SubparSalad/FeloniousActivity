// Breeding on the page, steps P1 to P4 of docs/proposals/your-own-cross.md: seeds that take
// their chances, the close look at the joints, pulling a male, the pollen of one left in,
// the envelope her ripe seeds go in when she is cut, and planting out of it.
// The rules are the simulation's (Growing/StrainGenetics.h, ClosetPollen.h and CrossBook.h);
// this is what a player does with them.
//
// Nothing here tells a plant's sex before it has started to flower (rule 2).

#include "Game.h"

#include "Growing/ClosetPollen.h"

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

	bool FGame::JointShows(std::size_t Pot) const
	{
		const FRunPot& InPot = R.Pots[Pot];
		// A bought plant that flowers by age gets genes only when pollen reaches it (PollenHour), and that
		// must not be what starts to offer a close look.
		return HasLooseSeeds() && InPot.bPlanted && InPot.Genes.bHasGenome && InPot.Plant.Stage >= PlantSim::EStage::Flowering
			&& InPot.Plant.Stage != PlantSim::EStage::Dead
			&& (!InPot.Line.Own.Strain.empty() || SeedKind(InPot.Strain).Strain->FloweringType == PlantSim::EFloweringType::Photoperiod);
	}

	bool FGame::IsMalePlant(std::size_t Pot) const
	{
		return JointShows(Pot) && PlantSim::IsMale(R.Pots[Pot].Genes);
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

	void FGame::LookAtJoint(std::size_t Pot)
	{
		FRunPot& InPot = R.Pots[Pot];
		if (!InPot.bPlanted || !JointShows(Pot))
		{
			Refuse(InPot.bPlanted ? "NotFlowering" : "NothingPlanted");
			return;
		}
		if (InPot.bJointSeen)
		{
			return;
		}
		InPot.bJointSeen = true;
		// What he says about a male gives the answer away, so it waits for the look. Once a run.
		if (IsMalePlant(Pot) && !Texted("Plumber_Male_02"))
		{
			TextScene("Plumber_Male_02");
		}
		Saved();
	}

	void FGame::PullMale(std::size_t Pot)
	{
		FRunPot& InPot = R.Pots[Pot];
		if (!IsMalePlant(Pot))
		{
			Refuse(InPot.bPlanted ? "NotAMale" : "NothingPlanted");
			return;
		}
		StopPouring();
		InPot.bPlanted = false;
		InPot.bJointSeen = false;
		// The capful waits for another plant, if one is standing.
		R.bCapfulInCan = R.bCapfulInCan && std::any_of(R.Pots.begin(), R.Pots.end(), [](const FRunPot& Any) { return Any.bPlanted; });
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

	void FGame::MaleAfterHour(std::size_t Pot)
	{
		const FRunPot& InPot = R.Pots[Pot];
		// He opened and is still in the pot: that was the other answer.
		if (IsMalePlant(Pot) && InPot.bJointSeen && InPot.Plant.FlowerProgress >= W.GeneticsRules->PollenFromFlowerProgress
			&& Texted("Plumber_Male_02") && !Texted("Plumber_Male_04") && !Texted("Plumber_Male_05"))
		{
			TextScene("Plumber_Male_05");
		}
	}

	void FGame::KeepSeeds(FRunPot& InPot)
	{
		// Nothing comes of a plant with no ripe seeds, which is every plant no male reached.
		const int Lot = PlantSim::KeepSeeds(R.Book, InPot.Line, InPot.Strain, InPot.Genes, InPot.Plant, *W.GeneticsRules, W.Shelf);
		if (Lot != 0)
		{
			Cue(FJson().Object().Str("cue", "Seeds").Int("lot", Lot).Int("seeds", PlantSim::FindEnvelope(R.Book, Lot)->Seeds).Close().Text());
		}
	}

	void FGame::TipEnvelope(const std::string& Lot)
	{
		const auto Named = std::find_if(R.Book.Envelopes.begin(), R.Book.Envelopes.end(),
			[&Lot](const PlantSim::FEnvelope& Envelope) { return std::to_string(Envelope.Lot) == Lot; });
		if (Named == R.Book.Envelopes.end())
		{
			Refuse("NoEnvelope");
		}
		else if (PlantSim::EnvelopesOver(R.Book, W.Shelf) == 0)
		{
			Refuse("ShelfNotFull"); // nothing asks for one to go
		}
		else
		{
			PlantSim::TipOut(R.Book, Named->Lot);
			Saved();
		}
	}

	std::string FGame::StrainTitle(const std::string& Strain) const
	{
		if (PlantSim::FindCross(R.Book, Strain) == nullptr)
		{
			return SeedKind(Strain).DisplayName;
		}
		const std::string& Given = GivenName(Strain);
		return Given.empty() ? ParentsOf(Strain) : Given;
	}

	std::string FGame::ParentsOf(const std::string& Strain) const
	{
		const PlantSim::FCross* Cross = PlantSim::FindCross(R.Book, Strain);
		if (Cross == nullptr)
		{
			return std::string();
		}
		// A parent that is a cross goes by its name, or in brackets by its own parents.
		const auto Parent = [this](const std::string& Of)
		{
			return PlantSim::FindCross(R.Book, Of) != nullptr && GivenName(Of).empty() ? "(" + StrainTitle(Of) + ")" : StrainTitle(Of);
		};
		return Parent(Cross->Mother) + " x " + Parent(Cross->Father);
	}

	void FGame::BookFamily(const std::string& Product)
	{
		if (const PlantSim::FCross* Cross = PlantSim::FindCross(R.Book, Product))
		{
			R.Stickers.Bred(GivenName(Product), ParentsOf(Product), Cross->Newest);
		}
	}

	std::vector<FNamedProduct> FGame::BredHere() const
	{
		std::vector<FNamedProduct> Bred;
		for (const PlantSim::FCross& Cross : R.Book.Crosses)
		{
			if (!R.Stickers.bCounts && !GivenName(Cross.Key).empty())
			{
				Bred.push_back({ GivenName(Cross.Key), 0.f, ParentsOf(Cross.Key), Cross.Newest });
			}
		}
		return Bred;
	}

	void FGame::SowEnvelope(const std::string& Lot, std::size_t Pot)
	{
		const auto Named = std::find_if(R.Book.Envelopes.begin(), R.Book.Envelopes.end(),
			[&Lot](const PlantSim::FEnvelope& Envelope) { return std::to_string(Envelope.Lot) == Lot; });
		const bool bKnown = Named != R.Book.Envelopes.end() && W.KindOfStrain(Named->StrainRow) != nullptr && W.GeneticsRules != nullptr;
		Why = !bKnown ? "NoEnvelope" : R.Pots[Pot].bPlanted ? "AlreadyPlanted" : !R.Pots[Pot].bSoil ? "NeedsSoil" : "";
		PlantSim::FSownSeed Seed;
		if (!Why.empty())
		{
			return;
		}
		// Which plant it grows into was settled when the pollen landed (rule 9): the envelope only counts them off.
		if (!PlantSim::TakeSeed(R.Book, Named->Lot, W.Genetics.Line(Named->StrainRow), *W.GeneticsRules, W.Shelf, R.Seed, Seed))
		{
			Why = "ShelfFull"; // one has to be tipped out first
			return;
		}
		PlantIn(Pot, Seed.StrainRow, Seed.Genes, Seed.Line);
		Saved();
	}

	void FGame::PollenHour()
	{
		if (!HasLooseSeeds())
		{
			return; // breeding comes to a real run later (the Breeding slice)
		}
		// A packet's plant that flowers by age has no genes, and pollen needs some to land on. A packet's
		// genes express as its row, so she is the same plant; she keeps them only if she is seeded.
		std::vector<PlantSim::FPlantGenes> Bought(R.Pots.size());
		std::vector<PlantSim::FPotInAir> Air;
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			FRunPot& InPot = R.Pots[Index];
			if (!InPot.bPlanted)
			{
				continue;
			}
			if (!InPot.Genes.bHasGenome)
			{
				Bought[Index] = PlantSim::SeedFromStrain(W.Genetics.Line(InPot.Strain), *W.GeneticsRules, 0);
			}
			Air.push_back({ static_cast<int>(Index), 0, &InPot.Plant, InPot.Genes.bHasGenome ? &InPot.Genes : &Bought[Index] }); // one closet
		}
		FJson Pots;
		Pots.Array();
		std::string From;
		for (const PlantSim::FPollinated& Each : PlantSim::SpreadPollen(Air, *W.GeneticsRules))
		{
			FRunPot& Mother = R.Pots[static_cast<std::size_t>(Each.Pot)];
			const FRunPot& Father = R.Pots[static_cast<std::size_t>(Each.FatherPot)];
			if (!Mother.Genes.bHasGenome)
			{
				Mother.Genes = Bought[static_cast<std::size_t>(Each.Pot)];
			}
			PlantSim::PollenLanded(R.Book, Mother.Line, PlantSim::BredOf(Father.Line, Father.Strain));
			if (std::find(R.SeededNews.begin(), R.SeededNews.end(), Mother.Key) == R.SeededNews.end())
			{
				R.SeededNews.push_back(Mother.Key);
			}
			Pots.StrItem(Mother.Key);
			From = Father.Key;
		}
		if (!From.empty() && !R.bAsleep)
		{
			Cue(FJson().Object().Str("cue", "Pollen").Str("from", From).Raw("pots", Pots.Close().Text()).Close().Text());
		}
	}
}
