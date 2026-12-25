export module JuceKit.Core:ScaledView;

import "JuceKit/JuceInterface.h";
import std;

/*
    ScaledView enlarges or reduces a window's contents together so each control can keep its
    normal layout coordinates. zoomFits checks the smallest permitted size after scaling and adds
    the space taken by the window frame. Ignoring that frame could leave part of the window off
    screen.
*/

export namespace KitUI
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
