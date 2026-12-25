export module JuceKit.Core:ButtonPane;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;

/*
    ButtonPane groups buttons in a row or grid. Its Selection setting determines what stays
    highlighted after a click. Momentary runs an action without selecting a button. Exclusive
    keeps one choice selected. ExclusiveOrNone also lets the user clear that choice by clicking it
    again. The pane manages selection so individual buttons do not need to track their neighbours.
*/

export namespace KitUI
{

class ButtonPane : public juce::Component
{
public:

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    IconButton& addButton(const Icon& icon, const juce::String& tooltip, std::function<void()> onClick = nullptr);
    IconButton& addButton(const juce::String& tooltip, std::function<void()> onClick = nullptr);

    void setSelectedButton(const IconButton* selected);

    int idealWidth(int height) const;

    struct Grid
    {
        int cellWidth;
        int cellHeight;
        int gap;
        int edgeInset;
    };

    enum class Selection { Momentary, Exclusive, ExclusiveOrNone };
    enum class Look      { Pane, Flat };

    std::function<void(const IconButton*)> onSelectionChanged;

    Selection           selection = Selection::Momentary;
    Look                look      = Look::Pane;
    std::optional<Grid> gridLayout;

    float insetRatio = Theme::contentInsetRatio;

private:

    juce::OwnedArray<IconButton> buttons;

    const IconButton* selectedButton = nullptr;
};

}
