export module JuceKit.Core:FileLabel;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;
import :ValueEditor;

/*
    FileLabel displays a name beside a remove button. Clicking the name reports a selection.
    Clicking the button calls onRemove so the containing list can ask for confirmation before
    removing an item. The label itself does not delete a file.
*/

export namespace KitUI
{

class FileLabel : public juce::Component
{
public:

    explicit FileLabel(juce::UndoManager& undoManager);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;

    void setGrabbed (bool shouldBeGrabbed);
    void setSelected(bool shouldBeSelected);

    static constexpr float fileLabelInsetRatio = 0.06f;
    static constexpr float removeButtonRatio   = 0.7f;
    static constexpr float fileTextWidthRatio  = 0.5f;
    static constexpr float fileTextHeightRatio = 0.6f;

    std::function<void()> onRemove;
    std::function<void()> onMouseClicked;

    int fileId = -1;

    bool grabbed  = false;
    bool selected = false;

    ValueEditor fileText;
    IconButton  removeButton;
};

}
