# Offline and vacation rules (queue job 6)
STATUS: paused 23 Dec 18:58 UTC by the coordinator for demo work. No PR. HEAD does NOT build (6ebe78e); a6a2661 builds, with exploit, balance and fuzz tests failing.
Done: model, table, save section 67, 29 model tests, docs, 12 offline bug files in docs/bug-hunt/bugs/.
Next 1: in Away/AwayModel.*: FHeld SeenAt+TimeOn (time on counted in total, cleared while the target is gone, set by Joined on an empty crew) replace Suspect*; FAway loses BackAt, gains BusinessCarry+PoliceCarry (< 3600 s, set on EVERY return; Take* gives 0 while counted on).
Next 1 (cont): Joined(..,Now,Day,bDealers); PushBills(Economy,LeftDay,ReturnDay): bills not late at leaving get due = ReturnDay + max(due - LeftDay - (DayOf(Economy.Minute) - LeftDay), 0), DaysLate 0; late ones stay as late.
Next 1 (cont): SetupForAwayHours(setup) = no eviction; server calls Step every tick; FCameBack loses BillDays. No staff speed column: DT_CrewRules AwaySpeedPercent 60 already does it.
Next 2: fix callers (AwayModelTests, AwayExploitTests; save tests, stress and balance already use the new form, balance never compiled), full test-sim.sh, check-repo.sh, test-tools.py.
Next 3: Opus review with save/load, set Fixed: lines, recheck docs/mechanics/13-while-youre-away.md and docs/changes, one PR, merge when checks pass.
Also open: a crash over a day turns a waiting warrant into a full search (AfterLoad); look-ins keep all regulars; anyone ends a vacation.
Ask d: design says a paper raid leaves the hidden stash alone and O22 "never seized" (code takes above $500/2 bags; live raids take all); full search if signed while on; a short drop on vacation frees your turf.
Assumptions: community servers only; an hour away is an hour, 7 days at most; regulars drift 10% a day to 50%; 14 days between vacations; L15, L26, O22 Pending; L17 not built.
