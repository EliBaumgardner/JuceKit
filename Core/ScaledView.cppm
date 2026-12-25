export module JuceKit.Core:ScaledView;

import "JuceKit/JuceInterface.h";
import std;

/*
    ScaledView applies the user's interface zoom to a whole component, letting its children keep
    their normal layout coordinates. When checking whether a zoom level fits the screen, it allows
    room for the window frame as well as the scaled contents.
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
