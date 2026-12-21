#include "MenuFieldRow.h"

namespace JuceKitUI
{

MenuFieldRow::MenuFieldRow(juce::UndoManager& undoManager)
    : JuceKitUI::LabeledEditor(undoManager)
{
    label.fontHeight     = JuceKitUI::Theme::labelFontHeight;
    editor.wheelResponse = JuceKitUI::ValueEditor::WheelResponse::StepValue;
    editor.backdrop      = JuceKitUI::ValueEditor::Backdrop::None;

    editor.setFontHeight(JuceKitUI::Theme::labelFontHeight);
}

void MenuFieldRow::resized()
{
    juce::Rectangle<int> labelArea = getLocalBounds().withTrimmedLeft(labelInset).withTrimmedRight(edgeInset);

    const juce::Rectangle<int> controlArea = labelArea.removeFromRight(controlWidth);
    const juce::Rectangle<int> editorArea  = controlArea.withSizeKeepingCentre(controlWidth, controlHeight);

    label.setBounds(labelArea);
    editor.setBounds(editorArea);
}

}
