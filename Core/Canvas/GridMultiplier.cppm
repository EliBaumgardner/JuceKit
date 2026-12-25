export module JuceKit.Core:GridMultiplier;

import "JuceKit/JuceProcessor.h";
import std;

import :EditCanvas;
import :TreeWatcher;

/*
    GridMultiplier translates the saved grid setting into the distance between snap positions on the
    canvas. Each change scales the original spacing, so doubling the grid and returning to the
    previous setting restores the original alignment.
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
