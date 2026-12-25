export module JuceKit.Core:GridMultiplier;

import "JuceKit/JuceProcessor.h";
import std;

import :EditCanvas;
import :TreeWatcher;

/*
    GridMultiplier changes the spacing of the grid and the places where a dragged node can snap
    into alignment. It multiplies the original spacing by the saved setting, so returning to the
    same setting restores the same grid. It limits invalid settings to prevent zero spacing.
*/

export namespace KitUI
{

class GridMultiplier : public juce::ValueTree::Listener
{
public:

    GridMultiplier(KitUI::EditCanvas& canvas, juce::ValueTree canvasSettings, const juce::Identifier& multiplierProperty, float baseSpacing);


    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

    static constexpr double minimumMultiplier = 1.0;
    static constexpr double maximumMultiplier = 4.0;

private:

    KitUI::EditCanvas& canvas;

    juce::ValueTree canvasSettings;

    juce::Identifier multiplierProperty;

    float baseSpacing;

    JuceKit::TreeWatcher settingsWatcher { *this, canvasSettings };
};

}
