// Scratch mutation-test runner (never part of the repository). Replaces TestMain.cpp in the harness build.
#include "TestFramework.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

int GMutant = -2;
bool GMutTrace = false;
unsigned char* GReach = nullptr;

// Assertion log, filled by the harness copy of TestFramework.h.
struct FAssertLog { int Count; struct { char File[64]; int Line; } Items[4000]; };
static FAssertLog* GFails = nullptr;   // failing assertions of the running child
static FAssertLog* GSeen = nullptr;    // assertions evaluated (trace)
static void Note(FAssertLog* Log, const char* File, int Line)
{
	if (Log == nullptr) { return; }
	const char* Base = std::strrchr(File, '/'); Base = Base ? Base + 1 : File;
	for (int I = 0; I < Log->Count; ++I) { if (Log->Items[I].Line == Line && std::strcmp(Log->Items[I].File, Base) == 0) { return; } }
	if (Log->Count < 4000) { std::strncpy(Log->Items[Log->Count].File, Base, 63); Log->Items[Log->Count].Line = Line; ++Log->Count; }
}
void MutNoteFail(const char* File, int Line) { Note(GFails, File, Line); }
void MutNoteSeen(const char* File, int Line) { if (GMutTrace) { Note(GSeen, File, Line); } }

template <class T> static T* Shared(size_t Count)
{
	void* P = mmap(nullptr, sizeof(T) * Count, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (P == MAP_FAILED) { std::perror("mmap"); std::exit(2); }
	return static_cast<T*>(P);
}

static double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct FChild { std::atomic<int> Test; std::atomic<int> Failed; };

static void Quiet()
{
	const int Null = open("/dev/null", O_WRONLY);
	dup2(Null, 1); dup2(Null, 2);
}

static std::vector<double> GTimes; // each test's normal running time
// Waits for a child up to Limit seconds. Returns the wait status, or -1 when it had to be stopped.
// With Watch, each test gets its own limit: a second and ten times its normal running time.
static int WaitFor(pid_t Child, double Limit, FChild* Watch = nullptr, const std::vector<int>* Order = nullptr)
{
	double Start = Now();
	int Last = Watch ? Watch->Test.load() : -1;
	useconds_t Nap = 100;
	for (;;)
	{
		int Status = 0;
		const pid_t Done = waitpid(Child, &Status, WNOHANG);
		if (Done == Child) { return Status; }
		if (Watch != nullptr)
		{
			const int At = Watch->Test.load();
			if (At != Last) { Last = At; Start = Now(); }
			const size_t Test = static_cast<size_t>((*Order)[static_cast<size_t>(At)]);
			Limit = 1.0 + 10.0 * (Test < GTimes.size() ? GTimes[Test] : 1.0);
		}
		if (Now() - Start > Limit) { kill(Child, SIGKILL); waitpid(Child, &Status, 0); return -1; }
		usleep(Nap);
		if (Nap < 2000) { Nap += 100; }
	}
}

int main(int Argc, char** Argv)
{
	const std::vector<SimTest::FTestCase>& Tests = SimTest::AllTests();
	const std::string Mode = Argc > 1 ? Argv[1] : "list";
	if (Mode == "list")
	{
		for (size_t I = 0; I < Tests.size(); ++I) { std::printf("%zu\t%s\n", I, Tests[I].Name); }
		return 0;
	}
	if (Mode == "trace")
	{
		// trace <mutant count> <out file> <workers> [first test] [last test]
		const int Mutants = std::atoi(Argv[2]);
		std::ofstream Out(Argv[3]);
		const int Workers = std::atoi(Argv[4]);
		std::vector<pid_t> Pids;
		std::atomic<int>* Next = Shared<std::atomic<int>>(1);
		const std::string Base = Argv[3];
		for (int W = 0; W < Workers; ++W)
		{
			const pid_t Pid = fork();
			if (Pid == 0)
			{
				std::ofstream Part(Base + "." + std::to_string(W));
				GReach = Shared<unsigned char>(static_cast<size_t>(Mutants) + 16);
				GSeen = Shared<FAssertLog>(1);
				GFails = Shared<FAssertLog>(1);
				const std::string Tmp = "/tmp/mut/t" + std::to_string(getpid());
				mkdir(Tmp.c_str(), 0700); setenv("TMPDIR", Tmp.c_str(), 1);
				for (;;)
				{
					const int I = Next->fetch_add(1);
					if (I >= static_cast<int>(Tests.size())) { break; }
					std::memset(GReach, 0, static_cast<size_t>(Mutants)); GSeen->Count = 0; GFails->Count = 0;
					// timing without the recorder, then the record itself
					double Took = 0.0; int Status = 0;
					{
						const double Start = Now();
						const pid_t C = fork();
						if (C == 0) { Quiet(); SimTest::FailuresInCurrentTest() = 0; Tests[I].Run(); _exit(SimTest::FailuresInCurrentTest() > 0 ? 1 : 0); }
						Status = WaitFor(C, 600.0);
						Took = Now() - Start;
					}
					const pid_t C = fork();
					if (C == 0) { Quiet(); GMutTrace = true; SimTest::FailuresInCurrentTest() = 0; Tests[I].Run(); _exit(SimTest::FailuresInCurrentTest() > 0 ? 1 : 0); }
					const int Status2 = WaitFor(C, 1200.0);
					Part << "T\t" << I << "\t" << Took << "\t" << Status << "\t" << Status2 << "\n";
					Part << "R\t" << I;
					for (int M = 0; M < Mutants; ++M) { if (GReach[M]) { Part << ' ' << M << (GReach[M] & 2 ? "+" : ""); } }
					Part << "\nA\t" << I;
					for (int A = 0; A < GSeen->Count; ++A) { Part << ' ' << GSeen->Items[A].File << ':' << GSeen->Items[A].Line; }
					Part << "\n"; Part.flush();
				}
				_exit(0);
			}
			Pids.push_back(Pid);
		}
		for (const pid_t P : Pids) { int S; waitpid(P, &S, 0); }
		for (int W = 0; W < Workers; ++W) { std::ifstream Part(Base + "." + std::to_string(W)); Out << Part.rdbuf(); }
		return 0;
	}
	if (Mode == "run")
	{
		// run <plan file> <out file> <workers> <first|all>
		// Plan lines: mutant limitSeconds test test test...
		struct FJob { int Mutant; double Limit; std::vector<int> Tests; };
		std::vector<FJob> Jobs;
		{
			std::ifstream In(Argv[2]); std::string Line;
			while (std::getline(In, Line)) { std::istringstream S(Line); FJob J; S >> J.Mutant >> J.Limit; int T; while (S >> T) { J.Tests.push_back(T); } Jobs.push_back(J); }
		}
		if (Argc > 6) { std::ifstream T(Argv[6]); double V; while (T >> V) { GTimes.push_back(V); } }
		const int Workers = std::atoi(Argv[4]);
		const bool bAll = std::string(Argv[5]) == "all";
		std::atomic<int>* Next = Shared<std::atomic<int>>(1);
		const std::string Base = Argv[3];
		std::vector<pid_t> Pids;
		for (int W = 0; W < Workers; ++W)
		{
			const pid_t Pid = fork();
			if (Pid == 0)
			{
				std::ofstream Part(Base + "." + std::to_string(W));
				FChild* Child = Shared<FChild>(1);
				GFails = Shared<FAssertLog>(1);
				const std::string Tmp = "/tmp/mut/t" + std::to_string(getpid());
				mkdir(Tmp.c_str(), 0700); setenv("TMPDIR", Tmp.c_str(), 1);
				unsigned char* Fails = Shared<unsigned char>(Tests.size());
				for (;;)
				{
					const int At = Next->fetch_add(1);
					if (At >= static_cast<int>(Jobs.size())) { break; }
					const FJob& J = Jobs[static_cast<size_t>(At)];
					std::memset(Fails, 0, Tests.size()); GFails->Count = 0;
					size_t From = 0; std::string Crashes; bool bKilled = false;
					while (From < J.Tests.size())
					{
						Child->Test = static_cast<int>(From);
						const pid_t C = fork();
						if (C == 0)
						{
							Quiet();
							struct rlimit Mem { 3ull << 30, 3ull << 30 }; setrlimit(RLIMIT_AS, &Mem);
							struct rlimit Core { 0, 0 }; setrlimit(RLIMIT_CORE, &Core);
							GMutant = J.Mutant;
							int Bad = 0;
							for (size_t I = From; I < J.Tests.size(); ++I)
							{
								Child->Test = static_cast<int>(I);
								SimTest::FailuresInCurrentTest() = 0;
								Tests[static_cast<size_t>(J.Tests[I])].Run();
								if (SimTest::FailuresInCurrentTest() > 0) { Fails[J.Tests[I]] = 1; Bad = 1; if (!bAll) { break; } }
							}
							_exit(Bad);
						}
						const int Status = WaitFor(C, J.Limit, Child, &J.Tests);
						if (Status == -1 || WIFSIGNALED(Status) || (WIFEXITED(Status) && WEXITSTATUS(Status) > 1))
						{
							const int Test = J.Tests[static_cast<size_t>(Child->Test.load())];
							Crashes += " " + std::to_string(Test) + (Status == -1 ? "T" : (WIFSIGNALED(Status) ? "S" + std::to_string(WTERMSIG(Status)) : "X" + std::to_string(WEXITSTATUS(Status))));
							bKilled = true;
							if (!bAll) { break; }
							From = static_cast<size_t>(Child->Test.load()) + 1;
							continue;
						}
						break;
					}
					std::string Failed;
					for (size_t T = 0; T < Tests.size(); ++T) { if (Fails[T]) { Failed += " " + std::to_string(T); bKilled = true; } }
					Part << J.Mutant << "\t" << (bKilled ? "K" : "S") << "\t" << Failed << "\t" << Crashes << "\t";
					for (int A = 0; A < GFails->Count; ++A) { Part << ' ' << GFails->Items[A].File << ':' << GFails->Items[A].Line; }
					Part << "\n"; Part.flush();
				}
				_exit(0);
			}
			Pids.push_back(Pid);
		}
		for (const pid_t P : Pids) { int S; waitpid(P, &S, 0); }
		std::ofstream Out(Base);
		for (int W = 0; W < Workers; ++W) { std::ifstream Part(Base + "." + std::to_string(W)); Out << Part.rdbuf(); }
		return 0;
	}
	return 2;
}
