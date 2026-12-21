module Smoke.Core;

import std;
import "JuceKit/StandardMacros.h";
import "Separator.h";

int countWords(std::string_view text)
{
    assert(! text.empty());

    const auto separators = std::ranges::count(text, SMOKE_SEPARATOR);
    const int words = static_cast<int>(separators) + 1;

    return words;
}
