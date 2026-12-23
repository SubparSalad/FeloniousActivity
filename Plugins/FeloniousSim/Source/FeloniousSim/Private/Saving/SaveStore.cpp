// The save store. See SaveStore.h.
//
// File layouts (all numbers least significant byte first):
//
// Every file starts with an 8-byte header:
//   "FASV"           4 bytes
//   format version   2 bytes (FileFormatVersion)
//   kind             2 bytes (1 snapshot, 2 journal)
//
// A promise every later layout has to keep: these 8 bytes stay as they are in every file, and
// a snapshot ends in the CRC-32 of every byte before it. That is how an older game tells a save
// from a newer one apart from a damaged one.
//
// Snapshot, after the header:
//   last sequence    8 bytes: the number of the newest journal record it includes
//   section count    4 bytes
//   each section:    type (2), key size (2), key, version (2), payload size (4), payload
//   checksum         4 bytes: CRC-32 of every byte before it
//
// Journal, after the header:
//   mark             4 bytes: which snapshot its changes go on from. It is the CRC-32 of what that
//                    snapshot holds (its bytes between the header and the checksum), so two
//                    snapshots of the same moment have the same mark, whatever their layout
//   checksum         4 bytes: CRC-32 of the 12 bytes before it
// and then one record per save action:
//   body size        4 bytes
//   checksum         4 bytes: CRC-32 of the body
//   body:            sequence (8), change count (2), then each change:
//                    op (1: put, 2: remove), type (2), key size (2), key,
//                    and for a put: version (2), payload size (4), payload
// A record holds every change of one action (a sale: cash in, bag out), so the
// checksum makes the whole action reach the save or none of it.
//
// Owner file: the 8-byte number of the store that opened the save last. It isn't
// part of the save itself, so it has no header and a damaged one does no harm.
//
// Older layouts, still read:
//   1  The journal had no mark and no checksum of it: its records came right after the header.
//      The snapshot was as it is now.

#include "Saving/SaveStore.h"

#include "SaveBytes.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <limits>
#include <set>
#include <utility>

namespace SaveSim
{
	namespace
	{
		constexpr std::uint8_t Magic[4] = { 'F', 'A', 'S', 'V' };
		constexpr std::uint16_t KindSnapshot = 1;
		constexpr std::uint16_t KindJournal = 2;
		constexpr std::size_t HeaderSize = 8;
		static_assert(JournalHeaderSize == HeaderSize + 4 + 4, "a journal's header ends in its mark and the checksum");
		constexpr std::uint16_t FirstMarkedLayout = 2; // journals before it don't say which snapshot they go on from
		constexpr std::size_t RecordPrefixSize = 8; // body size and checksum
		constexpr std::size_t SectionPrefixSize = 2 + 2 + 2 + 4; // type, key size, version and payload size
		constexpr std::size_t MaxKeyBytes = 0xFFFF;
		constexpr std::size_t MaxChangesPerRecord = 0xFFFF;
		constexpr std::size_t MaxRecordBytes = 64 * 1024 * 1024;
		constexpr std::uint8_t OpPut = 1;
		constexpr std::uint8_t OpRemove = 2;

		// The checksum takes eight bytes at a time ("slicing by 8"). Row 0 is the usual table, what
		// one byte does to the checksum. Row N is what that byte does when N more follow it.
		struct FCrcTable
		{
			std::uint32_t Entries[8][256] = {};

			constexpr FCrcTable()
			{
				for (std::uint32_t Index = 0; Index < 256; ++Index)
				{
					std::uint32_t Value = Index;
					for (int Bit = 0; Bit < 8; ++Bit)
					{
						Value = (Value & 1u) ? (0xEDB88320u ^ (Value >> 1)) : (Value >> 1);
					}
					Entries[0][Index] = Value;
				}
				for (int Row = 1; Row < 8; ++Row)
				{
					for (std::uint32_t Index = 0; Index < 256; ++Index)
					{
						const std::uint32_t Before = Entries[Row - 1][Index];
						Entries[Row][Index] = Entries[0][Before & 0xFFu] ^ (Before >> 8);
					}
				}
			}
		};

		constexpr FCrcTable CrcTable;

		void PutHeader(FBytes& Out, std::uint16_t Kind)
		{
			Bytes::PutBytes(Out, Magic, sizeof(Magic));
			Bytes::PutU16(Out, FileFormatVersion);
			Bytes::PutU16(Out, Kind);
		}

		// Whether the file ends in the checksum of everything before it, as every snapshot does.
		bool EndsInItsChecksum(const FBytes& Data)
		{
			if (Data.size() < HeaderSize + 4)
			{
				return false;
			}
			const std::size_t BodyEnd = Data.size() - 4;
			return Crc32(Data.data(), BodyEnd) == Bytes::FCursor(Data.data() + BodyEnd, 4).U32();
		}

		// Reads a file header. Returns Ok, Damaged (not our file, or the wrong kind) or Newer.
		EDecode ReadHeader(Bytes::FCursor& Cursor, std::uint16_t ExpectedKind)
		{
			if (Cursor.Remaining() < HeaderSize)
			{
				return EDecode::Damaged;
			}
			for (std::uint8_t Expected : Magic)
			{
				if (Cursor.U8() != Expected)
				{
					return EDecode::Damaged;
				}
			}
			const std::uint16_t Version = Cursor.U16();
			const std::uint16_t Kind = Cursor.U16();
			if (Version == 0)
			{
				return EDecode::Damaged;
			}
			if (Version > FileFormatVersion)
			{
				return EDecode::Newer;
			}
			return Kind == ExpectedKind ? EDecode::Ok : EDecode::Damaged;
		}

		// The layout a file says it has. Only for one whose header ReadHeader has read.
		std::uint16_t LayoutOf(const FBytes& File)
		{
			return Bytes::FCursor(File.data() + sizeof(Magic), 2).U16();
		}

		// What a journal is to the snapshot that was loaded.
		enum class EJournalOf : std::uint8_t
		{
			ThisSnapshot,    // its changes go on from it
			CantSay,         // its mark is damaged. Its changes have checksums of their own, and may be used
			AnotherSnapshot, // its changes go on from some other moment, or some other copy of the run
			Nothing          // it was cut off while it was being emptied: there is nothing in it
		};

		// Reads the rest of a journal's header, from right after its first eight bytes, and compares
		// it with the loaded snapshot's layout and mark. Leaves the cursor at the first record.
		EJournalOf ReadJournalMark(Bytes::FCursor& Cursor, const FBytes& Journal, std::uint16_t SnapshotLayout, std::uint32_t Mark)
		{
			if (LayoutOf(Journal) < FirstMarkedLayout)
			{
				// An old journal doesn't say. Beside an old snapshot it is used, as it always was. But the
				// game that writes a newer snapshot empties the old journal right after, so beside one of
				// those it is a leftover from that very moment, or it was put here from somewhere else.
				return SnapshotLayout < FirstMarkedLayout ? EJournalOf::ThisSnapshot : EJournalOf::AnotherSnapshot;
			}
			if (Cursor.Remaining() < JournalHeaderSize - HeaderSize)
			{
				return EJournalOf::Nothing;
			}
			const std::uint32_t Said = Cursor.U32();
			const std::uint32_t Checksum = Cursor.U32();
			if (Crc32(Journal.data(), JournalHeaderSize - 4) != Checksum)
			{
				return EJournalOf::CantSay;
			}
			return Said == Mark ? EJournalOf::ThisSnapshot : EJournalOf::AnotherSnapshot;
		}

		void PutKey(FBytes& Out, const std::string& Key)
		{
			Bytes::PutU16(Out, static_cast<std::uint16_t>(Key.size()));
			Bytes::PutBytes(Out, reinterpret_cast<const std::uint8_t*>(Key.data()), Key.size());
		}

		bool ReadKey(Bytes::FCursor& Cursor, std::string& Out)
		{
			const std::uint16_t Size = Cursor.U16();
			const std::uint8_t* Start = Cursor.Here();
			if (!Cursor.Skip(Size))
			{
				return false;
			}
			Out.assign(reinterpret_cast<const char*>(Start), Size);
			return true;
		}

		// How many bytes EncodeJournalRecord makes of these changes.
		std::size_t RecordSize(const std::vector<FChange>& Changes)
		{
			std::size_t Total = RecordPrefixSize + 8 + 2;
			for (const FChange& Change : Changes)
			{
				Total += 1 + 2 + 2 + Change.Id.Key.size() + (Change.bRemove ? 0 : 2 + 4 + Change.Section.Payload.size());
			}
			return Total;
		}

		// One journal record, read back.
		struct FRecord
		{
			std::uint64_t Sequence = 0;
			std::vector<FChange> Changes;
		};

		// Reads the next journal record. Returns false, without moving past it, if the
		// record is cut off or damaged.
		bool ReadRecord(Bytes::FCursor& Cursor, FRecord& Out)
		{
			if (Cursor.Remaining() < RecordPrefixSize)
			{
				return false;
			}
			Bytes::FCursor Peek = Cursor;
			const std::uint32_t BodySize = Peek.U32();
			const std::uint32_t Checksum = Peek.U32();
			if (BodySize > MaxRecordBytes || BodySize > Peek.Remaining())
			{
				return false;
			}
			// The checksum comes last, not first: the cursor can't read outside the body whatever is in
			// it, and bytes that aren't a record (see NewestInJournal) nearly always show it right away.
			const std::uint8_t* Body = Peek.Here();
			Bytes::FCursor BodyCursor(Body, BodySize);
			FRecord Record;
			Record.Sequence = BodyCursor.U64();
			if (Record.Sequence > HighestSequence)
			{
				return false; // not a number the game ever wrote
			}
			const std::uint16_t Count = BodyCursor.U16();
			for (std::uint16_t Index = 0; Index < Count && BodyCursor.Ok(); ++Index)
			{
				FChange Change;
				const std::uint8_t Op = BodyCursor.U8();
				Change.Id.Type = BodyCursor.U16();
				if (!ReadKey(BodyCursor, Change.Id.Key))
				{
					return false;
				}
				if (Op == OpPut)
				{
					Change.Section.Version = BodyCursor.U16();
					const std::uint32_t Size = BodyCursor.U32();
					const std::uint8_t* Start = BodyCursor.Here();
					if (Size > MaxSectionBytes || !BodyCursor.Skip(Size))
					{
						return false;
					}
					Change.Section.Payload.assign(Start, Start + Size);
				}
				else if (Op == OpRemove)
				{
					Change.bRemove = true;
				}
				else
				{
					return false;
				}
				Record.Changes.push_back(std::move(Change));
			}
			if (!BodyCursor.AtEnd() || Crc32(Body, BodySize) != Checksum)
			{
				return false;
			}

			Peek.Skip(BodySize);
			Cursor = Peek;
			Out = std::move(Record);
			return true;
		}

		// The number of the newest change in the rest of a journal, from a record at Cursor that can't
		// be read. LastRead is the number of the one before it. Whole records may follow the damaged one.
		// They can't be used, because they build on what is missing, but their numbers say how much that is.
		std::uint64_t NewestInJournal(Bytes::FCursor Cursor, std::uint64_t LastRead)
		{
			std::uint64_t Newest = LastRead;
			bool bEndsWhole = Cursor.Remaining() == 0;
			while (Cursor.Remaining() > 0)
			{
				FRecord Record;
				bEndsWhole = ReadRecord(Cursor, Record);
				if (bEndsWhole)
				{
					Newest = Record.Sequence;
				}
				else
				{
					Cursor.Skip(1);
				}
			}
			return bEndsWhole ? Newest : Newest + 1; // at least one more, which can't be read
		}

		// A number for one store, different from every other store's: in this copy of the
		// game (the counter), and in any other copy running at the same time (the clock and
		// where the store sits in memory). Never 0.
		std::uint64_t NewOwnerNumber(const void* Store)
		{
			static std::atomic<std::uint64_t> Counter{ 0 };
			std::uint64_t Value = static_cast<std::uint64_t>(std::chrono::system_clock::now().time_since_epoch().count())
				^ static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(Store))
				^ (++Counter << 40);
			// SplitMix64, so numbers made close together still differ in every byte.
			Value += 0x9E3779B97F4A7C15ull;
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			Value ^= Value >> 31;
			return Value == 0 ? 1 : Value;
		}

		FBytes EncodeOwner(std::uint64_t Number)
		{
			FBytes Out;
			Bytes::PutU64(Out, Number);
			return Out;
		}
	}

	std::uint32_t Crc32(const std::uint8_t* Data, std::size_t Size)
	{
		std::uint32_t Crc = 0xFFFFFFFFu;
		const auto& Table = CrcTable.Entries;
		std::size_t Index = 0;
		for (; Size - Index >= 8; Index += 8)
		{
			const std::uint8_t* const At = Data + Index;
			Crc = Table[7][(Crc ^ At[0]) & 0xFFu] ^ Table[6][((Crc >> 8) ^ At[1]) & 0xFFu]
				^ Table[5][((Crc >> 16) ^ At[2]) & 0xFFu] ^ Table[4][((Crc >> 24) ^ At[3]) & 0xFFu]
				^ Table[3][At[4]] ^ Table[2][At[5]] ^ Table[1][At[6]] ^ Table[0][At[7]];
		}
		for (; Index < Size; ++Index)
		{
			Crc = Table[0][(Crc ^ Data[Index]) & 0xFFu] ^ (Crc >> 8);
		}
		return Crc ^ 0xFFFFFFFFu;
	}

	FBytes EncodeSnapshot(const FSections& Sections, std::uint64_t LastSequence)
	{
		std::size_t Total = HeaderSize + 8 + 4 + 4;
		for (const auto& [Id, Section] : Sections)
		{
			Total += SectionPrefixSize + Id.Key.size() + Section.Payload.size();
		}
		FBytes Out;
		Out.reserve(Total);
		PutHeader(Out, KindSnapshot);
		Bytes::PutU64(Out, LastSequence);
		Bytes::PutU32(Out, static_cast<std::uint32_t>(Sections.size()));
		for (const auto& [Id, Section] : Sections)
		{
			Bytes::PutU16(Out, Id.Type);
			PutKey(Out, Id.Key);
			Bytes::PutU16(Out, Section.Version);
			Bytes::PutU32(Out, static_cast<std::uint32_t>(Section.Payload.size()));
			Bytes::PutBytes(Out, Section.Payload.data(), Section.Payload.size());
		}
		Bytes::PutU32(Out, Crc32(Out.data(), Out.size()));
		return Out;
	}

	EDecode DecodeSnapshot(const FBytes& Data, FSections& OutSections, std::uint64_t& OutLastSequence)
	{
		Bytes::FCursor Cursor(Data.data(), Data.size());
		const EDecode Header = ReadHeader(Cursor, KindSnapshot);
		if (Header == EDecode::Damaged)
		{
			return Header;
		}
		// Check the whole file before believing any of it, and that goes for the version too: one
		// damaged bit there looks just like a newer game.
		if (!EndsInItsChecksum(Data))
		{
			return EDecode::Damaged;
		}
		if (Header == EDecode::Newer)
		{
			return Header;
		}

		Bytes::FCursor Body(Data.data() + HeaderSize, Data.size() - 4 - HeaderSize);
		const std::uint64_t LastSequence = Body.U64();
		if (LastSequence > HighestSequence)
		{
			return EDecode::Damaged; // not a number the game ever wrote
		}
		const std::uint32_t Count = Body.U32();
		FSections Sections;
		for (std::uint32_t Index = 0; Index < Count; ++Index)
		{
			FSectionId Id;
			Id.Type = Body.U16();
			if (!ReadKey(Body, Id.Key))
			{
				return EDecode::Damaged;
			}
			FSection Section;
			Section.Version = Body.U16();
			const std::uint32_t Size = Body.U32();
			const std::uint8_t* Start = Body.Here();
			if (Size > MaxSectionBytes || !Body.Skip(Size))
			{
				return EDecode::Damaged;
			}
			Section.Payload.assign(Start, Start + Size);
			Sections[std::move(Id)] = std::move(Section);
		}
		if (!Body.AtEnd())
		{
			return EDecode::Damaged;
		}
		OutSections = std::move(Sections);
		OutLastSequence = LastSequence;
		return EDecode::Ok;
	}

	std::uint32_t SnapshotMark(const FBytes& Snapshot)
	{
		// Without the header, whose layout number says nothing about the moment. And without the
		// checksum: with that at the end, any two snapshots of the same size would have the same mark.
		return Snapshot.size() < HeaderSize + 4 ? 0 : Crc32(Snapshot.data() + HeaderSize, Snapshot.size() - HeaderSize - 4);
	}

	FBytes EncodeJournalHeader(std::uint32_t Mark)
	{
		FBytes Out;
		PutHeader(Out, KindJournal);
		Bytes::PutU32(Out, Mark);
		Bytes::PutU32(Out, Crc32(Out.data(), Out.size()));
		return Out;
	}

	FBytes EncodeJournalRecord(std::uint64_t Sequence, const std::vector<FChange>& Changes)
	{
		FBytes Out;
		Out.reserve(RecordSize(Changes));
		Out.resize(RecordPrefixSize); // filled in at the end, when the body is known
		Bytes::PutU64(Out, Sequence);
		Bytes::PutU16(Out, static_cast<std::uint16_t>(Changes.size()));
		for (const FChange& Change : Changes)
		{
			Bytes::PutU8(Out, Change.bRemove ? OpRemove : OpPut);
			Bytes::PutU16(Out, Change.Id.Type);
			PutKey(Out, Change.Id.Key);
			if (!Change.bRemove)
			{
				Bytes::PutU16(Out, Change.Section.Version);
				Bytes::PutU32(Out, static_cast<std::uint32_t>(Change.Section.Payload.size()));
				Bytes::PutBytes(Out, Change.Section.Payload.data(), Change.Section.Payload.size());
			}
		}
		const std::size_t BodySize = Out.size() - RecordPrefixSize;
		Bytes::SetNumber(Out.data(), static_cast<std::uint32_t>(BodySize));
		Bytes::SetNumber(Out.data() + 4, Crc32(Out.data() + RecordPrefixSize, BodySize));
		return Out;
	}

	// ---- The store ----

	FSaveStore::FSaveStore(IStorage& InStorage, std::string InSlot)
		: Storage(InStorage), Slot(std::move(InSlot)), OwnerNumber(NewOwnerNumber(this))
	{
	}

	// The owner file is a guard, never a reason to stop saving by itself: if it can't be
	// written, this copy saves as before, just without noticing another copy.
	void FSaveStore::TakeOwnership()
	{
		bOwnsSave = Storage.Write(OwnerName(), EncodeOwner(OwnerNumber));
		bOpenedElsewhere = false;
	}

	bool FSaveStore::StillOwnsSave()
	{
		if (bOpenedElsewhere)
		{
			return false;
		}
		// Only another copy's number counts. A missing or unreadable owner file says nothing
		// about who else is playing, so it never stops this copy saving. Two copies running at
		// the same moment could still both pass this check just before the other writes; it
		// is meant for a second window or copy opened later, not for writes racing in parallel.
		FBytes Owner;
		if (!bOwnsSave || !Storage.Read(OwnerName(), Owner) || Owner == EncodeOwner(OwnerNumber))
		{
			return true;
		}
		bOpenedElsewhere = true;
		bCanWrite = false;
		return false;
	}

	FLoadReport FSaveStore::Load(FSectionCheck Check)
	{
		FLoadReport Report;
		Sections.clear();
		Sequence = 0;
		JournalSize = 0;
		SnapshotBytes = 0;
		bCanWrite = false;
		bSnapshotOnDiskIsGood = false;
		bNextIsNewest = false;
		bNeedsCompact = false;
		bOwnsSave = false;
		bOpenedElsewhere = false;
		WhyNoWriting = ESaveProblem::None;

		// A file that is there but can't be read (another program has it open, or the disk
		// gave an error) is not a missing file: it may hold the newest progress. It is never
		// taken for "no save yet", and nothing is written over a file that may be the only
		// copy of that progress.
		std::string Unreadable; // the first such file that may be the newest copy of the save
		bool bBackupUnreadable = false;
		const auto Refuse = [this, &Report](const std::string& Name)
		{
			Sections.clear();
			Sequence = 0;
			bSnapshotOnDiskIsGood = false;
			Report.bFoundSave = true;
			Report.SnapshotFile.clear();
			WhyNoWriting = ESaveProblem::CantRead;
			Report.Problem = "A save file (" + Name + ") is there but can't be read right now. Another program may have it open. "
				"The save has not been changed. Close the game and try again.";
		};

		const auto RefuseNewer = [this, &Report]()
		{
			Sections.clear(); // nothing from an older copy is handed to the game either
			Sequence = 0;
			bSnapshotOnDiskIsGood = false;
			Report.bFoundSave = true;
			Report.SnapshotFile.clear();
			WhyNoWriting = ESaveProblem::NewerVersion;
			Report.Problem = "This save was made by a newer version of the game. Update the game to keep playing it. The save has not been changed.";
		};

		// 1. The snapshot. A crash while compacting can leave the newest one in the
		// .next file, so every candidate is read and the newest good one wins. The
		// backup is the exception: it only counts when the main file is missing or damaged.
		bool bAnySnapshotFile = false;
		bool bFoundGood = false;
		bool bMainDamaged = false;
		bool bMainGood = false;
		bool bSparePassedOver = false;
		std::size_t PassedOverNote = 0;
		std::uint64_t MainSequence = 0;
		std::uint16_t SnapshotLayout = FileFormatVersion; // of the one that is loaded, like its mark
		std::uint32_t Mark = 0;
		const std::string Candidates[] = { SnapshotName(), NextName(), BackupName() };
		for (const std::string& Name : Candidates)
		{
			FBytes Data;
			if (!Storage.Read(Name, Data))
			{
				if (Storage.Exists(Name))
				{
					if (Name == BackupName())
					{
						bBackupUnreadable = true;
					}
					else if (Unreadable.empty())
					{
						Unreadable = Name;
					}
				}
				continue;
			}
			// A damaged .next file is only a snapshot that was being written when the game
			// stopped. It doesn't count as a save on its own.
			bAnySnapshotFile = bAnySnapshotFile || Name != NextName();
			FSections Read;
			std::uint64_t ReadSequence = 0;
			const EDecode Result = DecodeSnapshot(Data, Read, ReadSequence);
			if (Result == EDecode::Newer)
			{
				RefuseNewer();
				return Report;
			}
			if (Result == EDecode::Damaged)
			{
				bMainDamaged = bMainDamaged || Name == SnapshotName();
				if (Name != NextName())
				{
					Report.Notes.push_back(Name + " is damaged and was skipped.");
				}
				continue;
			}
			// The backup is the main file from one tidy-up earlier, so beside a good main file it is
			// never the newer of the two. One that says it is was left by another copy of the run:
			// a kept copy of the save was put back over this folder, and its own files replaced only
			// the ones of the same name. Loading it would quietly undo what the player put back.
			if (Name == BackupName() && bMainGood)
			{
				if (ReadSequence > MainSequence)
				{
					bSparePassedOver = true;
					PassedOverNote = Report.Notes.size();
					Report.Notes.push_back(Name + " is from a later moment than " + SnapshotName() + ", so it belongs to another copy of this save and was passed over.");
				}
				continue;
			}
			if (Name == SnapshotName())
			{
				bMainGood = true;
				MainSequence = ReadSequence;
			}
			if (!bFoundGood || ReadSequence > Sequence)
			{
				bFoundGood = true;
				Sections = std::move(Read);
				Sequence = ReadSequence;
				Report.SnapshotFile = Name;
				SnapshotBytes = Data.size();
				SnapshotLayout = LayoutOf(Data);
				Mark = SnapshotMark(Data);
				// A good main file beside a newer .next one is still worth keeping, as the backup.
				bSnapshotOnDiskIsGood = Name == SnapshotName() || (bSnapshotOnDiskIsGood && Name == NextName());
				bNextIsNewest = Name == NextName();
			}
		}

		FBytes Journal;
		const bool bHasJournal = Storage.Read(JournalName(), Journal);
		if (!bHasJournal && Unreadable.empty() && Storage.Exists(JournalName()))
		{
			Unreadable = JournalName();
		}

		// The snapshot, the .next file and the journal can each hold the newest progress, so
		// one of them being unreadable refuses the save. The backup is always older than a good
		// snapshot, so it only matters when it may be the one good copy left.
		if (!Unreadable.empty())
		{
			Refuse(Unreadable);
			return Report;
		}
		if (bBackupUnreadable)
		{
			if (!bFoundGood)
			{
				Refuse(BackupName());
				return Report;
			}
			Report.Notes.push_back(BackupName() + " is there but couldn't be read; the save was loaded without it.");
		}

		if (!bFoundGood)
		{
			if (bAnySnapshotFile || bHasJournal)
			{
				Report.bFoundSave = true;
				WhyNoWriting = ESaveProblem::Damaged;
				Report.Problem = "The save files are damaged and no good copy was found. They have been left as they are.";
				return Report;
			}
			// No save yet: start an empty one.
			Report.bLoaded = true;
			TakeOwnership();
			bCanWrite = true;
			bNeedsCompact = true;
			Report.bCanWrite = Compact();
			if (!Report.bCanWrite)
			{
				Report.Problem = "The game can't write to its save folder, so progress won't be saved.";
			}
			return Report;
		}

		// A newer game keeps an older game's last save as its backup, so with a damaged main file the
		// backup can look like all there is. The journal beside it still says whose save this is.
		Bytes::FCursor Cursor(Journal.data(), Journal.size());
		const EDecode JournalHeader = ReadHeader(Cursor, KindJournal);
		if (JournalHeader == EDecode::Newer && Report.SnapshotFile == BackupName())
		{
			RefuseNewer();
			return Report;
		}

		Report.bFoundSave = true;
		Report.SnapshotSequence = Sequence;
		if (Report.SnapshotFile != SnapshotName())
		{
			Report.Notes.push_back("Loaded from " + Report.SnapshotFile + ".");
		}

		// 2. The journal: every change since the snapshot, in order.
		std::uint64_t Newest = Sequence; // the newest change there is a sign of, whether it can be used or not
		bool bMissing = false;           // changes are missing before the ones in the journal
		const bool bJournalDamaged = JournalHeader != EDecode::Ok && Journal.size() >= HeaderSize;
		const EJournalOf JournalOf = JournalHeader == EDecode::Ok ? ReadJournalMark(Cursor, Journal, SnapshotLayout, Mark) : EJournalOf::Nothing;
		if (JournalOf == EJournalOf::Nothing)
		{
			// Left behind by a crash while the journal was being emptied, or damaged. A journal is
			// always written by the same version as its snapshot, which was readable, so one that
			// claims to be newer is damaged too. Either way the snapshot is the best that can be done.
			Report.JournalBytesDropped = Journal.size();
			if (bJournalDamaged && Journal.size() > JournalHeaderSize) // a shorter one holds no change, whatever its layout
			{
				Newest = std::max(Newest, NewestInJournal(Bytes::FCursor(Journal.data() + HeaderSize, Journal.size() - HeaderSize), Sequence));
			}
		}
		else
		{
			FRecord Record;
			while (Cursor.Remaining() > 0)
			{
				if (!ReadRecord(Cursor, Record))
				{
					Report.JournalBytesDropped = Cursor.Remaining();
					Newest = std::max(Newest, NewestInJournal(Cursor, Record.Sequence > 0 ? Record.Sequence : Sequence));
					break;
				}
				if (Record.Sequence <= Sequence)
				{
					continue; // already in the snapshot
				}
				// A record that is passed over takes every record after it along: they build on it.
				if (Newest == Sequence && Record.Sequence != Sequence + 1)
				{
					// Changes are missing between the snapshot and this record: the snapshot
					// came from the backup. Mixing older and newer sections could, say, keep a
					// bag that was already sold, so the backup is used as it is.
					bMissing = true;
				}
				Newest = std::max(Newest, Record.Sequence);
				if (bMissing || JournalOf == EJournalOf::AnotherSnapshot)
				{
					// Another copy of the run counts its changes the same way, so its numbers can
					// follow on from this snapshot by chance. Only the mark tells the two apart, and
					// the other copy's cash on top of this one's bags would be a moment that never was.
					continue;
				}
				Sequence = Record.Sequence;
				++Report.JournalRecordsApplied;
				for (FChange& Change : Record.Changes)
				{
					if (Change.bRemove)
					{
						Sections.erase(Change.Id);
					}
					else
					{
						Sections[Change.Id] = std::move(Change.Section);
					}
				}
			}
		}

		if (JournalOf == EJournalOf::CantSay && Report.JournalRecordsApplied > 0)
		{
			Report.Notes.push_back("The start of the journal is damaged, so whether it goes on from " + Report.SnapshotFile + " couldn't be checked. Its changes were used.");
		}

		// What was lost, in words, and whether the journal is worth keeping for a bug report. The
		// power going out in the middle of the last change is the everyday case, and isn't.
		const std::uint64_t Lost = Newest - Sequence;
		const std::string HowMany = std::to_string(Lost);
		const std::string DroppedBytes = " (" + std::to_string(Report.JournalBytesDropped) + " bytes)";
		bool bKeepJournalCopy = false;
		if (Lost > 0 && (bMissing || (bMainDamaged && Report.SnapshotFile == BackupName() && Report.JournalRecordsApplied == 0)))
		{
			bKeepJournalCopy = true;
			Report.Notes.push_back(Report.SnapshotFile == BackupName()
				? "The newest changes, at least " + HowMany + ", couldn't be used because the main save file is " + (bMainDamaged ? "damaged" : "missing")
					+ "; the save was loaded from the backup."
				// A good main file with changes missing after it: the journal is from a later moment of
				// the run than the file beside it, as when one file of a kept copy is put back alone.
				: "The journal goes on from a later moment than " + Report.SnapshotFile + ", so its changes (at least " + HowMany
					+ " since then) couldn't be used; the save was loaded from " + Report.SnapshotFile + " alone.");
		}
		else if (Lost > 0 && JournalOf == EJournalOf::AnotherSnapshot)
		{
			// Nothing is missing and nothing is damaged: only the mark says it.
			bKeepJournalCopy = true;
			Report.Notes.push_back("The journal belongs to another copy of this save, not to " + Report.SnapshotFile + ", so its changes (at least " + HowMany
				+ ") weren't used; the save was loaded from " + Report.SnapshotFile + " alone.");
		}
		else if (bJournalDamaged)
		{
			bKeepJournalCopy = Lost > 0;
			Report.Notes.push_back("The journal is damaged; the save was loaded from the snapshot alone" + (Lost > 0
				? ", and the changes since then (" + HowMany + ") are lost." : std::string(".")));
		}
		else if (Lost > 1)
		{
			bKeepJournalCopy = true;
			Report.Notes.push_back("The journal is damaged partway, so the last " + HowMany + " changes" + DroppedBytes + " are lost; everything before them was kept.");
		}
		else if (Lost == 1)
		{
			Report.Notes.push_back("The last change in the journal was cut off" + DroppedBytes + " and was dropped; everything before it was kept.");
		}
		Report.ChangesLost = static_cast<int>(std::min<std::uint64_t>(Lost, static_cast<std::uint64_t>(std::numeric_limits<int>::max())));
		// Until the journal is emptied below, those records are still on disk. Numbering goes
		// on after them, so none of them can ever look like the next change to this save. A
		// change torn off after the very last number there is gets no number of its own: nothing
		// is ever written with one the next start would refuse.
		Sequence = std::min(Newest, HighestSequence);

		Report.LastSequence = Sequence;
		if (Check != nullptr && !Check(Sections, Report.Problem))
		{
			Sections.clear();
			WhyNoWriting = ESaveProblem::NewerVersion;
			return Report;
		}
		Report.bLoaded = true;

		// 3. Tidy up: one fresh snapshot, an empty journal. This also clears any
		// cut-off record, so new changes are never written after a broken one.
		// First this copy takes the save, so any other copy that has it open stops writing.
		TakeOwnership();
		bCanWrite = true;
		bNeedsCompact = true;
		// Passing a spare file over was a guess about which run the player meant, and nothing is
		// thrown away on a guess: it gets another name before the tidy-up puts a new spare in its place.
		if (bSparePassedOver && Storage.Rename(BackupName(), OtherCopyName()))
		{
			Report.Notes[PassedOverNote] += " It is kept as " + OtherCopyName() + ", which the game never reads.";
		}
		Report.bCanWrite = Compact();
		if (!Report.bCanWrite)
		{
			Report.Problem = "The save loaded, but the game can't write to its save folder, so new progress won't be saved.";
		}
		else if (bKeepJournalCopy)
		{
			// Only now: the save comes first, and emptying the journal has made the room its copy takes.
			if (Storage.Write(DamagedJournalName(), Journal))
			{
				Report.Notes.back() += " A copy of the journal was kept as " + DamagedJournalName() + ".";
			}
			else
			{
				Storage.Remove(DamagedJournalName()); // half a copy is no use, and takes up room
			}
		}
		return Report;
	}

	ESaveProblem FSaveStore::Problem() const
	{
		if (bOpenedElsewhere)
		{
			return ESaveProblem::OpenElsewhere;
		}
		if (!bCanWrite)
		{
			return WhyNoWriting;
		}
		// While a whole new snapshot is still owed, the last change didn't reach the disk in full.
		return bNeedsCompact ? ESaveProblem::CantWrite : ESaveProblem::None;
	}

	const char* ProblemRow(ESaveProblem Problem)
	{
		switch (Problem)
		{
		case ESaveProblem::NewerVersion:
			return "Save_NewerVersion";
		case ESaveProblem::CantRead:
			return "Save_CantRead";
		case ESaveProblem::Damaged:
			return "Save_Damaged";
		case ESaveProblem::CantWrite:
			return "Save_CantWrite";
		case ESaveProblem::OpenElsewhere:
			return "Save_OpenElsewhere";
		default:
			return "";
		}
	}

	const FSection* FSaveStore::Find(std::uint16_t Type, const std::string& Key) const
	{
		const auto It = Sections.find(FSectionId{ Type, Key });
		return It == Sections.end() ? nullptr : &It->second;
	}

	bool FSaveStore::Put(std::uint16_t Type, const std::string& Key, FSection Section)
	{
		std::vector<FChange> Changes(1);
		Changes[0].Id = FSectionId{ Type, Key };
		Changes[0].Section = std::move(Section);
		return Apply(std::move(Changes));
	}

	bool FSaveStore::Remove(std::uint16_t Type, const std::string& Key)
	{
		std::vector<FChange> Changes(1);
		Changes[0].Id = FSectionId{ Type, Key };
		Changes[0].bRemove = true;
		return Apply(std::move(Changes));
	}

	bool FSaveStore::Apply(std::vector<FChange> Changes)
	{
		if (!bCanWrite)
		{
			return false;
		}
		for (const FChange& Change : Changes)
		{
			if (Change.Id.Key.size() > MaxKeyBytes || Change.Section.Payload.size() > MaxSectionBytes)
			{
				return false;
			}
		}

		// Keep only the changes that change something. When one action writes a section more than
		// once, as a pot does while eight hours are slept through, only the last one counts: the
		// action is saved whole or not at all, so nobody could ever load the ones before it.
		std::vector<FChange> Effective;
		Effective.reserve(Changes.size());
		std::set<FSectionId> Seen;
		for (auto Change = Changes.rbegin(); Change != Changes.rend(); ++Change)
		{
			if (!Seen.insert(Change->Id).second)
			{
				continue;
			}
			const auto It = Sections.find(Change->Id);
			const bool bNothingNew = Change->bRemove ? It == Sections.end() : It != Sections.end() && It->second == Change->Section;
			if (!bNothingNew)
			{
				Effective.push_back(std::move(*Change));
			}
		}
		std::reverse(Effective.begin(), Effective.end()); // back in the order they were made
		if (Effective.size() > MaxChangesPerRecord)
		{
			return false;
		}
		if (Effective.empty())
		{
			// Nothing changed. If an earlier write failed, memory is still ahead of the disk, and
			// this is a good moment to try again before saying that all is saved.
			return !bNeedsCompact || Compact();
		}

		// Only a file made by hand stands at the last change number there is. One more change
		// would get a number the next start refuses, and be lost then without a word. So it is
		// refused now, and the game is told the save is damaged.
		if (Sequence >= HighestSequence)
		{
			bCanWrite = false;
			WhyNoWriting = ESaveProblem::Damaged;
			return false;
		}

		// The journal's record is made first, and then the changes move into memory, so a big hour
		// isn't copied. A snapshot needs no record: it is made from memory.
		++Sequence;
		const std::size_t Size = RecordSize(Effective);
		const bool bSnapshot = bNeedsCompact || JournalSize + Size > CompactAtJournalBytes() || Size > MaxRecordBytes;
		const FBytes Record = bSnapshot ? FBytes() : EncodeJournalRecord(Sequence, Effective);
		for (FChange& Change : Effective)
		{
			if (Change.bRemove)
			{
				Sections.erase(Change.Id);
			}
			else
			{
				Sections[Change.Id] = std::move(Change.Section);
			}
		}
		return bSnapshot ? Compact() : AppendRecord(Record);
	}

	std::size_t FSaveStore::CompactAtJournalBytes() const
	{
		constexpr std::size_t Smallest = 1024 * 1024;
		return FixedCompactAtBytes != 0 ? FixedCompactAtBytes : std::max(Smallest, 4 * SnapshotBytes);
	}

	bool FSaveStore::AppendRecord(const FBytes& Record)
	{
		if (!StillOwnsSave())
		{
			return false;
		}
		if (!Storage.Append(JournalName(), Record))
		{
			// Part of the record may have reached the disk. Nothing may be written after
			// it, so the next change writes a whole new snapshot instead.
			bNeedsCompact = true;
			return false;
		}
		JournalSize += Record.size();
		return true;
	}

	bool FSaveStore::Compact()
	{
		if (!bCanWrite || !StillOwnsSave())
		{
			return false;
		}
		bNeedsCompact = true;

		// A tidy-up that stopped halfway can leave the newest snapshot in the .next file. It gets
		// its place first, so it is never the file being written over. If it still can't be moved
		// (another program holds the main file), writing over it is the only way left to save.
		if (bNextIsNewest)
		{
			SwapInNext();
		}

		// Write the new snapshot beside the old one, then swap it in. At every step one
		// good snapshot exists, and the journal still holds every change it lacks.
		bNextIsNewest = false;
		const FBytes Snapshot = EncodeSnapshot(Sections, Sequence);
		if (!Storage.Write(NextName(), Snapshot))
		{
			return false;
		}
		bNextIsNewest = true;
		if (!SwapInNext())
		{
			return false;
		}

		const FBytes Header = EncodeJournalHeader(SnapshotMark(Snapshot));
		if (!Storage.Write(JournalName(), Header))
		{
			return false;
		}
		JournalSize = Header.size();
		SnapshotBytes = Snapshot.size();
		bNeedsCompact = false;
		return true;
	}

	// Makes the .next file the main one, and the main one the backup.
	bool FSaveStore::SwapInNext()
	{
		if (bSnapshotOnDiskIsGood && Storage.Exists(SnapshotName()) && !Storage.Rename(SnapshotName(), BackupName()))
		{
			return false;
		}
		if (!Storage.Rename(NextName(), SnapshotName()))
		{
			return false;
		}
		bSnapshotOnDiskIsGood = true;
		bNextIsNewest = false;
		return true;
	}

	bool FSaveStore::DeleteSave()
	{
		// Never delete a save another copy of the game has opened since this one did.
		if (bOwnsSave && !StillOwnsSave())
		{
			return false;
		}
		// The journal goes first and the snapshot last, and the first file that can't be
		// deleted (another program has it open) stops it there. So whether the game stops
		// part way through or a file is held, what is left still loads, as the old run or
		// an older copy of it, instead of looking damaged.
		bool bAllGone = true;
		for (const std::string& Name : { JournalName(), NextName(), BackupName(), SnapshotName() })
		{
			bAllGone = bAllGone && Storage.Remove(Name);
		}
		if (bAllGone)
		{
			Storage.Remove(DamagedJournalName()); // not part of the save, so it doesn't matter if it stays
			Storage.Remove(OtherCopyName());      // the same goes for a spare file that was set aside
		}
		Sections.clear();
		Sequence = 0;
		JournalSize = 0;
		SnapshotBytes = 0;
		bSnapshotOnDiskIsGood = false;
		bNextIsNewest = false;
		bNeedsCompact = true;
		bCanWrite = bAllGone;
		// A full disk never stops a delete. Another program holding a file does.
		WhyNoWriting = bAllGone ? ESaveProblem::None : ESaveProblem::CantRead;
		if (bCanWrite)
		{
			TakeOwnership(); // the fresh save belongs to this copy
		}
		return bCanWrite && Compact();
	}
}
