// Joins a stop to the case file. See RoadCase.h.

#include "Road/RoadCase.h"

namespace RoadSim
{
	CaseSim::FLink CarLink(int Vehicle)
	{
		return { CaseSim::ELinkKind::Car, static_cast<std::uint32_t>(Vehicle) };
	}

	void LookUp(const CaseSim::FCase& Case, const CaseSim::FData& CaseData, const FRoad& Road, int Player, FSeen& Seen)
	{
		const FVehicle* Vehicle = FindVehicle(Road, Seen.Vehicle);
		Seen.bSuspect = CaseData.Rules.bEnabled
			&& CaseSim::LineFor(CaseSim::Strength(Case, CaseData), CaseData) >= CaseSim::ELine::ReasonableSuspicion;
		Seen.bCarKnown = Vehicle != nullptr && (Vehicle->InNameOf == Player || CaseSim::IsTied(Case, CarLink(Vehicle->Id)));
	}

	FStopCase TellCase(CaseSim::FCase& Case, const CaseSim::FData& CaseData, const FStopEnd& End)
	{
		FStopCase Told;
		if (!End.bOver || !CaseData.Rules.bEnabled)
		{
			return Told;
		}
		// What police had before they found anything: permission to look isn't suspicion.
		const bool bSuspect = CaseSim::LineFor(CaseSim::Strength(Case, CaseData), CaseData) >= CaseSim::ELine::ReasonableSuspicion;
		const CaseSim::FLink Where = End.bPlateRun ? CarLink(End.Vehicle) : Case.Suspect;
		if (End.bPlateRun)
		{
			CaseSim::TieLink(Case, Where);
		}
		if (End.FoundIn == 0)
		{
			return Told; // never an empty search: that is for a home, and would cut the case
		}
		if (End.Search == ESearch::InSight)
		{
			CaseSim::RecordEvidence(Case, CaseData, CaseSim::EEvidence::PlainView, 1.f, Where, CaseSim::EBasis::PlainView, 0);
		}
		CaseSim::FSearch Search;
		Search.Basis = CaseSim::EBasis::PlainView; // they saw it, smelled it or felt it, or the dog did
		if (End.Search == ESearch::Consent)
		{
			Search.Basis = CaseSim::EBasis::Consent;
		}
		else if (End.Search == ESearch::Overstep)
		{
			Search.Basis = CaseSim::EBasis::NoBasis;
		}
		Search.Place = Where;
		Search.ProductGrams = End.Grams;
		Search.CashCents = End.Cash;
		Search.bPackagingFound = End.bTools;
		const CaseSim::FSearchResult Result = CaseSim::ResolveSearch(Case, CaseData, Search);
		Told.Record = Result.SearchItem;
		Told.bThrownOut = Result.bThrownOut;
		Told.bArrest = Result.bCanArrest && !Result.bThrownOut && (bSuspect || End.Search != ESearch::Consent);
		return Told;
	}
}
