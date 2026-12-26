export module JuceKit.Core:LabelPanel;

import "JuceKit/JuceInterface.h";
import std;

import :FileLabel;

/*
    LabelPanel lets the user select, remove and reorder files in a vertical list. When a drag
    changes the order, it reports the sequence of file IDs. The application can then tell which file
    moved even though several row numbers changed.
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

    void addFileLabel    (int fileId, juce::String fileName);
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

    std::optional<int> labelIndexAt(int positionY) const;

    int labelHeight = 0;
    int labelGap    = 0;

    std::optional<int> draggedIndex;

    bool orderChanged = false;

    juce::UndoManager& undoManager;
};

}
