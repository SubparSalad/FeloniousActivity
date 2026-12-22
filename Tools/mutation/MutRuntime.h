// Scratch mutation-testing runtime (never part of the repository). Force-included into every file.
#pragma once
#include <cstdint>
#include <cmath>
#include <type_traits>
#include <utility>
#include <cstddef>

extern int GMutant;           // the active mutant, or -2 for none
extern bool GMutTrace;        // recording which mutants each test reaches
extern unsigned char* GReach; // shared memory: bit 0 reached, bit 1 value would differ

static inline bool MOn(int Id) { return __builtin_expect(GMutant == Id, 0); }
static inline void MSee(int Id, bool bDiffers) { if (Id >= 0) { GReach[Id] |= bDiffers ? 3 : 1; } }
#define MTRACING __builtin_expect(GMutTrace, 0)

// Statement deletion: if (MLive(id)) { statement; }
static inline bool MLive(int Id) { if (MTRACING) { MSee(Id, true); } return !MOn(Id); }
static inline bool MGone(int Id) { if (MTRACING) { MSee(Id, true); } return MOn(Id); }

// A condition forced true or false.
static inline bool MCOND(int IdTrue, int IdFalse, bool bValue)
{
	if (MTRACING) { MSee(IdTrue, !bValue); MSee(IdFalse, bValue); }
	if (MOn(IdTrue)) { return true; }
	if (MOn(IdFalse)) { return false; }
	return bValue;
}

#define MUT_REL(Name, Op, BoundOp) \
template <class A, class B> static inline bool Name(int IdB, int IdT, int IdF, const A& L, const B& R) \
{ \
	const bool O = L Op R; \
	if (MTRACING) { MSee(IdB, O != (L BoundOp R)); MSee(IdT, !O); MSee(IdF, O); } \
	if (MOn(IdB)) { return L BoundOp R; } \
	if (MOn(IdT)) { return true; } \
	if (MOn(IdF)) { return false; } \
	return O; \
}
MUT_REL(MLT, <, <=)
MUT_REL(MLE, <=, <)
MUT_REL(MGT, >, >=)
MUT_REL(MGE, >=, >)
MUT_REL(MEQ, ==, !=)
MUT_REL(MNE, !=, ==)

template <class T> static inline bool MIsZero(const T& V) { return V == T(0); }

// Arithmetic: swap the operator, keep only the left side, keep only the right side.
#define MUT_ARITH(Name, Op, SwapOp, bGuardZero) \
template <class A, class B> static inline auto Name(int IdS, int IdL, int IdR, const A& L, const B& R) -> decltype(L Op R) \
{ \
	using T = decltype(L Op R); \
	const T O = L Op R; \
	if (MTRACING) \
	{ \
		if constexpr (std::is_integral_v<T>) { MSee(IdS, (bGuardZero && MIsZero(R)) || static_cast<T>(L SwapOp R) != O); } \
		else { MSee(IdS, static_cast<T>(L SwapOp R) != O); } \
		MSee(IdL, static_cast<T>(L) != O); MSee(IdR, static_cast<T>(R) != O); \
	} \
	if (MOn(IdS)) { return static_cast<T>(L SwapOp R); } \
	if (MOn(IdL)) { return static_cast<T>(L); } \
	if (MOn(IdR)) { return static_cast<T>(R); } \
	return O; \
}
MUT_ARITH(MADD, +, -, false)
MUT_ARITH(MSUB, -, +, false)
MUT_ARITH(MMUL, *, /, true)
MUT_ARITH(MDIV, /, *, false)
#define MUT_INTOP(Name, Op, SwapOp, bGuardZero) \
template <class A, class B> static inline auto Name(int IdS, int IdL, int IdR, const A& L, const B& R) -> decltype(L Op R) \
{ \
	using T = decltype(L Op R); \
	const T O = L Op R; \
	if (MTRACING) { MSee(IdS, (bGuardZero && MIsZero(R)) || static_cast<T>(L SwapOp R) != O); MSee(IdL, static_cast<T>(L) != O); MSee(IdR, static_cast<T>(R) != O); } \
	if (MOn(IdS)) { return static_cast<T>(L SwapOp R); } \
	if (MOn(IdL)) { return static_cast<T>(L); } \
	if (MOn(IdR)) { return static_cast<T>(R); } \
	return O; \
}
MUT_INTOP(MMOD, %, /, false)
MUT_INTOP(MXOR, ^, |, false)
MUT_INTOP(MBOR, |, ^, false)
MUT_INTOP(MBAND, &, |, false)
MUT_INTOP(MSHL, <<, >>, false)
MUT_INTOP(MSHR, >>, <<, false)

// Compound assignment: swap the operator, or plain assignment.
#define MUT_ASSIGN(Name, Op, SwapOp) \
template <class A, class B> static inline A& Name(int IdS, int IdA, A& L, const B& R) \
{ \
	if (MTRACING) { MSee(IdS, true); MSee(IdA, true); } \
	if (MOn(IdS)) { L SwapOp R; return L; } \
	if (MOn(IdA)) { L = static_cast<A>(R); return L; } \
	L Op R; \
	return L; \
}
MUT_ASSIGN(MADDA, +=, -=)
MUT_ASSIGN(MSUBA, -=, +=)
MUT_ASSIGN(MMULA, *=, /=)
MUT_ASSIGN(MDIVA, /=, *=)
MUT_ASSIGN(MXORA, ^=, |=)
MUT_ASSIGN(MORA, |=, ^=)
MUT_ASSIGN(MANDA, &=, |=)

template <class A> static inline A& MPREINC(int Id, A& V) { if (MTRACING) { MSee(Id, true); } if (MOn(Id)) { return --V; } return ++V; }
template <class A> static inline A& MPREDEC(int Id, A& V) { if (MTRACING) { MSee(Id, true); } if (MOn(Id)) { return ++V; } return --V; }
template <class A> static inline A MPOSTINC(int Id, A& V) { if (MTRACING) { MSee(Id, true); } const A Old = V; if (MOn(Id)) { return Old; } ++V; return Old; }

// Constants: whole numbers one up and one down; fractions doubled and halved (0 becomes 1).
template <class T> static inline T MCI(int IdUp, int IdDown, T V)
{
	if (MTRACING) { MSee(IdUp, true); MSee(IdDown, true); }
	if (MOn(IdUp)) { return static_cast<T>(V + 1); }
	if (MOn(IdDown)) { return static_cast<T>(V - 1); }
	return V;
}
template <class T> static inline T MCF(int IdUp, int IdDown, T V)
{
	if (MTRACING) { MSee(IdUp, true); MSee(IdDown, true); }
	if (MOn(IdUp)) { return V == T(0) ? T(1) : V * T(2); }
	if (MOn(IdDown)) { return V == T(0) ? T(-1) : (V == T(1) ? T(0) : V * T(0.5)); }
	return V;
}
static inline bool MFLIP(int Id, bool V) { if (MTRACING) { MSee(Id, true); } return MOn(Id) ? !V : V; }
template <class T> static inline T MPICK(int Id, T V, T Alt) { if (MTRACING) { MSee(Id, true); } return MOn(Id) ? Alt : V; }
template <class T> static inline T MNEG(int Id, T V) { if (MTRACING) { MSee(Id, V != T(0)); } return static_cast<T>(MOn(Id) ? V : -V); }

// A guard call (clamp, min, max): replaced by its first or its second argument.
template <class F, class A, class... Rest>
static inline auto MGUARD(int IdFirst, int IdSecond, F&& Fn, A&& First, Rest&&... Others)
{
	using T = std::decay_t<decltype(Fn(First, Others...))>;
	const T O = Fn(First, Others...);
	const T AsFirst = static_cast<T>(First);
	T AsSecond = O;
	if constexpr (sizeof...(Rest) > 0) { AsSecond = [](auto&& S, auto&&...) { return static_cast<T>(S); }(Others...); }
	if (MTRACING) { MSee(IdFirst, !(AsFirst == O)); MSee(IdSecond, !(AsSecond == O)); }
	if (MOn(IdFirst)) { return AsFirst; }
	if (MOn(IdSecond)) { return AsSecond; }
	return O;
}
