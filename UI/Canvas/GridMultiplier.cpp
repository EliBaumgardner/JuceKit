#include "GridMultiplier.h"

#include <cmath>

namespace JuceKitUI
{

GridMultiplier::GridMultiplier(JuceKitUI::EditCanvas& canvas, juce::ValueTree canvasSettings, const juce::Identifier& multiplierProperty, float baseSpacing)
    : canvas            (canvas),
      canvasSettings    (canvasSettings),
      multiplierProperty(multiplierProperty),
      baseSpacing       (baseSpacing)
{
    this->canvasSettings.addListener(this);

    valueTreePropertyChanged(this->canvasSettings, this->multiplierProperty);
}

GridMultiplier::~GridMultiplier()
{
    canvasSettings.removeListener(this);
}

void GridMultiplier::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property)
{
    const double storedMultiplier = canvasSettings.getProperty(multiplierProperty, minimumMultiplier);

    double multiplier = minimumMultiplier;

    if (property != multiplierProperty) {
        return;
    }

    if (std::isfinite(storedMultiplier)) {
        multiplier = juce::jlimit(minimumMultiplier, maximumMultiplier, storedMultiplier);
    }

    canvas.gridSpacing = baseSpacing * static_cast<float>(multiplier);

    canvas.repaint();
}

}
