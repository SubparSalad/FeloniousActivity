// The real tables with bigger bags switched on, for the tests. No preset has them on yet: the
// half and the ounce come with later versions, and BagsToStepUp is 0 until a screen has them.

#pragma once

#include "EconomyData.h"
#include "TestFramework.h"

#include <string>
#include <vector>

namespace SimTest
{
	// This setup with every bag size of DT_PackageSizes, each customer's TopOrder, and the rule on from
	// FromDay. The sizes it had keep their places.
	inline EconomySim::FSetup WhoBuyBigger(EconomySim::FSetup Setup, const std::string& DataFolder, int FromDay)
	{
		std::vector<std::string> Problems;
		const FTableReader Sizes = OpenTable(DataFolder, "Economy/DT_PackageSizes.csv", Problems);
		const auto IndexOf = [&Setup](const std::string& Name)
		{
			for (size_t Index = 0; Index < Setup.PackageSizes.size(); ++Index)
			{
				if (Setup.PackageSizes[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		};
		for (const std::vector<std::string>& Row : Sizes.Table.Rows)
		{
			if (IndexOf(Row[0]) < 0)
			{
				EconomySim::FPackageSize Size;
				Size.Name = Row[0];
				Size.Grams = static_cast<float>(Sizes.Number(Row, "Grams"));
				Size.StreetPrice = Sizes.Cents(Row, "StreetPriceUSD");
				Size.PriceShare = static_cast<float>(Sizes.Number(Row, "PriceShare"));
				Setup.PackageSizes.push_back(Size);
			}
		}
		const FTableReader Customers = OpenTable(DataFolder, "Economy/DT_Customers.csv", Problems);
		for (const std::vector<std::string>& Row : Customers.Table.Rows)
		{
			for (EconomySim::FCustomer& Customer : Setup.Customers)
			{
				if (Customer.Name == Row[0])
				{
					Customer.TopOrder = IndexOf(Customers.Text(Row, "TopOrder"));
				}
			}
		}
		Setup.Rules.BiggerBagsFromDay = FromDay;
		Setup.Rules.BagsToStepUp = 2;
		Setup.Rules.BagsAWeekCovered = 2;
		EXPECT_TRUE(Problems.empty() && IndexOf("Ounce") >= 0, "the tables load");
		return Setup;
	}
}
