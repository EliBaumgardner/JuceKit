module JuceKit.Core;

namespace KitUI
{

TerminalView::TerminalView(TerminalSession& terminalSession)
    : session(terminalSession)
{
    setWantsKeyboardFocus(true);

    setMouseCursor(juce::MouseCursor::IBeamCursor);

    session.onScreenChanged = [this] { repaint(); };
}

TerminalView::~TerminalView()
{
    session.onScreenChanged = nullptr;
}

void TerminalView::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    graphics.fillAll(lookAndFeel.windowColour);
    graphics.setFont(font);

    for (int row = 0; row < session.emulator.rows; ++row) {
        paintRow(graphics, row);
    }

    if (scrollOffset == 0 && session.emulator.cursor.visible) {
        paintCursor(graphics);
    }
}

void TerminalView::resized()
{
    fitGrid();
}

void TerminalView::parentHierarchyChanged()
{
    measureCells();
}

void TerminalView::lookAndFeelChanged()
{
    measureCells();
}

bool TerminalView::keyPressed(const juce::KeyPress& key)
{
    const juce::ModifierKeys modifiers = key.getModifiers();

    const juce::juce_wchar character = key.getTextCharacter();

    const juce::juce_wchar keyCharacter = static_cast<juce::juce_wchar>(key.getKeyCode());
    const juce::juce_wchar keyLetter    = juce::CharacterFunctions::toUpperCase(keyCharacter);

    const int clipboardKeysHeld = modifiers.getRawFlags() & clipboardModifiers;

    const bool isLetter = keyLetter >= 'A' && keyLetter <= 'Z';

    if (clipboardKeysHeld == clipboardModifiers) {
        if (keyLetter == 'C' && hasSelection) {
            juce::SystemClipboard::copyTextToClipboard(selectedText());

            return true;
        }

        if (keyLetter == 'V') {
            sendText(juce::SystemClipboard::getTextFromClipboard());

            return true;
        }

        return false;
    }

    if (! pressTerminalKey(key)) {
        if (modifiers.isCtrlDown() && isLetter) {
            const char controlByte = static_cast<char>(keyLetter - 'A' + 1);

            session.emulator.typeText(std::string(1, controlByte));
        }
        else if (character >= ' ') {
            session.emulator.typeText(juce::String::charToString(character).toStdString());
        }
    }

    scrollOffset = 0;
    hasSelection = false;

    session.sendInput();

    repaint();

    return true;
}

void TerminalView::mouseDown(const juce::MouseEvent& event)
{
    selectionStart = cellAt(event.getPosition());
    selectionEnd   = selectionStart;
    hasSelection   = false;

    grabKeyboardFocus();

    repaint();
}

void TerminalView::mouseDrag(const juce::MouseEvent& event)
{
    selectionEnd = cellAt(event.getPosition());
    hasSelection = true;

    repaint();
}

void TerminalView::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const int scrollbackLines = static_cast<int>(session.emulator.scrollback.size());
    const int linesUp         = scrollOffset + wheelLines;
    const int linesDown       = scrollOffset - wheelLines;

    if (wheel.deltaY > 0.0f) {
        scrollOffset = juce::jmin(scrollbackLines, linesUp);
    }
    else if (wheel.deltaY < 0.0f) {
        scrollOffset = juce::jmax(0, linesDown);
    }

    hasSelection = false;

    repaint();
}

void TerminalView::sendText(const juce::String& text)
{
    session.emulator.paste(text.toStdString());

    scrollOffset = 0;

    session.sendInput();

    repaint();
}

juce::String TerminalView::selectedText() const
{
    juce::String text;
    juce::String rowText;

    for (int row = 0; row < session.emulator.rows; ++row) {
        rowText.clear();

        for (int column = 0; column < session.emulator.columns; ++column) {
            const TerminalEmulator::Cell cell = shownCell(row, column);

            if (isSelected(row, column) && cell.character <= lastCodePoint) {
                rowText << juce::String::charToString(static_cast<juce::juce_wchar>(cell.character));
            }
        }

        if (rowText.isNotEmpty()) {
            if (text.isNotEmpty()) {
                text << "\n";
            }

            text << rowText.trimEnd();
        }
    }

    return text;
}

void TerminalView::measureCells()
{
    const CustomLookAndFeel* const lookAndFeel = dynamic_cast<CustomLookAndFeel*>(&getLookAndFeel());

    const juce::String widestGlyph = "M";

    if (lookAndFeel == nullptr) {
        return;
    }

    font       = lookAndFeel->font(Theme::FontStyle::Mono, fontHeight);
    cellWidth  = juce::GlyphArrangement::getStringWidth(font, widestGlyph);
    cellHeight = juce::roundToInt(font.getHeight());

    fitGrid();
}

void TerminalView::fitGrid()
{
    const int insetTotal  = textInset * 2;
    const int textWidth   = getWidth() - insetTotal;
    const int textHeight  = getHeight() - insetTotal;
    const int columnCount = static_cast<int>(static_cast<float>(textWidth) / cellWidth);
    const int rowCount    = textHeight / cellHeight;

    TerminalEmulator& emulator = session.emulator;

    if (columnCount < 1 || rowCount < 1) {
        return;
    }

    if (rowCount == emulator.rows && columnCount == emulator.columns) {
        return;
    }

    emulator.resize(rowCount, columnCount);
    session.pty.resize(rowCount, columnCount);

    const int scrollbackLines = static_cast<int>(emulator.scrollback.size());

    scrollOffset = juce::jmin(scrollOffset, scrollbackLines);
    hasSelection = false;

    repaint();
}

void TerminalView::paintRow(juce::Graphics& graphics, int row) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const juce::Colour selectionColour = lookAndFeel.accentColour.withAlpha(selectionAlpha);

    const float top      = static_cast<float>(textInset + row * cellHeight);
    const float height   = static_cast<float>(cellHeight);
    const float baseline = top + font.getAscent();

    for (int column = 0; column < session.emulator.columns; ++column) {
        const TerminalEmulator::Cell cell = shownCell(row, column);

        const float left  = static_cast<float>(textInset) + static_cast<float>(column) * cellWidth;
        const float width = cellWidth * static_cast<float>(juce::jmax(1, cell.width));

        juce::Colour foreground = lookAndFeel.textColour;
        juce::Colour background = lookAndFeel.windowColour;

        if (! cell.foreground.isDefault) {
            foreground = juce::Colour::fromRGB(cell.foreground.red, cell.foreground.green, cell.foreground.blue);
        }

        if (! cell.background.isDefault) {
            background = juce::Colour::fromRGB(cell.background.red, cell.background.green, cell.background.blue);
        }

        if (cell.reverse) {
            std::swap(foreground, background);
        }

        if (isSelected(row, column)) {
            background = selectionColour;
        }

        graphics.setColour(background);
        graphics.fillRect(left, top, width, height);

        if (cell.character != U' ' && cell.character <= lastCodePoint) {
            const juce::String glyph = juce::String::charToString(static_cast<juce::juce_wchar>(cell.character));

            const int glyphX = juce::roundToInt(left);
            const int glyphY = juce::roundToInt(baseline);

            graphics.setColour(foreground);
            graphics.drawSingleLineText(glyph, glyphX, glyphY);
        }
    }
}

void TerminalView::paintCursor(juce::Graphics& graphics) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const TerminalEmulator::Cursor& cursor = session.emulator.cursor;

    const float left   = static_cast<float>(textInset) + static_cast<float>(cursor.column) * cellWidth;
    const float top    = static_cast<float>(textInset + cursor.row * cellHeight);
    const float height = static_cast<float>(cellHeight);

    const juce::Rectangle<float> cursorBounds { left, top, cellWidth, height };

    graphics.setColour(lookAndFeel.textColour.withAlpha(cursorAlpha));

    if (hasKeyboardFocus(false)) {
        graphics.fillRect(cursorBounds);
    }
    else {
        graphics.drawRect(cursorBounds);
    }
}

bool TerminalView::pressTerminalKey(const juce::KeyPress& key)
{
    const juce::ModifierKeys keyModifiers = key.getModifiers();

    const std::array<KeyMapping, keyCount> mappings { {
        { juce::KeyPress::returnKey,    TerminalEmulator::Key::Enter },
        { juce::KeyPress::tabKey,       TerminalEmulator::Key::Tab },
        { juce::KeyPress::backspaceKey, TerminalEmulator::Key::Backspace },
        { juce::KeyPress::escapeKey,    TerminalEmulator::Key::Escape },
        { juce::KeyPress::upKey,        TerminalEmulator::Key::Up },
        { juce::KeyPress::downKey,      TerminalEmulator::Key::Down },
        { juce::KeyPress::leftKey,      TerminalEmulator::Key::Left },
        { juce::KeyPress::rightKey,     TerminalEmulator::Key::Right },
        { juce::KeyPress::homeKey,      TerminalEmulator::Key::Home },
        { juce::KeyPress::endKey,       TerminalEmulator::Key::End },
        { juce::KeyPress::pageUpKey,    TerminalEmulator::Key::PageUp },
        { juce::KeyPress::pageDownKey,  TerminalEmulator::Key::PageDown },
        { juce::KeyPress::insertKey,    TerminalEmulator::Key::Insert },
        { juce::KeyPress::deleteKey,    TerminalEmulator::Key::Delete }
    } };

    const TerminalEmulator::Modifiers modifiers { keyModifiers.isShiftDown(), keyModifiers.isAltDown(), keyModifiers.isCtrlDown() };

    const int keyCode = key.getKeyCode();

    for (const KeyMapping& mapping : mappings) {
        if (mapping.keyCode == keyCode) {
            session.emulator.pressKey(mapping.key, modifiers);

            return true;
        }
    }

    return false;
}

TerminalEmulator::Cell TerminalView::shownCell(int row, int column) const
{
    const TerminalEmulator& emulator = session.emulator;

    const int scrollbackLines = static_cast<int>(emulator.scrollback.size());
    const int lineIndex       = scrollbackLines - scrollOffset + row;
    const int screenRow       = row - scrollOffset;

    const std::size_t linePosition   = static_cast<std::size_t>(lineIndex);
    const std::size_t columnPosition = static_cast<std::size_t>(column);

    if (lineIndex >= scrollbackLines) {
        return emulator.cellAt(screenRow, column);
    }

    if (lineIndex < 0) {
        return TerminalEmulator::Cell {};
    }

    const std::vector<TerminalEmulator::Cell>& line = emulator.scrollback[linePosition];

    const int lineColumns = static_cast<int>(line.size());

    if (column >= lineColumns) {
        return TerminalEmulator::Cell {};
    }

    return line[columnPosition];
}

TerminalView::CellPosition TerminalView::cellAt(juce::Point<int> position) const
{
    const int lastRow     = session.emulator.rows - 1;
    const int lastColumn  = session.emulator.columns - 1;
    const int textX       = position.x - textInset;
    const int textY       = position.y - textInset;
    const int pointColumn = static_cast<int>(static_cast<float>(textX) / cellWidth);
    const int pointRow    = textY / cellHeight;

    CellPosition cell;

    cell.row    = juce::jlimit(0, lastRow, pointRow);
    cell.column = juce::jlimit(0, lastColumn, pointColumn);

    return cell;
}

bool TerminalView::isSelected(int row, int column) const
{
    const int columnCount = session.emulator.columns;
    const int startIndex  = selectionStart.row * columnCount + selectionStart.column;
    const int endIndex    = selectionEnd.row * columnCount + selectionEnd.column;
    const int cellIndex   = row * columnCount + column;
    const int firstIndex  = juce::jmin(startIndex, endIndex);
    const int lastIndex   = juce::jmax(startIndex, endIndex);

    return hasSelection && cellIndex >= firstIndex && cellIndex <= lastIndex;
}

}
