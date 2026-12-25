export module Smoke.Core:Words;

import std;

/*
    countWords gives the build test a function that uses a macro from another file. It counts
    spaces and adds one. The test uses nonempty text with a single space between words because
    adjacent spaces would produce an extra count.
*/

export int countWords(std::string_view text);
