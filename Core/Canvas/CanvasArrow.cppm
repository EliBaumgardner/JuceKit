export module JuceKit.Core:CanvasArrow;

import "JuceKit/JuceInterface.h";
import std;

import :ArrowAnimation;
import :FrameClock;
import :ValueEditor;
import :Visuals;

/*
    CanvasArrow represents one arrow between nodes or an arrow with a free end. A connected tip
    follows its destination node. A free tip has no destination to follow, so getTip uses its
    horizontal and vertical distances from the starting node. Moving that node preserves the
    arrow's length and direction.
*/

export namespace KitUI
{

class CanvasNode;

class CanvasArrow : public juce::Component
{
public:

    CanvasArrow(CanvasNode* startNode, CanvasNode* endNode, juce::UndoManager& undoManager);
    CanvasArrow(CanvasNode* startNode, juce::Point<int> tipOffset, juce::UndoManager& undoManager);

    void resized() override;

    void setArrowBounds ();
    void setTipOffset(juce::Point<int> offset);

    void endDrag ();
    void triggerSnapAnimation ();
    void advanceAnimation(double frameSec);

    void setHoverFade  (bool shouldBeVisible);
    void initHoverState(bool visibleNow);

    virtual void beginLabelEdit();

    virtual bool advanceExtraAnimation();
    virtual bool hasLabel () const;

    virtual juce::String getLabelText() const;

    bool isDangling() const
    {
        return endNode == nullptr;
    }

    ArrowGeometry getGeometry(float animationProgress) const;

    ArrowLabel getLabel(const ArrowGeometry& geometry, float headLength) const;

    juce::Path buildShaftPath(const ArrowGeometry& geometry, float headLength, juce::Point<float> origin) const;

    juce::Point<int> getTip() const;

    juce::Point<float> getHeadAnchor() const;

    static constexpr float curvePerpScale         = 0.8f;
    static constexpr float curveOffsetFactor      = 0.15f;
    static constexpr float headVisibleThreshold   = 0.3f;
    static constexpr float labelVisibleThreshold  = 0.8f;
    static constexpr float headAnchorInset        = 8.0f;
    static constexpr float arrowHeadLength        = 9.0f;
    static constexpr float arrowHeadLengthHover   = 11.0f;
    static constexpr float verticalLabelThreshold = 0.2f;
    static constexpr int   arrowBoundsPadding     = 40;
    static constexpr int   valueEditorWidth       = 30;
    static constexpr int   valueEditorHeight      = 12;

    CanvasNode* const startNode = nullptr;
    CanvasNode* const endNode   = nullptr;

    FrameClock* frameClock = nullptr;

    juce::Point<int> tipOffset;
    juce::Point<int> dragStartSpan;

    int danglingIndex = -1;

    std::unique_ptr<ValueEditor> labelEditor;

    juce::ValueTree arrowTree;

    ArrowAnimation           animation;
    FrameClock::Subscription animationFrames;

    bool editingLabel = false;
    bool isGhost      = false;
    bool dragging     = false;
    bool hovered      = false;
    bool selected     = false;

private:

    void buildLabelEditor(juce::UndoManager& undoManager);
};

}
