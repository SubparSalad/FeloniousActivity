// The case file, in plain C++: the case the police build against the player
// from evidence, what it lets them do, and what an arrest hands on to court.
// Stage 2 of the roadmap, "Heat and AI cops". Before then it stays switched
// off: with no DT_CaseRules row in use, nothing here adds or does anything.
//
// Like the plant and heat models, this file and CaseModel.cpp include no Unreal
// headers, so the same code builds in the game and in the automated tests
// (Plugins/FeloniousSim/Tests), which play whole cases in a fraction of a second.
// Every balance number arrives through FData, from the tables in Data/Law.
//
// How the case works (the law side design, "How police see heat" and
// "Evidence and building a case"):
// - Police never see the heat number. They see evidence items: a neighbor's
//   tip, a smell complaint, a sale to an undercover officer, what a search found,
//   a bank report. Each item has a kind (a row of DT_CaseEvidence), a source,
//   a strength, what it links to, how it was obtained, its chain of custody and
//   the item that led to it.
// - Heat becomes evidence through DT_CaseFeeds: each heat event names the kind
//   of evidence it turns into, and how much strength each point of heat adds.
//   Money signals from the laundering code and crew signals from the people who
//   work for the player feed in the same way.
// - Items fade unless something backs them up. Tips and witness statements
//   count for less until a detective confirms them, and lab tests take days.
// - Case strength is the totality of the circumstances: each kind of evidence
//   adds up to its cap, and every extra independent source makes the whole case
//   count for more. Ten tips from one tip line never add up to probable cause.
// - Strength crosses three lines named after the legal standards: reasonable
//   suspicion, probable cause, beyond a reasonable doubt.
// - An AI detective reviews the case once a day: opens a case on enough leads,
//   confirms tips, asks a judge for a search or arrest warrant, and lets a case
//   go cold when the leads dry up. The judge's reasons are kept for the player.
//   A file handed to a player (HandToPlayer) gets no review: the player does all of that.
// - The player weakens a case by going quiet (leads fade and the case goes
//   cold), by keeping things away from places the police have tied to them, by
//   leaving a search nothing to find (an empty search cuts the case and costs the
//   detective time), and after arrest by challenging evidence with a broken
//   chain of custody, which takes everything that came from it down too.
// - An arrest hands on an FArrestReport to the next phase (booking, bail, court):
//   the charges with their evidence, bail before the judge's adjustments, what was
//   seized, what gave the player away, what a lawyer can challenge, and discovery,
//   the full case file. The case's evidence goes to court with it, so the next
//   case starts from new evidence only (one incident, one arrest).
//
// Time is in-game minutes since midnight at the start of day 1, the clock the
// heat model and the save system use.

#pragma once

#include "Crew/CrewSignals.h"
#include "Heat/HeatModel.h"
#include "Laundering/MoneySignals.h"

#include <cstdint>

namespace CaseSim
{
	inline constexpr int HoursPerDay = HeatSim::HoursPerDay;
	inline constexpr int MinutesPerHour = HeatSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = HeatSim::MinutesPerDay;

	// The roadmap's releases, in order: the Release column of every table in
	// Data/Law. A row whose Release is later than the rules row's does nothing yet.
	enum class ERelease : std::uint8_t
	{
		Stage1,  // prototype: no case file
		Stage2,  // heat and AI cops: the first case file
		Stage3,  // playable slice: the front business, Cover and money signals
		Stage4,  // demo and Early Access
		Update1,
		Update2,
		Update3,
		Update4,
		Update5,
		Count
	};
	inline constexpr int ReleaseCount = static_cast<int>(ERelease::Count);
	inline constexpr const char* ReleaseNames[ReleaseCount] = {
		"Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5",
	};

	// Where evidence comes from: the Source column of DT_CaseEvidence. Every extra
	// source that adds to a case makes it stronger; more of the same source doesn't.
	enum class ESource : std::uint8_t
	{
		TipLine,    // a neighbor calls it in
		Complaint,  // a smell or noise complaint
		Witness,    // someone saw something and says so
		Records,    // utility and other records, by subpoena
		Police,     // an officer saw it
		Informant,  // someone who talks to police
		Undercover, // an officer bought from the player
		Physical,   // things police hold: product, plants, packaging, cash, trash
		Digital,    // phones
		Financial,  // bank reports, purchases, audits
		Count
	};
	inline constexpr int SourceCount = static_cast<int>(ESource::Count);
	inline constexpr const char* SourceNames[SourceCount] = {
		"TipLine", "Complaint", "Witness", "Records", "Police", "Informant", "Undercover", "Physical", "Digital", "Financial",
	};

	// Which kind of case evidence builds: the street case (selling and growing) or
	// the money case, which can win on its own (the law side design's L31).
	enum class ETrack : std::uint8_t
	{
		Street,
		Money,
		Count
	};
	inline constexpr int TrackCount = static_cast<int>(ETrack::Count);
	inline constexpr const char* TrackNames[TrackCount] = { "Street", "Money" };

	// The rows of DT_CaseEvidence. Each one needs code that adds it (a feed, a
	// search or a call below), so a new row needs a new name here and in
	// Tools/check-data.py before it does anything.
	enum class EEvidence : std::uint8_t
	{
		// Made from heat, through DT_CaseFeeds.
		NeighborTip,      // "lots of short visits at night"
		SmellComplaint,   // an address and a time
		WitnessStatement, // the landlord, a delivery driver or a repairman saw or smelled the grow
		UtilityRecords,   // a power bill far above normal living
		TrashPull,        // grow waste in the building's bin
		PatrolSighting,   // a patrol saw a grow light from the street
		CustomerTalks,    // a regular in trouble gives police your name
		// Police work.
		UndercoverBuy,    // a sale to an undercover officer: RecordUndercoverBuy
		PlainView,        // an officer saw something through the door: RecordEvidence
		SearchRecord,     // a search, which leads to what it found: ResolveSearch
		ProductSeized,
		GrowSeized,
		PackagingSeized,  // scales and bags
		CashSeized,
		PhoneSeized,
		// Made from money signals, through DT_CaseFeeds.
		LargeCashReport,
		StructuringFlag,
		BigCashPurchase,
		FrontAudit,
		NetWorthGap,
		// Made from crew signals, through DT_CaseFeeds.
		KnownAssociates, // police keep seeing the same people around the player
		CrewArrest,      // someone who works for the player was picked up
		CrewStatement,   // a crew member told police what they know
		CrewTip,         // someone who works, or worked, for the player let it slip
		// Found in a search too, from demo version 4. New kinds go last, so the numbers above never change.
		NotebookSeized,  // the player's notebook, when it says anything about product (CraftSim::IsEvidence)
		// The financial investigator's finding (Investigator/InvestigatorModel.h), stage 3.
		NetWorthAnalysis,
		Count
	};
	inline constexpr int EvidenceCount = static_cast<int>(EEvidence::Count);
	inline constexpr EEvidence NoEvidence = EEvidence::Count; // "None" in a table
	inline constexpr const char* EvidenceNames[EvidenceCount] = {
		"NeighborTip", "SmellComplaint", "WitnessStatement", "UtilityRecords", "TrashPull", "PatrolSighting",
		"CustomerTalks", "UndercoverBuy", "PlainView", "SearchRecord", "ProductSeized", "GrowSeized",
		"PackagingSeized", "CashSeized", "PhoneSeized", "LargeCashReport", "StructuringFlag", "BigCashPurchase",
		"FrontAudit", "NetWorthGap", "KnownAssociates", "CrewArrest", "CrewStatement", "CrewTip",
		"NotebookSeized", "NetWorthAnalysis",
	};

	// The money signals the laundering code sends (LaunderingSim::ESignal), by the
	// same names. The glue that turns one into evidence matches them by name.
	enum class EMoneySignal : std::uint8_t
	{
		LargeCashReport,  // a big cash deposit in one day
		StructuringFlag,  // repeated deposits kept under the reporting line
		BigCashPurchase,  // a big purchase paid in cash
		FrontDoesntAddUp, // a front reports more sales than it could make
		LifestyleGap,     // spending above Cover, once a week while it lasts
		Count
	};
	inline constexpr int MoneySignalCount = static_cast<int>(EMoneySignal::Count);
	inline constexpr const char* MoneySignalNames[MoneySignalCount] = {
		"LargeCashReport", "StructuringFlag", "BigCashPurchase", "FrontDoesntAddUp", "LifestyleGap",
	};
	static_assert(MoneySignalCount == LaunderingSim::SignalCount, "the case file needs a feed row name for every money signal");

	// The crew signals the crew model sends (CrewSim::ESignal), by the same names.
	// The glue that turns one into evidence matches them by name.
	enum class ECrewSignal : std::uint8_t
	{
		SeenWithYou,  // someone who works for the player and has met them, once a week
		CrewArrested, // police picked them up
		CrewTalked,   // they told police what they know
		CrewTipped,   // they let it slip
		Count
	};
	inline constexpr int CrewSignalCount = static_cast<int>(ECrewSignal::Count);
	inline constexpr const char* CrewSignalNames[CrewSignalCount] = {
		"SeenWithYou", "CrewArrested", "CrewTalked", "CrewTipped",
	};
	static_assert(CrewSignalCount == CrewSim::SignalCount, "the case file needs a feed row name for every crew signal");

	// What an item came from.
	enum class EFeed : std::uint8_t
	{
		Police, // police work: a buy, a search, a sighting
		Heat,   // a heat event (FItem::FeedIndex is its HeatSim::EHeatEvent)
		Money,  // a money signal (FItem::FeedIndex is its EMoneySignal)
		Crew,   // a crew signal (FItem::FeedIndex is its ECrewSignal)
		Count
	};
	inline constexpr const char* FeedNames[static_cast<int>(EFeed::Count)] = { "Police", "Heat", "Money", "Crew" };

	// How police got an item. Every police power needs a legal reason, and an item
	// got with none is thrown out at once, with everything that came from it (L24).
	enum class EBasis : std::uint8_t
	{
		Report,     // someone told police, or records came by subpoena
		Undercover, // an undercover officer bought it
		PlainView,  // in plain view or plain smell
		Consent,    // the player agreed to a search
		Warrant,    // a judge signed a warrant for it
		NoBasis,    // no legal reason: thrown out
		Count
	};
	inline constexpr int BasisCount = static_cast<int>(EBasis::Count);
	inline constexpr const char* BasisNames[BasisCount] = {
		"Report", "Undercover", "PlainView", "Consent", "Warrant", "NoBasis",
	};

	// An item's chain of custody: bagged, tagged, photographed and logged.
	enum class ECustody : std::uint8_t
	{
		Intact,
		SkippedStep, // weaker: it keeps SkippedStepShare of its strength
		Gap,         // a gap the defense can show: thrown out when challenged
		Count
	};
	inline constexpr const char* CustodyNames[static_cast<int>(ECustody::Count)] = { "Intact", "SkippedStep", "Gap" };

	// Why an item no longer counts.
	enum class EExclusion : std::uint8_t
	{
		None,
		NoBasis,         // got with no legal reason
		CustodyGap,      // challenged, and the chain of custody had a gap
		FruitOfExcluded, // it came from an item that was thrown out
		WarrantFell,     // a search whose warrant didn't stand up in court (RuleOnArguments)
		Count
	};
	inline constexpr const char* ExclusionNames[static_cast<int>(EExclusion::Count)] = {
		"None", "NoBasis", "CustodyGap", "FruitOfExcluded", "WarrantFell",
	};

	// The three lines a case crosses (the law side design, "The case file").
	enum class ELine : std::uint8_t
	{
		None,
		ReasonableSuspicion,   // police may follow you, briefly detain you and pat you down
		ProbableCause,         // police may arrest you and ask a judge for a search warrant
		BeyondReasonableDoubt, // the plea offer gets harsh and a trial likely goes against you
		Count
	};
	inline constexpr int LineCount = static_cast<int>(ELine::Count);
	inline constexpr const char* LineNames[LineCount] = {
		"None", "ReasonableSuspicion", "ProbableCause", "BeyondReasonableDoubt",
	};

	// The rows of DT_CaseWarrants.
	enum class EWarrant : std::uint8_t
	{
		Search, // a named place
		Arrest,
		Count
	};
	inline constexpr int WarrantCount = static_cast<int>(EWarrant::Count);
	inline constexpr const char* WarrantNames[WarrantCount] = { "Search", "Arrest" };

	// What the judge says.
	enum class ERuling : std::uint8_t
	{
		Approved,
		ComeBackWithMore, // close: the detective may ask again with more
		Denied,
		Count
	};
	inline constexpr const char* RulingNames[static_cast<int>(ERuling::Count)] = { "Approved", "ComeBackWithMore", "Denied" };

	// The judge's reason, shown to the player afterwards.
	enum class EReason : std::uint8_t
	{
		None,
		NoPlaceNamed,    // a search warrant must name a place tied to the suspect
		TooWeak,         // the evidence doesn't reach the line
		NotCorroborated, // strong enough, but from too few independent sources
		Stale,           // it would reach the line if it were fresh
		Tainted,         // it leans on evidence that was thrown out
		Count
	};
	inline constexpr const char* ReasonNames[static_cast<int>(EReason::Count)] = {
		"None", "NoPlaceNamed", "TooWeak", "NotCorroborated", "Stale", "Tainted",
	};

	// What an item links to. Evidence counts against the suspect only when one of
	// its links is tied to them: their own person, a home in their name, a car
	// whose plate came back to them. Evidence about a place police haven't tied to
	// the player waits, as a lead, until something ties it.
	enum class ELinkKind : std::uint8_t
	{
		Person,
		Place,
		Car,
		Phone,
		Business,
		Asset,
		Count
	};
	inline constexpr int LinkKindCount = static_cast<int>(ELinkKind::Count);
	inline constexpr const char* LinkKindNames[LinkKindCount] = { "Person", "Place", "Car", "Phone", "Business", "Asset" };

	struct FLink
	{
		ELinkKind Kind = ELinkKind::Person;
		std::uint32_t Id = 0; // which person, place or car: the game's own number for it
	};
	inline bool SameLink(const FLink& A, const FLink& B)
	{
		return A.Kind == B.Kind && A.Id == B.Id;
	}

	// Street whispers (L5): signs of the case that reach the player, since there
	// is no meter. Some are false. The game turns each into a scene or a text.
	enum class EWhisper : std::uint8_t
	{
		None,
		AskingAround,        // someone has been asking about you
		SameCarTwice,        // the same car parked outside twice
		RecordsPulled,       // the power company or the bank asked about you
		NewCustomerTooKeen,  // a new customer who asks too many questions
		FriendOnTheForce,    // a friend hears police are about to move
		Count
	};
	inline constexpr int WhisperCount = static_cast<int>(EWhisper::Count);
	inline constexpr const char* WhisperNames[WhisperCount] = {
		"None", "AskingAround", "SameCarTwice", "RecordsPulled", "NewCustomerTooKeen", "FriendOnTheForce",
	};

	// Where the case stands.
	enum class ECaseState : std::uint8_t
	{
		Leads, // no case yet: items sit in police systems as leads
		Open,  // a detective works it
		Cold,  // it was open, and the leads dried up
		Count
	};
	inline constexpr const char* CaseStateNames[static_cast<int>(ECaseState::Count)] = { "Leads", "Open", "Cold" };

	// One row of DT_CaseRules: the whole department, one row per preset.
	struct FRules
	{
		bool bEnabled = false;            // false with no rules row: the case file is switched off
		ERelease Release = ERelease::Stage2; // rows of the other tables from a later release do nothing
		float OpenCaseAt = 0.f;           // case strength at which a detective opens a case on the leads
		float ColdBelow = 0.f;            // an open case weaker than this...
		int ColdAfterDays = 0;            // ...at this many reviews in a row goes cold
		float ReasonableSuspicionAt = 0.f;
		float ProbableCauseAt = 0.f;
		float BeyondDoubtAt = 0.f;
		float SourceCountsFrom = 0.f;     // a source counts as independent once its evidence adds this much
		float CorroborationPercent = 0.f; // each independent source past the first adds this percent to the whole case
		int MaxCorroboratingSources = 0;  // sources past the first beyond this many add nothing more
		float UnconfirmedShare = 1.f;     // share a tip or statement counts for until a detective confirms it
		int ConfirmsPerDay = 0;           // items the detective confirms at each review
		int ReviewHour = 9;               // the hour of the detective's daily review
		float LabPendingShare = 1.f;      // share an item waiting for the lab counts for (a field test)
		int RetryWarrantDays = 0;         // days before asking again after a refused warrant or an empty search, and between a search with nothing to charge and the next
		int ServeHour = 6;                // a warrant is served at this hour, the day after approval or later
		float EmptySearchCutPercent = 0.f; // a search that finds nothing takes this percent off every item
		float SkippedStepChance = 0.f;    // chance a seized item's paperwork skips a step
		float SkippedStepShare = 1.f;     // share of its strength such an item keeps
		float CustodyGapChance = 0.f;     // chance a seized item has a gap the defense can show
		float WhisperChancePerDay = 0.f;  // chance each review that a true sign of the case reaches the player
		float FalseWhisperChancePerDay = 0.f; // chance each review, with no case open, of a false one
	};

	// One row of DT_CaseEvidence.
	struct FEvidenceRow
	{
		bool bActive = false;       // false when the row is missing or from a later release: it adds nothing
		ESource Source = ESource::TipLine;
		ETrack Track = ETrack::Street;
		float Strength = 0.f;       // strength of one item police record directly, an officer's own legwork included (feeds set their own)
		float MaxStrength = 0.f;    // the most all items of this kind together can add to a case
		float FadeDays = 0.f;       // in-game days to fade to nothing, at an even rate; 0 never fades
		int LabDays = 0;            // in-game days until the lab confirms it; 0 needs no lab
		int MergeDays = 0;          // reports within this many days of the first merge into one item; 0 never merge
		bool bNeedsConfirming = false; // counts for UnconfirmedShare until a detective confirms it
		bool bNeedsOpenCase = false;   // sits on file, adding nothing, until a case is open
		bool bOpensCase = false;       // opens a case by itself
		bool bSeizes = false;          // the money it records is marked for seizure
		bool bChainOfCustody = false;  // police hold it (product, a phone), so its paperwork can be weak
	};

	// One row of DT_CaseFeeds: how one heat event, money signal or crew signal becomes evidence.
	struct FFeedRow
	{
		bool bActive = false;          // false for Evidence None, a missing row or a later release
		EEvidence Evidence = NoEvidence;
		float StrengthPerUnit = 0.f;   // strength per point of heat, or per Size of a money or crew signal
	};

	// One row of DT_CaseWarrants.
	struct FWarrantRow
	{
		bool bActive = false;
		ELine NeedsLine = ELine::ProbableCause; // the affidavit must reach this line
		int MinSources = 1;           // independent sources the affidavit needs
		float FreshDays = 0.f;        // evidence older than this counts for StaleShare
		float StaleShare = 1.f;
		float ComeBackShare = 1.f;    // an affidavit at this share of the line hears "come back with more"
		int ValidDays = 1;            // days until an approved warrant expires
		bool bNamesPlace = false;     // must name a place tied to the suspect
		int MaxItems = 1;             // items in the affidavit; the judge reads no more than this
	};

	// One row of DT_CaseCharges. Charges are data only: a new row needs no code.
	inline constexpr int MaxCharges = 16;
	struct FChargeRow
	{
		bool bActive = false;
		int Group = 0;                // charges in one group are one offense at different tiers: only the most severe is filed
		ETrack Track = ETrack::Street;
		EEvidence Needs = NoEvidence; // evidence that must be in the case, or None
		EEvidence AlsoNeeds = NoEvidence;
		float MinGrams = 0.f;         // product seized and bought together, at least
		float MinTrackStrength = 0.f; // the track's own case strength, at least
		int Severity = 1;             // 1 (minor) to 5 (the most serious)
		std::int64_t BailCents = 0;   // bail for this charge before the judge's adjustments
	};

	// Everything the case file reads from the data tables.
	struct FData
	{
		FRules Rules;
		FEvidenceRow Evidence[EvidenceCount];
		FFeedRow HeatFeeds[HeatSim::EventCount];
		FFeedRow MoneyFeeds[MoneySignalCount];
		FFeedRow CrewFeeds[CrewSignalCount];
		FWarrantRow Warrants[WarrantCount];
		FChargeRow Charges[MaxCharges];
		int ChargeCount = 0;
	};

	inline constexpr int MaxLinks = 3;

	// One piece of evidence.
	struct FItem
	{
		int Id = 0;                    // 1 and up, never reused: "item 7" in discovery
		int CaseNumber = 1;            // the case it belongs to
		EEvidence Kind = EEvidence::NeighborTip;
		EFeed From = EFeed::Police;
		int FeedIndex = -1;            // the heat event, money signal or crew signal it came from
		float Strength = 0.f;          // at full strength, before fading, custody, confirming and the lab;
		                               // once it goes to court, what it counted for at the arrest
		float Grams = 0.f;             // product bought or seized
		std::int64_t Cents = 0;        // money paid, seized or reported
		std::int64_t AddedAtMinute = 0;
		std::int64_t LastAtMinute = 0; // the latest report merged into it; fading starts here
		int Reports = 1;               // reports merged into it, such as a day of smell complaints
		FLink Links[MaxLinks] = {};
		int LinkCount = 0;
		EBasis Basis = EBasis::Report;
		ECustody Custody = ECustody::Intact;
		EExclusion Excluded = EExclusion::None;
		int LedBy = 0;                 // the item that led to this one, such as the search that found it; 0 for none
		bool bConfirmed = false;       // a detective confirmed it
		bool bWithCourt = false;       // it went to court with an arrest, so no new case counts it
	};

	// Room for a long case: items that have faded away are dropped every review
	// (and counted, for discovery), so a busy case keeps about 60 at a time.
	inline constexpr int MaxItems = 256;
	inline constexpr int MaxTies = 32; // the player, their places and fronts, and a crew of 12
	inline constexpr int MaxAffidavitItems = 8;

	// A judge's ruling on a warrant, with the reasons, for the ruling screen.
	struct FRuling
	{
		EWarrant Type = EWarrant::Search;
		ERuling Result = ERuling::Denied;
		EReason Reason = EReason::None;
		float Strength = 0.f;   // what the affidavit adds up to, fresh items weighed more than stale
		float Needed = 0.f;     // the line it must reach
		int Sources = 0;        // independent sources in it
		int MinSources = 0;
		FLink Place;
		int Items[MaxAffidavitItems] = {}; // the items in the affidavit
		EEvidence Kinds[MaxAffidavitItems] = {}; // what each one was: an item can fade from the file later
		float Weights[MaxAffidavitItems] = {}; // what each one counted for
		int ItemCount = 0;
	};

	// A warrant the judge signed and police haven't served yet.
	struct FWarrant
	{
		bool bActive = false;
		EWarrant Type = EWarrant::Search;
		FLink Place;                      // the place a search warrant names
		std::int64_t ApprovedAtMinute = 0;
		std::int64_t ServeAtMinute = 0;   // when police come
		std::int64_t ExpiresAtMinute = 0; // gone if not used by then
		bool bServed = false;             // the hour report has said to serve it
	};

	// A search police made with a warrant, and the ruling it was signed on. Court weighs
	// the same affidavit again after the lawyer's arguments (WeighArguments).
	struct FSearchMade
	{
		int Item = 0; // the SearchRecord item everything it found hangs off
		FRuling Ruling;
	};
	// One case hardly ever holds two searches that found something. With no room, the oldest goes:
	// what it found stays, and can't be fought any more.
	inline constexpr int MaxSearches = 4;

	// The case against one suspect. Lives on the server only.
	struct FCase
	{
		std::int64_t Minute = 0;          // the in-game time the case has reached
		std::uint64_t RandomState = 0;
		ECaseState State = ECaseState::Leads;
		int CaseNumber = 1;               // goes up after each arrest
		std::int64_t OpenedAtMinute = 0;  // 0 while there is no open case
		int ColdReviews = 0;              // reviews in a row below ColdBelow
		FItem Items[MaxItems] = {};
		int ItemCount = 0;
		int NextItemId = 1;
		int FadedAway[EvidenceCount] = {};  // items of this case that faded to nothing, by kind, for discovery
		FLink Suspect;
		FLink Tied[MaxTies] = {};           // what police know is the suspect's: their person, home, car
		int TiedCount = 0;
		FWarrant Warrant;
		std::int64_t NextWarrantAtMinute = 0; // the detective can't ask a judge again before this
		bool bHasApproved = false;        // a judge has signed a warrant in this case...
		FRuling LastApproved;             // ...and this was the latest one, for the arrest report
		bool bSearchedSinceOpen = false;
		int Arrests = 0;
		float HeatSeen[HeatSim::EventCount] = {}; // the heat model's LifetimeAdded at the last SyncHeat
		FSearchMade Searches[MaxSearches] = {};   // searches with a warrant that found something, oldest first
		int SearchCount = 0;
		bool bWorkedByPlayer = false;     // a player is the officer on this file (HandToPlayer)
	};

	// What happened during an hour, so the game can react.
	struct FHourReport
	{
		float Strength = 0.f;
		ELine Line = ELine::None;
		ELine PreviousLine = ELine::None; // the line an hour ago
		ECaseState State = ECaseState::Leads;
		bool bReview = false;        // the detective reviewed the case this hour
		bool bCaseOpened = false;
		bool bCaseWentCold = false;
		int Confirmed = 0;           // items the detective confirmed
		int LabResults = 0;          // lab results that came back this hour
		FRuling Rulings[WarrantCount]; // what the judge said, when the detective asked for warrants this hour
		int RulingCount = 0;
		bool bServeWarrant = false;  // police serve the warrant this hour: play the raid or the arrest
		EWarrant ServeType = EWarrant::Search;
		FLink ServePlace;
		bool bWarrantExpired = false; // the warrant lapsed unused, or an arrest warrant was dropped with nothing left to charge
		EWhisper Whisper = EWhisper::None; // a sign that reaches the player this hour
		bool bWhisperTrue = false;   // for tests and debugging only: never shown
	};

	// What police found in a search. The game's search scene fills it in.
	struct FSearch
	{
		EBasis Basis = EBasis::Warrant; // the reason the officer gave; the server checks it
		FLink Place;
		float ProductGrams = 0.f;
		std::int64_t CashCents = 0;
		bool bGrowFound = false;
		bool bPackagingFound = false;    // scales and bags
		bool bPhoneFound = false;
		bool bNotebookFound = false;     // and it gives the player away: an empty one, or one about noodles, is no find
	};

	// What getting caught means for what the player keeps. The names are the
	// columns of Data/Progression/DT_CaughtCarryover.csv, so the carryover code
	// picks its column by name (the data check and the tests hold the two
	// together). Outcomes stack: a raid and then an arrest apply Raid, then Bail
	// or Jail.
	enum class ECaught : std::uint8_t
	{
		None,
		Warning, // picked up and let go: no probable cause or nothing to charge, nothing filed
		Raid,    // a search: it takes what it found
		Bail,    // booked, with bail set
		Jail,    // booked and held: bail wasn't posted (AfterBailHearing)
		Prison,  // sentenced: comes with the court step in update 3, unused until then
		Count
	};
	inline constexpr int CaughtCount = static_cast<int>(ECaught::Count);
	inline constexpr const char* CaughtNames[CaughtCount] = { "None", "Warning", "Raid", "Bail", "Jail", "Prison" };

	inline constexpr int MaxFindings = 6;
	struct FSearchResult
	{
		int SearchItem = 0;          // the SearchRecord item, 0 if the case file is off
		int Found[MaxFindings] = {}; // the items it found, each led by SearchItem
		int FoundCount = 0;
		bool bUsedWarrant = false;   // it used up the active search warrant
		bool bThrownOut = false;     // no legal basis: it and everything it found are excluded
		bool bEmpty = false;         // found nothing: the case was cut
		bool bCanArrest = false;     // probable cause and something to charge: arrest on the spot
		ECaught Caught = ECaught::None; // Raid for every search, empty or thrown out too; None if the case file is off
	};

	// What a lawyer's challenge to one item did.
	enum class EChallenge : std::uint8_t
	{
		NoSuchItem,
		AlreadyOut, // already thrown out
		ThrownOut,  // a custody gap: the item and everything from it are out
		Stands,
		Count
	};

	// One charge filed at booking.
	struct FFiledCharge
	{
		int Charge = 0;           // index into FData::Charges
		int Severity = 1;
		std::int64_t BailCents = 0;
		int Evidence[2] = {};     // the items it rests on (0 for none)
		bool bAwaitingLab = false; // filed on a field test: the lab result is still to come
	};

	// What getting caught hands on to booking, bail and court (#215: an arrest is
	// a new chapter, not a game over).
	struct FArrestReport
	{
		int CaseNumber = 0;
		std::int64_t Minute = 0;
		bool bHeld = false;          // false: no probable cause (or, in an arrest, nothing to charge), so the suspect walks and nothing is filed
		float Strength = 0.f;
		ELine Line = ELine::None;    // the plea offer follows it: harsh at BeyondReasonableDoubt
		float TrackStrength[TrackCount] = {};
		FFiledCharge Charges[MaxCharges] = {};
		int ChargeCount = 0;
		std::int64_t BailCents = 0;  // all charges together, before the judge looks at priors and flight risk
		std::int64_t CashSeizedCents = 0;
		std::int64_t AssetsMarkedCents = 0; // cash purchases marked for seizure
		float GramsSeized = 0.f;
		float GramsBought = 0.f;     // by undercover officers
		EEvidence TopKinds[3] = {};  // what gave the player away, biggest first: the leads, not what a search found
		int TopCount = 0;
		bool bByWarrant = false;     // a judge signed a warrant in this case...
		FRuling Warrant;             // ...and this was the latest: the affidavit and why the judge signed it
		int Challengeable[MaxItems] = {}; // items with a weak chain of custody, for the lawyer
		int ChallengeableCount = 0;
		int ItemsToCourt = 0;        // items that went to court with the case
		int FadedAway[EvidenceCount] = {}; // leads that faded before anyone needed them
		int PriorArrests = 0;        // arrests before this one
		ECaught Caught = ECaught::None; // from Arrest: Warning if the suspect walks, Bail once booked (AfterBailHearing can make it Jail); None from CourtReview or with the case file off
	};

	// One line of discovery (L6): the case file as the player's lawyer gets it.
	struct FDiscoveryLine
	{
		int Item = 0;
		EEvidence Kind = EEvidence::NeighborTip;
		ESource Source = ESource::TipLine;
		EFeed From = EFeed::Police;
		int FeedIndex = -1;       // the heat event, money signal or crew signal: "smell in the hallway"
		int Day = 0;              // the day of the first report
		int Reports = 1;
		float StrengthNow = 0.f;  // what it counts for now
		float Grams = 0.f;
		std::int64_t Cents = 0;
		EBasis Basis = EBasis::Report;
		ECustody Custody = ECustody::Intact;
		EExclusion Excluded = EExclusion::None;
		int LedBy = 0;
		int Informant = 0;        // informants show as "CI-1", "CI-2" unless they testify; 0 for others
		bool bConfirmed = false;
		bool bAwaitingLab = false;
	};

	// Case strength split up, for the "what gave you away" screen.
	struct FBreakdown
	{
		float Total = 0.f;                   // the case strength
		float ByKind[EvidenceCount] = {};    // each kind's share before corroboration, after its cap
		float BySource[SourceCount] = {};
		int Sources = 0;                     // independent sources that count
		float CorroborationTimes = 1.f;      // what the extra sources multiply the case by
	};

	// The clock. Day 1 is the first day; hours run 0 to 23.
	inline int DayOf(std::int64_t Minute) { return HeatSim::DayOf(Minute); }
	inline int HourOfDay(std::int64_t Minute) { return HeatSim::HourOfDay(Minute); }

	// A new case file on one suspect, at Minute, with a random stream of its own
	// worked out from Seed. Pass the run's one seed: selling, the regulars and heat
	// each make a different stream from it. Suspect and Home are tied from the
	// start: the lease is in their name.
	FCase NewCase(const FData& Data, std::uint64_t Seed, FLink Suspect, FLink Home, std::int64_t Minute);

	// Runs one in-game hour: lab results, the detective's daily review at
	// ReviewHour, warrants served and expiring. Call once per hour from the game
	// clock, and once for each hour skipped by sleeping, in order.
	FHourReport AdvanceGameHour(FCase& Case, const FData& Data);

	// Turns new heat into evidence. LifetimeAdded is the heat model's
	// FHeat::LifetimeAdded; the case keeps the last values it saw and adds only
	// what is new since then (or since the heat run began), so calling it every
	// hour or after every heat call adds the same evidence. If a value goes down, a
	// new heat run has started, and all of that event's heat in it is new. While the
	// case file is switched off it only notes the values, so switching it on later
	// doesn't bring old heat in. Place is where it happened. Returns the strength added.
	float SyncHeat(FCase& Case, const FData& Data, const float (&LifetimeAdded)[HeatSim::EventCount], FLink Place);

	// A money signal from the laundering code. Size is 1 for one ordinary signal,
	// or the gap as a share (0.5: 50% more than the front or Cover explains).
	// Cents is the money involved. Minute is when it happened. Returns the item's id, or 0.
	int RecordMoneySignal(FCase& Case, const FData& Data, EMoneySignal Signal, float Size, std::int64_t Cents,
		FLink Link, std::int64_t Minute);
	// The same, by the signal's row name: -1 if no signal has that name.
	int FindMoneySignal(const char* Name);

	// The glue from the money model (LaunderingModel.h): hands each signal it sent
	// to RecordMoneySignal, matched by row name. A signal about the player points
	// at the suspect. One about a front points at that business (FrontLink), which
	// the player bought in their own name, so police tie it to them the first time
	// its books come up. Call it with the signals in the order they came, every
	// hour or after each money call. Returns how many became evidence: none while
	// the case file or the money signals' release is switched off.
	int RecordMoneySignals(FCase& Case, const FData& Data, const LaunderingSim::FSignal* Signals, int Count);
	// The link for the front at this index of the money model's FMoney::Fronts.
	FLink FrontLink(int Front);

	// The glue from the crew model (CrewModel.h): hands each crew signal to this
	// suspect's case, matched by row name. Player is the suspect's index in the
	// crew's Met bits (0 in solo). In co-op, call it once per player's case with
	// the same signals: a crew member can name only the players they have met.
	// - What a crew member says about someone they've met points at that person. If
	//   they work inside a place, it names and ties the place too.
	// - Someone who has never met this player can only name the place, or nothing,
	//   so it waits until police tie them or the place some other way.
	// - A crew member's own arrest points at them, and at the place if they work
	//   inside one. It counts once police know they work for the player (seen
	//   together while a case is open, or paid in clean wages) or know the place.
	// Call it with the signals in the order they came. Returns how many became
	// evidence: none while the case file or the crew's release is switched off.
	int RecordCrewSignals(FCase& Case, const FData& Data, const CrewSim::FSignal* Signals, int Count, int Player);
	// The same names as RecordMoneySignals' FindMoneySignal: -1 if no crew signal has that name.
	int FindCrewSignal(const char* Name);
	// The link for a crew member, by their id in the crew model.
	FLink CrewLink(int Worker);

	// A sale to an undercover officer (the customer row's bIsUndercover). Each buy
	// is its own item, recorded with the grams and the money for the charges.
	int RecordUndercoverBuy(FCase& Case, const FData& Data, float Grams, std::int64_t PaidCents, FLink Place);

	// Any other evidence police record directly, such as PlainView when a knock
	// finds the grow in sight. Times scales the row's Strength. LedBy is the item
	// that led to it, or 0. Returns the item's id, or 0.
	int RecordEvidence(FCase& Case, const FData& Data, EEvidence Kind, float Times, FLink Link, EBasis Basis, int LedBy);

	// ----- A file a player works (the deputy test; player cops in Update 5)

	// From here on a player is the officer on this file, so the hour does nothing by itself: no
	// review, no tip confirmed, no warrant asked for or served, no whisper, and it never goes
	// cold. The file is open from this minute. Labs still report and a warrant still runs out.
	void HandToPlayer(FCase& Case, const FData& Data);

	// One piece of an officer's own legwork about a place: RecordEvidence with a name on it. Who
	// is the person who said it, so two people's words on one day are two items, and each can be
	// followed up by itself. For what the officer saw themselves, Who is the place again.
	int RecordLegwork(FCase& Case, const FData& Data, EEvidence Kind, float Times, FLink Place, FLink Who, EBasis Basis, int LedBy);

	// The officer followed this item up and it holds: it counts in full. False if there is
	// nothing to confirm: no such item, a kind that needs no confirming, or one that counts for
	// nothing or was confirmed before.
	bool ConfirmItem(FCase& Case, const FData& Data, int ItemId);

	// The officer followed this item up and it was wrong: it stays on file, and counts for
	// nothing from now on. False if there is nothing to take back.
	bool WithdrawItem(FCase& Case, int ItemId);

	// Police learned that something is the suspect's, such as a car whose plate
	// came back to them. Evidence linked to it now counts.
	void TieLink(FCase& Case, FLink Link);
	bool IsTied(const FCase& Case, FLink Link);

	// The case strength and its line right now.
	float Strength(const FCase& Case, const FData& Data);
	float TrackStrength(const FCase& Case, const FData& Data, ETrack Track);
	ELine LineFor(float CaseStrength, const FData& Data);
	float LineStrength(ELine Line, const FData& Data); // the strength a line starts at
	FBreakdown Breakdown(const FCase& Case, const FData& Data);

	// The kinds behind the most strength, biggest first. Returns how many it wrote.
	int TopKinds(const FBreakdown& Split, EEvidence* Out, int MaxCount);

	// What one item counts for right now, and whether it is waiting for the lab.
	float ItemStrengthNow(const FCase& Case, const FData& Data, const FItem& Item);
	bool AwaitingLab(const FCase& Case, const FData& Data, const FItem& Item);
	const FItem* FindItem(const FCase& Case, int ItemId);

	// The best affidavit the evidence allows: of every choice of items that fits, the
	// one that counts for most with the judge and that he would sign, or if he would
	// sign none, the one that counts for most. Written strongest first. A search
	// warrant's affidavit uses only evidence about the place it names. With
	// NewerThanMinute, only what was last reported after that minute. Returns how
	// many ids it wrote.
	int BuildAffidavit(const FCase& Case, const FData& Data, EWarrant Type, FLink Place, int* OutItems, int MaxCount,
		std::int64_t NewerThanMinute = -1);

	// The place police would name in a search warrant: the tied place with the
	// most evidence about it, or the suspect's home. With NewerThanMinute, only what
	// was last reported after that minute counts.
	FLink BestPlace(const FCase& Case, const FData& Data, std::int64_t NewerThanMinute = -1);

	// What a judge would say, without asking. ItemIds are the affidavit. The judge reads the
	// first MaxItems of them (DT_CaseWarrants), whoever sent the list.
	FRuling JudgeWarrant(const FCase& Case, const FData& Data, EWarrant Type, const int* ItemIds, int Count, FLink Place);

	// Asks a judge. On approval the warrant becomes active and is served at the
	// next ServeHour. A refusal makes the detective wait RetryWarrantDays.
	FRuling RequestWarrant(FCase& Case, const FData& Data, EWarrant Type, const int* ItemIds, int Count, FLink Place);

	// A search is over. A Warrant basis uses up the active search warrant for that
	// place; with none, it counts as no basis, and like any search with no basis it
	// is thrown out with everything it found. A search that finds nothing cuts the
	// case by EmptySearchCutPercent and makes the detective wait. After a warrant that
	// turns up nothing to charge, another search takes RetryWarrantDays and new evidence.
	FSearchResult ResolveSearch(FCase& Case, const FData& Data, const FSearch& Search);

	// A defense lawyer challenges one item. A gap in its chain of custody throws it
	// out, with everything that came from it (the fruit of the poisonous tree).
	EChallenge ChallengeItem(FCase& Case, const FData& Data, int ItemId);

	// Police arrest the suspect (on the spot after a search, or serving an arrest
	// warrant). With probable cause and something to charge, files those charges and
	// sends the case to court: its items stop counting and a new case number starts.
	// Without either, nothing is filed, the file stays and the suspect walks. The
	// report names the latest warrant the judge signed in the case, if any.
	FArrestReport Arrest(FCase& Case, const FData& Data);

	// After booking, the player posts bail or doesn't. Bail stays Bail when it
	// was posted and becomes Jail when it wasn't; any other outcome is unchanged.
	ECaught AfterBailHearing(const FArrestReport& Report, bool bBailPosted);

	// The same report for a case already in court, as it stands now: after a
	// lawyer's challenges, which charges still carry, and whether probable cause
	// still holds. The court phase calls it after each ruling on the evidence. It
	// leaves out the warrant: the court phase keeps the one from the arrest report.
	// StandsAt is the strength the charges need to stay filed: 0 for probable cause,
	// or FlatNoLine for a case that court has already taken on.
	FArrestReport CourtReview(const FCase& Case, const FData& Data, int CaseNumber, float StandsAt = 0.f);

	// Where a judge stops saying "come back with more" and says no: ComeBackShare of
	// probable cause. A search whose warrant is worth less than this falls, and so does
	// a whole case with less than this left.
	float FlatNoLine(const FData& Data);

	// A case in court, one line for each kind of evidence: what the discovery screen shows.
	struct FCourtFile
	{
		FBreakdown Split;                  // what each kind counts for now, and the case's strength
		bool bInFile[EvidenceCount] = {};  // it still counts, or a search warrant was built on it
	};
	FCourtFile CourtFile(const FCase& Case, const FData& Data, int CaseNumber);

	// What the judge makes of the lawyer's arguments.
	struct FCourtRuling
	{
		FBreakdown Before;
		FBreakdown After;
		int Fell[MaxSearches] = {}; // the SearchRecord items of the searches that fell
		int FellCount = 0;
	};

	// What would be left of a case in court if the judge accepted these arguments, without
	// changing it. Keeps is the share of each kind's strength that is left: 1 where nothing is
	// argued. A kind counts up to its MaxStrength first, so an argument always tells.
	// Then every search made with a warrant is weighed again: its affidavit, with the same
	// arguments taken off. Below ComeBackShare of the line it had to reach, the search
	// falls and takes everything it found with it. Rule once in a case: an affidavit doesn't
	// remember what was argued before.
	FCourtRuling WeighArguments(const FCase& Case, const FData& Data, int CaseNumber, const float (&Keeps)[EvidenceCount]);
	// The same, for good.
	FCourtRuling RuleOnArguments(FCase& Case, const FData& Data, int CaseNumber, const float (&Keeps)[EvidenceCount]);

	// Someone arrested again before court is tried for both together: the evidence of the
	// case From joins the case Into. Both must be in court. Returns how many items moved.
	int JoinCourtCases(FCase& Case, int From, int Into);

	// A case in court is over: its items leave the file. Returns how many there were.
	int CloseCourtCase(FCase& Case, int CaseNumber);

	// Discovery (L6): every item of one case, oldest first. Returns how many lines it wrote.
	int Discovery(const FCase& Case, const FData& Data, int CaseNumber, FDiscoveryLine* Out, int MaxCount);

	// Finds a row name in a name list. Returns -1 when it isn't there.
	inline int FindName(const char* const* Names, int Count, const char* Name)
	{
		return HeatSim::FindName(Names, Count, Name);
	}

	// Checks the data for mistakes the CSV check can't see, such as lines out of
	// order. Report(Where, Problem) is called once per problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = 0;
		const auto Require = [&Problems, &Report](bool bOk, const char* Where, const char* Problem)
		{
			if (!bOk)
			{
				Report(Where, Problem);
				++Problems;
			}
		};
		const FRules& Rules = Data.Rules;
		if (Rules.bEnabled)
		{
			// Written so that a NaN fails too.
			Require(Rules.OpenCaseAt > 0.f && Rules.OpenCaseAt <= 1000.f, "DT_CaseRules", "OpenCaseAt must be above 0 and at most 1000");
			Require(Rules.ColdBelow >= 0.f && Rules.ColdBelow < Rules.OpenCaseAt, "DT_CaseRules", "ColdBelow must be at least 0 and below OpenCaseAt");
			Require(Rules.ColdAfterDays >= 1 && Rules.ColdAfterDays <= 365, "DT_CaseRules", "ColdAfterDays must be 1 to 365");
			Require(Rules.ReasonableSuspicionAt >= Rules.OpenCaseAt, "DT_CaseRules", "ReasonableSuspicionAt must be at least OpenCaseAt");
			Require(Rules.ProbableCauseAt > Rules.ReasonableSuspicionAt, "DT_CaseRules", "ProbableCauseAt must be above ReasonableSuspicionAt");
			Require(Rules.BeyondDoubtAt > Rules.ProbableCauseAt && Rules.BeyondDoubtAt <= 10000.f, "DT_CaseRules", "BeyondDoubtAt must be above ProbableCauseAt");
			Require(Rules.SourceCountsFrom >= 0.f && Rules.SourceCountsFrom <= Rules.OpenCaseAt, "DT_CaseRules", "SourceCountsFrom must be 0 to OpenCaseAt");
			Require(Rules.CorroborationPercent >= 0.f && Rules.CorroborationPercent <= 200.f, "DT_CaseRules", "CorroborationPercent must be 0 to 200");
			Require(Rules.MaxCorroboratingSources >= 0 && Rules.MaxCorroboratingSources < SourceCount, "DT_CaseRules", "MaxCorroboratingSources must be 0 to 9");
			Require(Rules.UnconfirmedShare >= 0.f && Rules.UnconfirmedShare <= 1.f, "DT_CaseRules", "UnconfirmedShare must be 0 to 1");
			Require(Rules.ConfirmsPerDay >= 0 && Rules.ConfirmsPerDay <= MaxItems, "DT_CaseRules", "ConfirmsPerDay must be 0 to 256");
			Require(Rules.ReviewHour >= 0 && Rules.ReviewHour < HoursPerDay, "DT_CaseRules", "ReviewHour must be 0 to 23");
			Require(Rules.LabPendingShare >= 0.f && Rules.LabPendingShare <= 1.f, "DT_CaseRules", "LabPendingShare must be 0 to 1");
			Require(Rules.RetryWarrantDays >= 0 && Rules.RetryWarrantDays <= 60, "DT_CaseRules", "RetryWarrantDays must be 0 to 60");
			Require(Rules.ServeHour >= 0 && Rules.ServeHour < HoursPerDay, "DT_CaseRules", "ServeHour must be 0 to 23");
			Require(Rules.EmptySearchCutPercent >= 0.f && Rules.EmptySearchCutPercent <= 100.f, "DT_CaseRules", "EmptySearchCutPercent must be 0 to 100");
			Require(Rules.SkippedStepChance >= 0.f && Rules.CustodyGapChance >= 0.f && Rules.SkippedStepChance + Rules.CustodyGapChance <= 1.f,
				"DT_CaseRules", "SkippedStepChance and CustodyGapChance must be 0 or more and add up to at most 1");
			Require(Rules.SkippedStepShare >= 0.f && Rules.SkippedStepShare <= 1.f, "DT_CaseRules", "SkippedStepShare must be 0 to 1");
			Require(Rules.WhisperChancePerDay >= 0.f && Rules.WhisperChancePerDay <= 1.f, "DT_CaseRules", "WhisperChancePerDay must be 0 to 1");
			Require(Rules.FalseWhisperChancePerDay >= 0.f && Rules.FalseWhisperChancePerDay <= 1.f, "DT_CaseRules", "FalseWhisperChancePerDay must be 0 to 1");
		}
		for (int Index = 0; Index < EvidenceCount; ++Index)
		{
			const FEvidenceRow& Row = Data.Evidence[Index];
			if (!Row.bActive)
			{
				continue;
			}
			const char* Where = EvidenceNames[Index];
			Require(Row.Strength >= 0.f && Row.Strength <= 1000.f, Where, "Strength must be 0 to 1000");
			Require(Row.MaxStrength >= Row.Strength && Row.MaxStrength <= 1000.f, Where, "MaxStrength must be at least Strength and at most 1000");
			Require(Row.FadeDays >= 0.f && Row.FadeDays <= 3650.f, Where, "FadeDays must be 0 to 3650");
			Require(Row.LabDays >= 0 && Row.LabDays <= 60, Where, "LabDays must be 0 to 60");
			Require(Row.MergeDays >= 0 && Row.MergeDays <= 60, Where, "MergeDays must be 0 to 60");
			Require(!(Row.bOpensCase && Row.bNeedsOpenCase), Where, "can't both open a case and wait for one");
		}
		const auto CheckFeed = [&](const FFeedRow& Feed, const char* Where)
		{
			if (!Feed.bActive)
			{
				return;
			}
			const int Kind = static_cast<int>(Feed.Evidence);
			Require(Kind >= 0 && Kind < EvidenceCount && Data.Evidence[Kind].bActive, Where, "feeds evidence that isn't in use in this release");
			Require(Feed.StrengthPerUnit >= 0.f && Feed.StrengthPerUnit <= 100.f, Where, "StrengthPerUnit must be 0 to 100");
		};
		for (int Index = 0; Index < HeatSim::EventCount; ++Index)
		{
			CheckFeed(Data.HeatFeeds[Index], HeatSim::EventNames[Index]);
		}
		for (int Index = 0; Index < MoneySignalCount; ++Index)
		{
			CheckFeed(Data.MoneyFeeds[Index], MoneySignalNames[Index]);
		}
		for (int Index = 0; Index < CrewSignalCount; ++Index)
		{
			CheckFeed(Data.CrewFeeds[Index], CrewSignalNames[Index]);
		}
		for (int Index = 0; Index < WarrantCount; ++Index)
		{
			const FWarrantRow& Row = Data.Warrants[Index];
			if (!Row.bActive)
			{
				continue;
			}
			const char* Where = WarrantNames[Index];
			Require(Row.NeedsLine != ELine::None && static_cast<int>(Row.NeedsLine) < LineCount, Where, "NeedsLine must be one of the three lines");
			Require(Row.MinSources >= 1 && Row.MinSources <= SourceCount, Where, "MinSources must be 1 to 10");
			Require(Row.FreshDays > 0.f && Row.FreshDays <= 365.f, Where, "FreshDays must be above 0 and at most 365");
			Require(Row.StaleShare >= 0.f && Row.StaleShare <= 1.f, Where, "StaleShare must be 0 to 1");
			Require(Row.ComeBackShare > 0.f && Row.ComeBackShare <= 1.f, Where, "ComeBackShare must be above 0 and at most 1");
			Require(Row.ValidDays >= 1 && Row.ValidDays <= 60, Where, "ValidDays must be 1 to 60");
			Require(Row.MaxItems >= 1 && Row.MaxItems <= MaxAffidavitItems, Where, "MaxItems must be 1 to 8");
		}
		Require(Data.ChargeCount >= 0 && Data.ChargeCount <= MaxCharges, "DT_CaseCharges", "has more rows than the case file allows");
		const int Charges = Data.ChargeCount < 0 ? 0 : (Data.ChargeCount > MaxCharges ? MaxCharges : Data.ChargeCount);
		for (int Index = 0; Index < Charges; ++Index)
		{
			const FChargeRow& Row = Data.Charges[Index];
			if (!Row.bActive)
			{
				continue;
			}
			const auto InUse = [&Data](EEvidence Kind)
			{
				const int At = static_cast<int>(Kind);
				return Kind == NoEvidence || (At >= 0 && At < EvidenceCount && Data.Evidence[At].bActive);
			};
			Require(InUse(Row.Needs) && InUse(Row.AlsoNeeds), "DT_CaseCharges", "a charge needs evidence that isn't in use in this release");
			Require(Row.Needs != NoEvidence || Row.MinTrackStrength > 0.f, "DT_CaseCharges", "a charge must need some evidence or some track strength");
			Require(Row.MinGrams >= 0.f && Row.MinGrams <= 1000000.f, "DT_CaseCharges", "MinGrams must be 0 to 1000000");
			Require(Row.MinTrackStrength >= 0.f && Row.MinTrackStrength <= 10000.f, "DT_CaseCharges", "MinTrackStrength must be 0 to 10000");
			Require(Row.Severity >= 1 && Row.Severity <= 5, "DT_CaseCharges", "Severity must be 1 to 5");
			Require(Row.BailCents >= 0, "DT_CaseCharges", "BailUSD must not be negative");
		}
		return Problems;
	}
}
