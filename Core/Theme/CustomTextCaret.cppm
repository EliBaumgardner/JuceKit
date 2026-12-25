export module JuceKit.Core:CustomTextCaret;

import "JuceKit/JuceInterface.h";
import std;

/*
    CustomTextCaret marks where the next character will appear in a text field. It takes its colour
    from the field each time it draws, so an open editor follows a theme change without replacing
    the caret.
*/

export namespace KitUI
{

class CustomTextCaret : public juce::CaretComponent
{
public:

    explicit CustomTextCaret(juce::Component* keyFocusOwner);

    void paint(juce::Graphics& graphics) override;

    float caretWidth { 2.0f };
};

}
