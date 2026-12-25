export module JuceKit.Core:PropertyPanel;

import "JuceKit/JuceInterface.h";
import std;

import :CaptionLabel;
import :Theme;
import :ValueEditor;

/*
    PropertyPanel lays out a set of labelled controls in two columns. It can measure the longest
    caption to align the fields. That measurement needs the window's font, so the panel must have
    its look-and-feel before it calculates the label width.
*/

export namespace KitUI
{

class PropertyPanel : public juce::Component
{
public:

    struct Row;

    PropertyPanel();

    void paint  (juce::Graphics& graphics) override;
    void resized() override;

    void showRow(const juce::Component& control, bool shown);

    Row& addRow      (const juce::String& caption, juce::Component& control);
    Row& addNumberRow(const juce::String& caption, ValueEditor& editor, const NumberRange& range);

    int contentWidthFor(int availableWidth) const;
    int narrowestWidth () const;
    int fullHeight     () const;

    enum class Placement { Fill, BesideCaption, RightEdge };

    struct Row
    {
        explicit Row(juce::Component& control) : control(control) {}

        CaptionLabel caption;

        juce::Component& control;

        Placement placement = Placement::Fill;

        int controlWidth  = 0;
        int controlIndent = 0;
        int controlInset  = 0;
    };

    static constexpr int rowHeight = static_cast<int>(Theme::barHeight * Theme::menuRowHeightRatio + 0.5f);
    static constexpr int rowInset  = static_cast<int>(Theme::barHeight * Theme::menuSpacingRatio + 0.5f);

    juce::String widestValue { "127" };

    int rowGap         = rowInset;
    int captionWidth   = 0;
    int captionDivisor = 2;

private:

    void placeRow(Row& row, juce::Rectangle<int> area, int captionColumn);

    int widestCaption() const;

    std::vector<std::unique_ptr<Row>> rows;
};

}
