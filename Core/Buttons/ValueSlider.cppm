export module JuceKit.Core:ValueSlider;

import "JuceKit/JuceInterface.h";
import std;

/*
    ValueSlider turns a click or drag into a number in the control's range. A pointer can land
    between permitted values. For a control limited to whole numbers, for example, the slider
    rounds to a permitted number before it calls onValueChange. The listener reads the same value
    the slider stored.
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
