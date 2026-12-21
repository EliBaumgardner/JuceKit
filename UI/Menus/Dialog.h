#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Buttons/IconButton.h"

#include <functional>
#include <memory>
#include <vector>

/*
    A modal prompt drawn inside the window: a title, a message and a row of choices, over a dimmed
    view of the window behind it. The first choice is the accented default that Return picks. A close
    button in the box's top-right corner, and Escape, dismiss the prompt without running any choice,
    so a dialog needs no cancel choice of its own.

    The dialog is described and then shown on a component; it hosts itself in that component's scaled
    view, or its window, and deletes itself when dismissed.
*/

namespace JuceKitUI
{

class Dialog
{
public:

    void addButton(juce::String label, std::function<void()> action);
    void show     (juce::Component& target) const;

    juce::String title;
    juce::String message;

private:

    struct Button
    {
        juce::String          label;
        std::function<void()> action;
    };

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
