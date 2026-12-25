module JuceKit.Core;

namespace KitUI
{

PropertyPanel::PropertyPanel()
{
    setInterceptsMouseClicks(false, true);
}

void PropertyPanel::paint(juce::Graphics& graphics)
{
    const float dividerWidth = static_cast<float>(getWidth());

    bool isFirst = true;

    graphics.setColour(CustomLookAndFeel::get(*this).borderColour);

    for (const std::unique_ptr<Row>& row : rows) {
        const float dividerY = row->caption.getY() - rowGap * 0.5f;

        if (! row->control.isVisible()) {
            continue;
        }

        if (! isFirst) {
            graphics.fillRect(0.0f, dividerY, dividerWidth, Theme::borderThickness);
        }

        isFirst = false;
    }
}

void PropertyPanel::resized()
{
    int captionColumn = captionWidth;

    juce::Rectangle<int> area = getLocalBounds();

    if (captionColumn == 0) {
        captionColumn = juce::jmax(widestCaption(), getWidth() / captionDivisor);
    }

    for (const std::unique_ptr<Row>& row : rows) {
        if (! row->control.isVisible()) {
            continue;
        }

        placeRow(*row, area.removeFromTop(rowHeight), captionColumn);

        area.removeFromTop(rowGap);
    }
}

void PropertyPanel::showRow(const juce::Component& control, bool shown)
{
    const auto shownRow = std::ranges::find_if(rows, [&control](const std::unique_ptr<Row>& row) { return &row->control == &control; });

    if (shownRow == rows.end()) {
        return;
    }

    (*shownRow)->caption.setVisible(shown);
    (*shownRow)->control.setVisible(shown);

    resized();

    repaint();
}

PropertyPanel::Row& PropertyPanel::addRow(const juce::String& caption, juce::Component& control)
{
    Row& row = *rows.emplace_back(std::make_unique<Row>(control));

    row.caption.setText(caption, juce::dontSendNotification);

    control.setTitle(caption);

    addAndMakeVisible(row.caption);
    addAndMakeVisible(control);

    return row;
}

PropertyPanel::Row& PropertyPanel::addNumberRow(const juce::String& caption, ValueEditor& editor, const NumberRange& range)
{
    editor.backdrop = ValueEditor::Backdrop::None;
    editor.setFormat(std::make_unique<NumberFormat>(range));
    editor.setFontHeight(Theme::textHeight);

    return addRow(caption, editor);
}

int PropertyPanel::contentWidthFor(int availableWidth) const
{
    return juce::jlimit(narrowestWidth(), Theme::menuContentWidth, availableWidth);
}

int PropertyPanel::narrowestWidth() const
{
    const juce::Font font = CustomLookAndFeel::get(*this).font(Theme::FontStyle::Regular, Theme::textHeight);

    const int valueWidth = juce::GlyphArrangement::getStringWidthInt(font, widestValue) + juce::roundToInt(Theme::fieldTextInset) * 2;

    int width = 0;

    for (const std::unique_ptr<Row>& row : rows) {
        int rowWidth = widestCaption() + valueWidth;

        if (row->placement == Placement::RightEdge) {
            rowWidth = juce::GlyphArrangement::getStringWidthInt(font, row->caption.getText()) + row->controlWidth;
        }

        width = juce::jmax(width, rowWidth);
    }

    return width;
}

int PropertyPanel::fullHeight() const
{
    const int rowCount = static_cast<int>(rows.size());

    return rowCount * (rowHeight + rowGap) - rowGap;
}

void PropertyPanel::placeRow(Row& row, juce::Rectangle<int> area, int captionColumn)
{
    juce::Rectangle<int> controlArea = area.withTrimmedLeft(captionColumn + row.controlIndent);

    if (row.placement == Placement::BesideCaption) {
        controlArea = controlArea.withWidth(row.controlWidth);
    }

    if (row.placement == Placement::RightEdge) {
        controlArea   = area.withLeft(area.getRight() - row.controlWidth);
        captionColumn = area.getWidth() - row.controlWidth;
    }

    row.caption.setBounds(area.withWidth(captionColumn));
    row.control.setBounds(controlArea.reduced(0, row.controlInset));
}

int PropertyPanel::widestCaption() const
{
    const juce::Font font = CustomLookAndFeel::get(*this).font(Theme::FontStyle::Regular, Theme::textHeight);

    int width = 0;

    for (const std::unique_ptr<Row>& row : rows) {
        const int textWidth = juce::GlyphArrangement::getStringWidthInt(font, row->caption.getText());

        width = juce::jmax(width, textWidth);
    }

    return width;
}

}
