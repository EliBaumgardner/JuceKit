export module JuceKit.Core:ValueSlider;

import "JuceKit/JuceInterface.h";
import std;

/*
    ValueSlider lets the user set a number by clicking or dragging along a scale. It rounds the
    pointer position to an allowed step before reporting the change, keeping the displayed value and
    the value received by the application in agreement.
*/

export namespace KitUI
{

class ValueSlider : public juce::Component, public juce::SettableTooltipClient
{
public:

    ValueSlider();

    void paint(juce::Graphics& graphics) override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;

    std::function<void()> onValueChange;

    juce::Value                     boundValue;
    juce::NormalisableRange<double> range { 0.0, 1.0 };
    juce::String                    label;
    juce::String                    suffix;
};

}
