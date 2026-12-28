export module JuceKit.Core:Dialog;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;

/*
    Dialog presents a question or notice over the current window. Return chooses the first button.
    Escape and the close button dismiss the dialog without running a choice, so closing a request to
    discard changes leaves the document intact. The dialog takes every other key except Tab, which
    still moves between its buttons, so a key typed while it is open never edits what lies behind
    it. The component the dialog covers owns its panel, so a window that closes while a dialog is
    open takes the dialog with it instead of leaving it behind.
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

    class Panel;

    Panel& openPanel(juce::Component& host) const;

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

    struct OpenPanels : public juce::ReferenceCountedObject
    {
        std::vector<std::unique_ptr<Panel>> panels;
    };

    static const juce::Identifier openPanelsProperty;

    std::vector<Button> buttons;
};

}
