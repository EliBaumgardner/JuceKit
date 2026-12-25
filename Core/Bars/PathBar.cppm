export module JuceKit.Core:PathBar;

import "JuceKit/JuceInterface.h";
import std;

/*
    PathBar displays a file or folder path one name at a time, from left to right. It draws the
    final name more prominently so the current location stands out from the folders containing it.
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
