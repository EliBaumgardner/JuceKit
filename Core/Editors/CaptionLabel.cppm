export module JuceKit.Core:CaptionLabel;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    CaptionLabel identifies a control with text that follows the surrounding window's theme. A panel
    can create the label before joining a window because the label picks up the window's font and
    colours when it gains a parent.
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
