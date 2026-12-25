export module Smoke.App:Describe;

import std;

/*
    The describe function in Smoke.App turns a word count from Smoke.Core into text. The build test
    calls it through the application module so a missing link between the two libraries shows up
    when the test program is built.
*/

export std::string describe(std::string_view text);
