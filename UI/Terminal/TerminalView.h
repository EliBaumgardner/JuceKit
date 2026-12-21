#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "TerminalSession.h"

/*
    A terminal window inside a component: it shows a TerminalSession's screen cell by cell in the
    theme's monospace font, so shells and full-screen programs look and behave as they do in a
    terminal application. While it has focus it takes every key itself, apart from the
    application's own command shortcuts, so typing never reaches the editor's commands. Text can be
    selected with the mouse and copied, the clipboard pasted, and the wheel scrolls back through
    lines that left the top. Its grid follows the component's size, once the component is at least
    one cell in each direction, and the program is told each change. Its cells are measured from
    the font once it sits under the library's look-and-feel, and again whenever that changes. Cells
    left in the terminal's default colours take the theme's text and window colours, so reversed
    cells stay readable.

    It attaches to the session when it is made and detaches when it goes, and leaves the program
    running: the session's owner starts and stops it.
*/

namespace JuceKitUI
{

class TerminalView : public juce::Component
{
public:

    explicit TerminalView(TerminalSession& terminalSession);
    ~TerminalView() override;

    void paint                 (juce::Graphics& graphics) override;
    void resized               () override;
    void parentHierarchyChanged() override;
    void lookAndFeelChanged    () override;

    bool keyPressed(const juce::KeyPress& key) override;

    void mouseDown     (const juce::MouseEvent& event) override;
    void mouseDrag     (const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    void sendText(const juce::String& text);

    juce::String selectedText() const;

    struct CellPosition
    {
        int row    = 0;
        int column = 0;
    };

    struct KeyMapping
    {
        int keyCode;

        TerminalEmulator::Key key;
    };

    static constexpr int textInset  = 4;
    static constexpr int wheelLines = 3;
    static constexpr int keyCount   = 14;

    static constexpr char32_t lastCodePoint = 0x10FFFF;

    static constexpr float fontHeight     = 12.0f;
    static constexpr float selectionAlpha = 0.35f;
    static constexpr float cursorAlpha    = 0.7f;

    CellPosition selectionStart;
    CellPosition selectionEnd;

    int scrollOffset = 0;

    bool hasSelection = false;

private:

    void measureCells();
    void fitGrid     ();
    void paintRow    (juce::Graphics& graphics, int row) const;
    void paintCursor (juce::Graphics& graphics) const;

    bool pressTerminalKey(const juce::KeyPress& key);

    TerminalEmulator::Cell shownCell(int row, int column) const;

    CellPosition cellAt(juce::Point<int> position) const;

    bool isSelected(int row, int column) const;

    TerminalSession& session;

    juce::Font font { juce::FontOptions {} };

    float cellWidth = 1.0f;

    int cellHeight = 1;
};

}
