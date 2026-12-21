#include "TerminalEmulator.h"

#include <algorithm>
#include <utility>

namespace JuceKitUI
{

TerminalEmulator::TerminalEmulator(int rowCount, int columnCount)
{
    terminal = vterm_new(rowCount, columnCount);

    vterm_set_utf8(terminal, 1);
    vterm_output_set_callback(terminal, &writeOutput, this);

    screen = vterm_obtain_screen(terminal);

    callbacks.damage      = &damageArea;
    callbacks.movecursor  = &moveCursor;
    callbacks.settermprop = &setProperty;
    callbacks.sb_pushline = &pushLine;
    callbacks.sb_popline  = &popLine;
    callbacks.sb_clear    = &clearScrollback;

    vterm_screen_set_callbacks(screen, &callbacks, this);
    vterm_screen_enable_altscreen(screen, 1);
    vterm_screen_reset(screen, 1);

    rows    = rowCount;
    columns = columnCount;
}

TerminalEmulator::~TerminalEmulator()
{
    if (terminal != nullptr) {
        vterm_free(terminal);
    }
}

void TerminalEmulator::write(std::string_view bytes)
{
    const char* const bytesData = bytes.data();

    const std::size_t bytesLength = bytes.size();

    std::size_t outputSizeBeforeProbe = 0;

    if (! bytes.empty()) {
        vterm_input_write(terminal, bytesData, bytesLength);
    }

    vterm_screen_flush_damage(screen);

    outputSizeBeforeProbe = output.size();

    vterm_keyboard_start_paste(terminal);

    bracketedPaste = output.size() > outputSizeBeforeProbe;

    output.resize(outputSizeBeforeProbe);
}

void TerminalEmulator::resize(int rowCount, int columnCount)
{
    if (rowCount < 1 || columnCount < 1) {
        return;
    }

    vterm_set_size(terminal, rowCount, columnCount);

    rows    = rowCount;
    columns = columnCount;
    damaged = true;
}

void TerminalEmulator::reset()
{
    VTermValue primaryScreen {};

    primaryScreen.boolean = 0;

    vterm_state_set_termprop(vterm_obtain_state(terminal), VTERM_PROP_ALTSCREEN, &primaryScreen);
    vterm_screen_reset(screen, 1);

    scrollback.clear();
    title.clear();
    output.clear();

    cursor          = Cursor {};
    alternateScreen = false;
    bracketedPaste  = false;
    damaged         = true;
}

void TerminalEmulator::typeText(std::string_view text)
{
    const std::size_t length = text.size();

    std::size_t index = 0;

    std::uint32_t codePoint = 0;

    char controlByte = 0;

    while (index < length) {
        codePoint = decodeUtf8(text, index);

        if (codePoint < controlCodeLimit) {
            controlByte = static_cast<char>(codePoint);

            output.push_back(controlByte);
        }
        else {
            vterm_keyboard_unichar(terminal, codePoint, VTERM_MOD_NONE);
        }
    }
}

void TerminalEmulator::paste(std::string_view text)
{
    std::string pasted;

    pasted.reserve(text.size());

    for (const char character : text) {
        const std::uint32_t code = static_cast<unsigned char>(character);

        const bool kept = code >= controlCodeLimit || character == '\t' || character == '\n' || character == '\r';

        if (kept) {
            pasted.push_back(character);
        }
    }

    if (bracketedPaste) {
        output.append(bracketedPastePrefix);
        output.append(pasted);
        output.append(bracketedPasteSuffix);
    }
    else {
        output.append(pasted);
    }
}

void TerminalEmulator::pressKey(Key key, Modifiers modifiers)
{
    const VTermModifier modifier = modifierFrom(modifiers);

    VTermKey vtermKey = VTERM_KEY_NONE;

    switch (key) {
        case Key::Enter:     vtermKey = VTERM_KEY_ENTER;     break;
        case Key::Tab:       vtermKey = VTERM_KEY_TAB;       break;
        case Key::Backspace: vtermKey = VTERM_KEY_BACKSPACE; break;
        case Key::Escape:    vtermKey = VTERM_KEY_ESCAPE;    break;
        case Key::Up:        vtermKey = VTERM_KEY_UP;        break;
        case Key::Down:      vtermKey = VTERM_KEY_DOWN;      break;
        case Key::Left:      vtermKey = VTERM_KEY_LEFT;      break;
        case Key::Right:     vtermKey = VTERM_KEY_RIGHT;     break;
        case Key::Home:      vtermKey = VTERM_KEY_HOME;      break;
        case Key::End:       vtermKey = VTERM_KEY_END;       break;
        case Key::PageUp:    vtermKey = VTERM_KEY_PAGEUP;    break;
        case Key::PageDown:  vtermKey = VTERM_KEY_PAGEDOWN;  break;
        case Key::Insert:    vtermKey = VTERM_KEY_INS;       break;
        case Key::Delete:    vtermKey = VTERM_KEY_DEL;       break;
    }

    vterm_keyboard_key(terminal, vtermKey, modifier);
}

std::string TerminalEmulator::takeOutput()
{
    std::string pendingOutput = std::move(output);

    output.clear();

    return pendingOutput;
}

TerminalEmulator::Cell TerminalEmulator::cellAt(int row, int column) const
{
    const VTermPos position { row, column };

    VTermScreenCell screenCell {};

    int hasCell = 0;

    if (row < 0 || row >= rows || column < 0 || column >= columns) {
        return Cell {};
    }

    hasCell = vterm_screen_get_cell(screen, position, &screenCell);

    if (hasCell == 0) {
        return Cell {};
    }

    return makeCell(screenCell, screen);
}

std::string TerminalEmulator::rowText(int row) const
{
    std::string text;

    VTermPos position {};

    if (row < 0 || row >= rows) {
        return text;
    }

    position.row = row;

    for (int column = 0; column < columns; ++column) {
        position.col = column;

        appendRowCell(screen, position, text);
    }

    while (! text.empty() && text.back() == ' ') {
        text.pop_back();
    }

    return text;
}

int TerminalEmulator::damageArea(VTermRect, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    if (emulator != nullptr) {
        emulator->damaged = true;
    }

    return 1;
}

int TerminalEmulator::moveCursor(VTermPos position, VTermPos, int visible, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    if (emulator != nullptr) {
        emulator->cursor.row     = position.row;
        emulator->cursor.column  = position.col;
        emulator->cursor.visible = visible != 0;
        emulator->damaged        = true;
    }

    return 1;
}

int TerminalEmulator::setProperty(VTermProp property, VTermValue* value, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    if (emulator == nullptr || value == nullptr) {
        return 1;
    }

    switch (property) {
        case VTERM_PROP_ALTSCREEN:
            emulator->alternateScreen = value->boolean != 0;
            break;

        case VTERM_PROP_CURSORVISIBLE:
            emulator->cursor.visible = value->boolean != 0;
            break;

        case VTERM_PROP_TITLE:
            appendTitle(emulator->title, value->string);
            break;

        default:
            break;
    }

    emulator->damaged = true;

    return 1;
}

int TerminalEmulator::pushLine(int columnCount, const VTermScreenCell* cells, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    const std::size_t maxScrollback = static_cast<std::size_t>(scrollbackCapacity);

    std::size_t lineCapacity = 0;

    std::vector<Cell> line;

    VTermScreenCell sourceCell {};

    Cell cell;

    if (emulator == nullptr || cells == nullptr || columnCount < 0) {
        return 1;
    }

    lineCapacity = static_cast<std::size_t>(columnCount);

    line.reserve(lineCapacity);

    for (int column = 0; column < columnCount; ++column) {
        sourceCell = cells[column];
        cell       = makeCell(sourceCell, emulator->screen);

        line.push_back(cell);
    }

    emulator->scrollback.push_back(std::move(line));

    while (emulator->scrollback.size() > maxScrollback) {
        emulator->scrollback.pop_front();
    }

    return 1;
}

int TerminalEmulator::popLine(int columnCount, VTermScreenCell* cells, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    VTermState* state = nullptr;

    std::vector<Cell> line;

    if (emulator == nullptr || cells == nullptr || emulator->scrollback.empty()) {
        return 0;
    }

    state = vterm_obtain_state(emulator->terminal);
    line  = std::move(emulator->scrollback.back());

    emulator->scrollback.pop_back();

    restoreScrollbackLine(state, columnCount, line, cells);

    return 1;
}

int TerminalEmulator::clearScrollback(void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    if (emulator == nullptr) {
        return 0;
    }

    emulator->scrollback.clear();

    emulator->damaged = true;

    return 1;
}

void TerminalEmulator::writeOutput(const char* bytes, std::size_t length, void* user)
{
    TerminalEmulator* const emulator = static_cast<TerminalEmulator*>(user);

    if (emulator == nullptr || bytes == nullptr || length == 0) {
        return;
    }

    emulator->output.append(bytes, length);
}

TerminalEmulator::Cell TerminalEmulator::makeCell(const VTermScreenCell& screenCell, const VTermScreen* cellScreen)
{
    Cell cell;

    if (screenCell.chars[0] != 0) {
        cell.character = static_cast<char32_t>(screenCell.chars[0]);
    }
    else {
        cell.character = U' ';
    }

    cell.foreground = makeColour(screenCell.fg, cellScreen);
    cell.background = makeColour(screenCell.bg, cellScreen);
    cell.bold       = screenCell.attrs.bold != 0;
    cell.italic     = screenCell.attrs.italic != 0;
    cell.underline  = screenCell.attrs.underline != 0;
    cell.reverse    = screenCell.attrs.reverse != 0;
    cell.width      = static_cast<int>(screenCell.width);

    return cell;
}

TerminalEmulator::Colour TerminalEmulator::makeColour(VTermColor colour, const VTermScreen* cellScreen)
{
    const bool isDefaultForeground = VTERM_COLOR_IS_DEFAULT_FG(&colour);
    const bool isDefaultBackground = VTERM_COLOR_IS_DEFAULT_BG(&colour);

    Colour result;

    if (isDefaultForeground || isDefaultBackground) {
        return result;
    }

    vterm_screen_convert_color_to_rgb(cellScreen, &colour);

    result.red       = colour.rgb.red;
    result.green     = colour.rgb.green;
    result.blue      = colour.rgb.blue;
    result.isDefault = false;

    return result;
}

void TerminalEmulator::appendRowCell(const VTermScreen* cellScreen, VTermPos position, std::string& destination)
{
    VTermScreenCell screenCell {};

    std::uint32_t codePoint = 0;

    int hasCell = 0;

    hasCell = vterm_screen_get_cell(cellScreen, position, &screenCell);

    if (hasCell == 0) {
        return;
    }

    codePoint = screenCell.chars[0];

    if (codePoint == wideCharTrailMarker) {
        return;
    }

    if (codePoint == 0) {
        destination.push_back(' ');
    }
    else {
        appendUtf8(destination, codePoint);
    }
}

void TerminalEmulator::appendTitle(std::string& titleText, const VTermStringFragment& fragment)
{
    const char* const titleBytes = fragment.str;

    const std::size_t titleLength = fragment.len;

    if (fragment.initial) {
        titleText.clear();
    }

    if (titleBytes != nullptr && titleLength > 0) {
        titleText.append(titleBytes, titleLength);
    }
}

void TerminalEmulator::restoreScrollbackLine(VTermState* state, int columnCount, const std::vector<Cell>& line, VTermScreenCell* cells)
{
    VTermScreenCell blankCell {};

    Cell storedCell;

    std::size_t cellIndex = 0;

    int lineColumns = 0;
    int copyCount   = 0;

    blankCell.width = 1;
    vterm_state_get_default_colors(state, &blankCell.fg, &blankCell.bg);

    lineColumns = static_cast<int>(line.size());
    copyCount   = std::min(columnCount, lineColumns);

    for (int column = 0; column < copyCount; ++column) {
        cellIndex  = static_cast<std::size_t>(column);
        storedCell = line[cellIndex];

        fillScreenCell(storedCell, blankCell, cells[column]);
    }

    for (int column = copyCount; column < columnCount; ++column) {
        cells[column] = blankCell;
    }
}

void TerminalEmulator::fillScreenCell(const Cell& sourceCell, const VTermScreenCell& defaultCell, VTermScreenCell& targetCell)
{
    targetCell = defaultCell;

    targetCell.chars[0]      = static_cast<std::uint32_t>(sourceCell.character);
    targetCell.chars[1]      = 0;
    targetCell.attrs.bold    = sourceCell.bold;
    targetCell.attrs.italic  = sourceCell.italic;
    targetCell.attrs.reverse = sourceCell.reverse;

    if (sourceCell.width >= 1) {
        targetCell.width = static_cast<char>(sourceCell.width);
    }

    if (sourceCell.underline) {
        targetCell.attrs.underline = VTERM_UNDERLINE_SINGLE;
    }

    if (! sourceCell.foreground.isDefault) {
        vterm_color_rgb(&targetCell.fg, sourceCell.foreground.red, sourceCell.foreground.green, sourceCell.foreground.blue);
    }

    if (! sourceCell.background.isDefault) {
        vterm_color_rgb(&targetCell.bg, sourceCell.background.red, sourceCell.background.green, sourceCell.background.blue);
    }
}

void TerminalEmulator::appendUtf8(std::string& destination, std::uint32_t codePoint)
{
    std::size_t continuationCount = 0;
    std::size_t shift             = 0;

    std::uint32_t leadPrefix = 0;
    std::uint32_t payload    = 0;
    std::uint32_t leadByte   = 0;
    std::uint32_t taggedByte = 0;

    char outputByte = 0;

    if (codePoint > maxUnicodeCodePoint || (codePoint >= surrogateStart && codePoint <= surrogateEnd)) {
        codePoint = replacementCodePoint;
    }

    while (continuationCount < maxUtf8Continuations && codePoint > utf8MaxCodePoints[continuationCount]) {
        ++continuationCount;
    }

    shift      = continuationCount * utf8PayloadShift;
    leadPrefix = utf8LeadPrefixes[continuationCount];
    payload    = codePoint >> shift;
    leadByte   = leadPrefix | payload;
    outputByte = static_cast<char>(leadByte);

    destination.push_back(outputByte);

    while (continuationCount > 0) {
        --continuationCount;

        shift      = continuationCount * utf8PayloadShift;
        payload    = (codePoint >> shift) & continuationPayloadMask;
        taggedByte = continuationTag | payload;
        outputByte = static_cast<char>(taggedByte);

        destination.push_back(outputByte);
    }
}

bool TerminalEmulator::readUtf8Continuations(std::string_view text, std::size_t startIndex, std::size_t sequenceLength, std::uint32_t& codePoint)
{
    std::size_t nextIndex = 0;

    std::uint32_t maskedBits = 0;

    std::uint8_t continuation = 0;

    for (std::size_t offset = 1; offset < sequenceLength; ++offset) {
        nextIndex    = startIndex + offset;
        continuation = static_cast<std::uint8_t>(text[nextIndex]);

        if ((continuation & continuationMask) != continuationTag) {
            return false;
        }

        maskedBits = static_cast<std::uint32_t>(continuation & continuationPayloadMask);
        codePoint  = (codePoint << utf8PayloadShift) | maskedBits;
    }

    return true;
}

std::uint32_t TerminalEmulator::decodeUtf8(std::string_view text, std::size_t& index)
{
    const std::uint8_t leadByte = static_cast<std::uint8_t>(text[index]);

    if (leadByte <= maxAsciiCodePoint) {
        ++index;

        return static_cast<std::uint32_t>(leadByte);
    }

    return decodeMultibyteUtf8(text, index);
}

std::uint32_t TerminalEmulator::decodeMultibyteUtf8(std::string_view text, std::size_t& index)
{
    const std::size_t remaining = text.size() - index;

    const std::uint8_t leadByte = static_cast<std::uint8_t>(text[index]);

    std::size_t tableIndex     = 0;
    std::size_t sequenceLength = 0;

    std::uint32_t codePoint = 0;

    bool hasContinuations = false;

    if (leadByte < minTwoByteLead || leadByte >= fourBytePrefixLimit) {
        ++index;

        return replacementCodePoint;
    }

    while (tableIndex < maxMultibyteTableIndex && leadByte >= utf8LeadLimits[tableIndex]) {
        ++tableIndex;
    }

    sequenceLength = tableIndex + twoByteLength;

    if (remaining < sequenceLength) {
        ++index;

        return replacementCodePoint;
    }

    codePoint        = static_cast<std::uint32_t>(leadByte & utf8LeadMasks[tableIndex]);
    hasContinuations = readUtf8Continuations(text, index, sequenceLength, codePoint);

    if (! hasContinuations || codePoint < utf8MinCodePoints[tableIndex] || codePoint > maxUnicodeCodePoint
        || (codePoint >= surrogateStart && codePoint <= surrogateEnd)) {
        ++index;

        return replacementCodePoint;
    }

    index += sequenceLength;

    return codePoint;
}

VTermModifier TerminalEmulator::modifierFrom(Modifiers modifiers)
{
    int modifierBits = VTERM_MOD_NONE;

    if (modifiers.shift) {
        modifierBits |= VTERM_MOD_SHIFT;
    }

    if (modifiers.alt) {
        modifierBits |= VTERM_MOD_ALT;
    }

    if (modifiers.control) {
        modifierBits |= VTERM_MOD_CTRL;
    }

    return static_cast<VTermModifier>(modifierBits);
}

}
