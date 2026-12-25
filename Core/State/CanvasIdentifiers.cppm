export module JuceKit.Core:CanvasIdentifiers;

import "JuceKit/JuceProcessor.h";
import std;

/*
    CanvasIdentifiers defines the names used to save node positions and connections. An arrow to
    another node stores that node's ID so the arrow follows it when it moves. An arrow with a free
    end instead stores the tip's position relative to its starting node. Existing documents depend
    on the spelling of these names.
*/

export namespace JuceKit
{

class CanvasIdentifiers
{
public:

    static const juce::Identifier Id;
    static const juce::Identifier XPosition;
    static const juce::Identifier YPosition;

    static const juce::Identifier NodeChildrenIds;
    static const juce::Identifier DanglingArrows;
    static const juce::Identifier DanglingArrow;

    static const juce::Identifier ArrowTipX;
    static const juce::Identifier ArrowTipY;
};

}
