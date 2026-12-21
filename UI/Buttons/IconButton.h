#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Theme/Icon.h"
#include "../Theme/Theme.h"

namespace JuceKitUI
{

class CustomLookAndFeel;

/*
    How a button is drawn right now. look says how a selected button shows it: Tinted, Accent and
    Raised fill its tile, and Dot draws a text button with no tile at all, as a dot before its text
    that is filled while selected and an empty ring otherwise.
*/

struct ButtonState
{
    enum class Look { Tinted, Accent, Raised, Dot };

    Look look = Look::Tinted;

    bool isHovered  = false;
    bool isDown     = false;
    bool isSelected = false;

    juce::String text;
};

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
