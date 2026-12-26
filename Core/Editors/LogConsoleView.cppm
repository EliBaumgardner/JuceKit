export module JuceKit.Core:LogConsoleView;

import "JuceKit/JuceInterface.h";
import std;

/*
    LogConsoleView keeps a scrollable history of messages and follows new output while the reader is
    at the bottom. Scrolling back pauses that movement so incoming messages do not pull the reader
    away from an earlier line. When the history fills, the oldest messages drop out.
*/

export namespace KitUI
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

    std::optional<int> entryIndexAt(int positionY) const;

    juce::String joinedText() const;

    enum class Severity { Info, Muted, Success, Warning, Error };
    enum class Scroll   { FollowsEnd, Held };

    struct Entry
    {
        Severity severity = Severity::Info;

        juce::String category;
        juce::String text;

        std::optional<int> actionId;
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

    std::optional<int> hoveredEntry;
};

}
