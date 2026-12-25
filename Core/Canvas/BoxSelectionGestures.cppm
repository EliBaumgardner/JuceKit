export module JuceKit.Core:BoxSelectionGestures;

import "JuceKit/JuceInterface.h";
import std;

/*
    BoxSelectionGestures replaces the current node selection with the visible nodes whose centres
    fall inside a rectangle the user drags. A rectangle that clips the edge of a large node leaves
    it unselected, so making the node look larger does not make it easier to select by accident.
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
