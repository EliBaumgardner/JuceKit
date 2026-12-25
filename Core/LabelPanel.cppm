export module JuceKit.Core:LabelPanel;

import "JuceKit/JuceInterface.h";
import std;

import :FileLabel;

/*
    LabelPanel displays a list of file names that can be reordered by dragging. A row number can
    refer to another file after a move. onLabelsReordered supplies the file IDs in their new order
    so the application can update its list without losing track of which file moved.
*/

export namespace KitUI
{

class LabelPanel : public juce::Component
{
public:

    explicit LabelPanel(juce::UndoManager& undoManager);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp  (const juce::MouseEvent& event) override;

    void addFileLabel    (juce::String fileName);
    void removeFileLabel (const FileLabel* label);
    void setSelectedLabel(const FileLabel* label);
    void applyOrder      (std::span<const int> fileIds);

    static constexpr float labelAspectRatio = 0.3f;
    static constexpr float labelGapRatio    = 0.12f;

    std::vector<std::unique_ptr<FileLabel>> labels;

    std::function<void(FileLabel*)>       onLabelClicked;
    std::function<void(int)>              onLabelRemoved;
    std::function<void(std::vector<int>)> onLabelsReordered;

private:

    int labelIndexAt(int positionY) const;

    int labelHeight = 0;
    int labelGap    = 0;

    int  draggedIndex = -1;
    bool orderChanged = false;

    juce::UndoManager& undoManager;
};

}
