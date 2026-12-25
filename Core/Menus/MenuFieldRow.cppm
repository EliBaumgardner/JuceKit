export module JuceKit.Core:MenuFieldRow;

import std;

import :LabeledEditor;
import :Theme;

/*
    MenuFieldRow adds a labelled number field to a popup menu. The label leaves room on the left
    for the check marks used by other menu items so their text lines up. Turning the mouse wheel
    over the field changes the number one step at a time.
*/

export namespace KitUI
{

class MenuFieldRow : public KitUI::LabeledEditor
{
public:

    explicit MenuFieldRow(juce::UndoManager& undoManager);

    void resized() override;

    static constexpr int edgeInset     = static_cast<int>(KitUI::Theme::popupMenuItemInset + KitUI::Theme::popupMenuTextInset);
    static constexpr int tickGutter    = KitUI::Theme::popupMenuItemHeight - static_cast<int>(KitUI::Theme::popupMenuItemGap * 2.0f);
    static constexpr int labelInset    = edgeInset + tickGutter - KitUI::Theme::popupMenuPadding;

    static constexpr float controlWidthRatio  = 0.36f;
    static constexpr float controlHeightRatio = 0.72f;

    static constexpr int controlWidth  = static_cast<int>(KitUI::Theme::menuContentWidth * controlWidthRatio);
    static constexpr int controlHeight = static_cast<int>(KitUI::Theme::popupMenuItemHeight * controlHeightRatio);
};

}
