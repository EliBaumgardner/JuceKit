export module JuceKit.Core:CanvasController;

import "JuceKit/JuceInterface.h";
import std;

import :ArrowGestures;
import :BoxSelectionGestures;
import :NodeGestures;

/*
    CanvasController interprets mouse gestures on a graph and routes them to the appropriate editing
    tools. Where a drag begins matters. Grabbing a connected arrowhead moves the destination node,
    while grabbing a free tip lets the user redirect the arrow.
*/

export namespace KitUI
{

class EditCanvas;
class CanvasDocument;
class CanvasNode;

class CanvasController : public juce::MouseListener
{
public:

    CanvasController(EditCanvas& canvas, CanvasDocument& document);

    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp   (const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

    enum class Gesture { Idle, EditingValue, MovingArrowHead, ArrowSelected, MovingDanglingTip, DrawingArrow };

    ArrowGestures        arrowGestures;
    NodeGestures         nodeGestures;
    BoxSelectionGestures boxSelectionGestures;

    Gesture gesture = Gesture::Idle;

    juce::Component::SafePointer<CanvasNode> draggingValueNode;

private:

    void dragValue(const juce::MouseEvent& e);

    void handleCanvasMouseDown(const juce::MouseEvent& e);
    void handleCanvasMouseDrag(const juce::MouseEvent& e);
    void handleNodeMouseDown  (const juce::MouseEvent& e, CanvasNode& node);
    void handleNodeMouseDrag  (const juce::MouseEvent& e, CanvasNode& node);

    static constexpr int dragThreshold = 5;

    EditCanvas&        canvas;
    CanvasDocument&    document;
    juce::UndoManager& undoManager;

    double dragStartValue = 0.0;
};

}
