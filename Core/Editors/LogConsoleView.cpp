module JuceKit.Core;

namespace KitUI
{

LogConsoleView::LogConsoleView()
{
    addAndMakeVisible(scrollBar);

    scrollBar.addListener(this);
    scrollBar.setAutoHide(true);

    updateScrollBar();
}

void LogConsoleView::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const int visibleLines = getHeight() / lineHeight;
    const int entryCount   = static_cast<int>(entries.size());
    const int startLine    = juce::jmax(0, firstVisibleLine);
    const int endLine      = startLine + visibleLines;
    const int lastLine     = juce::jmin(entryCount, endLine);

    const juce::Rectangle<int> bounds = getLocalBounds();

    int screenLine = 0;

    graphics.setColour(lookAndFeel.windowColour);
    graphics.fillRect(bounds);

    for (int entryIndex = startLine; entryIndex < lastLine; ++entryIndex) {
        screenLine = entryIndex - startLine;

        paintEntry(graphics, entryIndex, screenLine);
    }
}

void LogConsoleView::resized()
{
    const int visibleLines  = getHeight() / lineHeight;
    const int entryCount    = static_cast<int>(entries.size());
    const int overflowLines = entryCount - visibleLines;
    const int lastFirstLine = juce::jmax(0, overflowLines);

    juce::Rectangle<int> bounds = getLocalBounds();

    const juce::Rectangle<int> barBounds = bounds.removeFromRight(Theme::scrollBarThickness);

    scrollBar.setBounds(barBounds);

    if (scroll == Scroll::FollowsEnd) {
        firstVisibleLine = lastFirstLine;
    }
    else {
        firstVisibleLine = juce::jlimit(0, lastFirstLine, firstVisibleLine);
    }

    updateScrollBar();
}

void LogConsoleView::mouseMove(const juce::MouseEvent& event)
{
    const std::optional<int> index = entryIndexAt(event.y);

    if (index != hoveredEntry) {
        hoveredEntry = index;

        repaint();
    }
}

void LogConsoleView::mouseExit(const juce::MouseEvent&)
{
    hoveredEntry.reset();

    repaint();
}

void LogConsoleView::mouseDown(const juce::MouseEvent& event)
{
    const std::optional<int> index = entryIndexAt(event.y);

    size_t entryPosition = 0;

    std::optional<int> actionId;

    if (! index.has_value()) {
        return;
    }

    entryPosition = static_cast<size_t>(*index);
    actionId      = entries[entryPosition].actionId;

    if (actionId.has_value() && onActionClicked != nullptr) {
        onActionClicked(*actionId);
    }
}

void LogConsoleView::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    int targetLine = firstVisibleLine;

    if (wheel.deltaY > 0.0f) {
        targetLine = firstVisibleLine - wheelLines;

        scrollToLine(targetLine);
    }
    else if (wheel.deltaY < 0.0f) {
        targetLine = firstVisibleLine + wheelLines;

        scrollToLine(targetLine);
    }
}

void LogConsoleView::append(Entry entry)
{
    const int visibleLines = getHeight() / lineHeight;

    int entryCount    = static_cast<int>(entries.size());
    int overflowLines = 0;
    int lastFirstLine = 0;

    if (entryCount >= capacity) {
        entries.pop_front();

        if (scroll == Scroll::Held && firstVisibleLine > 0) {
            --firstVisibleLine;
        }
    }

    entries.push_back(std::move(entry));

    entryCount    = static_cast<int>(entries.size());
    overflowLines = entryCount - visibleLines;
    lastFirstLine = juce::jmax(0, overflowLines);

    if (scroll == Scroll::FollowsEnd) {
        firstVisibleLine = lastFirstLine;
    }

    updateScrollBar();

    repaint();
}

void LogConsoleView::clear()
{
    entries.clear();

    firstVisibleLine = 0;
    scroll           = Scroll::FollowsEnd;
    hoveredEntry     = std::nullopt;

    updateScrollBar();

    repaint();
}

void LogConsoleView::scrollToLine(int firstLine)
{
    const int visibleLines  = getHeight() / lineHeight;
    const int entryCount    = static_cast<int>(entries.size());
    const int overflowLines = entryCount - visibleLines;
    const int lastFirstLine = juce::jmax(0, overflowLines);

    firstVisibleLine = juce::jlimit(0, lastFirstLine, firstLine);

    if (firstVisibleLine == lastFirstLine) {
        scroll = Scroll::FollowsEnd;
    }
    else {
        scroll = Scroll::Held;
    }

    updateScrollBar();

    repaint();
}

std::optional<int> LogConsoleView::entryIndexAt(int positionY) const
{
    const int entryCount   = static_cast<int>(entries.size());
    const int visibleLines = getHeight() / lineHeight;
    const int lineOffset   = positionY / lineHeight;
    const int index        = firstVisibleLine + lineOffset;

    if (positionY < 0 || lineOffset >= visibleLines) {
        return std::nullopt;
    }

    if (index >= 0 && index < entryCount) {
        return index;
    }

    return std::nullopt;
}

juce::String LogConsoleView::joinedText() const
{
    juce::StringArray lines;

    juce::String formatted;

    for (const Entry& entry : entries) {
        if (entry.category.isNotEmpty()) {
            formatted = "[" + entry.category + "] " + entry.text;
        }
        else {
            formatted = entry.text;
        }

        lines.add(formatted);
    }

    return lines.joinIntoString("\n");
}

void LogConsoleView::scrollBarMoved(juce::ScrollBar*, double newRangeStart)
{
    const int targetLine = juce::roundToInt(newRangeStart);

    scrollToLine(targetLine);
}

void LogConsoleView::updateScrollBar()
{
    const int visibleLines = getHeight() / lineHeight;

    const double totalLines = static_cast<double>(entries.size());
    const double shownLines = static_cast<double>(visibleLines);
    const double firstLine  = static_cast<double>(firstVisibleLine);

    scrollBar.setRangeLimits(0.0, totalLines, juce::dontSendNotification);
    scrollBar.setCurrentRange(firstLine, shownLines, juce::dontSendNotification);
}

void LogConsoleView::paintEntry(juce::Graphics& graphics, int entryIndex, int screenLine) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const juce::Font monoFont = lookAndFeel.font(Theme::FontStyle::Mono, fontHeight);

    const size_t entryPosition = static_cast<size_t>(entryIndex);

    const Entry& entry = entries[entryPosition];

    const int lineY        = screenLine * lineHeight;
    const int rawWidth     = getWidth() - Theme::scrollBarThickness;
    const int contentWidth = juce::jmax(0, rawWidth);
    const int textLeft     = textInset + categoryWidth;

    const juce::Rectangle<int> lineBounds     { 0, lineY, contentWidth, lineHeight };
    const juce::Rectangle<int> categoryBounds { textInset, lineY, categoryWidth, lineHeight };
    const juce::Rectangle<int> textBounds     = lineBounds.withTrimmedLeft(textLeft).withTrimmedRight(textInset);

    const juce::Colour textColour = severityColour(entry.severity);

    if (entryIndex == hoveredEntry && entry.actionId.has_value()) {
        graphics.setColour(lookAndFeel.hoverColour);
        graphics.fillRect(lineBounds);
    }

    graphics.setFont(monoFont);

    if (entry.category.isNotEmpty()) {
        graphics.setColour(lookAndFeel.mutedTextColour);
        graphics.drawText(entry.category, categoryBounds, juce::Justification::centredLeft, false);
    }

    graphics.setColour(textColour);
    graphics.drawText(entry.text, textBounds, juce::Justification::centredLeft, true);

    if (entry.actionId.has_value()) {
        paintEntryUnderline(graphics, entry.text, textBounds, textColour);
    }
}

void LogConsoleView::paintEntryUnderline(juce::Graphics& graphics, const juce::String& text, juce::Rectangle<int> textBounds, juce::Colour colour) const
{
    const juce::Font monoFont = CustomLookAndFeel::get(*this).font(Theme::FontStyle::Mono, fontHeight);

    const int stringWidth    = juce::GlyphArrangement::getStringWidthInt(monoFont, text);
    const int underlineWidth = juce::jmin(stringWidth, textBounds.getWidth());
    const int underlineX     = textBounds.getX();
    const int underlineY     = textBounds.getBottom() - underlineBottomInset;

    const juce::Rectangle<int> underlineBounds { underlineX, underlineY, underlineWidth, 1 };

    if (underlineWidth <= 0) {
        return;
    }

    graphics.setColour(colour);
    graphics.fillRect(underlineBounds);
}

juce::Colour LogConsoleView::severityColour(Severity severity) const
{
    const Theme& theme = CustomLookAndFeel::get(*this);

    switch (severity) {
        case Severity::Info:    return theme.textColour;
        case Severity::Muted:   return theme.mutedTextColour;
        case Severity::Success: return theme.successColour;
        case Severity::Warning: return theme.warningColour;
        case Severity::Error:   return theme.errorColour;
    }

    return theme.textColour;
}

}