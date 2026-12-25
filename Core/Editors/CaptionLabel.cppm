export module JuceKit.Core:CaptionLabel;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    CaptionLabel shows a short label using the window's font and colours. A label can be
    constructed before it belongs to a window. It updates its appearance when added to a parent
    and when the theme changes, so a label created early still matches the other controls.
*/

export namespace KitUI
{

class CaptionLabel : public juce::Label
{
public:

    CaptionLabel();

    void parentHierarchyChanged() override;
    void lookAndFeelChanged() override;

    enum class Tone { Strong, Soft, Muted };

    Theme::FontStyle fontStyle = Theme::FontStyle::Regular;

    Tone tone = Tone::Muted;

    float fontHeight = Theme::textHeight;
};

}
