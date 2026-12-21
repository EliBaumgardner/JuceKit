#pragma once

#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

#include <vterm.h>

/*
    The screen of a terminal, worked out from the bytes a shell writes: the grid of characters with
    their colours and styles, where the cursor is, the lines that have scrolled off the top, and
    whether a full-screen program has switched to the alternate screen. It also turns what the user
    types, the keys they press and the text they paste into the bytes the shell expects, and holds
    them until they are taken to be sent.

    The escape sequences are read by libvterm; this class keeps that library behind one boundary so
    the view never touches it. It knows nothing of processes or drawing: PtySession carries the
    bytes and TerminalView paints the screen. It is used on one thread at a time.
*/

namespace JuceKitUI
{

class TerminalEmulator
{
public:

    TerminalEmulator(int rowCount, int columnCount);
    ~TerminalEmulator();

    void write   (std::string_view bytes);
    void resize  (int rowCount, int columnCount);
    void reset   ();
    void typeText(std::string_view text);
    void paste   (std::string_view text);

    struct Modifiers;
    enum class Key;

    void pressKey(Key key, Modifiers modifiers);

    std::string takeOutput();

    struct Cell;

    [[nodiscard]] Cell        cellAt (int row, int column) const;
    [[nodiscard]] std::string rowText(int row) const;

    TerminalEmulator           (const TerminalEmulator&) = delete;
    TerminalEmulator& operator=(const TerminalEmulator&) = delete;

    enum class Key
    {
        Enter,
        Tab,
        Backspace,
        Escape,
        Up,
        Down,
        Left,
        Right,
        Home,
        End,
        PageUp,
        PageDown,
        Insert,
        Delete
    };

    struct Modifiers
    {
        bool shift   = false;
        bool alt     = false;
        bool control = false;
    };

    struct Colour
    {
        std::uint8_t red   = 0;
        std::uint8_t green = 0;
        std::uint8_t blue  = 0;

        bool isDefault = true;
    };

    struct Cell
    {
        char32_t character = U' ';

        Colour foreground;
        Colour background;

        bool bold      = false;
        bool italic    = false;
        bool underline = false;
        bool reverse   = false;

        int width = 1;
    };

    struct Cursor
    {
        int row    = 0;
        int column = 0;

        bool visible = true;
    };

    static constexpr int scrollbackCapacity = 2000;

    std::deque<std::vector<Cell>> scrollback;

    std::string title;

    Cursor cursor;

    int rows    = 0;
    int columns = 0;

    bool alternateScreen = false;
    bool bracketedPaste  = false;
    bool damaged         = false;

private:

    static int damageArea     (VTermRect rect, void* user);
    static int moveCursor     (VTermPos position, VTermPos oldPosition, int visible, void* user);
    static int setProperty    (VTermProp property, VTermValue* value, void* user);
    static int pushLine       (int columnCount, const VTermScreenCell* cells, void* user);
    static int popLine        (int columnCount, VTermScreenCell* cells, void* user);
    static int clearScrollback(void* user);

    static void writeOutput(const char* bytes, std::size_t length, void* user);

    static Cell   makeCell  (const VTermScreenCell& screenCell, const VTermScreen* cellScreen);
    static Colour makeColour(VTermColor colour, const VTermScreen* cellScreen);

    static void appendRowCell        (const VTermScreen* cellScreen, VTermPos position, std::string& destination);
    static void appendTitle          (std::string& titleText, const VTermStringFragment& fragment);
    static void restoreScrollbackLine(VTermState* state, int columnCount, const std::vector<Cell>& line, VTermScreenCell* cells);
    static void fillScreenCell       (const Cell& sourceCell, const VTermScreenCell& defaultCell, VTermScreenCell& targetCell);
    static void appendUtf8           (std::string& destination, std::uint32_t codePoint);

    static bool readUtf8Continuations(std::string_view text, std::size_t startIndex, std::size_t sequenceLength, std::uint32_t& codePoint);

    static std::uint32_t decodeUtf8         (std::string_view text, std::size_t& index);
    static std::uint32_t decodeMultibyteUtf8(std::string_view text, std::size_t& index);

    static VTermModifier modifierFrom(Modifiers modifiers);

    static constexpr std::size_t twoByteLength          = 2;
    static constexpr std::size_t utf8MultibyteCount     = 3;
    static constexpr std::size_t maxMultibyteTableIndex = 2;
    static constexpr std::size_t utf8SequenceCount      = 4;
    static constexpr std::size_t maxUtf8Continuations   = 3;
    static constexpr std::size_t utf8PayloadShift       = 6;

    static constexpr std::uint32_t controlCodeLimit      = 0x20;
    static constexpr std::uint32_t maxAsciiCodePoint     = 0x7F;
    static constexpr std::uint32_t minTwoByteCodePoint   = 0x80;
    static constexpr std::uint32_t maxTwoByteCodePoint   = 0x7FF;
    static constexpr std::uint32_t minThreeByteCodePoint = 0x800;
    static constexpr std::uint32_t maxThreeByteCodePoint = 0xFFFF;
    static constexpr std::uint32_t minFourByteCodePoint  = 0x10000;
    static constexpr std::uint32_t maxUnicodeCodePoint   = 0x10FFFF;
    static constexpr std::uint32_t surrogateStart        = 0xD800;
    static constexpr std::uint32_t surrogateEnd          = 0xDFFF;
    static constexpr std::uint32_t replacementCodePoint  = 0xFFFD;
    static constexpr std::uint32_t wideCharTrailMarker   = static_cast<std::uint32_t>(-1);

    static constexpr std::uint8_t continuationMask        = 0xC0;
    static constexpr std::uint8_t continuationTag         = 0x80;
    static constexpr std::uint8_t continuationPayloadMask = 0x3F;
    static constexpr std::uint8_t minTwoByteLead          = 0xC2;
    static constexpr std::uint8_t twoBytePrefix           = 0xC0;
    static constexpr std::uint8_t threeBytePrefix         = 0xE0;
    static constexpr std::uint8_t fourBytePrefix          = 0xF0;
    static constexpr std::uint8_t fourBytePrefixLimit     = 0xF5;
    static constexpr std::uint8_t twoBytePayloadMask      = 0x1F;
    static constexpr std::uint8_t threeBytePayloadMask    = 0x0F;
    static constexpr std::uint8_t fourBytePayloadMask     = 0x07;

    static constexpr std::string_view bracketedPastePrefix = "\x1b[200~";
    static constexpr std::string_view bracketedPasteSuffix = "\x1b[201~";

    static constexpr std::uint32_t utf8MaxCodePoints[utf8SequenceCount] = {
        maxAsciiCodePoint, maxTwoByteCodePoint, maxThreeByteCodePoint, maxUnicodeCodePoint
    };

    static constexpr std::uint32_t utf8LeadPrefixes[utf8SequenceCount] = {
        0, twoBytePrefix, threeBytePrefix, fourBytePrefix
    };

    static constexpr std::uint8_t utf8LeadLimits[utf8MultibyteCount] = {
        threeBytePrefix, fourBytePrefix, fourBytePrefixLimit
    };

    static constexpr std::uint8_t utf8LeadMasks[utf8MultibyteCount] = {
        twoBytePayloadMask, threeBytePayloadMask, fourBytePayloadMask
    };

    static constexpr std::uint32_t utf8MinCodePoints[utf8MultibyteCount] = {
        minTwoByteCodePoint, minThreeByteCodePoint, minFourByteCodePoint
    };

    VTerm*       terminal = nullptr;
    VTermScreen* screen   = nullptr;

    VTermScreenCallbacks callbacks {};

    std::string output;
};

}
