// The save store: keeps the game's saved state on disk, safely.
//
// The saved state is a set of sections. Each section belongs to one thing in
// the game (the clock, a pot, the cash jar) and is found by a type number and a
// key (such as "Pot1", or "" when there is only one). Each section carries its
// own version number and its bytes (tagged fields, see SaveFields.h). The store
// doesn't know what is inside a section; SaveSections.h does.
//
// How it is kept on disk, so that a crash loses seconds and never the save:
//   Run.fasave          The snapshot: every section at one moment.
//   Run.fajournal       The journal: every section written since that snapshot, one
//                       record each, added to the end of the file as it happens. It starts
//                       with the mark of that snapshot (see SnapshotMark).
//   Run.fasave.backup   The snapshot before the current one, in case it is damaged.
//   Run.fasave.next     A new snapshot while it is being written.
//   Run.faowner         Which copy of the game has the save open (see below).
//   Run.fajournal.damaged  Only after more than the last change was lost to damage, or after the
//                       journal turned out to be another copy's: a copy of it, for a bug
//                       report. The game never reads it.
//   Run.fasave.other    Only after a spare file from another copy of the run was passed over
//                       (a kept copy pasted over the folder): that file, kept so that nothing
//                       is thrown away on a guess. The game never reads it.
//
// Every record and snapshot carries a checksum, so a half-written record (the
// power went out mid-write) is noticed and dropped on loading, and everything
// before it is kept. Records are numbered, so loading never applies an older
// record over a newer snapshot. Another copy of the same run numbers its records the
// same way, so the journal also carries the mark of its own snapshot: on top of any
// other one, loading applies none of it. Now and then (and on every load) the store
// "compacts": it writes a fresh snapshot and empties the journal.
//
// The store never overwrites a save it could not read, such as one made by a
// newer version of the game (damaged or not: its journal says so too). A file that is there but can't be read (another
// program has it open, or the disk gave an error) counts as a save too, not as a
// missing file: the load is refused and every file is left as it is. Only an
// unreadable backup beside a good snapshot is passed over, since the snapshot is
// always the newer of the two.
//
// Only one copy of the game may write a save. Each store that loads it writes a
// number of its own to Run.faowner and checks it before every write. If another
// copy (a second window in the editor's two-player test, or a second copy of the
// game) has opened the save since, the number has changed, so the older copy stops
// saving instead of writing its older state over the newer copy's. The copy that
// opened the save last wins, so a copy that crashed never blocks the next start.
// The owner file is only a guard: if it can't be written or read, saving goes on.
//
// Plain C++ with no Unreal headers. The game supplies the file access through
// IStorage; the tests supply an in-memory one that can simulate a crash at any byte.

#pragma once

#include "Saving/SaveFields.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace SaveSim
{
	// The layout of the files themselves (not of what is in the sections). Raise it
	// only when the file layout changes, and keep reading every older layout.
	//   2  The journal starts with the mark of the snapshot it goes on from.
	//   1  The first one.
	inline constexpr std::uint16_t FileFormatVersion = 2;

	// One section's address: what kind of thing it is, and which one.
	struct FSectionId
	{
		std::uint16_t Type = 0;
		std::string Key;

		bool operator<(const FSectionId& Other) const
		{
			return Type != Other.Type ? Type < Other.Type : Key < Other.Key;
		}
		bool operator==(const FSectionId& Other) const
		{
			return Type == Other.Type && Key == Other.Key;
		}
	};

	// One section: its version and its fields.
	struct FSection
	{
		std::uint16_t Version = 0;
		FBytes Payload;

		bool operator==(const FSection& Other) const
		{
			return Version == Other.Version && Payload == Other.Payload;
		}
	};

	using FSections = std::map<FSectionId, FSection>;

	// One change to the save: a section written or deleted.
	struct FChange
	{
		FSectionId Id;
		bool bRemove = false;
		FSection Section; // the new section; unused when removing
	};

	// File access, supplied by the game (Unreal's file system) or by the tests.
	class IStorage
	{
	public:
		virtual ~IStorage() = default;

		// Whether the file exists.
		virtual bool Exists(const std::string& Name) = 0;
		// Reads a whole file. False if it is missing or can't be read. The store asks
		// Exists to tell the two apart, so Exists must stay true for a file that is
		// there but locked or unreadable.
		virtual bool Read(const std::string& Name, FBytes& Out) = 0;
		// Creates or empties the file, writes the bytes, and makes sure they reach the disk.
		virtual bool Write(const std::string& Name, const FBytes& Bytes) = 0;
		// Adds the bytes to the end of the file (creating it if needed), and makes sure they reach the disk.
		virtual bool Append(const std::string& Name, const FBytes& Bytes) = 0;
		// Renames a file, replacing any file already called To, in one step.
		virtual bool Rename(const std::string& From, const std::string& To) = 0;
		// Deletes a file. True if it is gone afterwards, including when it never existed.
		virtual bool Remove(const std::string& Name) = 0;
	};

	// What is wrong with the save right now, for the title screen and the pause menu to say.
	// The words are rows of Data/UI/DT_ScreenText.csv, so they can be translated and changed
	// without touching the code. ProblemRow gives the row's name.
	enum class ESaveProblem : std::uint8_t
	{
		None,
		NewerVersion,  // a newer version of the game made the save
		CantRead,      // a save file is there but can't be read, or deleted for a new run, right now
		Damaged,       // the files are damaged, with no good copy among them
		CantWrite,     // the last change isn't on the disk: it's full, or the folder can't be written
		OpenElsewhere, // another copy of the game has opened the save since
		Count
	};

	// The row of DT_ScreenText that says it, such as "Save_Damaged". Empty for None.
	const char* ProblemRow(ESaveProblem Problem);

	// What happened during a load, for the log.
	struct FLoadReport
	{
		bool bFoundSave = false;    // there was a save to load
		bool bLoaded = false;       // the game can use what was loaded (or start fresh, if there was none)
		bool bCanWrite = false;     // later changes will be saved
		std::string Problem;        // why the save couldn't be loaded or written, in English for the log. Players read ProblemRow's words
		std::vector<std::string> Notes; // anything repaired along the way, such as a cut-off last record
		std::string SnapshotFile;   // which snapshot file the save came from
		std::uint64_t SnapshotSequence = 0;
		std::uint64_t LastSequence = 0;
		int JournalRecordsApplied = 0;
		int ChangesLost = 0;        // changes newer than what was loaded that couldn't be used, going by the journal's numbers
		std::size_t JournalBytesDropped = 0;
	};

	class FSaveStore
	{
	public:
		// Slot is the start of the file names, such as "Run".
		FSaveStore(IStorage& InStorage, std::string InSlot);

		// Checks the loaded sections before anything is written, such as
		// SaveSim::CheckVersions. Returns false with a message to refuse the save, which it
		// does for one reason only: a newer version of the game made it.
		using FSectionCheck = bool (*)(const FSections& Sections, std::string& OutProblem);

		// Reads the save from disk, repairs what it safely can, and tidies the files.
		// Call once before anything else. With no save on disk, starts an empty one.
		// If Check refuses the save, nothing is written and the save stays read-only.
		FLoadReport Load(FSectionCheck Check = nullptr);

		// Whether changes can be saved: true after a good load, false after a failed one.
		bool CanWrite() const { return bCanWrite; }

		// True once another copy of the game has opened this save since this one did. This
		// copy then stops saving, so it can't write its older state over the other copy's.
		bool OpenedElsewhere() const { return bOpenedElsewhere; }

		// What the player should be told now. CantWrite clears by itself: a change that couldn't be
		// written is tried again with the next one, and once that works nothing is wrong. The others
		// stay until DeleteSave works or the game starts again.
		ESaveProblem Problem() const;

		// A section, or nullptr if the save has none.
		const FSection* Find(std::uint16_t Type, const std::string& Key) const;
		const FSections& All() const { return Sections; }

		// Saves a section, replacing what was there. Writing the same bytes again costs nothing.
		// Returns false if it couldn't be saved (the change is still kept in memory, and the
		// store tries again with a full snapshot on the next change).
		bool Put(std::uint16_t Type, const std::string& Key, FSection Section);

		// Deletes a section, such as a bag that was sold.
		bool Remove(std::uint16_t Type, const std::string& Key);

		// Saves several changes as one: after a crash, either all of them are in the save
		// or none are. Use it whenever one action changes two things, such as a sale
		// (cash in, bag out) or a harvest (pot emptied, tray filled), so a crash can
		// never keep both the bag and the cash. An in-game hour is one action too: with 200
		// pots that is one write to the disk instead of 200. If a section is in it more than
		// once, the last one counts.
		bool Apply(std::vector<FChange> Changes);

		// Writes a fresh snapshot and empties the journal. The game calls this when the
		// player sleeps; the store also does it by itself when the journal gets long.
		bool Compact();

		// Deletes the save files and starts an empty save, for a new run. False if a file
		// can't be deleted, such as when another program has it open: nothing more is saved
		// this session, and what is left on disk still loads as the old run next time.
		bool DeleteSave();

		// The journal size that triggers a compaction, in bytes. Left alone, it is 1 MB or four
		// times the last snapshot, whichever is more, so a big save isn't rewritten whole every
		// few in-game hours. Setting it fixes it at that many bytes, for the tests.
		void SetCompactAtJournalBytes(std::size_t Bytes) { FixedCompactAtBytes = Bytes; }
		std::size_t CompactAtJournalBytes() const;

		std::uint64_t LastSequence() const { return Sequence; }
		std::size_t JournalBytes() const { return JournalSize; }

		std::string SnapshotName() const { return Slot + ".fasave"; }
		std::string NextName() const { return Slot + ".fasave.next"; }
		std::string BackupName() const { return Slot + ".fasave.backup"; }
		std::string JournalName() const { return Slot + ".fajournal"; }
		std::string OwnerName() const { return Slot + ".faowner"; }
		std::string DamagedJournalName() const { return Slot + ".fajournal.damaged"; }
		std::string OtherCopyName() const { return Slot + ".fasave.other"; }

	private:
		bool AppendRecord(const FBytes& Record);
		bool SwapInNext();
		void TakeOwnership();
		bool StillOwnsSave();

		IStorage& Storage;
		std::string Slot;
		FSections Sections;
		std::uint64_t Sequence = 0;
		std::size_t JournalSize = 0;
		std::size_t SnapshotBytes = 0;       // the size of the snapshot the journal follows on from
		std::size_t FixedCompactAtBytes = 0; // 0: worked out from the snapshot's size
		bool bCanWrite = false;
		bool bSnapshotOnDiskIsGood = false; // the current snapshot file is worth keeping as the backup
		bool bNextIsNewest = false;         // the .next file is whole, and newer than the current snapshot
		bool bNeedsCompact = false;         // the journal may end in a broken record: snapshot before appending
		std::uint64_t OwnerNumber = 0;      // this store's own number in the owner file
		bool bOwnsSave = false;             // this store has written its number to the owner file
		bool bOpenedElsewhere = false;
		ESaveProblem WhyNoWriting = ESaveProblem::None; // why the save is closed to changes, while bCanWrite is false
	};

	// ---- The file layout, open for the tests and for tools ----

	// CRC-32 (the checksum used by zip and PNG files).
	std::uint32_t Crc32(const std::uint8_t* Data, std::size_t Size);

	// The largest section the store accepts, so a damaged size can't ask for gigabytes.
	inline constexpr std::size_t MaxSectionBytes = 16 * 1024 * 1024;

	// The highest change number a save may hold. The game never gets near it (a change every
	// second for a hundred billion years), so a file that claims more was made by hand, and
	// counting on from the very highest would start again at zero, below everything saved.
	inline constexpr std::uint64_t HighestSequence = std::uint64_t(1) << 62;

	FBytes EncodeSnapshot(const FSections& Sections, std::uint64_t LastSequence);

	// Which moment of which copy of the run a snapshot file is: a number worked out from what
	// it holds. Two files of the same moment have the same mark, also in two layouts.
	std::uint32_t SnapshotMark(const FBytes& Snapshot);

	// What a journal starts with, before its first record. Mark is its snapshot's.
	inline constexpr std::size_t JournalHeaderSize = 16;
	FBytes EncodeJournalHeader(std::uint32_t Mark);
	FBytes EncodeJournalRecord(std::uint64_t Sequence, const std::vector<FChange>& Changes);

	enum class EDecode : std::uint8_t
	{
		Ok,
		Damaged,   // not a whole, valid file
		Newer      // made by a newer version of the game
	};

	EDecode DecodeSnapshot(const FBytes& Bytes, FSections& OutSections, std::uint64_t& OutLastSequence);
}
