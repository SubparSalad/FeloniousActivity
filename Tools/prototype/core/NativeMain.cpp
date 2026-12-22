// The same game in a terminal: a line on standard input, an answer on standard output.
// For the test that compares this build with the browser's, and for trying a line by hand.
// Left out of the browser build.

#include "Main.h"

#include <iostream>
#include <string>

int main()
{
	std::string Line;
	while (std::getline(std::cin, Line))
	{
		std::cout << proto_call(Line.c_str()) << "\n";
		std::cout.flush();
	}
	return 0;
}
