export module JuceKit.Core:IconButton;

import "JuceKit/JuceInterface.h";
import std;

import :Icon;
import :Theme;
import :Visuals;

/*
    IconButton displays an icon or text and calls onClick when activated. Its state
    distinguishes holding down the mouse button from selecting a tool. The press ends when the
    user releases the mouse. The selection can stay visible until another tool is chosen.
*/

export namespace KitUI
{

class IconButton : public juce::Component, public juce::SettableTooltipClient
{
public:

    IconButton();

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void setText    (juce::String newText);
    void setCaption (const juce::String& newCaption);
    void setSelected(bool shouldBeSelected);

    void lookAndFeelChanged() override;
    void enablementChanged () override;

    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp   (const juce::MouseEvent& event) override;

    using Painter = std::function<void(juce::Graphics&, juce::Rectangle<float>, const ButtonState&)>;

    static constexpr int captionHeight = 12;
    static constexpr int captionGap    = 2;

    std::function<void()> onClick;
    std::function<void()> onRightClick;

    Painter painter;

    const Icon* icon = nullptr;

    ButtonState state;

private:

    juce::Label caption;
};

}
