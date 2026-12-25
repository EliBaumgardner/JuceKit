export module JuceKit.Core:CanvasIdentifiers;

import "JuceKit/JuceProcessor.h";
import std;

/*
    CanvasIdentifiers defines the field names shared by documents that store a graph of nodes and
    arrows. A connected arrow names its destination by node ID. A free arrow stores its tip relative
    to its starting node, so the tip can move with that node.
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
