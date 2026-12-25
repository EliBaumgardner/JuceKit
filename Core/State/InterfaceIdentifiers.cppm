export module JuceKit.Core:InterfaceIdentifiers;

import "JuceKit/JuceProcessor.h";
import std;

/*
    InterfaceIdentifiers defines the names used to save the interface zoom, theme colour and
    colour presets. A user can open the same preferences file after upgrading. Renaming the saved
    field along with a C++ variable would make the earlier preference appear to be missing.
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
