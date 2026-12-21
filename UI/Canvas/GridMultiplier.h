#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <UI/Canvas/EditCanvas.h>

/*
    Follows a multiplier in the canvas settings. A change to that property rescales the grid
    and snap spacing from the canvas's base spacing and repaints the canvas. A stored value
    outside minimumMultiplier to maximumMultiplier, or not a number, is held to that range, so
    a damaged or hand-edited setting can never give the grid a spacing of zero or less.
*/

namespace JuceKitUI
{

class GridMultiplier : public juce::ValueTree::Listener
{
public:

    GridMultiplier(JuceKitUI::EditCanvas& canvas, juce::ValueTree canvasSettings, const juce::Identifier& multiplierProperty, float baseSpacing);
    ~GridMultiplier() override;

    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

    static constexpr double minimumMultiplier = 1.0;
    static constexpr double maximumMultiplier = 4.0;

private:

    JuceKitUI::EditCanvas& canvas;

    juce::ValueTree canvasSettings;

    juce::Identifier multiplierProperty;

    float baseSpacing;
};

}
