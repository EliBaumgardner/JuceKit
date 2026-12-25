export module Smoke.Core:Words;

import std;

/*
    The countWords function gives the build test a public operation in Smoke.Core that Smoke.App can
    call. It reads its separator from a header unit, letting one small example exercise both a
    header import and a call across module boundaries.
*/

export int countWords(std::string_view text);
