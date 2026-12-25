export module JuceKit.Core:BoxSelectionGestures;

import "JuceKit/JuceInterface.h";
import std;

/*
    BoxSelectionGestures selects nodes inside a rectangle the user draws by dragging. On release,
    it tests whether each visible node's centre lies inside. A larger outline can overlap the
    rectangle without moving the centre, so changing how large a node looks does not change which
    rectangle selects it.
*/

export namespace KitUI
{

class EditCanvas;

class BoxSelectionGestures
{
public:

    explicit BoxSelectionGestures(EditCanvas& canvas);

    void begin(juce::Point<int> clickPoint);
    void update(const juce::MouseEvent& e);
    void finish ();

private:

    EditCanvas& canvas;

    juce::Point<int> anchor;
};

}
