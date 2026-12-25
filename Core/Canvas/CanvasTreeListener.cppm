export module JuceKit.Core:CanvasTreeListener;

import "JuceKit/JuceInterface.h";
import std;

/*
    CanvasTreeListener records which parts of the displayed graph need updating when the underlying
    document changes. It collects changes for EditCanvas to apply together. A move made by undo
    follows the same path to the screen as a move made with the mouse.
*/

export namespace KitUI
{

class EditCanvas;

class CanvasTreeListener : public juce::ValueTree::Listener
{
public:

    explicit CanvasTreeListener(EditCanvas& canvas);

    void valueTreeChildAdded     (juce::ValueTree& parent, juce::ValueTree& child) override;
    void valueTreeChildRemoved   (juce::ValueTree& parent, juce::ValueTree& child, int childIndex) override;
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& propertyIdentifier) override;

private:

    void enqueueDanglingArrowsChanged(const juce::ValueTree& nodeTree) const;

    EditCanvas& canvas;
};

}
