#include "MenuFieldRow.h"

namespace KitUI
{

MenuFieldRow::MenuFieldRow(juce::UndoManager& undoManager)
    : KitUI::LabeledEditor(undoManager)
{
    label.fontHeight     = KitUI::Theme::labelFontHeight;
    editor.wheelResponse = KitUI::ValueEditor::WheelResponse::StepValue;
    editor.backdrop      = KitUI::ValueEditor::Backdrop::None;

    editor.setFontHeight(KitUI::Theme::labelFontHeight);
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
