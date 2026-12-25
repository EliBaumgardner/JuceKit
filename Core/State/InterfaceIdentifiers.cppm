export module JuceKit.Core:InterfaceIdentifiers;

import "JuceKit/JuceProcessor.h";
import std;

/*
    InterfaceIdentifiers defines the saved names for interface preferences and colour presets. A
    plugin can keep zoom and theme colour on the user's computer while saving the palette with a
    patch. Both kinds of storage depend on these names remaining stable across releases.
*/

export namespace JuceKit
{

class InterfaceIdentifiers
{
public:

    static const juce::Identifier ColourPresets;
    static const juce::Identifier ColourPreset;
    static const juce::Identifier PresetColour;

    static const juce::Identifier ThemeColour;
    static const juce::Identifier InterfaceZoom;
};

}
