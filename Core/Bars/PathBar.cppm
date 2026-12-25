export module JuceKit.Core:PathBar;

import "JuceKit/JuceInterface.h";
import std;

/*
    PathBar shows where the current file or folder sits in a hierarchy. It emphasises the last name
    in the path so the reader can distinguish the current location from its parent folders.
*/

export namespace KitUI
{

class PathBar : public juce::Component
{
public:

    void paint(juce::Graphics& graphics) override;

    static constexpr int preferredHeight = 18;
    static constexpr int pathInset       = 12;
    static constexpr int separatorWidth  = 14;

    static constexpr float pathFontHeight = 10.0f;

    juce::StringArray segments;
};

}
