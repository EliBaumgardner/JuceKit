module JuceKit.Core;

namespace KitUI
{

GridMultiplier::GridMultiplier(KitUI::EditCanvas& canvas, juce::ValueTree canvasSettings, const juce::Identifier& multiplierProperty, float baseSpacing)
    : canvas            (canvas),
      canvasSettings    (canvasSettings),
      multiplierProperty(multiplierProperty),
      baseSpacing       (baseSpacing)
{

    valueTreePropertyChanged(this->canvasSettings, this->multiplierProperty);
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
