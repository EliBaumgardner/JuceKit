export module JuceKit.Core:CanvasTreeListener;

import "JuceKit/JuceInterface.h";
import std;

/*
    CanvasTreeListener watches the saved graph for changes. A node can move because the user
    dragged it or because the user undid an earlier move. Both change the document, so one
    listener can handle both. It records what changed for EditCanvas::handleAsyncUpdate to apply
    to the display.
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
