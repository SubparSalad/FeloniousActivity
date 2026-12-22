// The prototype's only entry point. One line of text goes in, one line of JSON comes out,
// and the answer stays valid until the next call. See Tools/prototype/interface.md.

#pragma once

extern "C" const char* proto_call(const char* Line);
