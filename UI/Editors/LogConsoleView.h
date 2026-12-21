#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <deque>
#include <functional>

/*
    A scrolling log of one-line entries in a monospaced font, as a console shows them: each entry
    has a short category in a column of its own, its text in a colour for its severity, and may
    carry an action the owner runs when the user clicks the line. It keeps a bounded number of
    entries, dropping the oldest once full, and paints only the lines in view, so a long run of
    output costs no more to draw than a short one.

    While the view follows the end it keeps the newest entry in sight as entries arrive; scrolling
    away holds the view where the user left it until they scroll back to the end. Every entry's
    text can be read back joined into one string, for copying.
*/

namespace JuceKitUI
{

class LogConsoleView : public juce::Component, private juce::ScrollBar::Listener
{
public:

    struct Entry;

    LogConsoleView();

    void paint  (juce::Graphics& graphics) override;
    void resized() override;

    void mouseMove     (const juce::MouseEvent& event) override;
    void mouseExit     (const juce::MouseEvent& event) override;
    void mouseDown     (const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    void append      (Entry entry);
    void clear       ();
    void scrollToLine(int firstLine);

    int entryIndexAt(int positionY) const;

    juce::String joinedText() const;

    enum class Severity { Info, Muted, Success, Warning, Error };
    enum class Scroll   { FollowsEnd, Held };

    struct Entry
    {
        Severity severity = Severity::Info;

        juce::String category;
        juce::String text;

        int actionId = -1;
    };

    static constexpr int capacity      = 4096;
    static constexpr int lineHeight    = 15;
    static constexpr int textInset     = 6;
    static constexpr int categoryWidth = 80;
    static constexpr int wheelLines    = 3;

    static constexpr float fontHeight = 11.0f;

    std::function<void(int)> onActionClicked;

    std::deque<Entry> entries;

    juce::ScrollBar scrollBar { true };

    Scroll scroll = Scroll::FollowsEnd;

    int firstVisibleLine = 0;

private:

    void scrollBarMoved(juce::ScrollBar* movedBar, double newRangeStart) override;

    void updateScrollBar    ();
    void paintEntry         (juce::Graphics& graphics, int entryIndex, int screenLine) const;
    void paintEntryUnderline(juce::Graphics& graphics, const juce::String& text, juce::Rectangle<int> textBounds, juce::Colour colour) const;

    juce::Colour severityColour(Severity severity) const;

    static constexpr int underlineBottomInset = 2;

    int hoveredEntry = -1;
};

}
