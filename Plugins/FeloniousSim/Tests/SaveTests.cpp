// Automated tests for saving and loading. Run them with: bash Tools/test-sim.sh
//
// What they check:
//   - every value comes back exactly as it was saved, bit for bit;
//   - a crash at any byte of any write loses at most the change being written;
//   - damaged files never load broken numbers, and fall back to the backup when they can;
//   - a save from a newer version is refused and left untouched;
//   - a plant saved and loaded every few hours grows exactly like one that never was;
//   - the version one save in Tests/Fixtures still loads (saves must never break).

#include "PlantData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace SaveSim;
using SimTest::FDiskStorage;
using SimTest::FMemoryStorage;
using SimTest::ReadHexFile;
using SimTest::Reopen;
using SimTest::SameBits;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Data()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	// Every float of the plant and batch models. With the size checks in
	// SaveSections.cpp, this makes sure no field is left out of the save.
	using FPlantFloat = float PlantSim::FPlant::*;
	const FPlantFloat PlantFloats[] = {
		&PlantSim::FPlant::AgeHours, &PlantSim::FPlant::StageHours, &PlantSim::FPlant::Frame,
		&PlantSim::FPlant::BudGrams, &PlantSim::FPlant::FlowerProgress, &PlantSim::FPlant::Water,
		&PlantSim::FPlant::RootWetness, &PlantSim::FPlant::Feed, &PlantSim::FPlant::Health,
		&PlantSim::FPlant::Stress, &PlantSim::FPlant::TipBurn, &PlantSim::FPlant::Legginess,
		&PlantSim::FPlant::GrowthHours, &PlantSim::FPlant::LastWaterScore, &PlantSim::FPlant::LastFeedScore,
		&PlantSim::FPlant::LastDailyLight, &PlantSim::FPlant::FlowerStatHours, &PlantSim::FPlant::FlowerCareSum,
		&PlantSim::FPlant::FlowerStressSum, &PlantSim::FPlant::FlowerLightSum,
		&PlantSim::FPlant::NightTrouble, &PlantSim::FPlant::MaleFlowersOpen, &PlantSim::FPlant::RipenShift,
	};

	using FBatchFloat = float PlantSim::FBatch::*;
	const FBatchFloat BatchFloats[] = {
		&PlantSim::FBatch::DryGrams, &PlantSim::FBatch::Moisture, &PlantSim::FBatch::PotencyPercent,
		&PlantSim::FBatch::Care, &PlantSim::FBatch::AromaPotential, &PlantSim::FBatch::Consistency,
		&PlantSim::FBatch::TrimQuality, &PlantSim::FBatch::DryingHours, &PlantSim::FBatch::DryProgress,
		&PlantSim::FBatch::DaysToDry, &PlantSim::FBatch::DrySmoothnessScore, &PlantSim::FBatch::AromaKeep,
		&PlantSim::FBatch::MoldDays, &PlantSim::FBatch::CureHours, &PlantSim::FBatch::Taint,
		&PlantSim::FBatch::CutRipeness, &PlantSim::FBatch::WorstTroubleStress, &PlantSim::FBatch::Light,
		&PlantSim::FBatch::AmberLoss,
	};

	// The fields counted here, the stage, the worst trouble and the plant's arrays fill
	// the whole struct; if a field is added to the model, these fail along with the size checks.
	static_assert(sizeof(PlantFloats) / sizeof(PlantFloats[0]) == 23, "list every float of FPlant");
	static_assert(sizeof(BatchFloats) / sizeof(BatchFloats[0]) == 19, "list every float of FBatch");

	bool SamePlant(const PlantSim::FPlant& A, const PlantSim::FPlant& B)
	{
		bool bSame = A.Stage == B.Stage && A.LightHistoryNext == B.LightHistoryNext && A.LightHoursRecorded == B.LightHoursRecorded
			&& A.NightHours == B.NightHours && A.bMaleFlowers == B.bMaleFlowers;
		for (FPlantFloat Field : PlantFloats)
		{
			bSame = bSame && SameBits(A.*Field, B.*Field);
		}
		for (int Hour = 0; Hour < PlantSim::HoursPerDay; ++Hour)
		{
			bSame = bSame && SameBits(A.LightHistory[Hour], B.LightHistory[Hour]);
		}
		for (int Trouble = 0; Trouble < PlantSim::TroubleCount; ++Trouble)
		{
			bSame = bSame && SameBits(A.TroubleStress[Trouble], B.TroubleStress[Trouble]);
		}
		return bSame;
	}

	bool SameBatch(const PlantSim::FBatch& A, const PlantSim::FBatch& B)
	{
		bool bSame = A.Stage == B.Stage && A.WorstTrouble == B.WorstTrouble;
		for (FBatchFloat Field : BatchFloats)
		{
			bSame = bSame && SameBits(A.*Field, B.*Field);
		}
		return bSame;
	}

	// A small, fixed random stream, so every run of the tests is the same.
	struct FRandom
	{
		std::uint64_t State = 0x5EED5EEDu;

		std::uint64_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Z = State;
			Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
			Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
			return Z ^ (Z >> 31);
		}

		std::size_t Below(std::size_t Limit)
		{
			return Limit == 0 ? 0 : static_cast<std::size_t>(Next() % Limit);
		}
	};

	FSection MakeSection(std::uint16_t Version, const std::string& Text)
	{
		FFieldWriter Writer;
		Writer.WriteString(1, Text);
		return FSection{ Version, Writer.TakeBytes() };
	}

	std::string Describe(const FSections& Sections)
	{
		std::string Text;
		for (const auto& [Id, Section] : Sections)
		{
			Text += std::to_string(Id.Type) + "/" + Id.Key + " v" + std::to_string(Section.Version) + " (" + std::to_string(Section.Payload.size()) + " bytes); ";
		}
		return Text.empty() ? "nothing" : Text;
	}

	// ---- The plant, grown the way a careful player would ----

	struct FPot
	{
		PlantSim::FPlant Plant;
		PlantSim::FLamp Lamp{ 0.35f, 40.f, 25.f }; // the starter lamp
		int LightHours = 18;
	};

	void TendOneHour(FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, int Hour)
	{
		if (Pot.Plant.Water < 0.35f)
		{
			PlantSim::Water(Pot.Plant, Rules, 0.8f);
		}
		if (Strain.FloweringType == PlantSim::EFloweringType::Photoperiod && Pot.Plant.Stage == PlantSim::EStage::Vegetative
			&& Pot.Plant.StageHours >= Strain.VegDays * PlantSim::HoursPerDay)
		{
			Pot.LightHours = 12;
		}
		const bool bLampOn = Hour % PlantSim::HoursPerDay < Pot.LightHours;
		const float Distance = Pot.Lamp.BestDistanceCm; // the lamp is kept at its best height
		PlantSim::AdvanceGameHour(Pot.Plant, Strain, Rules, PlantSim::LightAtCanopy(Pot.Lamp, bLampOn, Distance));
	}

	// Saves the pot into a store on memory files, closes it, opens a new one and loads the pot back.
	PlantSim::FPlant SaveAndLoadPlant(const PlantSim::FPlant& Plant, FMemoryStorage& Disk)
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = "Strain";
		Pot.RulesRow = "Rules";
		Pot.Plant = Plant;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			EXPECT_TRUE(Store.Put(Section::Plant, "Pot1", WritePlant(Pot)), "the pot was saved");
		}
		const FSections Loaded = Reopen(Disk);
		const auto It = Loaded.find(FSectionId{ Section::Plant, "Pot1" });
		FPlantSave Back;
		std::string Problem;
		EXPECT_TRUE(It != Loaded.end() && ReadPlant(It->second, Back, Problem), "the pot loaded back: " + Problem);
		return Back.Plant;
	}

}

// ---------------------------------------------------------------------------
// Tagged fields
// ---------------------------------------------------------------------------

SIM_TEST("every kind of saved value comes back exactly as it was written")
{
	const float Floats[] = { 0.f, -0.f, 1.f / 3.f, std::numeric_limits<float>::denorm_min(), -1e30f, 1e-30f };
	FFieldWriter Nested;
	Nested.WriteInt32(1, -7);
	Nested.WriteString(2, "inside");

	FFieldWriter Writer;
	Writer.WriteBool(1, true);
	Writer.WriteBool(2, false);
	Writer.WriteInt32(3, std::numeric_limits<std::int32_t>::min());
	Writer.WriteInt64(4, -1234567890123456789LL);
	Writer.WriteUInt64(5, std::numeric_limits<std::uint64_t>::max());
	Writer.WriteFloat(6, 0.1f);
	Writer.WriteDouble(7, 0.1);
	Writer.WriteString(8, std::string("Short Notice \xE2\x80\x94 caf\xC3\xA9 \0 end", 25));
	Writer.WriteString(9, "");
	Writer.WriteFloats(10, Floats, 6);
	Writer.WriteObject(11, Nested);

	const FFieldReader Reader(Writer.Bytes());
	EXPECT_TRUE(Reader.IsValid(), "the fields read back as valid");
	bool True = false;
	bool False = true;
	std::int32_t Int32 = 0;
	std::int64_t Int64 = 0;
	std::uint64_t UInt64 = 0;
	float Float = 0.f;
	double Double = 0.0;
	std::string Text;
	std::string Empty = "not empty";
	float FloatsBack[6] = {};
	FFieldReader NestedBack;
	EXPECT_TRUE(Reader.ReadBool(1, True) && True, "true");
	EXPECT_TRUE(Reader.ReadBool(2, False) && !False, "false");
	EXPECT_TRUE(Reader.ReadInt32(3, Int32) && Int32 == std::numeric_limits<std::int32_t>::min(), "the smallest int32");
	EXPECT_TRUE(Reader.ReadInt64(4, Int64) && Int64 == -1234567890123456789LL, "a large negative int64");
	EXPECT_TRUE(Reader.ReadUInt64(5, UInt64) && UInt64 == std::numeric_limits<std::uint64_t>::max(), "the largest uint64 (a random stream's state)");
	EXPECT_TRUE(Reader.ReadFloat(6, Float) && SameBits(Float, 0.1f), "a float, bit for bit");
	EXPECT_TRUE(Reader.ReadDouble(7, Double) && SameBits(Double, 0.1), "a double, bit for bit");
	EXPECT_TRUE(Reader.ReadString(8, Text) && Text == std::string("Short Notice \xE2\x80\x94 caf\xC3\xA9 \0 end", 25), "UTF-8 text with a zero byte inside");
	EXPECT_TRUE(Reader.ReadString(9, Empty) && Empty.empty(), "empty text");
	EXPECT_TRUE(Reader.ReadFloats(10, FloatsBack, 6) == 6, "six floats");
	for (int Index = 0; Index < 6; ++Index)
	{
		EXPECT_TRUE(SameBits(FloatsBack[Index], Floats[Index]), "float list entry " + std::to_string(Index) + ", bit for bit (signed zero and tiny numbers too)");
	}
	EXPECT_TRUE(Reader.ReadObject(11, NestedBack) && NestedBack.IsValid(), "a nested object");
	NestedBack.ReadInt32(1, Int32);
	NestedBack.ReadString(2, Text);
	EXPECT_TRUE(Int32 == -7 && Text == "inside", "the nested object's fields");
	EXPECT_TRUE(Reader.FieldCount() == 11, "eleven fields");
}

SIM_TEST("missing fields keep their defaults, and fields or types this version doesn't know are skipped")
{
	FFieldWriter Writer;
	Writer.WriteInt32(1, 5);
	Writer.WriteFloat(500, 9.f); // a field from a later version
	FBytes Bytes = Writer.TakeBytes();
	// A field of a type added in a later version (type 200, 3 bytes).
	const std::uint8_t FutureField[] = { 2, 0, 200, 3, 0, 0, 0, 0xAA, 0xBB, 0xCC };
	Bytes.insert(Bytes.end(), std::begin(FutureField), std::end(FutureField));

	const FFieldReader Reader(Bytes);
	EXPECT_TRUE(Reader.IsValid(), "fields from a later version don't make the section invalid");
	std::int32_t Known = 0;
	float Missing = 42.f;
	EXPECT_TRUE(Reader.ReadInt32(1, Known) && Known == 5, "the known field reads");
	EXPECT_TRUE(!Reader.ReadFloat(3, Missing) && Missing == 42.f, "a missing field keeps its default");
	EXPECT_TRUE(!Reader.Has(2), "a field of an unknown type is skipped");
	EXPECT_TRUE(Reader.Has(500), "an unknown field number is still stepped over cleanly");
}

SIM_TEST("an object written in place is the same, byte for byte, as one written apart and copied in")
{
	FFieldWriter Deepest;
	Deepest.WriteString(1, "deepest");
	FFieldWriter Middle;
	Middle.WriteFloat(1, 2.5f);
	Middle.WriteObject(2, Deepest);
	Middle.WriteObject(3, FFieldWriter()); // an object with nothing in it
	Middle.WriteInt32(4, -7);
	FFieldWriter Apart;
	Apart.WriteBool(1, true);
	Apart.WriteObject(2, Middle);
	Apart.WriteString(3, "after");

	FFieldWriter InPlace;
	InPlace.WriteBool(1, true);
	InPlace.WriteObjectWith(2, [](FFieldWriter& Inner)
	{
		Inner.WriteFloat(1, 2.5f);
		Inner.WriteObjectWith(2, [](FFieldWriter& Innermost) { Innermost.WriteString(1, "deepest"); });
		Inner.WriteObjectWith(3, [](FFieldWriter&) {});
		Inner.WriteInt32(4, -7);
	});
	InPlace.WriteString(3, "after");
	EXPECT_TRUE(InPlace.TakeBytes() == Apart.TakeBytes(), "both ways write the same bytes");
}

SIM_TEST("a field saved as a different type counts as missing instead of being misread")
{
	FFieldWriter Writer;
	Writer.WriteFloat(1, 2.5f);
	const FFieldReader Reader(Writer.Bytes());
	std::int32_t AsInt = 77;
	std::string AsText = "default";
	EXPECT_TRUE(!Reader.ReadInt32(1, AsInt) && AsInt == 77, "a float isn't read as an int");
	EXPECT_TRUE(!Reader.ReadString(1, AsText) && AsText == "default", "a float isn't read as text");
}

SIM_TEST("a repeated field reads back as a list in order, and a single read takes the last copy")
{
	FFieldWriter Writer;
	for (int Index = 0; Index < 300; ++Index)
	{
		FFieldWriter Mark;
		Mark.WriteString(1, "SmellLeak");
		Mark.WriteInt64(2, 420 + Index * 60);
		Writer.WriteObject(5, Mark);
		Writer.WriteString(6, "Level" + std::to_string(Index));
	}
	const FFieldReader Reader(Writer.Bytes());
	const std::vector<FFieldReader> Marks = Reader.ReadObjects(5);
	const std::vector<std::string> Levels = Reader.ReadStrings(6);
	EXPECT_TRUE(Marks.size() == 300 && Levels.size() == 300, "300 copies of each come back");
	bool bInOrder = true;
	for (std::size_t Index = 0; Index < Marks.size(); ++Index)
	{
		std::int64_t Minute = 0;
		Marks[Index].ReadInt64(2, Minute);
		bInOrder = bInOrder && Minute == 420 + static_cast<std::int64_t>(Index) * 60 && Levels[Index] == "Level" + std::to_string(Index);
	}
	EXPECT_TRUE(bInOrder, "the copies are in the order they were written");
	std::string Last;
	EXPECT_TRUE(Reader.ReadString(6, Last) && Last == "Level299", "a single read takes the last copy");
}

SIM_TEST("cut-off or random bytes in a section never read out of bounds")
{
	FFieldWriter Writer;
	Writer.WriteString(1, "abc");
	Writer.WriteFloat(2, 1.f);
	Writer.WriteInt64(3, 9);
	const FBytes Full = Writer.Bytes();
	int ValidCuts = 0;
	for (std::size_t Length = 0; Length < Full.size(); ++Length)
	{
		const FFieldReader Cut(Full.data(), Length);
		ValidCuts += Cut.IsValid() ? 1 : 0;
	}
	EXPECT_TRUE(ValidCuts == 3, "only cuts between whole fields are valid (got " + std::to_string(ValidCuts) + ")");

	FRandom Random;
	for (int Round = 0; Round < 20000; ++Round)
	{
		FBytes Noise(Random.Below(64));
		for (std::uint8_t& Byte : Noise)
		{
			Byte = static_cast<std::uint8_t>(Random.Next());
		}
		const FFieldReader Reader(Noise);
		std::string Text;
		float Floats[4];
		Reader.ReadString(static_cast<std::uint16_t>(Random.Below(4)), Text);
		Reader.ReadFloats(static_cast<std::uint16_t>(Random.Below(4)), Floats, 4);
		Reader.ReadObjects(static_cast<std::uint16_t>(Random.Below(4)));

		FSections Sections;
		std::uint64_t Sequence = 0;
		DecodeSnapshot(Noise, Sections, Sequence);
	}
	EXPECT_TRUE(true, "20,000 random inputs read without a crash");
}

SIM_TEST("the checksum is the standard CRC-32")
{
	const char* Text = "123456789";
	EXPECT_TRUE(Crc32(reinterpret_cast<const std::uint8_t*>(Text), 9) == 0xCBF43926u, "CRC-32 of 123456789 is CBF43926");
	EXPECT_TRUE(Crc32(nullptr, 0) == 0u, "CRC-32 of nothing is 0");
}

SIM_TEST("the checksum is the same worked out eight bytes at a time as one bit at a time")
{
	// The plain way, straight from the definition, to check the quick one against.
	const auto Plain = [](const std::uint8_t* Data, std::size_t Size)
	{
		std::uint32_t Crc = 0xFFFFFFFFu;
		for (std::size_t Index = 0; Index < Size; ++Index)
		{
			Crc ^= Data[Index];
			for (int Bit = 0; Bit < 8; ++Bit)
			{
				Crc = (Crc & 1u) ? (0xEDB88320u ^ (Crc >> 1)) : (Crc >> 1);
			}
		}
		return Crc ^ 0xFFFFFFFFu;
	};
	FRandom Random{ 61 };
	FBytes Bytes(5000);
	for (std::uint8_t& Byte : Bytes)
	{
		Byte = static_cast<std::uint8_t>(Random.Next());
	}
	int Wrong = 0;
	for (std::size_t Start = 0; Start < 9; ++Start)
	{
		for (std::size_t Size = 0; Size <= 70; ++Size)
		{
			Wrong += Crc32(Bytes.data() + Start, Size) != Plain(Bytes.data() + Start, Size) ? 1 : 0;
		}
	}
	EXPECT_TRUE(Wrong == 0, std::to_string(Wrong) + " short pieces got another checksum");
	EXPECT_TRUE(Crc32(Bytes.data(), Bytes.size()) == Plain(Bytes.data(), Bytes.size()), "and so did a long one");
}

// ---------------------------------------------------------------------------
// The store: files on disk
// ---------------------------------------------------------------------------

SIM_TEST("a save comes back exactly after closing and reopening the game")
{
	FMemoryStorage Disk;
	FSections Expected;
	{
		FSaveStore Store(Disk, "Run");
		const FLoadReport First = Store.Load(&CheckVersions);
		EXPECT_TRUE(First.bLoaded && First.bCanWrite && !First.bFoundSave, "a first start makes an empty save");
		for (int Index = 0; Index < 20; ++Index)
		{
			const std::string Key = "Thing" + std::to_string(Index % 7);
			const FSection Section = MakeSection(1, "value " + std::to_string(Index));
			EXPECT_TRUE(Store.Put(static_cast<std::uint16_t>(100 + Index % 3), Key, Section), "put " + std::to_string(Index));
			Expected[FSectionId{ static_cast<std::uint16_t>(100 + Index % 3), Key }] = Section;
		}
	}
	FLoadReport Report;
	const FSections Loaded = Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.bFoundSave && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly");
	EXPECT_TRUE(Report.JournalRecordsApplied == 20, "all 20 changes came from the journal");
	EXPECT_TRUE(Loaded == Expected, "the loaded save is " + Describe(Loaded) + " but should be " + Describe(Expected));
}

SIM_TEST("the newest copy of a section wins, deleted sections stay deleted, and unchanged writes cost nothing")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(30, "", MakeSection(1, "cash 6000"));
	Store.Put(30, "", MakeSection(1, "cash 9500"));
	Store.Put(11, "Tray1", MakeSection(1, "buds"));
	Store.Remove(11, "Tray1");
	const std::size_t Before = Store.JournalBytes();
	const std::uint64_t SequenceBefore = Store.LastSequence();
	EXPECT_TRUE(Store.Put(30, "", MakeSection(1, "cash 9500")), "writing the same section again succeeds");
	EXPECT_TRUE(Store.Remove(11, "Tray1"), "deleting a section that is already gone succeeds");
	EXPECT_TRUE(Store.JournalBytes() == Before && Store.LastSequence() == SequenceBefore, "and writes nothing");

	const FSections Loaded = Reopen(Disk);
	EXPECT_TRUE(Loaded.size() == 1, "one section is left: " + Describe(Loaded));
	EXPECT_TRUE(Loaded.count(FSectionId{ 30, "" }) == 1 && Loaded.at(FSectionId{ 30, "" }) == MakeSection(1, "cash 9500"), "the cash is the newest value");
}

SIM_TEST("compacting keeps everything, empties the journal and keeps the old snapshot as a backup")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(2, "", MakeSection(1, "day 1"));
	EXPECT_TRUE(Store.Compact(), "the first compaction works");
	Store.Put(2, "", MakeSection(1, "day 2"));
	Store.Put(10, "Pot1", MakeSection(1, "seedling"));
	EXPECT_TRUE(Store.Compact(), "the second compaction works");
	EXPECT_TRUE(Store.JournalBytes() == JournalHeaderSize && Disk.Files.at("Run.fajournal") == EncodeJournalHeader(SnapshotMark(Disk.Files.at("Run.fasave"))),
		"the journal holds only its header, with the mark of the new snapshot");
	EXPECT_TRUE(Disk.Files.count("Run.fasave.backup") == 1 && Disk.Files.count("Run.fasave.next") == 0, "the old snapshot became the backup");

	FSections BackupSections;
	std::uint64_t BackupSequence = 0;
	EXPECT_TRUE(DecodeSnapshot(Disk.Files.at("Run.fasave.backup"), BackupSections, BackupSequence) == EDecode::Ok, "the backup is a good snapshot");
	EXPECT_TRUE(BackupSections.at(FSectionId{ 2, "" }) == MakeSection(1, "day 1"), "the backup holds day 1");

	const FSections Loaded = Reopen(Disk);
	EXPECT_TRUE(Loaded.size() == 2 && Loaded.at(FSectionId{ 2, "" }) == MakeSection(1, "day 2"), "the save holds day 2 and the pot");

	// A long journal compacts by itself.
	FMemoryStorage Disk2;
	FSaveStore Small(Disk2, "Run");
	Small.Load();
	Small.SetCompactAtJournalBytes(400);
	for (int Hour = 0; Hour < 100; ++Hour)
	{
		Small.Put(2, "", MakeSection(1, "hour " + std::to_string(Hour)));
		EXPECT_TRUE(Small.JournalBytes() <= 400, "the journal stays under its limit");
	}
	EXPECT_TRUE(Reopen(Disk2).at(FSectionId{ 2, "" }) == MakeSection(1, "hour 99"), "the last hour survives the automatic compactions");
}

SIM_TEST("the journal is tidied at 1 MB, or at four times the snapshot for a big save")
{
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		EXPECT_TRUE(Store.CompactAtJournalBytes() == 1024 * 1024, "a new save tidies at 1 MB");
		for (int Index = 0; Index < 8; ++Index)
		{
			Store.Put(static_cast<std::uint16_t>(100 + Index), "Big", MakeSection(1, std::string(100 * 1024, 'a')));
		}
		EXPECT_TRUE(Store.Compact(), "the big save is tidied");
		const std::size_t Snapshot = Disk.Files.at("Run.fasave").size();
		EXPECT_TRUE(Store.CompactAtJournalBytes() == 4 * Snapshot, "and then the journal may grow to four times its size");
		for (int Hour = 0; Hour < 25; ++Hour)
		{
			Store.Put(100, "Big", MakeSection(1, std::string(100 * 1024, static_cast<char>('b' + Hour))));
		}
		EXPECT_TRUE(Store.JournalBytes() > 2 * 1024 * 1024, "25 writes of 100 KB stay in the journal");
	}
	FSaveStore Again(Disk, "Run");
	Again.Load(&CheckVersions);
	EXPECT_TRUE(Again.CompactAtJournalBytes() == 4 * Disk.Files.at("Run.fasave").size(), "a loaded save goes by its snapshot too");
	Again.SetCompactAtJournalBytes(400);
	EXPECT_TRUE(Again.CompactAtJournalBytes() == 400, "a set limit stays as set");
}

SIM_TEST("a crash at any byte of any write loses at most the action being written, and a sale is never half saved")
{
	// One play session's worth of changes, including compactions and deletions.
	struct FStep
	{
		int Kind; // 0 put, 1 remove, 2 compact, 3 a sale: put the cash and remove the bag together
		std::uint16_t Type;
		std::string Key;
		std::string Text;
	};
	const std::vector<FStep> Script = {
		{ 0, 1, "", "run info" }, { 0, 2, "", "minute 420" }, { 0, 10, "Pot1", "seed" },
		{ 0, 2, "", "minute 480" }, { 0, 10, "Pot1", "sprout" }, { 2, 0, "", "" },
		{ 0, 20, "Bag1", "3.5 g" }, { 0, 20, "Bag2", "7 g" }, { 3, 30, "Bag1", "cash 95" },
		{ 0, 2, "", "minute 1500" }, { 2, 0, "", "" }, { 3, 30, "Bag2", "cash 160" },
		{ 0, 10, "Pot1", "replanted" }, { 1, 10, "Pot1", "" }, { 0, 2, "", "minute 1560" },
	};
	const auto Run = [](FSaveStore& Store, const FStep& Step, FSections* Expected)
	{
		if (Step.Kind == 0)
		{
			if (Expected != nullptr)
			{
				(*Expected)[FSectionId{ Step.Type, Step.Key }] = MakeSection(1, Step.Text);
			}
			return Store.Put(Step.Type, Step.Key, MakeSection(1, Step.Text));
		}
		if (Step.Kind == 1)
		{
			if (Expected != nullptr)
			{
				Expected->erase(FSectionId{ Step.Type, Step.Key });
			}
			return Store.Remove(Step.Type, Step.Key);
		}
		if (Step.Kind == 3)
		{
			std::vector<FChange> Sale(2);
			Sale[0].Id = FSectionId{ Step.Type, "" };
			Sale[0].Section = MakeSection(1, Step.Text);
			Sale[1].Id = FSectionId{ 20, Step.Key };
			Sale[1].bRemove = true;
			if (Expected != nullptr)
			{
				(*Expected)[Sale[0].Id] = Sale[0].Section;
				Expected->erase(Sale[1].Id);
			}
			return Store.Apply(std::move(Sale));
		}
		return Store.Compact();
	};

	// Total bytes the whole script writes, to try a crash at every one of them.
	long long TotalUnits = 0;
	{
		FMemoryStorage Counter;
		Counter.CrashBudget = 1LL << 40;
		FSaveStore Store(Counter, "Run");
		Store.Load(&CheckVersions);
		for (const FStep& Step : Script)
		{
			Run(Store, Step, nullptr);
		}
		TotalUnits = (1LL << 40) - Counter.CrashBudget;
	}
	EXPECT_GT(TotalUnits, 500, "the script writes enough to be a real test");

	int Failures = 0;
	for (long long Budget = 0; Budget <= TotalUnits; ++Budget)
	{
		FMemoryStorage Disk;
		Disk.CrashBudget = Budget;
		FSections Done;       // every change whose write finished
		FSections WithCrashed; // the same plus the change that was being written
		{
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			for (const FStep& Step : Script)
			{
				if (Disk.bCrashed)
				{
					break;
				}
				WithCrashed = Done;
				const bool bOk = Run(Store, Step, &WithCrashed);
				if (bOk && !Disk.bCrashed)
				{
					Done = WithCrashed;
				}
			}
		}

		// The power comes back and the game starts again.
		FLoadReport Report;
		const FSections Loaded = Reopen(Disk, &Report);
		const bool bGood = Report.bLoaded && Report.bCanWrite && (Loaded == Done || Loaded == WithCrashed);

		// And the save keeps working afterwards.
		Disk.bCrashed = false;
		Disk.CrashBudget = -1;
		FSaveStore After(Disk, "Run");
		After.Load(&CheckVersions);
		After.Put(99, "after", MakeSection(1, "after the crash"));
		const FSections Final = Reopen(Disk);
		const bool bKeepsWorking = Final.count(FSectionId{ 99, "after" }) == 1 && Final.size() == Loaded.size() + 1;

		if ((!bGood || !bKeepsWorking) && ++Failures <= 3)
		{
			SimTest::Fail(__FILE__, __LINE__, "crash after " + std::to_string(Budget) + " bytes: loaded " + Describe(Loaded)
				+ " but expected " + Describe(Done) + (Report.Problem.empty() ? "" : " (" + Report.Problem + ")")
				+ (bKeepsWorking ? "" : "; the save stopped working afterwards"));
		}
	}
	EXPECT_TRUE(Failures == 0, std::to_string(Failures) + " of " + std::to_string(TotalUnits + 1) + " crash points lost or broke the save");
}

SIM_TEST("a damaged byte anywhere in the journal never loads a broken save")
{
	FMemoryStorage Disk;
	std::vector<FSections> States; // the save after each change
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(2, "", MakeSection(1, "minute 420"));
		Store.Compact();
		States.push_back(Store.All());
		for (int Index = 0; Index < 8; ++Index)
		{
			if (Index == 5)
			{
				Store.Remove(2, "");
			}
			else
			{
				Store.Put(static_cast<std::uint16_t>(10 + Index % 2), "Pot" + std::to_string(Index % 3), MakeSection(1, "change " + std::to_string(Index)));
			}
			States.push_back(Store.All());
		}
	}
	const FBytes Journal = Disk.Files.at("Run.fajournal");
	int Bad = 0;
	for (std::size_t Position = 0; Position < Journal.size(); ++Position)
	{
		for (std::uint8_t Flip : { std::uint8_t(0x01), std::uint8_t(0x80), std::uint8_t(0xFF) })
		{
			FMemoryStorage Damaged;
			Damaged.Files = Disk.Files;
			Damaged.Files["Run.fajournal"][Position] ^= Flip;
			FLoadReport Report;
			const FSections Loaded = Reopen(Damaged, &Report);
			bool bIsAnEarlierState = false;
			for (const FSections& State : States)
			{
				bIsAnEarlierState = bIsAnEarlierState || Loaded == State;
			}
			if (!Report.bLoaded || !bIsAnEarlierState)
			{
				++Bad;
			}
		}
	}
	EXPECT_TRUE(Bad == 0, std::to_string(Bad) + " damaged journals loaded something that was never saved");
}

SIM_TEST("a damaged snapshot falls back to the backup without mixing in newer changes")
{
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(10, "Pot1", MakeSection(1, "seedling"));
		Store.Put(30, "", MakeSection(1, "cash 60"));
		Store.Compact(); // backup: empty; snapshot: seedling, 60
		Store.Put(10, "Pot1", MakeSection(1, "flowering"));
		Store.Put(30, "", MakeSection(1, "cash 95"));
		Store.Compact(); // backup: seedling, 60; snapshot: flowering, 95
		Store.Put(30, "", MakeSection(1, "cash 120")); // journal
	}
	Disk.Files["Run.fasave"][20] ^= 0x10;

	FLoadReport Report;
	const FSections Loaded = Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.SnapshotFile == "Run.fasave.backup", "the backup was used");
	EXPECT_TRUE(Loaded.size() == 2 && Loaded.at(FSectionId{ 10, "Pot1" }) == MakeSection(1, "seedling")
		&& Loaded.at(FSectionId{ 30, "" }) == MakeSection(1, "cash 60"), "the backup is loaded as it was: " + Describe(Loaded));
	EXPECT_TRUE(Report.Notes.size() >= 2, "the log says what happened");

	// Both snapshots damaged: refuse, and change nothing.
	FMemoryStorage Broken;
	{
		FSaveStore Store(Broken, "Run");
		Store.Load();
		Store.Put(30, "", MakeSection(1, "cash 60"));
		Store.Compact();
		Store.Put(30, "", MakeSection(1, "cash 95"));
		Store.Compact();
	}
	Broken.Files["Run.fasave"][12] ^= 0x01;
	Broken.Files["Run.fasave.backup"][12] ^= 0x01;
	const auto FilesBefore = Broken.Files;
	FSaveStore Store(Broken, "Run");
	const FLoadReport Refused = Store.Load(&CheckVersions);
	EXPECT_TRUE(!Refused.bLoaded && !Refused.Problem.empty() && !Store.CanWrite(), "a save with no good snapshot is refused");
	EXPECT_TRUE(!Store.Put(30, "", MakeSection(1, "cash 0")), "and nothing can be written over it");
	EXPECT_TRUE(Broken.Files == FilesBefore, "the damaged files are left exactly as they were");
}

SIM_TEST("changes left out because the main save file was damaged never come back into the save the backup started")
{
	// Another program holds the main save file, so no new one can be swapped into its place
	// and the old journal stays on disk.
	class FHeldSnapshot : public FMemoryStorage
	{
	public:
		bool bHeld = false;
		bool Rename(const std::string& From, const std::string& To) override
		{
			return !(bHeld && (From == "Run.fasave" || To == "Run.fasave")) && FMemoryStorage::Rename(From, To);
		}
	};
	// With every record in the old journal whole, and with one in the middle damaged so nothing after it can be read.
	for (const bool bJournalDamagedToo : { false, true })
	{
		// The player makes this many changes before starting the game again. The old journal
		// holds changes 3 to 6, so one of these counts ends right before each of them.
		for (int Changes = 0; Changes <= 7; ++Changes)
		{
			FHeldSnapshot Disk;
			{
				FSaveStore Store(Disk, "Run");
				Store.Load();
				Store.Put(30, "", MakeSection(1, "cash 60"));
				Store.Compact(); // change 1, and the backup later on
				Store.Put(30, "", MakeSection(1, "cash 95"));
				Store.Compact(); // change 2: the main save file
				for (const char* Bag : { "Bag1", "Bag2", "Bag3", "Bag4" })
				{
					Store.Put(20, Bag, MakeSection(1, "sealed")); // changes 3 to 6: the journal
				}
			}
			Disk.Files["Run.fasave"][20] ^= 0x10;
			if (bJournalDamagedToo)
			{
				FBytes& Journal = Disk.Files["Run.fajournal"];
				Journal[8 + (Journal.size() - 8) * 3 / 8] ^= 0x10; // the middle of the second of the four
			}
			Disk.bHeld = true;
			FSections Played;
			std::uint64_t LastSequence = 0;
			{
				FSaveStore Store(Disk, "Run");
				const FLoadReport Report = Store.Load(&CheckVersions);
				EXPECT_TRUE(Report.bLoaded && Report.SnapshotFile == "Run.fasave.backup" && Store.All().size() == 1, "the backup is loaded, without the bags");
				EXPECT_TRUE(Report.LastSequence == Store.LastSequence(), "the report says where the save's numbering goes on from");
				for (int Change = 1; Change <= Changes; ++Change)
				{
					Store.Put(30, "", MakeSection(1, "cash " + std::to_string(60 + Change)));
				}
				Played = Store.All();
				LastSequence = Store.LastSequence();
			}
			Disk.bHeld = false;
			FLoadReport Report;
			const FSections Loaded = Reopen(Disk, &Report);
			EXPECT_TRUE(Report.bLoaded && Loaded == Played, std::to_string(Changes) + " changes later" + (bJournalDamagedToo ? ", with a damaged journal," : "")
				+ " the save holds " + Describe(Loaded) + "instead of " + Describe(Played));
			EXPECT_TRUE(Report.LastSequence >= LastSequence, "the numbering never goes back");
		}
	}
}

SIM_TEST("a save from a newer version of the game is refused and left untouched")
{
	// The file layout is newer.
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(2, "", MakeSection(1, "minute 420"));
		Store.Compact();
	}
	FBytes& Snapshot = Disk.Files["Run.fasave"];
	Snapshot[4] = static_cast<std::uint8_t>(FileFormatVersion + 1);
	Snapshot.resize(Snapshot.size() - 4);
	const std::uint32_t Checksum = Crc32(Snapshot.data(), Snapshot.size());
	for (int Shift = 0; Shift < 32; Shift += 8)
	{
		Snapshot.push_back(static_cast<std::uint8_t>((Checksum >> Shift) & 0xFFu));
	}
	auto FilesBefore = Disk.Files;
	{
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(!Report.bLoaded && Report.Problem.find("newer version") != std::string::npos, "a newer file layout is refused: " + Report.Problem);
		EXPECT_TRUE(!Store.Put(2, "", MakeSection(1, "minute 0")), "and can't be written over");
		EXPECT_TRUE(Store.Problem() == ESaveProblem::NewerVersion, "the player is told why");
	}
	EXPECT_TRUE(Disk.Files == FilesBefore, "the files are untouched");

	// A section is newer.
	FMemoryStorage Disk2;
	{
		FSaveStore Store(Disk2, "Run");
		Store.Load();
		FSection Future = WritePlant(FPlantSave{});
		Future.Version = PlantVersion + 1;
		Store.Put(Section::Plant, "Pot1", Future);
	}
	FilesBefore = Disk2.Files;
	{
		FSaveStore Store(Disk2, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(!Report.bLoaded && Report.Problem.find("newer version") != std::string::npos, "a newer plant section is refused: " + Report.Problem);
		EXPECT_TRUE(!Store.CanWrite(), "and can't be written over");
		EXPECT_TRUE(Store.Problem() == ESaveProblem::NewerVersion, "the player is told why");
	}
	EXPECT_TRUE(Disk2.Files == FilesBefore, "the files are untouched");

	FPlantSave Pot;
	std::string Problem;
	FSection Future = WritePlant(FPlantSave{});
	Future.Version = PlantVersion + 1;
	EXPECT_TRUE(!ReadPlant(Future, Pot, Problem) && !Problem.empty(), "the plant reader refuses a newer plant too");

	// Only the .next file is newer (a newer build stopped while tidying up). The save is
	// still refused, and the older snapshot beside it is not handed to the game in its place.
	FMemoryStorage Disk3;
	{
		FSaveStore Store(Disk3, "Run");
		Store.Load();
		Store.Put(2, "", MakeSection(1, "minute 420"));
		Store.Compact();
	}
	Disk3.Files["Run.fasave.next"] = Snapshot;
	FilesBefore = Disk3.Files;
	{
		FSaveStore Store(Disk3, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(!Report.bLoaded && Report.Problem.find("newer version") != std::string::npos, "a newer .next file is refused: " + Report.Problem);
		EXPECT_TRUE(Store.All().empty() && !Store.CanWrite(), "and the older snapshot is not handed to the game instead: " + Describe(Store.All()));
	}
	EXPECT_TRUE(Disk3.Files == FilesBefore, "the files are untouched");
}

SIM_TEST("a save that is there but can't be read right now is never taken for a new game or written over")
{
	// A virus scan or a cloud-sync program can hold a file for a moment, and a disk can fail
	// to read one. The file is still the save. Only a file that isn't there means "no save yet".
	FMemoryStorage Disk;
	FSections Expected;
	std::uint64_t LastSequence = 0;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(10, "Pot1", MakeSection(1, "seedling"));
		Store.Put(30, "", MakeSection(1, "cash 60"));
		Store.Compact(); // backup: empty; snapshot: seedling, 60
		Store.Put(10, "Pot1", MakeSection(1, "flowering"));
		Store.Compact(); // backup: seedling, 60; snapshot: flowering, 60
		Store.Put(30, "", MakeSection(1, "cash 95")); // journal
		Expected = Store.All();
		LastSequence = Store.LastSequence();
	}
	// A crash while tidying up leaves the newest snapshot in the .next file.
	Disk.Files["Run.fasave.next"] = EncodeSnapshot(Expected, LastSequence);
	const auto FilesBefore = Disk.Files;

	const std::vector<std::set<std::string>> Cases = {
		{ "Run.fasave", "Run.fajournal", "Run.fasave.backup", "Run.fasave.next" }, // the whole folder
		{ "Run.fasave" },      // the backup is older: falling back to it would lose days
		{ "Run.fajournal" },   // the journal holds everything since the last tidy-up
		{ "Run.fasave.next" }, // may be the newest snapshot there is
	};
	for (const std::set<std::string>& Locked : Cases)
	{
		const std::string Which = Locked.size() > 1 ? std::string("every file") : *Locked.begin();
		Disk.Locked = Locked;
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(Report.bFoundSave && !Report.bLoaded && !Report.Problem.empty(),
			"with " + Which + " unreadable the save is refused, not started again from nothing: " + Report.Problem);
		EXPECT_TRUE(!Store.CanWrite() && !Store.Put(30, "", MakeSection(1, "cash 0")) && !Store.Compact(),
			"with " + Which + " unreadable nothing can be written");
		EXPECT_TRUE(Store.Problem() == ESaveProblem::CantRead, "with " + Which + " unreadable the player is told why");
		EXPECT_TRUE(Store.All().empty(), "with " + Which + " unreadable no half-loaded save is handed to the game: " + Describe(Store.All()));
		EXPECT_TRUE(Disk.Files == FilesBefore, "with " + Which + " unreadable every file is left exactly as it was");
	}

	// Once the files can be read again, the whole save is there.
	Disk.Locked.clear();
	FLoadReport Report;
	const FSections Loaded = Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Loaded == Expected,
		"the save loads whole once it can be read: " + Describe(Loaded) + " should be " + Describe(Expected));
}

SIM_TEST("an unreadable backup doesn't stop a good save from loading, but is never taken for no backup at all")
{
	FMemoryStorage Disk;
	FSections Expected;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(30, "", MakeSection(1, "cash 60"));
		Store.Compact();
		Store.Put(30, "", MakeSection(1, "cash 95"));
		Store.Compact(); // backup: 60; snapshot: 95
		Store.Put(10, "Pot1", MakeSection(1, "seedling")); // journal
		Expected = Store.All();
	}

	// The snapshot and the journal are good and newer than any backup, so the save loads.
	{
		FMemoryStorage Restarted;
		Restarted.Files = Disk.Files;
		Restarted.Locked = { "Run.fasave.backup" };
		FSaveStore Store(Restarted, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Store.All() == Expected, "the save loads from its good snapshot and journal: " + Report.Problem);
		bool bSaid = false;
		for (const std::string& Note : Report.Notes)
		{
			bSaid = bSaid || Note.find("Run.fasave.backup") != std::string::npos;
		}
		EXPECT_TRUE(bSaid, "and the log says the backup couldn't be read");
	}

	// The snapshot is damaged and the backup can't be read: the backup may be the only good
	// copy, so the save is refused and nothing is touched.
	Disk.Files["Run.fasave"][12] ^= 0x01;
	const auto DamagedBefore = Disk.Files;
	Disk.Locked = { "Run.fasave.backup" };
	{
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(Report.bFoundSave && !Report.bLoaded && !Report.Problem.empty() && !Store.CanWrite(), "a damaged snapshot with an unreadable backup is refused: " + Report.Problem);
		EXPECT_TRUE(Disk.Files == DamagedBefore, "and every file is left exactly as it was");
	}

	// No snapshot at all beside an unreadable backup is not a first start either.
	Disk.Files.erase("Run.fasave");
	Disk.Files.erase("Run.fajournal");
	const auto AloneBefore = Disk.Files;
	{
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(Report.bFoundSave && !Report.bLoaded && !Report.Problem.empty() && !Store.CanWrite(), "an unreadable backup alone is refused, not started again from nothing: " + Report.Problem);
		EXPECT_TRUE(Disk.Files == AloneBefore, "and it is left exactly as it was");
	}
}

SIM_TEST("sections this version doesn't know are kept through loads and compactions")
{
	FMemoryStorage Disk;
	const FSection Unknown = MakeSection(3, "from a system this build doesn't have");
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(777, "Somewhere", Unknown);
		Store.Compact();
	}
	Reopen(Disk);
	const FSections Loaded = Reopen(Disk);
	EXPECT_TRUE(Loaded.count(FSectionId{ 777, "Somewhere" }) == 1 && Loaded.at(FSectionId{ 777, "Somewhere" }) == Unknown, "the unknown section is unchanged");
}

SIM_TEST("a must-know section this version doesn't know stops the save loading, and nothing writes over it")
{
	const FSection Unknown = MakeSection(1, "from a feature an older game must not play past");
	// Only the numbers from 1000 to 1999 say so. Every other unknown number is carried along.
	for (const std::uint16_t Type : { 777, 999, 1000, 1777, 1999, 2000 }) // none is a number the save plan hands to a feature of the PC game
	{
		const bool bMustKnow = Type >= 1000 && Type <= 1999;
		FSections Save;
		Save[FSectionId{ Section::Money, "" }] = MakeSection(1, "a section every game knows");
		Save[FSectionId{ Type, "Somewhere" }] = Unknown;
		std::string Problem;
		EXPECT_TRUE(CurrentVersionOf(Type) == 0, "no game knows section " + std::to_string(Type) + " yet");
		EXPECT_TRUE(IsMustKnowSection(Type) == bMustKnow && CheckVersions(Save, Problem) == !bMustKnow,
			"a save with an unknown section " + std::to_string(Type) + (bMustKnow ? " is refused" : " opens"));
		EXPECT_TRUE(Problem.empty() == !bMustKnow, "and the player is told why only when it is refused: " + Problem);
	}

	// Through the files, as the game opens them: the save is found, not loaded, and left as it was.
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(Section::Money, "", MakeSection(1, "cash 6000"));
		Store.Put(1777, "Somewhere", Unknown);
		Store.Compact();
		Store.Put(Section::Money, "", MakeSection(1, "cash 9500")); // one change still in the journal
	}
	const auto Before = Disk.Files;
	FMemoryStorage Restarted;
	Restarted.Files = Disk.Files;
	FSaveStore Store(Restarted, "Run");
	const FLoadReport Report = Store.Load(&CheckVersions);
	EXPECT_TRUE(Report.bFoundSave && !Report.bLoaded && !Report.Problem.empty() && !Store.CanWrite(), "the save is found and refused: " + Report.Problem);
	EXPECT_TRUE(!Store.Put(Section::Money, "", MakeSection(1, "cash 0")), "nothing can be written to it");
	EXPECT_TRUE(Restarted.Files == Before, "and its files are left exactly as they were");
}

SIM_TEST("damaged sizes in the journal can't make the loader read or allocate too much")
{
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(2, "", MakeSection(1, "minute 420"));
	}
	const std::uint8_t Huge[] = { 0xF0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 1, 2, 3 };
	FBytes& Journal = Disk.Files["Run.fajournal"];
	Journal.insert(Journal.end(), std::begin(Huge), std::end(Huge));
	FLoadReport Report;
	const FSections Loaded = Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Loaded.size() == 1 && Report.JournalBytesDropped == sizeof(Huge), "the bad record is dropped and the rest kept");
}

SIM_TEST("deleting the save starts an empty one")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(30, "", MakeSection(1, "cash 60"));
	Store.Compact();
	Store.Put(30, "", MakeSection(1, "cash 95"));
	EXPECT_TRUE(Store.DeleteSave(), "the save is deleted");
	EXPECT_TRUE(Store.All().empty() && Store.CanWrite(), "the new save is empty and writable");
	EXPECT_TRUE(Disk.Files.count("Run.fasave.backup") == 0, "the backup went too");
	FLoadReport Report;
	EXPECT_TRUE(Reopen(Disk, &Report).empty() && Report.bLoaded, "an empty save loads");
}

SIM_TEST("a save that can't be deleted because another program has a file open is never left looking damaged")
{
	// Files that another program holds: they can be read, but not deleted.
	class FHeldFiles : public FMemoryStorage
	{
	public:
		std::string Held;
		bool Remove(const std::string& Name) override { return (Name != Held || Files.count(Name) == 0) && FMemoryStorage::Remove(Name); }
	};

	for (const char* Held : { "Run.fajournal", "Run.fasave.next", "Run.fasave.backup", "Run.fasave" })
	{
		const std::string With = std::string("with ") + Held + " held by another program, ";
		FHeldFiles Disk;
		FSections AtLastTidyUp;
		FSections Older;
		FSaveStore Store(Disk, "Run");
		Store.Load(&CheckVersions);
		Store.Put(30, "", MakeSection(1, "cash 60"));
		Store.Compact();
		Older = Store.All();
		Store.Put(30, "", MakeSection(1, "cash 95"));
		Store.Compact();
		AtLastTidyUp = Store.All();
		Store.Put(10, "Pot1", MakeSection(1, "seedling")); // only in the journal
		const FSections Whole = Store.All();
		// An older snapshot that a crash left behind, so all four files are there.
		Disk.Files["Run.fasave.next"] = EncodeSnapshot(Older, 1);
		Disk.Held = Held;
		EXPECT_TRUE(!Store.DeleteSave(), With + "deleting says it failed");
		EXPECT_TRUE(!Store.CanWrite() && !Store.Put(30, "", MakeSection(1, "cash 0")), With + "nothing of a new run is written over what is left");

		FLoadReport Report;
		const FSections Left = Reopen(Disk, &Report);
		EXPECT_TRUE(Report.bLoaded && Report.Problem.empty(), With + "the next start still loads: " + Report.Problem);
		const bool bJournalHeld = std::string(Held) == "Run.fajournal";
		EXPECT_TRUE(Left == (bJournalHeld ? Whole : AtLastTidyUp), With + "it loads the old run and never a mix: " + Describe(Left));

		// Once the other program lets go, deleting works.
		Disk.Held.clear();
		FSaveStore Again(Disk, "Run");
		Again.Load(&CheckVersions);
		EXPECT_TRUE(Again.DeleteSave() && Again.CanWrite(), With + "and later let go, the save is deleted");
		EXPECT_TRUE(Reopen(Disk, &Report).empty() && Report.bLoaded, With + "and later let go, a new run starts empty");
	}
}

SIM_TEST("a second copy of the game opening the same save can't write over the first: the older copy stops saving and says so")
{
	// In the editor's two-player test both windows share one save folder, and two copies of
	// the game can be started on one computer. Whichever opened the save last owns it.
	FMemoryStorage Disk;
	FSaveStore First(Disk, "Run");
	EXPECT_TRUE(First.Load(&CheckVersions).bCanWrite, "the first copy opens the save");
	EXPECT_TRUE(First.Put(200, "Pot1", MakeSection(1, "watered once")), "the first copy saves a pour");

	FSaveStore Second(Disk, "Run");
	EXPECT_TRUE(Second.Load(&CheckVersions).bCanWrite, "a second copy opens the same save");
	const FSection* Seen = Second.Find(200, "Pot1");
	EXPECT_TRUE(Seen != nullptr && *Seen == MakeSection(1, "watered once"), "and sees what the first had saved");
	EXPECT_TRUE(Second.Put(201, "", MakeSection(1, "opened by the second copy")), "the second copy saves a change of its own");

	// The first copy keeps playing. Saving now would mix its changes into the second copy's
	// files, and the second copy's next tidy-up would write over them anyway.
	const bool bHarvestSaved = First.Put(202, "Tray1", MakeSection(1, "harvested by the first copy"));
	EXPECT_TRUE(!bHarvestSaved, "the first copy's next change is refused");
	EXPECT_TRUE(First.OpenedElsewhere() && !First.CanWrite(), "the first copy knows another copy has the save and stops saving");
	EXPECT_TRUE(!First.Compact(), "it can't tidy up over the second copy's files");
	EXPECT_TRUE(!First.DeleteSave(), "or delete the save the second copy has open");
	EXPECT_TRUE(!Second.OpenedElsewhere() && Second.CanWrite(), "the second copy carries on saving");

	EXPECT_TRUE(Second.Put(200, "Pot1", MakeSection(1, "watered by the second copy")), "the second copy saves a pour");
	EXPECT_TRUE(Second.Compact(), "and tidies up as it closes");

	// Everything a copy was told it saved is in the save, and nothing it was refused.
	const FSections Loaded = Reopen(Disk);
	const auto Pot = Loaded.find(FSectionId{ 200, "Pot1" });
	const auto Note = Loaded.find(FSectionId{ 201, "" });
	EXPECT_TRUE(Pot != Loaded.end() && Pot->second == MakeSection(1, "watered by the second copy"), "the pot is the second copy's last save");
	EXPECT_TRUE(Note != Loaded.end() && Note->second == MakeSection(1, "opened by the second copy"), "the second copy's own change is kept");
	EXPECT_TRUE(bHarvestSaved == (Loaded.count(FSectionId{ 202, "Tray1" }) == 1),
		"the first copy's harvest is in the save exactly when it was told it was saved");

	// A copy that stopped, or crashed, never blocks the next start.
	FSaveStore Restarted(Disk, "Run");
	EXPECT_TRUE(Restarted.Load(&CheckVersions).bCanWrite && Restarted.Put(200, "Pot1", MakeSection(1, "after a restart")),
		"the next start opens the save and saves as normal");
}

SIM_TEST("an owner file that can't be written never stops a good save from saving")
{
	// A folder where only the owner file is refused (its permissions, say).
	class FNoOwnerFile : public FMemoryStorage
	{
	public:
		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			return Name != "Run.faowner" && FMemoryStorage::Write(Name, Bytes);
		}
	};

	FNoOwnerFile Disk;
	FSaveStore Store(Disk, "Run");
	const FLoadReport Report = Store.Load(&CheckVersions);
	EXPECT_TRUE(Report.bLoaded && Report.bCanWrite && Report.Problem.empty(), "a new save starts and can be written: " + Report.Problem);
	EXPECT_TRUE(Store.Put(200, "Pot1", MakeSection(1, "watered")) && Store.Compact(), "changes and tidy-ups are saved");
	EXPECT_TRUE(Store.DeleteSave() && Store.CanWrite(), "the save can still be deleted for a new run");
	EXPECT_TRUE(Store.Put(200, "Pot1", MakeSection(1, "new run")), "and the new run saves");

	FNoOwnerFile Again;
	Again.Files = Disk.Files;
	FSaveStore Reopened(Again, "Run");
	const FLoadReport Loaded = Reopened.Load(&CheckVersions);
	const FSection* Pot = Reopened.Find(200, "Pot1");
	EXPECT_TRUE(Loaded.bCanWrite && Pot != nullptr && *Pot == MakeSection(1, "new run"), "it loads and keeps saving after a restart");
}

SIM_TEST("several changes saved as one action come back together")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(20, "Bag1", MakeSection(1, "3.5 g"));
	Store.Put(30, "", MakeSection(1, "cash 60"));
	const std::uint64_t Before = Store.LastSequence();
	std::vector<FChange> Sale(3);
	Sale[0].Id = FSectionId{ 30, "" };
	Sale[0].Section = MakeSection(1, "cash 95");
	Sale[1].Id = FSectionId{ 20, "Bag1" };
	Sale[1].bRemove = true;
	Sale[2].Id = FSectionId{ 20, "NeverExisted" };
	Sale[2].bRemove = true;
	EXPECT_TRUE(Store.Apply(Sale), "the sale is saved");
	EXPECT_TRUE(Store.LastSequence() == Before + 1, "as one journal record");
	const FSections Loaded = Reopen(Disk);
	EXPECT_TRUE(Loaded.size() == 1 && Loaded.at(FSectionId{ 30, "" }) == MakeSection(1, "cash 95"), "cash in and bag out: " + Describe(Loaded));
	EXPECT_TRUE(Store.Apply({}), "an empty action is fine");
	EXPECT_TRUE(Store.LastSequence() == Before + 1, "and writes nothing");
}

SIM_TEST("when one action writes a section more than once, the last one counts and the rest are never written")
{
	const auto Put = [](const std::string& Key, const std::string& Text)
	{
		FChange Change;
		Change.Id = FSectionId{ 10, Key };
		Change.Section = MakeSection(1, Text);
		return Change;
	};
	const auto Remove = [](const std::string& Key)
	{
		FChange Change;
		Change.Id = FSectionId{ 10, Key };
		Change.bRemove = true;
		return Change;
	};
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(10, "Kept", MakeSection(1, "before"));
	Store.Put(10, "Same", MakeSection(1, "same"));
	const std::uint64_t Sequence = Store.LastSequence();
	const std::size_t Bytes = Store.JournalBytes();

	// Eight hours slept through, saved as one action.
	std::vector<FChange> Night;
	for (int Hour = 0; Hour < 8; ++Hour)
	{
		Night.push_back(Put("Pot1", "hour " + std::to_string(Hour)));
		Night.push_back(Put("Same", Hour == 7 ? "same" : "hour " + std::to_string(Hour)));
	}
	Night.push_back(Remove("Pot2"));
	Night.push_back(Put("Pot2", "put after it was removed"));
	Night.push_back(Put("Kept", "changed, then removed"));
	Night.push_back(Remove("Kept"));
	EXPECT_TRUE(Store.Apply(Night), "the night is saved");
	EXPECT_TRUE(Store.LastSequence() == Sequence + 1, "as one journal record");
	const std::size_t Written = Store.JournalBytes() - Bytes;
	EXPECT_TRUE(Written == EncodeJournalRecord(Sequence + 1, { Put("Pot1", "hour 7"), Put("Pot2", "put after it was removed"), Remove("Kept") }).size(),
		"with each section once: " + std::to_string(Written) + " bytes");

	FSections Expected;
	Expected[FSectionId{ 10, "Pot1" }] = MakeSection(1, "hour 7");
	Expected[FSectionId{ 10, "Pot2" }] = MakeSection(1, "put after it was removed");
	Expected[FSectionId{ 10, "Same" }] = MakeSection(1, "same");
	EXPECT_TRUE(Store.All() == Expected, "the game has the last of each: " + Describe(Store.All()));
	EXPECT_TRUE(Reopen(Disk) == Expected, "and so does the save");
	EXPECT_TRUE(Store.Apply({ Put("Pot1", "back"), Put("Pot1", "hour 7") }) && Store.LastSequence() == Sequence + 1, "there and back again writes nothing");
}

SIM_TEST("an hour of 200 pots is one write to the disk, and a crash at any byte of it leaves all of the old hour or all of the new one")
{
	// The hour goes into the journal, and then into a fresh snapshot, because the journal is full.
	const auto HourOf = [](int Hour)
	{
		std::vector<FChange> Changes(201);
		for (int Pot = 0; Pot < 200; ++Pot)
		{
			Changes[Pot].Id = FSectionId{ 10, "Pot" + std::to_string(Pot) };
			Changes[Pot].Section = MakeSection(1, "h" + std::to_string(Hour) + "p" + std::to_string(Pot));
		}
		Changes[200].Id = FSectionId{ 2, "" };
		Changes[200].Section = MakeSection(1, "hour " + std::to_string(Hour));
		return Changes;
	};
	for (const bool bJournalIsFull : { false, true })
	{
		FMemoryStorage Start;
		FSections Old;
		FSections New;
		{
			FSaveStore Store(Start, "Run");
			Store.Load();
			Store.Apply(HourOf(1));
			Old = Store.All();
		}
		// How many bytes the hour takes, with nothing going wrong.
		FMemoryStorage Whole = Start;
		{
			FSaveStore Store(Whole, "Run");
			Store.Load(&CheckVersions);
			const std::uint64_t Sequence = Store.LastSequence();
			Store.SetCompactAtJournalBytes(bJournalIsFull ? 1 : 1024 * 1024);
			const FBytes Snapshot = Whole.Files.at("Run.fasave");
			EXPECT_TRUE(Store.Apply(HourOf(2)), "the hour is saved");
			EXPECT_TRUE(Store.LastSequence() == Sequence + 1, "as one action");
			EXPECT_TRUE((Whole.Files.at("Run.fasave") != Snapshot) == bJournalIsFull, "in the journal, or in a snapshot when that is full");
			New = Store.All();
		}
		EXPECT_TRUE(Old.size() == 201 && New.size() == 201 && Old != New, "every pot changed");

		int Olds = 0;
		int News = 0;
		int Neither = 0;
		for (long long Budget = 0;; ++Budget)
		{
			FMemoryStorage Disk = Start;
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			Store.SetCompactAtJournalBytes(bJournalIsFull ? 1 : 1024 * 1024);
			Disk.CrashBudget = Budget;
			const bool bSaved = Store.Apply(HourOf(2));
			const bool bCrashed = Disk.bCrashed;
			Disk.bCrashed = false;
			Disk.CrashBudget = -1;
			const FSections Loaded = Reopen(Disk);
			Olds += Loaded == Old ? 1 : 0;
			News += Loaded == New ? 1 : 0;
			Neither += Loaded == Old || Loaded == New ? 0 : 1;
			EXPECT_TRUE(!bSaved || Loaded == New, "an hour the game was told is saved is there");
			if (!bCrashed)
			{
				break;
			}
		}
		EXPECT_TRUE(Neither == 0, std::to_string(Neither) + " crashes left part of an hour");
		EXPECT_TRUE(Olds > 1000 && News > 0, "the crashes hit the whole of the write: " + std::to_string(Olds) + " before it counted");
	}
}

SIM_TEST("200 real pots all fit in one action, and come back bit for bit")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	std::vector<FChange> Changes;
	FSections Expected;
	for (int Pot = 0; Pot < 200; ++Pot)
	{
		FPlantSave Save;
		Save.bHasPlant = true;
		Save.StrainRow = "ShortNotice";
		Save.RulesRow = "Standard";
		Save.Plant.Health = static_cast<float>(Pot) / 200.f;
		FChange Change;
		Change.Id = FSectionId{ Section::Plant, "Pot" + std::to_string(Pot) };
		Change.Section = WritePlant(Save);
		Expected[Change.Id] = Change.Section;
		Changes.push_back(std::move(Change));
	}
	EXPECT_TRUE(Store.Apply(std::move(Changes)), "200 pots are saved");
	EXPECT_TRUE(Reopen(Disk) == Expected, "and all come back");
}

SIM_TEST("a full disk loses no change: the next write saves everything in a fresh snapshot")
{
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Put(30, "", MakeSection(1, "cash 60"));
	Disk.bFailAppends = true;
	EXPECT_TRUE(!Store.Put(30, "", MakeSection(1, "cash 95")), "the failed write is reported");
	Disk.bFailAppends = false;
	EXPECT_TRUE(Store.Put(10, "Pot1", MakeSection(1, "seedling")), "the next write works");
	const FSections Loaded = Reopen(Disk);
	EXPECT_TRUE(Loaded.at(FSectionId{ 30, "" }) == MakeSection(1, "cash 95") && Loaded.count(FSectionId{ 10, "Pot1" }) == 1, "both changes are in the save");
}

SIM_TEST("an action that changes nothing still doesn't say saved while an earlier change isn't on the disk")
{
	const auto Put = [](const std::string& Text)
	{
		FChange Change;
		Change.Id = FSectionId{ 30, "" };
		Change.Section = MakeSection(1, Text);
		return Change;
	};
	FMemoryStorage Disk;
	FSaveStore Store(Disk, "Run");
	Store.Load();
	Store.Apply({ Put("cash 60") });
	Disk.bFailAppends = true;
	EXPECT_TRUE(!Store.Apply({ Put("cash 95") }), "the failed write is reported");
	Disk.bFailAppends = false;
	EXPECT_TRUE(Store.Apply({ Put("cash 10"), Put("cash 95") }), "there and back again changes nothing, and succeeds");
	EXPECT_TRUE(Reopen(Disk).at(FSectionId{ 30, "" }) == MakeSection(1, "cash 95"), "so the change that failed is on the disk now");
}

SIM_TEST("the store works the same on real files on disk")
{
	// A folder of its own for each run, so two runs of the tests at once can't share it.
	const std::filesystem::path Folder = std::filesystem::temp_directory_path() / ("felonious-save-test-" + std::to_string(std::random_device()()));
	std::filesystem::remove_all(Folder);
	{
		FDiskStorage Disk(Folder);
		FSaveStore Store(Disk, "Run");
		EXPECT_TRUE(Store.Load(&CheckVersions).bCanWrite, "a new save is made on disk");
		Store.Put(2, "", MakeSection(1, "minute 420"));
		Store.Compact();
		Store.Put(2, "", MakeSection(1, "minute 480"));
		Store.Put(10, "Pot1", MakeSection(1, "seed"));
	}
	{
		// Cut the last record in half, as a power cut would.
		const std::filesystem::path Journal = Folder / "Run.fajournal";
		std::filesystem::resize_file(Journal, std::filesystem::file_size(Journal) - 5);
		FDiskStorage Disk(Folder);
		FSaveStore Store(Disk, "Run");
		const FLoadReport Report = Store.Load(&CheckVersions);
		EXPECT_TRUE(Report.bLoaded && Report.JournalRecordsApplied == 1 && Report.JournalBytesDropped > 0, "the cut-off record is dropped");
		EXPECT_TRUE(Store.All().size() == 1 && *Store.Find(2, "") == MakeSection(1, "minute 480"), "everything before it is kept");
		EXPECT_TRUE(std::filesystem::file_size(Journal) == JournalHeaderSize, "the journal was tidied");
	}
	std::filesystem::remove_all(Folder);
}

// ---------------------------------------------------------------------------
// The game's sections
// ---------------------------------------------------------------------------

SIM_TEST("every field of the plant and the batch survives a save, bit for bit")
{
	FPlantSave Pot;
	Pot.bHasPlant = true;
	Pot.StrainRow = "ShortNotice";
	Pot.RulesRow = "VersionOne";
	Pot.Plant.Stage = PlantSim::EStage::Flowering;
	float Value = 1.25f;
	for (FPlantFloat Field : PlantFloats)
	{
		Pot.Plant.*Field = Value;
		Value += 1.f;
	}
	for (int Hour = 0; Hour < PlantSim::HoursPerDay; ++Hour)
	{
		Pot.Plant.LightHistory[Hour] = 100.f + static_cast<float>(Hour) / 7.f;
	}
	Pot.Plant.LightHistoryNext = 17;
	Pot.Plant.LightHoursRecorded = 23;
	Pot.Plant.NightHours = 13;
	Pot.Plant.bMaleFlowers = true;
	for (float& Tally : Pot.Plant.TroubleStress)
	{
		Tally = Value;
		Value += 0.125f;
	}
	Pot.LampLightOutput = 0.35f;
	Pot.LampBestDistanceCm = 40.f;
	Pot.LampBurnDistanceCm = 25.f;
	Pot.LampHeightAboveSoilCm = 87.5f;
	Pot.bLampOn = true;

	FPlantSave PotBack;
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(Pot), PotBack, Problem), "the plant reads back: " + Problem);
	EXPECT_TRUE(SamePlant(Pot.Plant, PotBack.Plant), "every plant field is the same");
	EXPECT_TRUE(PotBack.bHasPlant && PotBack.StrainRow == "ShortNotice" && PotBack.RulesRow == "VersionOne", "the pot's rows are the same");
	EXPECT_TRUE(PotBack.LampHeightAboveSoilCm == 87.5f && PotBack.bLampOn && PotBack.LampLightOutput == 0.35f
		&& PotBack.LampBestDistanceCm == 40.f && PotBack.LampBurnDistanceCm == 25.f, "the lamp is the same");

	FBatchSave Tray;
	Tray.bHasBatch = true;
	Tray.RulesRow = "VersionOne";
	Tray.Batch.Stage = PlantSim::EBatchStage::Curing;
	Value = -3.5f;
	for (FBatchFloat Field : BatchFloats)
	{
		Tray.Batch.*Field = Value;
		Value += 0.75f;
	}
	Tray.Batch.WorstTrouble = PlantSim::ETrouble::Dim;
	FBatchSave TrayBack;
	EXPECT_TRUE(ReadBatch(WriteBatch(Tray), TrayBack, Problem), "the batch reads back: " + Problem);
	EXPECT_TRUE(SameBatch(Tray.Batch, TrayBack.Batch) && TrayBack.bHasBatch && TrayBack.RulesRow == "VersionOne", "every batch field is the same");

	FPlantSave EmptyPot;
	EXPECT_TRUE(ReadPlant(WritePlant(FPlantSave{}), EmptyPot, Problem) && !EmptyPot.bHasPlant, "an empty pot saves and loads");

	FClockSave Clock;
	Clock.GameMinutes = 420 + 6 * MinutesPerDay + 13 * 60 + 5;
	FClockSave ClockBack;
	EXPECT_TRUE(ReadClock(WriteClock(Clock), ClockBack, Problem) && ClockBack.GameMinutes == Clock.GameMinutes, "the clock saves and loads");

	FRunInfoSave Info{ "VersionOne", "0.1.0" };
	FRunInfoSave InfoBack;
	EXPECT_TRUE(ReadRunInfo(WriteRunInfo(Info), InfoBack, Problem) && InfoBack.GameRulesRow == "VersionOne" && InfoBack.SavedByBuild == "0.1.0", "the run info saves and loads");
}

SIM_TEST("a save holds a run once anything besides the run info is in it")
{
	// The title screen shows Continue for a save that holds a run. The game writes the run
	// info by itself whenever it opens a save, so that alone is not somebody's run.
	FSections Sections;
	EXPECT_TRUE(!HoldsRun(Sections), "an empty save holds no run");
	Sections[FSectionId{ Section::RunInfo, "" }] = WriteRunInfo({ "VersionOne", "0.1.0" });
	EXPECT_TRUE(!HoldsRun(Sections), "a save that was only ever opened holds no run");
	Sections[FSectionId{ Section::Clock, "" }] = WriteClock({ 600 });
	EXPECT_TRUE(HoldsRun(Sections), "a clock that has started is a run");
	Sections.erase(FSectionId{ Section::Clock, "" });
	EXPECT_TRUE(!HoldsRun(Sections), "and without it there is none again");
	Sections[FSectionId{ Section::Plant, "Pot_1" }] = WritePlant(FPlantSave{});
	EXPECT_TRUE(HoldsRun(Sections), "a pot is a run, even an empty one");
}

SIM_TEST("the clock turns in-game minutes into the day and the time")
{
	FClockSave Clock;
	Clock.GameMinutes = 7 * 60; // a new run, WakeUpHour 7
	EXPECT_TRUE(Clock.Day() == 1 && Clock.HourOfDay() == 7 && Clock.MinuteOfHour() == 0, "minute 420 is 7:00 on day 1");
	Clock.GameMinutes = MinutesPerDay;
	EXPECT_TRUE(Clock.Day() == 2 && Clock.HourOfDay() == 0, "minute 1440 is midnight starting day 2");
	Clock.GameMinutes = 7 * MinutesPerDay - 1;
	EXPECT_TRUE(Clock.Day() == 7 && Clock.HourOfDay() == 23 && Clock.MinuteOfHour() == 59, "the minute before day 8 is 23:59 on day 7, rent day");
}

SIM_TEST("a damaged plant is refused rather than loaded with broken numbers")
{
	FPlantSave Good;
	Good.bHasPlant = true;
	Good.StrainRow = "ShortNotice";
	Good.RulesRow = "VersionOne";

	const auto Refused = [](const FSection& Section)
	{
		FPlantSave Back;
		std::string Problem;
		return !ReadPlant(Section, Back, Problem) && !Problem.empty();
	};

	FPlantSave NaN = Good;
	NaN.Plant.Health = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(Refused(WritePlant(NaN)), "a health that isn't a number");

	FPlantSave Infinite = Good;
	Infinite.Plant.LightHistory[3] = std::numeric_limits<float>::infinity();
	EXPECT_TRUE(Refused(WritePlant(Infinite)), "an endless light reading");

	FPlantSave PastEnd = Good;
	PastEnd.Plant.LightHistoryNext = PlantSim::HoursPerDay;
	EXPECT_TRUE(Refused(WritePlant(PastEnd)), "a light history position past the end, which would read outside memory");

	FPlantSave Negative = Good;
	Negative.Plant.LightHistoryNext = -1;
	EXPECT_TRUE(Refused(WritePlant(Negative)), "a negative light history position");

	FPlantSave TooMany = Good;
	TooMany.Plant.LightHoursRecorded = PlantSim::HoursPerDay + 1;
	EXPECT_TRUE(Refused(WritePlant(TooMany)), "more recorded light hours than a day has");

	FPlantSave NoStrain = Good;
	NoStrain.StrainRow.clear();
	EXPECT_TRUE(Refused(WritePlant(NoStrain)), "a plant with no strain");

	// A stage number that doesn't exist, written by hand.
	FFieldWriter Model;
	Model.WriteInt32(1, 99);
	FFieldWriter Pot;
	Pot.WriteBool(1, true);
	Pot.WriteString(2, "ShortNotice");
	Pot.WriteString(3, "VersionOne");
	Pot.WriteObject(4, Model);
	EXPECT_TRUE(Refused(FSection{ PlantVersion, Pot.TakeBytes() }), "an unknown growth stage");

	FBatchSave BadBatch;
	BadBatch.bHasBatch = true;
	BadBatch.RulesRow = "VersionOne";
	BadBatch.Batch.Moisture = -std::numeric_limits<float>::infinity();
	FBatchSave BatchBack;
	std::string Problem;
	EXPECT_TRUE(!ReadBatch(WriteBatch(BadBatch), BatchBack, Problem), "a batch with an endless moisture");

	FClockSave ClockBack;
	FClockSave Backwards;
	Backwards.GameMinutes = -5;
	EXPECT_TRUE(!ReadClock(WriteClock(Backwards), ClockBack, Problem), "a clock before the run began");
}

SIM_TEST("a number far beyond anything that grows is refused, before an hour turns it into no number at all")
{
	const PlantSim::FRules& Rules = Data().RulesRow("VersionOne");
	const PlantSim::FStrain& Strain = Data().Strain("ShortNotice");
	std::string Problem;
	const auto Loads = [&Problem](const PlantSim::FPlant& Plant)
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = "ShortNotice";
		Pot.RulesRow = "VersionOne";
		Pot.Plant = Plant;
		FPlantSave Back;
		return ReadPlant(WritePlant(Pot), Back, Problem);
	};
	const auto BatchLoads = [&Problem](const PlantSim::FBatch& Batch)
	{
		FBatchSave Tray;
		Tray.bHasBatch = true;
		Tray.RulesRow = "VersionOne";
		Tray.Batch = Batch;
		FBatchSave Back;
		return ReadBatch(WriteBatch(Tray), Back, Problem);
	};

	// A plant in flower, so every number it has is in use.
	FPot Grown;
	Grown.Plant = PlantSim::NewPlant(Rules);
	for (int Hour = 0; Hour < 24 * 60 && Grown.Plant.Stage != PlantSim::EStage::Flowering; ++Hour)
	{
		TendOneHour(Grown, Strain, Rules, Hour);
	}
	EXPECT_TRUE(Grown.Plant.Stage == PlantSim::EStage::Flowering && Loads(Grown.Plant), "the plant it starts from is in flower and loads");

	int Accepted = 0;
	for (std::size_t Field = 0; Field < std::size(PlantFloats); ++Field)
	{
		for (float Sign : { 1.f, -1.f })
		{
			PlantSim::FPlant Broken = Grown.Plant;
			Broken.*PlantFloats[Field] = Sign * 3.4e38f;
			EXPECT_TRUE(!Loads(Broken), "plant number " + std::to_string(Field) + " at 3.4e38 is refused");

			// The biggest number that is let in must not break the plant later on. Growth is
			// multiplied by health, so health has a lower limit than the rest.
			const float Biggest = PlantFloats[Field] == &PlantSim::FPlant::Health ? 1000.f : 1e12f;
			FPot Odd = Grown;
			Odd.Plant.*PlantFloats[Field] = Sign * Biggest;
			if (!Loads(Odd.Plant))
			{
				// Only the hours it has grown can't be below zero: they are divided by.
				EXPECT_TRUE(Sign < 0.f && PlantFloats[Field] == &PlantSim::FPlant::GrowthHours, "plant number " + std::to_string(Field) + " far past any real plant is let in");
				continue;
			}
			++Accepted;
			for (int Hour = 0; Hour < 24 * 30; ++Hour)
			{
				TendOneHour(Odd, Strain, Rules, Hour);
			}
			EXPECT_TRUE(Loads(Odd.Plant), "a plant loaded with number " + std::to_string(Field) + " at the most that is let in grows for a month and still loads: " + Problem);
		}
	}
	EXPECT_TRUE(Accepted == 2 * static_cast<int>(std::size(PlantFloats)) - 1, "numbers far past any real plant are let in: only the impossible is refused");
	PlantSim::FPlant Bright = Grown.Plant;
	Bright.LightHistory[5] = 3.4e38f;
	EXPECT_TRUE(!Loads(Bright), "a light reading of 3.4e38 is refused");

	PlantSim::FPlant Backwards = Grown.Plant;
	Backwards.GrowthHours = -1.f;
	EXPECT_TRUE(!Loads(Backwards), "an hour less than none grown is refused: the next hour would divide by nothing");

	PlantSim::FBatch Buds;
	Buds.DryGrams = 20.f;
	EXPECT_TRUE(BatchLoads(Buds), "the buds it starts from load");
	for (std::size_t Field = 0; Field < std::size(BatchFloats); ++Field)
	{
		for (float Sign : { 1.f, -1.f })
		{
			PlantSim::FBatch Broken = Buds;
			Broken.*BatchFloats[Field] = Sign * 3.4e38f;
			EXPECT_TRUE(!BatchLoads(Broken), "bud number " + std::to_string(Field) + " at 3.4e38 is refused");

			PlantSim::FBatch Odd = Buds;
			Odd.*BatchFloats[Field] = Sign * 1e12f;
			EXPECT_TRUE(BatchLoads(Odd), "bud number " + std::to_string(Field) + " far past any real harvest is let in");
			for (int Hour = 0; Hour < 24 * 30; ++Hour)
			{
				PlantSim::AdvanceBatchGameHour(Odd, Rules, 1.f);
			}
			EXPECT_TRUE(BatchLoads(Odd), "buds loaded with number " + std::to_string(Field) + " at the most that is let in dry for a month and still load: " + Problem);
		}
	}

	FClockSave Clock;
	EXPECT_TRUE(!ReadClock(WriteClock({ std::numeric_limits<std::int64_t>::max() }), Clock, Problem), "a clock at the end of time is refused");
	EXPECT_TRUE(ReadClock(WriteClock({ 1'000'000 * MinutesPerDay }), Clock, Problem), "a clock a million days in still loads");
}

SIM_TEST("bytes that belong to another section, or to nothing, never load as an empty pot or an empty tray")
{
	FFieldWriter Nothing;
	const FSection Others[] = { FinishSection(1, Nothing), WriteClock({ 600 }), WriteRunInfo({ "VersionOne", "test" }), MakeSection(1, "cash 60") };
	for (const FSection& Other : Others)
	{
		FPlantSave Pot;
		FBatchSave Tray;
		std::string Problem;
		EXPECT_TRUE(!ReadPlant(Other, Pot, Problem) && !Problem.empty(), "refused as a pot");
		Problem.clear();
		EXPECT_TRUE(!ReadBatch(Other, Tray, Problem) && !Problem.empty(), "refused as a tray");
	}
	FPlantSave Pot;
	FBatchSave Tray;
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(FPlantSave{}), Pot, Problem) && !Pot.bHasPlant, "a pot saved empty still loads empty");
	EXPECT_TRUE(ReadBatch(WriteBatch(FBatchSave{}), Tray, Problem) && !Tray.bHasBatch, "and so does a tray");
}

SIM_TEST("a plant saved and loaded every few hours grows exactly like one that never was")
{
	const PlantSim::FRules& Rules = Data().RulesRow("VersionOne");
	for (const char* StrainName : { "ShortNotice", "RentParty" })
	{
		const PlantSim::FStrain& Strain = Data().Strain(StrainName);
		const int Hours = static_cast<int>(PlantSim::HoursPerDay * 12);

		FPot Straight;
		Straight.Plant = PlantSim::NewPlant(Rules);
		FPot Saved = Straight;
		FMemoryStorage Disk;
		int Loads = 0;
		bool bSameAllAlong = true;
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			TendOneHour(Straight, Strain, Rules, Hour);
			TendOneHour(Saved, Strain, Rules, Hour);
			if (Hour % 5 == 4)
			{
				Saved.Plant = SaveAndLoadPlant(Saved.Plant, Disk);
				++Loads;
			}
			bSameAllAlong = bSameAllAlong && SamePlant(Straight.Plant, Saved.Plant);
		}
		EXPECT_GT(Loads, 50, "the plant was saved and loaded many times");
		EXPECT_TRUE(bSameAllAlong, std::string(StrainName) + ": the saved plant matched the unsaved one every hour");
		EXPECT_TRUE(Straight.Plant.Stage != PlantSim::EStage::Seed && Straight.Plant.BudGrams > 0.f, std::string(StrainName) + ": the test grew a real plant");

		// Harvest both, then dry and cure, saving the batch every few hours.
		PlantSim::FBatch StraightBatch;
		PlantSim::FBatch SavedBatch;
		const bool bCut = PlantSim::Harvest(Straight.Plant, Strain, Rules, Rules.DefaultTrimQuality, StraightBatch)
			&& PlantSim::Harvest(Saved.Plant, Strain, Rules, Rules.DefaultTrimQuality, SavedBatch);
		EXPECT_TRUE(bCut, std::string(StrainName) + ": both plants could be harvested");
		for (int Hour = 0; Hour < 72; ++Hour)
		{
			if (Hour == 24)
			{
				PlantSim::MoveToJar(StraightBatch, Rules);
				PlantSim::MoveToJar(SavedBatch, Rules);
			}
			if (Hour % 12 == 0)
			{
				PlantSim::Burp(StraightBatch, Rules);
				PlantSim::Burp(SavedBatch, Rules);
			}
			PlantSim::AdvanceBatchGameHour(StraightBatch, Rules, 1.f);
			PlantSim::AdvanceBatchGameHour(SavedBatch, Rules, 1.f);
			if (Hour % 7 == 3)
			{
				FBatchSave Tray{ true, "VersionOne", SavedBatch };
				FBatchSave Back;
				std::string Problem;
				EXPECT_TRUE(ReadBatch(WriteBatch(Tray), Back, Problem), "the batch loads back");
				SavedBatch = Back.Batch;
			}
		}
		EXPECT_TRUE(SameBatch(StraightBatch, SavedBatch), std::string(StrainName) + ": the saved batch matches the unsaved one");
		const PlantSim::FQuality A = PlantSim::GradeBatch(StraightBatch, Rules);
		const PlantSim::FQuality B = PlantSim::GradeBatch(SavedBatch, Rules);
		EXPECT_TRUE(SameBits(A.Overall, B.Overall) && SameBits(A.WeightGrams, B.WeightGrams) && A.Grade == B.Grade,
			std::string(StrainName) + ": both batches get the same report card");
	}
}

SIM_TEST("a thirsty grow saved and loaded every few hours is cut with the same memory as one that never was")
{
	const PlantSim::FRules& Rules = Data().RulesRow("VersionOne");
	const PlantSim::FStrain& Strain = Data().Strain("ShortNotice");
	const PlantSim::FLamp Lamp{ 0.35f, 40.f, 25.f };
	// Watered only once its leaves hang, so the pot keeps drying out.
	const auto ThirstyHour = [&](PlantSim::FPlant& Plant, int Hour)
	{
		if (Plant.Water < 0.12f)
		{
			PlantSim::Water(Plant, Rules, 0.6f);
		}
		const bool bLampOn = Hour % PlantSim::HoursPerDay < 18;
		PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
	};

	PlantSim::FPlant Straight = PlantSim::NewPlant(Rules);
	PlantSim::FPlant Saved = Straight;
	FMemoryStorage Disk;
	for (int Hour = 0; Hour < 24 * 60 && Straight.Stage != PlantSim::EStage::Ripe; ++Hour)
	{
		ThirstyHour(Straight, Hour);
		ThirstyHour(Saved, Hour);
		if (Hour % 5 == 4)
		{
			Saved = SaveAndLoadPlant(Saved, Disk);
		}
	}
	EXPECT_TRUE(SamePlant(Straight, Saved), "the same plant, its trouble tallies too");
	PlantSim::FBatch Cut;
	PlantSim::FBatch CutSaved;
	EXPECT_TRUE(PlantSim::Harvest(Straight, Strain, Rules, 0.8f, Cut) && PlantSim::Harvest(Saved, Strain, Rules, 0.8f, CutSaved), "both can be cut");
	EXPECT_TRUE(Cut.WorstTrouble == PlantSim::ETrouble::Dry && Cut.WorstTroubleStress > 0.f && Cut.CutRipeness >= 1.f, "cut ripe, after a thirsty grow");
	FBatchSave Tray{ true, "VersionOne", CutSaved };
	FBatchSave Back;
	std::string Problem;
	EXPECT_TRUE(ReadBatch(WriteBatch(Tray), Back, Problem) && SameBatch(Cut, Back.Batch), "and the tray remembers it: " + Problem);
}

SIM_TEST("what a harvest remembers is saved only once there is something to remember, and broken values of it are refused")
{
	// Nothing troubled or cut yet: the new fields stay out, so such a save reads as it did before them.
	FFieldWriter Plain;
	WritePlantModel(Plain, PlantSim::NewPlant(Data().RulesRow("VersionOne")));
	EXPECT_TRUE(!FFieldReader(Plain.Bytes()).Has(29), "a plant nothing troubled writes no tallies");
	FFieldWriter PlainBatch;
	WriteBatchModel(PlainBatch, PlantSim::FBatch{});
	const FFieldReader PlainFields(PlainBatch.Bytes());
	EXPECT_TRUE(!PlainFields.Has(17) && !PlainFields.Has(18) && !PlainFields.Has(19), "a batch that remembers nothing writes none of it");

	std::string Problem;
	const auto ReadTallies = [&Problem](const float* Values, std::size_t Count, PlantSim::FPlant& Out)
	{
		FFieldWriter Model;
		WritePlantModel(Model, PlantSim::FPlant{});
		Model.WriteFloats(29, Values, Count);
		return ReadPlantModel(FFieldReader(Model.Bytes()), Out, Problem);
	};
	PlantSim::FPlant Back;
	const float Fewer[] = { 0.f, 0.5f, 0.25f }; // from a game with fewer troubles
	EXPECT_TRUE(ReadTallies(Fewer, 3, Back) && Back.TroubleStress[1] == 0.5f && Back.TroubleStress[2] == 0.25f && Back.TroubleStress[3] == 0.f,
		"a shorter list loads, and the troubles it lacks count nothing");
	float More[PlantSim::TroubleCount + 1] = {};
	More[1] = 0.5f;
	More[PlantSim::TroubleCount] = 0.25f; // one of a later game's
	EXPECT_TRUE(ReadTallies(More, PlantSim::TroubleCount + 1, Back) && Back.TroubleStress[1] == 0.5f, "a longer list loads, and keeps the troubles this game knows");
	for (float Bad : { -0.5f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 3.4e38f })
	{
		float Values[PlantSim::TroubleCount] = {};
		Values[2] = Bad;
		EXPECT_TRUE(!ReadTallies(Values, PlantSim::TroubleCount, Back), "a tally of " + std::to_string(Bad) + " is refused");
	}
	const auto ReadTrouble = [&Problem](std::int32_t Number, PlantSim::FBatch& Out)
	{
		FFieldWriter Model;
		WriteBatchModel(Model, PlantSim::FBatch{});
		Model.WriteInt32(18, Number);
		return ReadBatchModel(FFieldReader(Model.Bytes()), Out, Problem);
	};
	PlantSim::FBatch BatchBack;
	EXPECT_TRUE(!ReadTrouble(-1, BatchBack), "a trouble numbered -1 is refused");
	for (std::int32_t Later : { PlantSim::TroubleCount, 255 })
	{
		BatchBack.WorstTrouble = PlantSim::ETrouble::Dry;
		EXPECT_TRUE(ReadTrouble(Later, BatchBack) && BatchBack.WorstTrouble == PlantSim::ETrouble::None, "a later game's trouble " + std::to_string(Later) + " loads as none");
	}
}

SIM_TEST("a plant saved and loaded in the middle of broken nights goes on exactly like one that never was")
{
	// Standard numbers, slowed down so the plant is still flowering when its male flowers open.
	PlantSim::FRules Rules = Data().RulesRow("Standard");
	Rules.BiologySpeed = 1.f;
	EXPECT_GT(Rules.BrokenNightsToMaleFlowers, 0.f, "the Standard row has broken nights switched on");
	const PlantSim::FStrain& Strain = Data().Strain("QuietNeighbor");
	for (int Every : { 1, 5 })
	{
		PlantSim::FPlant Straight = PlantSim::NewPlant(Rules);
		Straight.Stage = PlantSim::EStage::Flowering;
		Straight.Frame = 0.5f;
		PlantSim::FPlant Saved = Straight;
		FMemoryStorage Disk;
		bool bSameAllAlong = true;
		bool bSameSignals = true;
		std::uint32_t Seen = PlantSim::Event::None;
		for (int Hour = 0; Hour < PlantSim::HoursPerDay * 8; ++Hour)
		{
			// 12 on, 12 off, with the lamp switched on for an hour in the dark on the first four nights.
			const int HourOfDay = Hour % PlantSim::HoursPerDay;
			const bool bLit = HourOfDay < 12 || (HourOfDay == 18 && Hour < PlantSim::HoursPerDay * 4);
			const PlantSim::FLight Light{ bLit ? 1.f : 0.f, 0.f };
			Straight.Water = Saved.Water = 0.5f;
			Straight.Feed = Saved.Feed = 0.5f;
			const std::uint32_t Events = PlantSim::AdvanceGameHour(Straight, Strain, Rules, Light);
			bSameSignals = bSameSignals && Events == PlantSim::AdvanceGameHour(Saved, Strain, Rules, Light);
			Seen |= Events;
			if (Hour % Every == Every - 1)
			{
				Saved = SaveAndLoadPlant(Saved, Disk);
			}
			bSameAllAlong = bSameAllAlong && SamePlant(Straight, Saved);
		}
		const std::string What = ", saved every " + std::to_string(Every) + " hours";
		EXPECT_TRUE(bSameAllAlong && bSameSignals, "the saved plant matched the unsaved one every hour, signals included" + What);
		const std::uint32_t All = PlantSim::Event::NightBroken | PlantSim::Event::GrewMaleFlowers | PlantSim::Event::MaleFlowersOpened;
		EXPECT_TRUE((Seen & All) == All, "the test broke nights, grew male flowers and opened them" + What);
		EXPECT_TRUE(PlantSim::HasOpenMaleFlowers(Saved) && Saved.NightTrouble > 0.f && Saved.NightTrouble < 1.f,
			"and ended with open flowers and the trouble fading" + What);
	}

	// A plant that has just started flowering in the dark saves that its hours are not counted yet.
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = "QuietNeighbor";
		Pot.RulesRow = "Standard";
		Pot.Plant = PlantSim::NewPlant(Rules);
		Pot.Plant.Stage = PlantSim::EStage::Flowering;
		Pot.Plant.NightHours = PlantSim::NightHoursWaiting;
		FPlantSave Back;
		std::string Problem;
		EXPECT_TRUE(ReadPlant(WritePlant(Pot), Back, Problem) && Back.Plant.NightHours == PlantSim::NightHoursWaiting,
			"a plant waiting for its first light loads still waiting");
	}

	// The hours since the last whole night must be inside a day, like the light history's position.
	for (int Hours : { -2, PlantSim::HoursPerDay, 1000000 })
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = "QuietNeighbor";
		Pot.RulesRow = "Standard";
		Pot.Plant = PlantSim::NewPlant(Rules);
		Pot.Plant.NightHours = Hours;
		FPlantSave Back;
		std::string Problem;
		EXPECT_TRUE(!ReadPlant(WritePlant(Pot), Back, Problem), "night hours of " + std::to_string(Hours) + " are refused");
	}

	// A plant that broken nights never touched is saved without them, as before the rule existed.
	FPlantSave Untouched;
	Untouched.bHasPlant = true;
	Untouched.StrainRow = "QuietNeighbor";
	Untouched.RulesRow = "Standard";
	Untouched.Plant = PlantSim::NewPlant(Rules);
	FPlantSave Touched = Untouched;
	Touched.Plant.NightHours = 5;
	EXPECT_LT(WritePlant(Untouched).Payload.size(), WritePlant(Touched).Payload.size(), "only a plant with night trouble writes it");
}

SIM_TEST("the version one save in Tests/Fixtures still loads (saves must never break)")
{
	// These files were made by the first version of the save code. They must keep
	// loading, with these exact values, in every later version of the game. Never
	// change or regenerate them: when a section's version goes up, add a new fixture
	// beside them and keep this test.
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/SaveVersion1/";
	FMemoryStorage Disk;
	bool bSnapshotRead = false;
	bool bJournalRead = false;
	Disk.Files["Run.fasave"] = ReadHexFile(Folder + "Run.fasave.hex", bSnapshotRead);
	Disk.Files["Run.fajournal"] = ReadHexFile(Folder + "Run.fajournal.hex", bJournalRead);
	EXPECT_TRUE(bSnapshotRead && bJournalRead, "the fixture files were found in " + Folder);

	FLoadReport Report;
	const FSections Loaded = Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the version one save loads cleanly: " + Report.Problem);
	EXPECT_TRUE(Report.JournalRecordsApplied == 3, "three changes came from its journal");
	EXPECT_TRUE(Disk.Files.at("Run.fasave")[4] == FileFormatVersion && Disk.Files.at("Run.fajournal") == EncodeJournalHeader(SnapshotMark(Disk.Files.at("Run.fasave"))),
		"and from now on it is kept in today's file layout");
	EXPECT_TRUE(Loaded.size() == 4, "it holds run info, the clock, a pot and a tray: " + Describe(Loaded));
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Batch, "Tray2" }) == 0, "the tray its journal deleted stays deleted");

	std::string Problem;
	FRunInfoSave Info;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::RunInfo, "" }) == 1 && ReadRunInfo(Loaded.at(FSectionId{ Section::RunInfo, "" }), Info, Problem), "run info: " + Problem);
	EXPECT_TRUE(Info.GameRulesRow == "VersionOne" && Info.SavedByBuild == "fixture-1", "run info values");

	FClockSave Clock;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Clock, "" }) == 1 && ReadClock(Loaded.at(FSectionId{ Section::Clock, "" }), Clock, Problem), "clock: " + Problem);
	EXPECT_TRUE(Clock.GameMinutes == 4865 && Clock.Day() == 4 && Clock.HourOfDay() == 9 && Clock.MinuteOfHour() == 5, "the clock reads 9:05 on day 4");

	FPlantSave Pot;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Plant, "Pot1" }) == 1 && ReadPlant(Loaded.at(FSectionId{ Section::Plant, "Pot1" }), Pot, Problem), "pot: " + Problem);
	EXPECT_TRUE(Pot.bHasPlant && Pot.StrainRow == "ShortNotice" && Pot.RulesRow == "VersionOne", "the pot holds Short Notice on version one rules");
	EXPECT_TRUE(Pot.Plant.Stage == PlantSim::EStage::Flowering, "the plant is flowering");
	EXPECT_TRUE(Pot.Plant.AgeHours == 820.f && Pot.Plant.Water == 0.427832842f && Pot.Plant.Health == 0.98963356f, "age, water and health");
	EXPECT_TRUE(Pot.Plant.Frame == 0.168459237f && Pot.Plant.LightHistory[5] == 0.0835031793f && Pot.Plant.LightHistoryNext == 17, "frame and light history");
	EXPECT_TRUE(Pot.LampHeightAboveSoilCm == 90.f && Pot.bLampOn && Pot.LampLightOutput == 0.35f, "the lamp");

	FBatchSave Tray;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Batch, "Tray1" }) == 1 && ReadBatch(Loaded.at(FSectionId{ Section::Batch, "Tray1" }), Tray, Problem), "tray: " + Problem);
	EXPECT_TRUE(Tray.bHasBatch && Tray.RulesRow == "VersionOne" && Tray.Batch.Stage == PlantSim::EBatchStage::Drying, "the tray holds a drying batch");
	EXPECT_TRUE(Tray.Batch.DryGrams == 4.47027349f && Tray.Batch.PotencyPercent == 10.4574881f, "its weight and potency");

	// Harvests didn't remember their grow yet: an old one reads as not known.
	bool bNothingCounted = true;
	for (float Tally : Pot.Plant.TroubleStress)
	{
		bNothingCounted = bNothingCounted && Tally == 0.f;
	}
	EXPECT_TRUE(bNothingCounted, "an old pot has no troubles counted");
	EXPECT_TRUE(Tray.Batch.CutRipeness < 0.f && Tray.Batch.WorstTrouble == PlantSim::ETrouble::None && Tray.Batch.WorstTroubleStress == 0.f
			&& Tray.Batch.Light < 0.f,
		"and an old harvest has nothing to remember");
}
