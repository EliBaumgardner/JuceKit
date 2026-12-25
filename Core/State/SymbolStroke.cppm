export module JuceKit.Core:SymbolStroke;

import "JuceKit/JuceProcessor.h";
import std;

/*
    SymbolStroke is one line of a symbol the user drew: its path in a unit square and its width
    as a share of that square. A plugin's document saves a symbol as a list of these, and the
    theme scales them into whatever area the symbol is shown in, so the same saved symbol reads
    the same at every size.
*/

export namespace JuceKit
{

struct SymbolStroke
{
    juce::Path path;
    float      width = 0.0f;
};

}
