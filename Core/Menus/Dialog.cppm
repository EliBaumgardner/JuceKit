export module JuceKit.Core:Dialog;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;

/*
    Dialog asks the user to choose an action without leaving the current window. Return accepts
    the first choice. Escape and the close button leave every action untouched. This distinction
    matters for a confirmation such as deleting a file, where closing the question must leave the
    file in place.
*/

export namespace KitUI
{

class Dialog
{
public:

    struct Button;

    void addButton(juce::String label, std::function<void()> action);
    void show     (juce::Component& target) const;

    static void showNotice(juce::Component& target, const juce::String& title, const juce::String& message);
    static void confirm   (juce::Component& target, const juce::String& title, const juce::String& message, const Button& action);

    struct Button
    {
        juce::String          label;
        std::function<void()> action;
    };

    juce::String title;
    juce::String message;

private:

    class Panel : public juce::Component
    {
    public:

        explicit Panel(const Dialog& dialog);

        void paint  (juce::Graphics& graphics) override;
        void resized() override;

        void parentSizeChanged() override;

        bool keyPressed(const juce::KeyPress& key) override;

    private:

        juce::String title;
        juce::String message;

        juce::TextLayout titleLayout;
        juce::TextLayout messageLayout;

        juce::Rectangle<int> box;
        juce::Rectangle<int> titleArea;
        juce::Rectangle<int> messageArea;

        std::vector<std::unique_ptr<IconButton>> buttons;

        IconButton closeButton;

        static constexpr int dismissedResult   = 0;
        static constexpr int firstButtonResult = 1;
    };

    std::vector<Button> buttons;
};

}
