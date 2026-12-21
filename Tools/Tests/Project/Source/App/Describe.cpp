module Smoke.App;

import std;
import Smoke.Core;

std::string describe(std::string_view text)
{
    const int words = countWords(text);

    return std::format("{} words", words);
}
