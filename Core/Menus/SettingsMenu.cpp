module JuceKit.Core;

namespace KitUI
{

SettingsMenu::SettingsMenu(CustomLookAndFeel& lookAndFeel, ScaledView& scaledView, juce::ValueTree colourPresets, juce::UndoManager& undoManager)
    : lookAndFeel        (lookAndFeel),
      scaledView         (scaledView),
      undoManager        (undoManager),
      themeColourSelector(colourPresets, undoManager)
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(panel);

    panel.rowGap = 0;

    PropertyPanel::Row& themeColourRow = panel.addRow("Theme colour", themeColourSelector);

    themeColourRow.placement           = PropertyPanel::Placement::RightEdge;
    themeColourRow.controlWidth        = juce::roundToInt(PropertyPanel::rowHeight * selectorWidthRatio);
    themeColourRow.controlInset        = juce::roundToInt(PropertyPanel::rowHeight * controlInsetRatio);
    themeColourSelector.colour         = lookAndFeel.accentColour;
    themeColourSelector.onColourPicked = [this](juce::Colour pickedColour) { applyColour(pickedColour); };

    ValueEditor& zoomEditor = addNumberRow("Interface zoom", { .minimum = ScaledView::minimumZoom, .maximum = ScaledView::maximumZoom,
                                                               .decimalPlaces = ValueFormat::editableDecimalPlaces, .suffix = "x" });

    zoomEditor.boundValue     = static_cast<double>(scaledView.zoom);
    zoomEditor.onValueChange  = [this, &zoomEditor]() { applyZoom(zoomEditor); };
    zoomEditor.onEditFinished = [this, &zoomEditor]() { applyZoom(zoomEditor); };
}

void SettingsMenu::paint(juce::Graphics& graphics)
{
    graphics.fillAll(lookAndFeel.surfaceColour);
}

void SettingsMenu::resized()
{
    panel.setBounds(getLocalBounds().reduced(PropertyPanel::rowInset));
}

ValueEditor& SettingsMenu::addNumberRow(const juce::String& caption, const NumberRange& range)
{
    ValueEditor& editor = *numberEditors.emplace_back(std::make_unique<ValueEditor>(undoManager));

    PropertyPanel::Row& row = panel.addNumberRow(caption, editor, range);

    row.placement    = PropertyPanel::Placement::RightEdge;
    row.controlWidth = juce::roundToInt(PropertyPanel::rowHeight * editorWidthRatio);
    row.controlInset = juce::roundToInt(PropertyPanel::rowHeight * controlInsetRatio);

    return editor;
}

juce::Point<int> SettingsMenu::narrowestSize() const
{
    const int contentWidth  = PropertyPanel::rowInset * horizontalPaddingCount + panel.narrowestWidth();
    const int contentHeight = PropertyPanel::rowInset * 2 + panel.fullHeight();

    return { contentWidth, contentHeight };
}

void SettingsMenu::applyColour(juce::Colour pickedColour)
{
    juce::Desktop& desktop = juce::Desktop::getInstance();

    lookAndFeel.applyThemeColour(pickedColour);

    scaledView.interfaceSettings.setValue(JuceKit::InterfaceIdentifiers::ThemeColour.toString(), pickedColour.toString());

    for (int index = 0; index < desktop.getNumComponents(); ++index) {
        desktop.getComponent(index)->sendLookAndFeelChange();
    }
}

void SettingsMenu::applyZoom(ValueEditor& zoomEditor)
{
    const double enteredZoom = zoomEditor.boundValue.getValue();

    if (! scaledView.zoomFits(static_cast<float>(enteredZoom))) {
        zoomEditor.boundValue = static_cast<double>(scaledView.zoom);

        return;
    }

    scaledView.interfaceSettings.setValue(JuceKit::InterfaceIdentifiers::InterfaceZoom.toString(), enteredZoom);
}

}
