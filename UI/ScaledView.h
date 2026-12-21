#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace JuceKitUI
{

class ScaledView : public juce::Component, private juce::ChangeListener
{
public:

    ScaledView(juce::Component& content, juce::PropertiesFile& interfaceSettings);
    ~ScaledView() override;

    void resized() override;

    bool zoomFits(float candidateZoom) const;

    juce::Point<int> scaledMinimumSize() const;

    static constexpr float minimumZoom = 1.0f;
    static constexpr float maximumZoom = 2.0f;

    static constexpr int tooltipDelayMs = 400;

    std::function<void()> onZoomChanged;

    juce::Component&      content;
    juce::PropertiesFile& interfaceSettings;
    juce::Point<int>      minimumContentSize;

    juce::TooltipWindow tooltipWindow;

    float zoom         = 1.0f;
    float previousZoom = 1.0f;

private:

    void changeListenerCallback(juce::ChangeBroadcaster*) override;
};

}
