export module Smoke.App:Describe;

import std;

/*
    The build test uses describe to format a word count as text. The function belongs to Smoke.App
    and calls countWords in Smoke.Core. Running the test verifies that the two C++ modules link
    together, which compiling each module separately would not establish.
*/

export std::string describe(std::string_view text);
