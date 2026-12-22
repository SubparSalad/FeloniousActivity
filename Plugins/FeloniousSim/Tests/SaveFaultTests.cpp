// Tests for the moments when one step of saving goes wrong: a file another program holds
// can't be moved, the disk is full, or the save folder can't be written at all. Each test
// fails one named step and checks that nothing is lost, that the store says so, and that it
// tries again. Run them with: bash Tools/test-sim.sh
//
// SaveTests.cpp has the store's other tests, and SaveStressTests.cpp plays all of this at random.

#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>

using namespace SaveSim;
using SimTest::FMemoryStorage;

namespace
{
	const std::string Snapshot = "Run.fasave";
	const std::string Next = "Run.fasave.next";
	const std::string Backup = "Run.fasave.backup";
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
