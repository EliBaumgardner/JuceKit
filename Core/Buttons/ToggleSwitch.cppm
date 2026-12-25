export module JuceKit.Core:ToggleSwitch;

import "JuceKit/JuceInterface.h";
import std;

/*
    ToggleSwitch lets the user turn a setting on or off. It changes the displayed state before
    reporting the new value, so the application can store that value directly.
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
