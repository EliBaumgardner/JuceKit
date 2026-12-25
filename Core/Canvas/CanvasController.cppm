export module JuceKit.Core:CanvasController;

import "JuceKit/JuceInterface.h";
import std;

import :ArrowGestures;
import :BoxSelectionGestures;
import :NodeGestures;

/*
    CanvasController handles mouse actions that graph editors have in common. When the user drags
    an arrow, the pointer can cross another node before release. Remembering the action that
    started the drag prevents the crossing from turning it into a node move. Individual editors
    can handle their own tools before passing ordinary gestures here.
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
