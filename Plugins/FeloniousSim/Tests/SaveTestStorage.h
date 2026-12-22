// Helpers shared by the save tests: files kept in memory that can "lose power"
// part way through a write, files in a real folder, a bit-for-bit compare,
// the fixture reader, and reopening a save as the game does when it starts.
// Any test of a save section can use them (SaveTests.cpp, HeatSaveTests.cpp).

#pragma once

#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>

namespace SimTest
{
	using SaveSim::FBytes;
	using SaveSim::IStorage;

	inline bool SameBits(float A, float B)
	{
		std::uint32_t BitsA = 0;
		std::uint32_t BitsB = 0;
		std::memcpy(&BitsA, &A, 4);
		std::memcpy(&BitsB, &B, 4);
		return BitsA == BitsB;
	}

	inline bool SameBits(double A, double B)
	{
		std::uint64_t BitsA = 0;
		std::uint64_t BitsB = 0;
		std::memcpy(&BitsA, &A, 8);
		std::memcpy(&BitsB, &B, 8);
		return BitsA == BitsB;
	}

	// Files kept in memory. It can also "lose power" part way through: set
	// CrashBudget, and once that many bytes (a rename or delete counts as one) have
	// been written, the write in progress stops where it is and every later call fails.
	class FMemoryStorage : public IStorage
	{
	public:
		std::map<std::string, FBytes> Files;
		long long CrashBudget = -1; // below 0: never crash
		bool bCrashed = false;
		bool bFailAppends = false;   // simulates a full disk for journal writes
		// Files that are there but can't be read just now, as when a virus scan or a
		// cloud-sync program has them open, or the disk gives an error.
		std::set<std::string> Locked;

		bool Exists(const std::string& Name) override
		{
			return !bCrashed && Files.count(Name) == 1;
		}

		bool Read(const std::string& Name, FBytes& Out) override
		{
			if (bCrashed || Locked.count(Name) == 1)
			{
				return false;
			}
			const auto It = Files.find(Name);
			if (It == Files.end())
			{
				return false;
			}
			Out = It->second;
			return true;
		}

		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			if (bCrashed)
			{
				return false;
			}
			Files[Name].clear();
			return AddBytes(Files[Name], Bytes);
		}

		bool Append(const std::string& Name, const FBytes& Bytes) override
		{
			if (bCrashed || bFailAppends)
			{
				return false;
			}
			return AddBytes(Files[Name], Bytes);
		}

		bool Rename(const std::string& From, const std::string& To) override
		{
			if (bCrashed || Files.count(From) == 0 || !Spend())
			{
				return false;
			}
			FBytes Moved = std::move(Files[From]);
			Files.erase(From);
			Files[To] = std::move(Moved);
			return true;
		}

		bool Remove(const std::string& Name) override
		{
			if (bCrashed)
			{
				return false;
			}
			if (Files.count(Name) == 0)
			{
				return true;
			}
			if (!Spend())
			{
				return false;
			}
			Files.erase(Name);
			return true;
		}

	private:
		bool Spend()
		{
			if (CrashBudget == 0)
			{
				bCrashed = true;
				return false;
			}
			if (CrashBudget > 0)
			{
				--CrashBudget;
			}
			return true;
		}

		bool AddBytes(FBytes& File, const FBytes& Bytes)
		{
			for (std::uint8_t Byte : Bytes)
			{
				if (!Spend())
				{
					return false;
				}
				File.push_back(Byte);
			}
			return true;
		}
	};

	// Files on the real disk, in a folder of their own. The game's version of this
	// (in the Unreal subsystem) also makes sure each write reaches the disk.
	class FDiskStorage : public IStorage
	{
	public:
		explicit FDiskStorage(std::filesystem::path InFolder)
			: Folder(std::move(InFolder))
		{
			std::filesystem::create_directories(Folder);
		}

		bool Exists(const std::string& Name) override
		{
			return std::filesystem::exists(Folder / Name);
		}

		bool Read(const std::string& Name, FBytes& Out) override
		{
			std::ifstream File(Folder / Name, std::ios::binary);
			if (!File)
			{
				return false;
			}
			Out.assign(std::istreambuf_iterator<char>(File), std::istreambuf_iterator<char>());
			return true;
		}

		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			std::ofstream File(Folder / Name, std::ios::binary | std::ios::trunc);
			File.write(reinterpret_cast<const char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size()));
			File.flush();
			return static_cast<bool>(File);
		}

		bool Append(const std::string& Name, const FBytes& Bytes) override
		{
			std::ofstream File(Folder / Name, std::ios::binary | std::ios::app);
			File.write(reinterpret_cast<const char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size()));
			File.flush();
			return static_cast<bool>(File);
		}

		bool Rename(const std::string& From, const std::string& To) override
		{
			std::error_code Error;
			std::filesystem::rename(Folder / From, Folder / To, Error);
			return !Error;
		}

		bool Remove(const std::string& Name) override
		{
			std::error_code Error;
			std::filesystem::remove(Folder / Name, Error);
			return !Error && !std::filesystem::exists(Folder / Name);
		}

		std::filesystem::path Folder;
	};

	// Reads a file of hex bytes such as "46 41 53 56", the way the fixtures in
	// Tests/Fixtures are kept so Git can show them. bOk is false if the file is
	// missing or holds anything else.
	inline FBytes ReadHexFile(const std::string& Path, bool& bOk)
	{
		std::ifstream File(Path);
		bOk = static_cast<bool>(File);
		FBytes Bytes;
		std::string Token;
		while (File >> Token)
		{
			if (Token.size() != 2)
			{
				bOk = false;
				break;
			}
			Bytes.push_back(static_cast<std::uint8_t>(std::stoul(Token, nullptr, 16)));
		}
		return Bytes;
	}

	// Opens a save on the given files, as the game does when it starts.
	inline SaveSim::FSections Reopen(FMemoryStorage& Disk, SaveSim::FLoadReport* OutReport = nullptr)
	{
		FMemoryStorage Restarted;
		Restarted.Files = Disk.Files;
		SaveSim::FSaveStore Store(Restarted, "Run");
		const SaveSim::FLoadReport Report = Store.Load(&SaveSim::CheckVersions);
		if (OutReport != nullptr)
		{
			*OutReport = Report;
		}
		Disk.Files = Restarted.Files;
		return Store.All();
	}
}
