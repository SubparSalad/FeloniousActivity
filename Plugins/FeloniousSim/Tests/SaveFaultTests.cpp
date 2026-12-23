// Tests for the moments when one step of saving goes wrong: a file another program holds
// can't be moved, the disk is full, or the save folder can't be written at all. Each test
// fails one named step and checks that nothing is lost, that the store says so, and that it
// tries again. Run them with: bash Tools/test-sim.sh
//
// SaveTests.cpp has the store's other tests, and SaveStressTests.cpp plays all of this at random.

#include "PlantData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace SaveSim;
using SimTest::FMemoryStorage;

namespace
{
	const std::string Snapshot = "Run.fasave";
	const std::string Next = "Run.fasave.next";
	const std::string Backup = "Run.fasave.backup";
	const std::string OtherCopy = "Run.fasave.other";
	const std::string OwnerFile = "Run.faowner";

	// A disk where the steps named in Failing go wrong, and every other step works.
	class FFaultyStorage : public FMemoryStorage
	{
	public:
		std::set<std::string> Failing;  // "write Run.fasave.next", "move Run.fasave.next", ...
		bool bHalfWritten = false;      // a write that fails still leaves its first few bytes
		bool bReadOnlyFolder = false;   // nothing in the folder can be changed

		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			if (!Fails("write " + Name))
			{
				return FMemoryStorage::Write(Name, Bytes);
			}
			if (bHalfWritten)
			{
				FMemoryStorage::Write(Name, FBytes(Bytes.begin(), Bytes.begin() + 3));
			}
			return false;
		}

		bool Append(const std::string& Name, const FBytes& Bytes) override { return !Fails("append " + Name) && FMemoryStorage::Append(Name, Bytes); }
		bool Rename(const std::string& From, const std::string& To) override { return !Fails("move " + From) && FMemoryStorage::Rename(From, To); }
		bool Remove(const std::string& Name) override { return !Fails("delete " + Name) && FMemoryStorage::Remove(Name); }

	private:
		bool Fails(const std::string& Step) const { return bReadOnlyFolder || Failing.count(Step) == 1; }
	};

	FSection Text(const std::string& Words)
	{
		FFieldWriter Writer;
		Writer.WriteString(1, Words);
		return FSection{ 1, Writer.TakeBytes() };
	}

	bool Holds(const FSections& Sections, const std::string& Key, const std::string& Words)
	{
		const auto It = Sections.find(FSectionId{ 200, Key });
		return It != Sections.end() && It->second == Text(Words);
	}

	// What one snapshot file holds, or nothing if it is missing or damaged.
	bool ReadSnapshot(const FMemoryStorage& Disk, const std::string& Name, FSections& OutSections)
	{
		OutSections.clear();
		std::uint64_t Sequence = 0;
		const auto File = Disk.Files.find(Name);
		return File != Disk.Files.end() && DecodeSnapshot(File->second, OutSections, Sequence) == EDecode::Ok;
	}

	std::string JournalName(const FMemoryStorage& Disk)
	{
		for (const auto& [Name, Bytes] : Disk.Files)
		{
			if (Name != Snapshot && Name != Next && Name != Backup && Name != OwnerFile)
			{
				return Name;
			}
		}
		return "";
	}

	// A save with $100 in the backup, $200 in the main file and the bag in the journal.
	void SaveThreeSteps(FMemoryStorage& Disk)
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(200, "Cash", Text("$100"));
		Store.Compact();
		Store.Put(200, "Cash", Text("$200"));
		Store.Compact();
		Store.Put(200, "Bag", Text("sealed"));
	}
}

SIM_TEST("a damaged main save file is never moved over the good backup")
{
	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	Disk.Files.at(Snapshot).back() ^= 0xFF;
	// The new save can't be moved into place, so the backup is still the only copy of its own.
	Disk.Failing = { "move " + Next };
	FSaveStore Store(Disk, "Run");
	const FLoadReport Report = Store.Load();
	EXPECT_TRUE(Report.bLoaded && !Report.bCanWrite && Report.SnapshotFile == Backup, "the backup loads, and the game says it can't save");
	FSections Sections;
	EXPECT_TRUE(ReadSnapshot(Disk, Backup, Sections) && Holds(Sections, "Cash", "$100"), "the backup is still whole after the start");
	Store.Compact();
	EXPECT_TRUE(ReadSnapshot(Disk, Backup, Sections) && Holds(Sections, "Cash", "$100"), "and after trying again");
	Disk.Failing.clear();
	EXPECT_TRUE(Store.Put(200, "Cash", Text("$150")), "once the file is let go of, the next change saves");
	EXPECT_TRUE(ReadSnapshot(Disk, Snapshot, Sections) && Holds(Sections, "Cash", "$150"), "in a whole new main file");
	EXPECT_TRUE(ReadSnapshot(Disk, Backup, Sections) && Holds(Sections, "Cash", "$100"), "with the good backup kept beside it");
}

SIM_TEST("whichever step of a tidy-up fails, it says so, nothing is lost, and the next change writes a whole new save")
{
	std::string Journal;
	{
		FMemoryStorage Disk;
		SaveThreeSteps(Disk);
		Journal = JournalName(Disk);
	}
	for (const std::string& Step : { "write " + Next, "move " + Snapshot, "move " + Next, "write " + Journal })
	{
		for (const bool bHalfWritten : { false, true })
		{
			const std::string What = "when it can't " + Step + (bHalfWritten ? " whole" : "");
			FFaultyStorage Disk;
			SaveThreeSteps(Disk);
			FSaveStore Store(Disk, "Run");
			Store.Load();
			Store.Put(200, "Scale", Text("bought"));

			Disk.bHalfWritten = bHalfWritten;
			Disk.Failing = { Step };
			EXPECT_TRUE(!Store.Compact(), What + ", it doesn't say the save is tidy");
			FMemoryStorage Restarted;
			Restarted.Files = Disk.Files;
			FSections Loaded = SimTest::Reopen(Restarted);
			EXPECT_TRUE(Loaded.size() == 3 && Holds(Loaded, "Scale", "bought"), What + ", a restart right then still has everything");

			Disk.Failing.clear();
			EXPECT_TRUE(Store.CanWrite() && Store.Put(200, "Lamp", Text("on")), What + ", the next change is saved");
			FSections Whole;
			EXPECT_TRUE(ReadSnapshot(Disk, Snapshot, Whole) && Whole == Store.All() && Whole.size() == 4, What + ", that change wrote a whole new main file");
			FLoadReport Report;
			Loaded = SimTest::Reopen(Disk, &Report);
			EXPECT_TRUE(Loaded == Whole && Report.Notes.empty(), What + ", the next start finds all of it with nothing to report");
		}
	}
}

SIM_TEST("a save folder that can't be written is reported, for a new save and for one that is already there")
{
	FFaultyStorage Empty;
	Empty.bReadOnlyFolder = true;
	FSaveStore New(Empty, "Run");
	const FLoadReport Fresh = New.Load();
	EXPECT_TRUE(Fresh.bLoaded && !Fresh.bFoundSave && !Fresh.bCanWrite, "a new save starts, and says it can't be written");
	EXPECT_TRUE(Fresh.Problem.find("progress won't be saved") != std::string::npos, "in words for the player: " + Fresh.Problem);
	EXPECT_TRUE(!New.Put(200, "Cash", Text("$60")), "a change isn't called saved");
	Empty.bReadOnlyFolder = false;
	EXPECT_TRUE(New.Put(200, "Lamp", Text("on")) && SimTest::Reopen(Empty).size() == 2, "once the folder can be written, both changes are saved");

	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	const auto Before = Disk.Files;
	Disk.bReadOnlyFolder = true;
	FSaveStore Store(Disk, "Run");
	const FLoadReport Report = Store.Load();
	EXPECT_TRUE(Report.bLoaded && Report.bFoundSave && !Report.bCanWrite, "a save that is there loads, and says it can't be written");
	EXPECT_TRUE(Report.Problem.find("new progress won't be saved") != std::string::npos, "in words for the player: " + Report.Problem);
	EXPECT_TRUE(Holds(Store.All(), "Cash", "$200") && Holds(Store.All(), "Bag", "sealed"), "with everything in it");
	EXPECT_TRUE(!Store.Put(200, "Lamp", Text("on")) && Disk.Files == Before, "a change isn't called saved, and the files are as they were");
}

SIM_TEST("the player is told what is wrong with the save, and no longer once it saves again")
{
	const auto Says = [](const FSaveStore& Store) { return std::string(ProblemRow(Store.Problem())); };

	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	const auto Good = Disk.Files;
	{
		FSaveStore Store(Disk, "Run");
		EXPECT_TRUE(Says(Store).empty(), "nothing is wrong before the save is asked for");
		Store.Load();
		EXPECT_TRUE(Says(Store).empty(), "nothing is wrong after a good load");

		// The disk fills up while playing. The game goes on, and the screens have to say so.
		Disk.bReadOnlyFolder = true;
		Store.Put(200, "Cash", Text("$300"));
		EXPECT_TRUE(Says(Store) == "Save_CantWrite", "a change that can't be written is a problem: " + Says(Store));
		Store.Put(200, "Cash", Text("$300"));
		EXPECT_TRUE(Says(Store) == "Save_CantWrite", "writing the same thing again, which costs nothing, doesn't hide it: " + Says(Store));
		Disk.bReadOnlyFolder = false;
		Store.Put(200, "Cash", Text("$310"));
		EXPECT_TRUE(Says(Store).empty(), "once a change is written, nothing is wrong: " + Says(Store));

		FSaveStore Second(Disk, "Run");
		Second.Load();
		Store.Put(200, "Cash", Text("$320"));
		EXPECT_TRUE(Says(Store) == "Save_OpenElsewhere" && Says(Second).empty(), "the copy that stopped saving says so: " + Says(Store));
	}

	const auto LoadedWith = [&Good, &Says](auto&& Change) {
		FFaultyStorage Broken;
		Broken.Files = Good;
		Change(Broken);
		FSaveStore Store(Broken, "Run");
		Store.Load();
		return Says(Store);
	};
	EXPECT_TRUE(LoadedWith([](FFaultyStorage& Broken) { Broken.bReadOnlyFolder = true; }) == "Save_CantWrite", "a folder that can't be written");
	EXPECT_TRUE(LoadedWith([](FFaultyStorage& Broken) {
		Broken.Files.at(Snapshot).back() ^= 0xFF;
		Broken.Files.at(Backup).back() ^= 0xFF;
	}) == "Save_Damaged", "no good copy left");

	FFaultyStorage Held;
	Held.Files = Good;
	FSaveStore Store(Held, "Run");
	Store.Load();
	Held.Failing = { "delete " + Snapshot };
	EXPECT_TRUE(!Store.DeleteSave() && Says(Store) == "Save_CantRead",
		"a save that couldn't be deleted saves nothing more, and says another program has it, not that the disk is full: " + Says(Store));
	Held.Failing.clear();
	EXPECT_TRUE(Store.DeleteSave() && Says(Store).empty(), "until it can: " + Says(Store));

	// The words themselves are in the table, where they can be translated.
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const SimTest::FCsvTable Words = SimTest::ReadCsv(std::string(Root ? Root : ".") + "/Data/UI/DT_ScreenText.csv");
	for (int Index = 1; Index < static_cast<int>(ESaveProblem::Count); ++Index)
	{
		const std::string Row = ProblemRow(static_cast<ESaveProblem>(Index));
		const bool bThere = std::any_of(Words.Rows.begin(), Words.Rows.end(), [&Row](const auto& Cells) { return Cells[0] == Row; });
		EXPECT_TRUE(!Row.empty() && bThere, "DT_ScreenText has the row '" + Row + "' for problem " + std::to_string(Index));
	}
}

SIM_TEST("a finished save that couldn't be moved into place yet is newer than the old main file, and is the one that loads")
{
	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.SetCompactAtJournalBytes(1); // so the change goes into a new snapshot, and not into the journal
		Disk.Failing = { "move " + Snapshot };
		Store.Put(200, "Cash", Text("$300"));
	}
	FSections Main;
	EXPECT_TRUE(ReadSnapshot(Disk, Snapshot, Main) && Holds(Main, "Cash", "$200"), "the old main file is still there, and still good");
	Disk.Failing.clear();
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.SnapshotFile == Next && Holds(Loaded, "Cash", "$300") && Holds(Loaded, "Bag", "sealed"), "the newer one loads");
}

SIM_TEST("changes the main save file already holds are passed over in the journal without a word about damage")
{
	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	const std::string Journal = JournalName(Disk);
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(200, "Cash", Text("$300"));
		Store.Put(200, "Cash", Text("$400"));
		Disk.Failing = { "write " + Journal }; // the new main file is in place, the old journal stays
		Store.Compact();
	}
	Disk.Failing.clear();
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Holds(Loaded, "Cash", "$400") && Report.JournalRecordsApplied == 0, "nothing is played twice");
	EXPECT_TRUE(Report.Notes.empty() && Report.SnapshotFile == Snapshot, "and nothing is called damaged: " + (Report.Notes.empty() ? "" : Report.Notes[0]));
}

SIM_TEST("a deleted save starts from nothing, and still notices when a second copy of the game opens it")
{
	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	Disk.Failing = { "write " + OwnerFile }; // this copy can't leave its mark until the save is deleted
	FSaveStore First(Disk, "Run");
	First.Load();
	Disk.Failing.clear();
	EXPECT_TRUE(First.DeleteSave() && First.All().empty() && First.LastSequence() == 0, "the new run starts empty, with its changes counted from one");
	EXPECT_TRUE(First.Put(200, "Cash", Text("$60")), "and saves");

	FSaveStore Second(Disk, "Run");
	EXPECT_TRUE(Second.Load().bCanWrite && Holds(Second.All(), "Cash", "$60"), "a second copy of the game opens it");
	const auto Before = Disk.Files;
	EXPECT_TRUE(!First.Put(200, "Cash", Text("$0")) && First.OpenedElsewhere() && Disk.Files == Before, "the first one notices, and stops writing");
}

SIM_TEST("a file that doesn't start the way a save does is damaged, whatever the rest of it says")
{
	constexpr std::size_t HeaderSize = 8; // four letters, the format version and the kind of file
	FMemoryStorage Disk;
	SaveThreeSteps(Disk);
	const std::string Journal = JournalName(Disk);
	const auto Whole = Disk.Files;

	// The journal's first bytes have no checksum of their own, so each of them is looked at.
	for (std::size_t At = 0; At < HeaderSize; ++At)
	{
		for (const std::uint8_t Byte : { 0, 1, 2, 255 })
		{
			Disk.Files = Whole;
			if (Disk.Files.at(Journal)[At] == Byte)
			{
				continue;
			}
			Disk.Files.at(Journal)[At] = Byte;
			FLoadReport Report;
			const FSections Loaded = SimTest::Reopen(Disk, &Report);
			const std::string Where = "byte " + std::to_string(At) + " of the journal as " + std::to_string(Byte);
			EXPECT_TRUE(Report.bLoaded && Report.JournalRecordsApplied == 0 && Report.JournalBytesDropped == Whole.at(Journal).size(), Where + ": it isn't read");
			EXPECT_TRUE(Loaded.size() == 1 && Holds(Loaded, "Cash", "$200") && Report.Notes.size() == 1, Where + ": the main file is used alone, and the report says so");
		}
	}

	// A snapshot is checked whole, so here the checksum is made right again after the change.
	for (std::size_t At = 0; At < HeaderSize; ++At)
	{
		FBytes Bytes = Whole.at(Snapshot);
		const bool bVersion = At == 4 || At == 5;
		Bytes[At] = bVersion ? 0 : static_cast<std::uint8_t>(Bytes[At] ^ 0xFF); // no format has ever had the number 0
		const std::uint32_t Checksum = Crc32(Bytes.data(), Bytes.size() - 4);
		for (std::size_t Index = 0; Index < 4; ++Index)
		{
			Bytes[Bytes.size() - 4 + Index] = static_cast<std::uint8_t>(Checksum >> (8 * Index));
		}
		FSections Sections;
		std::uint64_t Sequence = 0;
		const bool bSame = Bytes == Whole.at(Snapshot); // the high byte of the version is 0 already
		EXPECT_TRUE(DecodeSnapshot(Bytes, Sections, Sequence) == (bSame ? EDecode::Ok : EDecode::Damaged), "byte " + std::to_string(At) + " of the main file");
	}
}

// ---- What the game says about damage, and what it keeps ----

namespace
{
	// $200 in the main file, and this many changes after it in the journal: a bag each.
	void SaveManyBags(FMemoryStorage& Disk, int Bags)
	{
		SaveThreeSteps(Disk);
		FSaveStore Store(Disk, "Run");
		Store.Load();
		for (int Bag = 1; Bag <= Bags; ++Bag)
		{
			Store.Put(200, "Bag" + std::to_string(Bag), Text("sealed"));
		}
	}

	// Where each record of a journal starts, and one more for where the last one ends.
	std::vector<std::size_t> RecordStarts(const FBytes& Journal)
	{
		std::vector<std::size_t> Starts = { 8 };
		while (Starts.back() + 8 <= Journal.size())
		{
			const std::size_t At = Starts.back();
			Starts.push_back(At + 8 + (Journal[At] | static_cast<std::size_t>(Journal[At + 1]) << 8 | static_cast<std::size_t>(Journal[At + 2]) << 16));
		}
		return Starts;
	}

	bool AnyNote(const FLoadReport& Report, const std::string& Words)
	{
		return std::any_of(Report.Notes.begin(), Report.Notes.end(), [&Words](const std::string& Note) { return Note.find(Words) != std::string::npos; });
	}
}

SIM_TEST("a journal damaged partway says how many changes were lost, and a copy of it is kept for a bug report")
{
	constexpr int Bags = 9;
	FMemoryStorage Whole;
	SaveManyBags(Whole, Bags);
	const std::string Journal = JournalName(Whole);
	const std::vector<std::size_t> Starts = RecordStarts(Whole.Files.at(Journal));
	EXPECT_TRUE(Starts.size() == Bags + 1 && Starts.back() == Whole.Files.at(Journal).size(), "the journal holds a record for each bag");

	// Every byte of every record but the last: its size, its checksum and what is in it.
	for (std::size_t At = Starts[0]; At < Starts[Bags - 1]; ++At)
	{
		const int Before = static_cast<int>(std::upper_bound(Starts.begin(), Starts.end(), At) - Starts.begin()) - 1;
		for (const std::uint8_t Flip : { std::uint8_t(0x01), std::uint8_t(0x80), std::uint8_t(0xFF) })
		{
			FMemoryStorage Disk;
			Disk.Files = Whole.Files;
			Disk.Files.at(Journal)[At] ^= Flip;
			const FBytes Damaged = Disk.Files.at(Journal);
			FLoadReport Report;
			const FSections Loaded = SimTest::Reopen(Disk, &Report);
			const std::string Where = "byte " + std::to_string(At) + ", in change " + std::to_string(Before + 1) + ": ";
			EXPECT_TRUE(Report.bLoaded && Report.JournalRecordsApplied == Before && Loaded.size() == 2u + static_cast<unsigned>(Before), Where + "every change before it is kept");
			EXPECT_TRUE(Report.ChangesLost == Bags - Before && Report.JournalBytesDropped == Damaged.size() - Starts[static_cast<std::size_t>(Before)],
				Where + "it counts what was lost: " + std::to_string(Report.ChangesLost));
			EXPECT_TRUE(Report.Notes.size() == 1 && AnyNote(Report, "the last " + std::to_string(Bags - Before) + " changes") && !AnyNote(Report, "cut off"),
				Where + "and says so: " + (Report.Notes.empty() ? "nothing" : Report.Notes[0]));
			EXPECT_TRUE(Disk.Files.count(Journal + ".damaged") == 1 && Disk.Files.at(Journal + ".damaged") == Damaged, Where + "the damaged journal is kept beside the save");
		}
	}

	// The power going out while the last change was written is the everyday case. It loses that one, and there is nothing to report.
	for (std::size_t Size = Starts[Bags - 1] + 1; Size < Starts[Bags]; ++Size)
	{
		FMemoryStorage Disk;
		Disk.Files = Whole.Files;
		Disk.Files.at(Journal).resize(Size);
		FLoadReport Report;
		SimTest::Reopen(Disk, &Report);
		EXPECT_TRUE(Report.JournalRecordsApplied == Bags - 1 && Report.ChangesLost == 1 && Report.Notes.size() == 1 && AnyNote(Report, "The last change in the journal was cut off"),
			"cut off after " + std::to_string(Size) + " bytes: " + (Report.Notes.empty() ? "nothing" : Report.Notes[0]));
		EXPECT_TRUE(Disk.Files.count(Journal + ".damaged") == 0, "and no copy is kept");
	}

	// Damaged in two places, and cut off as well.
	FFaultyStorage Disk;
	Disk.Files = Whole.Files;
	Disk.Files.at(Journal)[Starts[2] + 12] ^= 0x04;
	Disk.Files.at(Journal)[Starts[5]] ^= 0x04;
	Disk.Files.at(Journal).resize(Starts[8] + 5);
	const auto Before = Disk.Files;
	FLoadReport Report;
	SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.JournalRecordsApplied == 2 && Report.ChangesLost == 7, "both are counted: " + std::to_string(Report.ChangesLost));

	// A copy that can't be written never gets in the way of the save, and isn't promised.
	Disk.Files = Before;
	Disk.Failing = { "write " + Journal + ".damaged" };
	FSaveStore Store(Disk, "Run");
	Report = Store.Load();
	EXPECT_TRUE(Report.bLoaded && Report.bCanWrite && Report.ChangesLost == 7 && !AnyNote(Report, ".damaged"), "the save goes on without the copy");

	// The copy goes with the save it came from.
	Disk.Failing.clear();
	Disk.Files = Before;
	SimTest::Reopen(Disk);
	EXPECT_TRUE(Disk.Files.count(Journal + ".damaged") == 1, "the copy is there");
	FSaveStore Last(Disk, "Run");
	Last.Load();
	EXPECT_TRUE(Last.DeleteSave() && Disk.Files.count(Journal + ".damaged") == 0, "until the save is deleted");
}

SIM_TEST("a damaged version number is damage, not a newer game, so the backup is tried")
{
	FMemoryStorage Whole;
	SaveThreeSteps(Whole);
	for (const std::size_t At : { std::size_t(4), std::size_t(5) })
	{
		for (int Bit = 0; Bit < 8; ++Bit)
		{
			const std::string Where = "bit " + std::to_string(Bit) + " of byte " + std::to_string(At) + ": ";
			FMemoryStorage Disk;
			Disk.Files = Whole.Files;
			Disk.Files.at(Snapshot)[At] ^= static_cast<std::uint8_t>(1 << Bit);
			FMemoryStorage Alone;
			Alone.Files[Snapshot] = Disk.Files.at(Snapshot);

			FLoadReport Report;
			const FSections Loaded = SimTest::Reopen(Disk, &Report);
			EXPECT_TRUE(Report.bLoaded && Report.SnapshotFile == Backup && Holds(Loaded, "Cash", "$100"), Where + "the backup loads" + (Report.bLoaded ? "" : " instead of: " + Report.Problem));
			EXPECT_TRUE(AnyNote(Report, Snapshot + " is damaged"), Where + "and the log says why");

			// With no backup there is nothing to load, but it isn't blamed on the version of the game.
			const auto Before = Alone.Files;
			FSaveStore Store(Alone, "Run");
			Report = Store.Load();
			EXPECT_TRUE(!Report.bLoaded && Report.Problem.find("damaged") != std::string::npos && Report.Problem.find("newer") == std::string::npos, Where + "alone: " + Report.Problem);
			EXPECT_TRUE(Alone.Files == Before, Where + "and it is left as it is");
		}
	}
}

SIM_TEST("power lost while tidying up a save that never got into place loses nothing, even when the journal is damaged")
{
	// The game stopped halfway through swapping in a new save, so the newest whole copy is the .next file...
	FFaultyStorage Disk;
	SaveThreeSteps(Disk);
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(200, "Cash", Text("$300"));
		Disk.Failing = { "move " + Next };
		Store.Compact();
	}
	Disk.Failing.clear();
	// ...and the journal, which has the same changes, was damaged.
	const std::string Journal = JournalName(Disk);
	Disk.Files.at(Journal)[8 + 12] ^= 0x10;
	const auto Before = Disk.Files;
	{
		FSections Sections;
		EXPECT_TRUE(ReadSnapshot(Disk, Next, Sections) && Holds(Sections, "Cash", "$300"), "the .next file holds the newest changes");
	}

	// Now the power goes at every single step of the next start.
	bool bFinished = false;
	int Steps = 0;
	for (; !bFinished && Steps < 5000; ++Steps)
	{
		Disk.Files = Before;
		Disk.bCrashed = false;
		Disk.CrashBudget = Steps;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load();
		}
		bFinished = !Disk.bCrashed;
		Disk.bCrashed = false;
		Disk.CrashBudget = -1;
		FMemoryStorage After;
		After.Files = Disk.Files;
		FLoadReport Report;
		const FSections Loaded = SimTest::Reopen(After, &Report);
		EXPECT_TRUE(Holds(Loaded, "Cash", "$300") && Holds(Loaded, "Bag", "sealed"), "power lost after " + std::to_string(Steps) + " bytes: loaded from " + Report.SnapshotFile);
	}
	EXPECT_TRUE(bFinished && Steps > 50, "every step was tried: " + std::to_string(Steps));
}

SIM_TEST("an older game never takes over a newer game's save, even when that save is damaged")
{
	// What a newer game leaves after it has opened a save from this one: its own main file and
	// journal, and this game's last save as the backup.
	const auto MakeNewer = [](FBytes& File, bool bSnapshot)
	{
		File[4] = static_cast<std::uint8_t>(FileFormatVersion + 1);
		const std::uint32_t Checksum = Crc32(File.data(), File.size() - 4);
		for (std::size_t Index = 0; bSnapshot && Index < 4; ++Index)
		{
			File[File.size() - 4 + Index] = static_cast<std::uint8_t>(Checksum >> (8 * Index));
		}
	};
	FMemoryStorage Newer;
	SaveManyBags(Newer, 3);
	const std::string Journal = JournalName(Newer);
	MakeNewer(Newer.Files.at(Snapshot), true);
	MakeNewer(Newer.Files.at(Journal), false);

	for (const std::string& Name : { Snapshot, Journal })
	{
		for (std::size_t At = 0; At < Newer.Files.at(Name).size(); ++At)
		{
			for (const std::uint8_t Flip : { std::uint8_t(0x01), std::uint8_t(0x03), std::uint8_t(0x80), std::uint8_t(0xFF) })
			{
				FMemoryStorage Disk;
				Disk.Files = Newer.Files;
				Disk.Files.at(Name)[At] ^= Flip;
				const auto Before = Disk.Files;
				FSaveStore Store(Disk, "Run");
				const FLoadReport Report = Store.Load();
				EXPECT_TRUE(!Report.bLoaded && Report.Problem.find("newer version") != std::string::npos && Store.All().empty() && !Store.CanWrite(),
					"byte " + std::to_string(At) + " of " + Name + " damaged: refused as newer: " + Report.Problem);
				EXPECT_TRUE(Disk.Files == Before, "and every file is left alone");
			}
		}
	}
}

SIM_TEST("keeping a copy of a damaged journal never takes the room the save itself needs")
{
	// A disk with only so much room.
	class FSmallDisk : public FMemoryStorage
	{
	public:
		std::size_t Room = 0;

		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			Files[Name].clear();
			return Append(Name, Bytes);
		}

		bool Append(const std::string& Name, const FBytes& Bytes) override
		{
			std::size_t Used = 0;
			for (const auto& [Other, Held] : Files)
			{
				Used += Held.size();
			}
			const std::size_t Fits = std::min(Bytes.size(), Room > Used ? Room - Used : 0);
			FMemoryStorage::Append(Name, FBytes(Bytes.begin(), Bytes.begin() + static_cast<std::ptrdiff_t>(Fits)));
			return Fits == Bytes.size();
		}
	};
	FMemoryStorage Whole;
	SaveManyBags(Whole, 40);
	const std::string Journal = JournalName(Whole);
	Whole.Files.at(Journal)[8 + 12] ^= 0x10; // the first of the forty
	std::size_t Used = 0;
	for (const auto& [Name, Bytes] : Whole.Files)
	{
		Used += Bytes.size();
	}

	int Copies = 0;
	int Saves = 0;
	for (std::size_t Free = 0; Free < 2 * Whole.Files.at(Journal).size(); Free += 7)
	{
		FSmallDisk Disk;
		Disk.Files = Whole.Files;
		Disk.Room = Used + Free;
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load();
		const std::string Where = std::to_string(Free) + " bytes free: ";
		EXPECT_TRUE(Report.bLoaded && Report.ChangesLost == 40, Where + "it loads");
		// The new main file is no bigger than the old one here, so it fits as soon as there is room for one more.
		const bool bRoomForOne = Free >= Whole.Files.at(Snapshot).size();
		EXPECT_TRUE(Report.bCanWrite || !bRoomForOne, Where + "the save itself is written");
		const bool bCopy = Disk.Files.count(Journal + ".damaged") == 1;
		EXPECT_TRUE(!bCopy || Disk.Files.at(Journal + ".damaged") == Whole.Files.at(Journal), Where + "the copy is whole or not there");
		EXPECT_TRUE(bCopy == AnyNote(Report, ".damaged"), Where + "and only promised when it is there");
		if (Report.bCanWrite)
		{
			EXPECT_TRUE(Store.Put(200, "Lamp", Text("on")), Where + "and the next change still fits");
			++Saves;
		}
		Copies += bCopy ? 1 : 0;
	}
	EXPECT_TRUE(Saves > 0 && Copies > 0, "it was tried with room for both");
}

SIM_TEST("with the main save file and the journal both damaged, it says the newest changes are lost, and keeps the journal")
{
	constexpr int Bags = 120;
	FMemoryStorage Whole;
	SaveManyBags(Whole, Bags); // changes 4 to 123 are in the journal, and the backup holds the first two
	const std::string Journal = JournalName(Whole);
	Whole.Files.at(Snapshot)[20] ^= 0x10;
	const std::vector<std::size_t> Starts = RecordStarts(Whole.Files.at(Journal));
	std::uint64_t Kept = 0;
	{
		FSections Sections;
		EXPECT_TRUE(DecodeSnapshot(Whole.Files.at(Backup), Sections, Kept) == EDecode::Ok, "the backup is whole");
	}
	const int Newer = Bags + 3 - static_cast<int>(Kept);

	const auto Try = [&](const std::string& Where, std::size_t At, std::size_t Size, int Lost)
	{
		FMemoryStorage Disk;
		Disk.Files = Whole.Files;
		if (At > 0)
		{
			Disk.Files.at(Journal)[At] ^= 0x10;
		}
		Disk.Files.at(Journal).resize(Size);
		const FBytes Before = Disk.Files.at(Journal);
		FLoadReport Report;
		const FSections Loaded = SimTest::Reopen(Disk, &Report);
		EXPECT_TRUE(Report.bLoaded && Report.SnapshotFile == Backup && Holds(Loaded, "Cash", "$200") && Report.JournalRecordsApplied == 0, Where + ": the backup is used as it is");
		EXPECT_TRUE(Report.ChangesLost == Lost, Where + ": changes counted as lost: " + std::to_string(Report.ChangesLost) + ", not " + std::to_string(Lost));
		EXPECT_TRUE(!AnyNote(Report, "was kept;") && !AnyNote(Report, "everything before") && AnyNote(Report, "newest changes, at least " + std::to_string(Lost)), Where + ": it says so");
		EXPECT_TRUE(Disk.Files.count(Journal + ".damaged") == 1 && Disk.Files.at(Journal + ".damaged") == Before, Where + ": the journal is kept");
	};
	Try("the journal whole", 0, Starts.back(), Newer);
	Try("its first change damaged", Starts[0] + 12, Starts.back(), Newer);
	Try("its header damaged", 1, Starts.back(), Newer);
	Try("a change in the middle damaged", Starts[60] + 12, Starts.back(), Newer);
	Try("its last change cut off", 0, Starts.back() - 3, Newer);
	Try("only one change in it, and that one cut off", 0, Starts[1] - 3, 1);
}

// ---- Save folders put back by hand ----
//
// Nothing the game does itself leaves these behind. A player does, by copying a kept copy of
// the save back over the folder instead of replacing the folder, or by copying one file of it;
// so does a program that keeps two PCs' folders the same, one file at a time.

namespace
{
	// A run that sells a bag at every step: the cash and the bags left always change together.
	// OutCopies gets the files as they were after the steps asked for, as a copy of the folder would hold them.
	void PlaySales(FMemoryStorage& Disk, int Steps, const std::set<int>& CopyAfter, std::map<int, std::map<std::string, FBytes>>& OutCopies, int TidyEvery = 10)
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		for (int Step = 1; Step <= Steps; ++Step)
		{
			Store.Apply({ { { 200, "Cash" }, false, Text("$" + std::to_string(Step * 10)) }, { { 200, "Bags" }, false, Text(std::to_string(100 - Step)) } });
			if (CopyAfter.count(Step) == 1)
			{
				OutCopies[Step] = Disk.Files;
			}
			if (Step % TidyEvery == 0)
			{
				Store.Compact(); // the player slept
			}
		}
	}

	// Whether the save is the run exactly as it was after this step.
	bool IsStep(const FSections& Sections, int Step)
	{
		return Sections.size() == 2 && Holds(Sections, "Cash", "$" + std::to_string(Step * 10)) && Holds(Sections, "Bags", std::to_string(100 - Step));
	}

	// Which step the save is at, or 0 if the cash and the bags are from different moments.
	int StepOf(const FSections& Sections)
	{
		for (int Step = 1; Step <= 100; ++Step)
		{
			if (IsStep(Sections, Step))
			{
				return Step;
			}
		}
		return 0;
	}
}

SIM_TEST("a kept copy of the save copied back over the folder is the run that loads, not the spare file the newer run left beside it")
{
	FMemoryStorage Disk;
	std::map<int, std::map<std::string, FBytes>> Copies;
	PlaySales(Disk, 40, { 5, 25 }, Copies);
	EXPECT_TRUE(Disk.Files.count(Backup) == 1 && Copies[5].count(Backup) == 0, "the run has a spare file by now, and the copy from its first hour has none");

	// The copy from the first session goes back over the folder. Its files replace the ones of
	// the same name, and the newer run's spare file stays where it was.
	FMemoryStorage Early = Disk;
	for (const auto& [Name, Bytes] : Copies[5])
	{
		Early.Files[Name] = Bytes;
	}
	FLoadReport Report;
	FSections Sections = SimTest::Reopen(Early, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.bCanWrite && Report.SnapshotFile == Snapshot, "the main file that was put back is the one that loads: " + Report.SnapshotFile);
	EXPECT_TRUE(IsStep(Sections, 5), "and the run is where the copy was made, at step 5, not at step " + std::to_string(StepOf(Sections)));
	EXPECT_TRUE(Report.ChangesLost == 0 && Report.Problem.empty(), "nothing is called lost or damaged");
	EXPECT_TRUE(Report.Notes.size() == 1 && Report.Notes[0].find("was passed over") != std::string::npos && Report.Notes[0].find("kept as " + OtherCopy) != std::string::npos,
		"and the log says the spare file was passed over, and where it is now");

	// Passing it over was a guess about which run the player meant, so nothing is thrown away on
	// it: the tidy-up that follows doesn't write over the spare file, which is kept under a name
	// the game never reads.
	const FBytes NewerSpare = Disk.Files[Backup];
	const auto StillKept = [&NewerSpare](const FMemoryStorage& On)
	{
		const auto File = On.Files.find(OtherCopy);
		return File != On.Files.end() && File->second == NewerSpare;
	};
	FSections Kept;
	EXPECT_TRUE(StillKept(Early) && ReadSnapshot(Early, OtherCopy, Kept) && IsStep(Kept, 30), "the spare file the newer run left is kept, byte for byte, as " + OtherCopy);
	Sections = SimTest::Reopen(Early, &Report);
	EXPECT_TRUE(IsStep(Sections, 5) && Report.Notes.empty(), "and it is still there at the next start, with nothing more to say");
	EXPECT_TRUE(StillKept(Early), "the kept file is left alone by later starts");
	{
		// Played on and slept: the kept file is still not part of the save.
		FSaveStore Store(Early, "Run");
		Store.Load();
		Store.Put(200, "Cash", Text("$60"));
		Store.Put(200, "Bags", Text("94"));
		EXPECT_TRUE(Store.Compact() && Store.Compact() && StillKept(Early), "nor by playing on and sleeping twice");
	}
	EXPECT_TRUE(IsStep(SimTest::Reopen(Early), 6), "and the run that was put back goes on from where it was");

	// If the newer run was the one wanted after all, the kept file is it: put in the main file's
	// place by hand, with the rest of the folder taken away, it loads.
	FMemoryStorage Wanted;
	Wanted.Files[Snapshot] = Early.Files[OtherCopy];
	EXPECT_TRUE(IsStep(SimTest::Reopen(Wanted, &Report), 30) && Report.Problem.empty(), "the kept file loads as the newer run at its last tidy-up but one");

	// Delete Save takes it along, like every other file of the old run.
	{
		FSaveStore Store(Early, "Run");
		Store.Load();
		EXPECT_TRUE(Store.DeleteSave() && Early.Files.count(OtherCopy) == 0, "a new run doesn't keep the old run's set-aside file");
	}

	// A later copy has a spare file of its own, so every file is replaced.
	FMemoryStorage Later = Disk;
	for (const auto& [Name, Bytes] : Copies[25])
	{
		Later.Files[Name] = Bytes;
	}
	Sections = SimTest::Reopen(Later, &Report);
	EXPECT_TRUE(Report.bLoaded && IsStep(Sections, 25), "a copy from step 25 loads as step 25");
}

SIM_TEST("one file of a kept copy put back alone loads as a moment the run really had, never as cash from one and bags from another")
{
	FMemoryStorage Disk;
	std::map<int, std::map<std::string, FBytes>> Copies;
	PlaySales(Disk, 43, { 25, 43 }, Copies);

	// Only the main file of the older copy, beside the newer run's journal and spare.
	FMemoryStorage OnlyMain = Disk;
	OnlyMain.Files[Snapshot] = Copies[25].at(Snapshot);
	FLoadReport Report;
	FSections Sections = SimTest::Reopen(OnlyMain, &Report);
	EXPECT_TRUE(Report.bLoaded && IsStep(Sections, 20), "the main file loads as it is, the run at its last sleep before the copy (step 20), not step " + std::to_string(StepOf(Sections)));
	EXPECT_TRUE(Report.ChangesLost == 23 && Report.JournalRecordsApplied == 0, "the newer run's journal goes on from step 40, so none of it is put on top of step 20");
	EXPECT_TRUE(Report.Notes.size() == 2 && Report.Notes[0].find("Run.fasave.backup is from a later moment") != std::string::npos
		&& Report.Notes[1].find("loaded from Run.fasave alone") != std::string::npos && Report.Notes[1].find("is damaged") == std::string::npos,
		"and the log says what happened to the spare and to the journal, without calling a good file damaged");
	EXPECT_TRUE(OnlyMain.Files.count("Run.fajournal.damaged") == 1, "and they are kept beside the save for a bug report");

	// Only the journal of the older copy, beside the newer run's main file.
	FMemoryStorage OnlyJournal = Disk;
	OnlyJournal.Files["Run.fajournal"] = Copies[25].at("Run.fajournal");
	Sections = SimTest::Reopen(OnlyJournal, &Report);
	EXPECT_TRUE(Report.bLoaded && IsStep(Sections, 40), "an older journal changes nothing: every change in it is already in the main file");

	// The main file deleted by hand: the spare is the newest whole copy there is.
	FMemoryStorage NoMain = Disk;
	NoMain.Files.erase(Snapshot);
	Sections = SimTest::Reopen(NoMain, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.SnapshotFile == Backup && IsStep(Sections, 30), "without a main file the spare loads, as step 30");
	EXPECT_TRUE(StepOf(Sections) != 0, "and the journal's later changes are not put on top of it");

	// The spare put where the main file was, to go back one sleep.
	FMemoryStorage SpareAsMain = Disk;
	SpareAsMain.Files[Snapshot] = SpareAsMain.Files.at(Backup);
	Sections = SimTest::Reopen(SpareAsMain, &Report);
	EXPECT_TRUE(Report.bLoaded && IsStep(Sections, 30), "the spare copied over the main file goes back one sleep, to step 30");

	// The two files swapped by name, and an empty file where each should be.
	FMemoryStorage Swapped = Disk;
	std::swap(Swapped.Files.at(Snapshot), Swapped.Files.at("Run.fajournal"));
	Sections = SimTest::Reopen(Swapped, &Report);
	EXPECT_TRUE(Report.bLoaded && IsStep(Sections, 30) && Report.SnapshotFile == Backup, "a journal named as the main file isn't a save: the spare loads");
	for (const std::string& Emptied : { Snapshot, std::string("Run.fajournal"), Backup })
	{
		FMemoryStorage Empty = Disk;
		Empty.Files[Emptied].clear();
		Sections = SimTest::Reopen(Empty, &Report);
		EXPECT_TRUE(Report.bLoaded && StepOf(Sections) != 0, "with " + Emptied + " emptied the save still loads as one moment of the run");
		EXPECT_TRUE(StepOf(Sections) == (Emptied == Snapshot ? 30 : Emptied == Backup ? 43 : 40), Emptied + " emptied loads step " + std::to_string(StepOf(Sections)));
	}
}

// ---- A save somebody made by hand ----

SIM_TEST("a save file forged to hold the last change number there can be never loses a change in silence: above the limit it is refused, at the limit every change is saved or refused out loud")
{
	// Every change has a number one higher than the last. The game never gets near the highest:
	// a change a second for a billion years doesn't. A file that claims it was made by hand, and
	// counting on from it starts again at zero, below everything already saved.
	const std::uint64_t Highest = ~std::uint64_t(0);
	const auto Says = [](const FSaveStore& Store) { return std::string(ProblemRow(Store.Problem())); };
	FSections Forged;
	Forged[{ 200, "Cash" }] = Text("$999999");
	for (const std::uint64_t Claimed : { Highest, Highest - 1, HighestSequence + 1 })
	{
		const std::string With = "claiming change " + std::to_string(Claimed) + ": ";
		FMemoryStorage Disk;
		Disk.Files[Snapshot] = EncodeSnapshot(Forged, Claimed);
		const FBytes Before = Disk.Files[Snapshot];
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load();
		EXPECT_TRUE(!Report.bLoaded && !Store.CanWrite() && Says(Store) == "Save_Damaged", With + "the file is called damaged: " + Says(Store));
		EXPECT_TRUE(Disk.Files[Snapshot] == Before, With + "and is left as it was");
	}

	// A file forged to stand at the limit itself, or a few changes short of it, loads. The store
	// never counts past the limit: a change numbered above it would be refused at the next start,
	// which is the same silent loss one step later. So every sale is either saved for good or
	// refused out loud, over as many starts as it takes to run out of numbers.
	for (const std::uint64_t Short : { 0u, 1u, 3u, 7u })
	{
		const std::string With = std::to_string(Short) + " short of the limit: ";
		FMemoryStorage Disk;
		Disk.Files[Snapshot] = EncodeSnapshot(Forged, HighestSequence - Short);
		std::uint64_t Accepted = 0;
		std::uint64_t Refused = 0;
		for (int Start = 1; Start <= 3; ++Start)
		{
			FSaveStore Store(Disk, "Run");
			const FLoadReport Report = Store.Load();
			EXPECT_TRUE(Report.bLoaded && Report.ChangesLost == 0 && Store.LastSequence() == HighestSequence - Short + Accepted,
				With + "start " + std::to_string(Start) + " loads with every change that was accepted, and none called lost");
			EXPECT_TRUE(Holds(Store.All(), "Cash", Accepted == 0 ? "$999999" : "$" + std::to_string(Accepted)), With + "the cash is the last sale that was accepted");
			for (int Sale = 1; Sale <= 5; ++Sale)
			{
				const bool bRoom = Store.LastSequence() < HighestSequence;
				const bool bSaved = Store.Put(200, "Cash", Text("$" + std::to_string(Accepted + 1)));
				EXPECT_TRUE(bSaved == bRoom, With + (bRoom ? "a sale with a number left for it is saved" : "a sale past the last number is refused"));
				Accepted += bSaved ? 1 : 0;
				Refused += bSaved ? 0 : 1;
				EXPECT_TRUE(bSaved || (!Store.CanWrite() && Says(Store) == "Save_Damaged"), With + "and the refusal is said, as a damaged save: " + Says(Store));
			}
			EXPECT_TRUE(Store.LastSequence() <= HighestSequence, With + "the count never passes the limit");
		}
		EXPECT_TRUE(Accepted == Short && Refused == 15 - Short, With + std::to_string(Accepted) + " sales were saved and " + std::to_string(Refused) + " refused");
		FLoadReport Last;
		EXPECT_TRUE(Holds(SimTest::Reopen(Disk, &Last), "Cash", Short == 0 ? "$999999" : "$" + std::to_string(Short)) && Last.bLoaded && Last.Problem.empty(),
			With + "and the save still loads, as it was after the last sale it took");
	}

	// The limit and a last change torn off after it: the torn change gets no number past the limit either.
	{
		FMemoryStorage Disk;
		Disk.Files[Snapshot] = EncodeSnapshot(Forged, HighestSequence);
		{
			FSaveStore Store(Disk, "Run");
			Store.Load();
		}
		const std::string Journal = JournalName(Disk);
		Disk.Files[Journal].push_back(0x55); // the start of a change that never finished
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load();
		EXPECT_TRUE(Report.bLoaded && Store.LastSequence() == HighestSequence && Report.ChangesLost == 1, "a torn change after the last number leaves the save at the last number");
		EXPECT_TRUE(Holds(SimTest::Reopen(Disk), "Cash", "$999999"), "and it loads again at the next start");
	}

	// The same number forged into the journal, after a real change: the real change is kept, the
	// forged one is so many torn bytes, and what the player does next is still there afterwards.
	for (const std::uint64_t Claimed : { Highest, HighestSequence + 1 })
	{
		const std::string With = "a journal claiming change " + std::to_string(Claimed) + ": ";
		FMemoryStorage Disk;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load();
			Store.Put(200, "Cash", Text("$10"));
			Store.Put(200, "Bags", Text("99"));
		}
		const FBytes Record = EncodeJournalRecord(Claimed, { { { 200, "Cash" }, false, Text("$999999") } });
		const std::string Journal = JournalName(Disk);
		Disk.Files[Journal].insert(Disk.Files[Journal].end(), Record.begin(), Record.end());

		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load();
		// Bytes that are no change are read as a last change cut off by a power cut, so one number is passed over for it.
		EXPECT_TRUE(Report.bLoaded && Store.CanWrite() && Store.LastSequence() == 3 && Report.ChangesLost == 1,
			With + "the save loads just past its last real change, at " + std::to_string(Store.LastSequence()) + " with " + std::to_string(Report.ChangesLost) + " lost");
		EXPECT_TRUE(Holds(Store.All(), "Cash", "$10") && Holds(Store.All(), "Bags", "99"), With + "with the real cash and bags");
		EXPECT_TRUE(Store.Put(200, "Bags", Text("98")) && Store.LastSequence() == 4, With + "the next sale is change 4");
		EXPECT_TRUE(Holds(SimTest::Reopen(Disk), "Bags", "98"), With + "and it is still there at the next start");
	}

	// A forged change the store can read, at the limit or just short of it, counts as a later
	// moment of the run: the real cash and bags load, the count stands where the forged change
	// put it, and from there every sale is saved for good or refused out loud, as above.
	for (const std::uint64_t Short : { 0u, 2u })
	{
		const std::string With = "a journal claiming a change " + std::to_string(Short) + " short of the limit: ";
		FMemoryStorage Disk;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load();
			Store.Put(200, "Cash", Text("$10"));
			Store.Put(200, "Bags", Text("99"));
		}
		const FBytes Record = EncodeJournalRecord(HighestSequence - Short, { { { 200, "Cash" }, false, Text("$999999") } });
		const std::string Journal = JournalName(Disk);
		Disk.Files[Journal].insert(Disk.Files[Journal].end(), Record.begin(), Record.end());

		int Bags = 99;
		std::uint64_t Accepted = 0;
		for (int Start = 1; Start <= 3; ++Start)
		{
			FSaveStore Store(Disk, "Run");
			const FLoadReport Report = Store.Load();
			EXPECT_TRUE(Report.bLoaded && Store.LastSequence() == HighestSequence - Short + Accepted, With + "start " + std::to_string(Start) + " stands where the forged change and the sales since put it");
			EXPECT_TRUE(Report.ChangesLost == (Start == 1 ? std::numeric_limits<int>::max() : 0), With + "the changes called lost are a number, not an overflow: " + std::to_string(Report.ChangesLost));
			EXPECT_TRUE(Holds(Store.All(), "Cash", "$10") && Holds(Store.All(), "Bags", std::to_string(Bags)), With + "the real cash is there, and every bag sale that was accepted");
			for (int Sale = 1; Sale <= 3; ++Sale)
			{
				const bool bRoom = Store.LastSequence() < HighestSequence;
				const bool bSaved = Store.Put(200, "Bags", Text(std::to_string(Bags - 1)));
				EXPECT_TRUE(bSaved == bRoom && (bSaved || Says(Store) == "Save_Damaged"), With + "a sale is saved while a number is left, and refused out loud after");
				Bags -= bSaved ? 1 : 0;
				Accepted += bSaved ? 1 : 0;
			}
		}
		EXPECT_TRUE(Accepted == Short && Holds(SimTest::Reopen(Disk), "Bags", std::to_string(Bags)), With + "nothing that was called saved is missing after three starts");
	}
}

// ---- A save with no run in it ----

SIM_TEST("a save that was only opened, or deleted for a new run that never began, holds no run to continue; once something of a run is saved it does")
{
	// What the game does at every start: read the save, ask whether it holds a run (the title
	// screen's Continue goes by the answer), and only then note which build opened it.
	struct FStart
	{
		bool bFilesFound = false; // what Continue went by before: the files are there and load
		bool bRunFound = false;   // what it goes by now
	};
	const auto Start = [](FMemoryStorage& Disk, const auto& Play) {
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		FStart Found;
		Found.bFilesFound = Report.bLoaded && Report.bFoundSave;
		Found.bRunFound = Found.bFilesFound && HoldsRun(Store.All());
		FRunInfoSave Info;
		Info.GameRulesRow = "VersionOne";
		Info.SavedByBuild = "a test";
		EXPECT_TRUE(Store.Put(Section::RunInfo, "", WriteRunInfo(Info)), "The start notes which build opened the save");
		Play(Store);
		return Found;
	};
	const auto Nothing = [](FSaveStore&) {};

	FMemoryStorage Disk;
	FStart Found = Start(Disk, Nothing);
	EXPECT_TRUE(!Found.bFilesFound && !Found.bRunFound, "The very first start finds no save and no run");

	// The game was opened and closed at the title. The save files are there now, with only the
	// note about the build in them, and there is nothing to continue. Twice, because each start
	// writes that note again.
	for (int Again = 0; Again < 2; ++Again)
	{
		Found = Start(Disk, Nothing);
		EXPECT_TRUE(Found.bFilesFound, "A save that was only opened is found as files");
		EXPECT_TRUE(!Found.bRunFound, "A save that was only opened holds no run to continue");
	}

	// A run begins in this start: the clock is the first thing a new run saves.
	Found = Start(Disk, [](FSaveStore& Store) {
		EXPECT_TRUE(Store.Put(Section::Clock, "", WriteClock(FClockSave{})), "The new run's clock is saved");
		EXPECT_TRUE(HoldsRun(Store.All()), "From then on there is a run to continue, in the same session too");
	});
	EXPECT_TRUE(!Found.bRunFound, "The start a run begins in found none itself");
	Found = Start(Disk, Nothing);
	EXPECT_TRUE(Found.bRunFound, "The start after it finds a run to continue");

	// Delete Save, and the game is closed before a new run begins.
	Found = Start(Disk, [](FSaveStore& Store) {
		EXPECT_TRUE(Store.DeleteSave(), "The save can be deleted");
		EXPECT_TRUE(!HoldsRun(Store.All()), "Right after the delete there is nothing to continue");
	});
	EXPECT_TRUE(Found.bRunFound, "The run was there at the start it was deleted in");
	for (int Again = 0; Again < 2; ++Again)
	{
		Found = Start(Disk, Nothing);
		EXPECT_TRUE(!Found.bRunFound, "A deleted save holds no run to continue");
	}

	// And a run begun after a delete is found like any other.
	Found = Start(Disk, [](FSaveStore& Store) {
		EXPECT_TRUE(Store.Put(Section::Clock, "", WriteClock(FClockSave{})), "The next run's clock is saved");
	});
	Found = Start(Disk, Nothing);
	EXPECT_TRUE(Found.bRunFound, "A run begun after a delete is found at the next start");
}
