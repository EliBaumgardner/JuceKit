export module JuceKit.Core:SymbolStroke;

import "JuceKit/JuceProcessor.h";
import std;

/*
    SymbolStroke represents one pen stroke in a hand-drawn symbol. Its path and width are relative
    to a unit square, so the renderer can scale the same drawing to a small menu item or a larger
    editing area without changing its proportions.
*/

export namespace JuceKit
{

struct SymbolStroke
{
    juce::Path path;
    float      width = 0.0f;
};

}
