export module JuceKit.Core:CanvasNode;

import "JuceKit/JuceInterface.h";
import std;

import :FrameClock;
import :ValueEditor;

/*
    CanvasNode is the on-screen component for one node in a document. It tracks arrows entering
    and leaving the node so a move can reposition both sets without searching the entire graph. A
    subclass describes the node's outline so arrows can stop at its edge even when the node is not
    circular.
*/

export namespace KitUI
{

class CanvasArrow;

class CanvasNode : public juce::Component
{
public:

    explicit CanvasNode(juce::UndoManager& undoManager);

    void setSelectVisual(bool isSelected);
    void setSelectVisual ();
    void refreshValueDisplay ();

    virtual void setHoverVisual(bool isHovered);
    virtual void respondToClick(juce::Point<int> localPoint);
    virtual void incomingAngleChanged ();

    virtual juce::Point<int> getNodeCentre() const;

    virtual juce::Rectangle<int> getBoundsAt(juce::Point<int> position) const;

    virtual float getVisualRadius () const;
    virtual float getBodyExtent(juce::Point<float> approachDirection) const;

    std::function<void(CanvasNode*, bool)> onSelected;

    std::unordered_multimap<int, CanvasArrow*> nodeArrows;

    std::vector<CanvasArrow*> incomingArrows;

    juce::ValueTree nodeValueTree;
    ValueEditor     nodeValueEditor;

    FrameClock* frameClock = nullptr;

    int nodeId = -1;

    float incomingAngle = 0.0f;
    float arrowTipReach = 0.0f;

    bool isHovered           = false;
    bool isSelected          = false;
    bool isRoot              = false;
    bool takesArrows         = false;
    bool takesArrowHeads     = true;
    bool connectsByDrag      = false;
    bool arrowPointsToParent = false;

protected:

    juce::UndoManager& undoManager;
};

}
