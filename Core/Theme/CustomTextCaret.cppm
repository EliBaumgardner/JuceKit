export module JuceKit.Core:CustomTextCaret;

import "JuceKit/JuceInterface.h";
import std;

/*
    CustomTextCaret draws the vertical line that marks where the next character will appear. It
    uses the requested width and reads the text field's current caret colour when painting, so
    changing the theme does not require a new cursor for every field.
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
