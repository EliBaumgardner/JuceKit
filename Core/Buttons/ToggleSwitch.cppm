export module JuceKit.Core:ToggleSwitch;

import "JuceKit/JuceInterface.h";
import std;

/*
    ToggleSwitch controls a setting with two states, on and off. A click updates isOn and calls
    onToggle with the new value. Save that value directly. Inverting it a second time would leave
    the setting and the switch showing opposite states.
*/

export namespace KitUI
{

class ToggleSwitch : public juce::Component
{
public:

    void paint(juce::Graphics& graphics) override;

    void mouseDown(const juce::MouseEvent& event) override;

    static constexpr float trackInset = 2.0f;

    std::function<void(bool)> onToggle;

    bool isOn = true;
};

}
