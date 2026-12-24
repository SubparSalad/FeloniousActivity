// The phone's log in the save. See PhoneSaveSections.h.
//
// The field numbers are written into save files: never change or reuse a number.
//
// If a line with brackets fails to compile, a value was added to that struct: name it there,
// then save it with a new number.

#include "Saving/PhoneSaveSections.h"

#include "FieldList.h"

#include <algorithm>

namespace SaveSim
{
	namespace
	{
		using PhoneSim::EValueKind;

		// What one {Token} stands for. Only the value its kind uses is saved.
		template <typename TFields, typename TValue>
		void ValueFields(TFields& Fields, TValue& Value)
		{
			auto& [Token, Kind, Whole, Grams, Name] = Value;
			Fields.Text(1, Token);
			Fields.Must(2); // read as cents, a visit at minute 9000 would cost $90
			Fields.Named(2, Kind, PhoneSim::ValueKindNames);
			if (Kind == EValueKind::Grams)
			{
				Fields.Number(4, Grams);
			}
			else if (Kind == EValueKind::Package || Kind == EValueKind::Typed)
			{
				Fields.Text(5, Name);
			}
			else
			{
				Fields.CentsEitherWay(3, Whole);
			}
		}

		template <typename TFields, typename TText>
		void TextFields(TFields& Fields, TText& Text)
		{
			auto& [Thread, Minute, Table, Row, Values, Order, bRead] = Text;
			Fields.Text(1, Thread);
			Fields.Check(!Thread.empty()); // nobody could ever read it, and the phone would stay lit
			Fields.Minute(2, Minute);
			Fields.Text(3, Table);
			Fields.Text(4, Row);
			Fields.List(5, Values, [](auto& Inner, auto& Value) { ValueFields(Inner, Value); });
			Fields.Count(6, Order);
			Fields.Bool(7, bRead);
		}

		template <typename TFields, typename TCard>
		void CardFields(TFields& Fields, TCard& Card)
		{
			auto& [Order, Customer, Package, AskedPackage, VisitMinute, bOnCredit, Ended, Price] = Card;
			Fields.Whole(1, Order, 1, Limits::HighestCount);
			Fields.Check(Order > 0); // it is 0 when the save has none, or has something else there
			Fields.Text(2, Customer);
			Fields.Text(3, Package);
			Fields.Minute(4, VisitMinute);
			Fields.Bool(5, bOnCredit);
			Fields.Must(6); // read as open, a sold order would ask for an answer again
			Fields.Named(6, Ended, PhoneSim::EndingNames);
			Fields.Cents(7, Price);
			if (TFields::bReading || !AskedPackage.empty()) // left out on every other order, so their saves stay as they were
			{
				Fields.Text(220, AskedPackage); // offering less has 220 to 239 (docs/proposals/save-plan.md)
			}
		}

		bool HasTwoOfOneOrder(const std::vector<PhoneSim::FCard>& Cards)
		{
			std::vector<int> Numbers;
			for (const PhoneSim::FCard& Card : Cards)
			{
				Numbers.push_back(Card.Order);
			}
			std::sort(Numbers.begin(), Numbers.end());
			return std::adjacent_find(Numbers.begin(), Numbers.end()) != Numbers.end();
		}

		// The game keeps 60 texts. A file somebody made by hand can hold a hundred thousand, and going
		// through those at the next text would freeze the game for minutes. Only the newest are kept.
		void DropExcess(std::vector<PhoneSim::FText>& Texts)
		{
			constexpr std::size_t MostFromAFile = 1'000;
			if (Texts.size() > MostFromAFile)
			{
				Texts.erase(Texts.begin(), Texts.end() - static_cast<std::ptrdiff_t>(MostFromAFile));
			}
		}

		template <typename TFields, typename TLog>
		void LogFields(TFields& Fields, TLog& Log)
		{
			auto& [Texts, OnTheWay, Cards] = Log;
			int Entries = 0;
			const auto OneText = [&Entries](auto& Inner, auto& Text)
			{
				++Entries;
				TextFields(Inner, Text);
			};
			Fields.List(1, Texts, OneText);
			Fields.List(2, Cards, [&Entries](auto& Inner, auto& Card)
			{
				++Entries;
				CardFields(Inner, Card);
			});
			Fields.List(3, OnTheWay, OneText);
			Fields.Check(!HasTwoOfOneOrder(Cards));

			// Last of all, how many there are. A section that lost its end can stop between two
			// texts, where nothing else shows that there were more.
			int Saved = TFields::bReading ? -1 : Entries;
			Fields.Count(4, Saved);
			Fields.Check(Saved == Entries);
		}
	}

	FSection WritePhone(const PhoneSim::FLog& Log)
	{
		return WriteSectionWith(PhoneVersion, Log, [](auto& Fields, auto& Model) { LogFields(Fields, Model); });
	}

	bool ReadPhone(const FSection& Section, PhoneSim::FLog& Out, std::string& OutProblem)
	{
		if (!ReadSectionWith(Section, PhoneVersion, "phone", Out, OutProblem, [](auto& Fields, auto& Model) { LogFields(Fields, Model); }))
		{
			return false;
		}
		DropExcess(Out.Texts);
		DropExcess(Out.OnTheWay);
		return true;
	}

	PhoneSim::FLog PhoneWhenMissing(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup)
	{
		PhoneSim::FLog Log;
		PhoneSim::MatchOrders(Log, Economy, Setup);
		return Log;
	}
}
