export module JuceKit.Core:ArrowGestures;

import "JuceKit/JuceInterface.h";
import std;

/*
    ArrowGestures controls where the ends of arrows land. Dragging directly from a node to make a
    connection needs a nearby destination. Releasing over empty space cancels that attempt. The
    arrow tool also lets the user draw an arrow with a free end. It connects only when the tip is
    inside a node that the document accepts.
*/

export namespace KitUI
{

class CanvasNode;
class CanvasArrow;
class EditCanvas;
class CanvasDocument;

class ArrowGestures
{
public:

    ArrowGestures(EditCanvas& canvas, CanvasDocument& document);

    void beginMovingTip(CanvasArrow& danglingArrow);
    void dragTip       (juce::Point<int> cursor);
    void finishTip ();

    void updateHover (juce::Point<float> cursor);
    void removeArrow (CanvasArrow& arrow);
    void setArrowMode(bool enabled);

    bool beginTipFromNode(CanvasNode& node);

    static constexpr float danglingArrowGrabRadius = 14.0f;
    static constexpr float arrowHoverRadius        = 8.0f;
    static constexpr float arrowHeadGrabRadius     = 16.0f;
    static constexpr float arrowLabelGrabRadius    = 10.0f;

    bool arrowMode = false;

private:

    CanvasNode* findTipSnapTarget(const CanvasNode& startNode, juce::Point<int> tip) const;

    enum class TipGesture { None, MovingDanglingTip, CreatingDanglingArrow, ConnectingNode };

    static constexpr float connectSnapThreshold = 20.0f;

    EditCanvas&        canvas;
    CanvasDocument&    document;
    juce::UndoManager& undoManager;

    TipGesture tipGesture = TipGesture::None;

    juce::Component::SafePointer<CanvasArrow> draggingDanglingArrow;
    juce::Component::SafePointer<CanvasNode>  tipSnapTarget;
    juce::Component::SafePointer<CanvasNode>  newArrowSourceNode;
};

}
