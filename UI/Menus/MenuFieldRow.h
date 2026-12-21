#pragma once

#include <UI/Editors/LabeledEditor.h>
#include <UI/Theme/Theme.h>

/*
    Lays out a labelled number field in a pop-up menu. The label clears the tick column
    and the value sits at the right edge. Scrolling over the field steps its value.
*/

namespace KitUI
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
