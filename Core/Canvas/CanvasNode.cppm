export module JuceKit.Core:CanvasNode;

import "JuceKit/JuceInterface.h";
import std;

import :FrameClock;
import :ValueEditor;

/*
    CanvasNode presents one document node as an interactive component on the graph. It describes the
    node's visible boundary to the arrows that meet it, so an arrow can stop at the edge of a square
    or circle even when both shapes occupy the same component bounds.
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
