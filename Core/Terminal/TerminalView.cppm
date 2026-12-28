export module JuceKit.Core:TerminalView;

import "JuceKit/JuceInterface.h";
import std;

import :TerminalSession;

/*
    TerminalView displays a terminal session and forwards the user's keystrokes to the running
    program. It reports how many rows and columns fit after a resize so the program and the emulator
    agree on where lines wrap. Closing the view leaves the session running. Copy and paste take
    Command on macOS. Elsewhere they take Control with Shift, because Control alone has to reach
    the program: Control-C interrupts it.
*/

export namespace KitUI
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

#if JUCE_MAC
    static constexpr int platformClipboardModifiers = juce::ModifierKeys::commandModifier;
#else
    static constexpr int platformClipboardModifiers = juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier;
#endif

    static constexpr char32_t lastCodePoint = 0x10FFFF;

    static constexpr float fontHeight     = 12.0f;
    static constexpr float selectionAlpha = 0.35f;
    static constexpr float cursorAlpha    = 0.7f;

    CellPosition selectionStart;
    CellPosition selectionEnd;

    int scrollOffset = 0;

    int clipboardModifiers = platformClipboardModifiers;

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
