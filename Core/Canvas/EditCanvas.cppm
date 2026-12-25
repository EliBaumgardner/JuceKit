export module JuceKit.Core:EditCanvas;

import "JuceKit/JuceInterface.h";
import std;

import :ArrowManager;
import :CanvasHitTester;
import :CanvasTreeListener;
import :FrameClock;
import :NodeManager;

/*
    EditCanvas turns an application's graph document into a working view of nodes and arrows. It
    builds the view when a graph opens, then applies the changes collected by CanvasTreeListener.
    Moving one node can update its position and the arrows touching it without rebuilding the rest
    of the view.
*/

export namespace KitUI
{

class CanvasDocument;
class CanvasNode;
class CanvasArrow;

class EditCanvas : public juce::Component
{
public:

    struct AsyncUpdate;

    explicit EditCanvas(CanvasDocument& document);

    void paint(juce::Graphics& graphics) override;

    void clearCanvas ();
    void childrenChanged () override;
    void cancelPendingUpdatesFor(int nodeId);

    void showGrid();
    void hideGrid();

    virtual void rebuildFromNodeMap(const juce::ValueTree& stateTree);
    virtual void handleAsyncUpdate ();

    virtual void nodeCreated        (CanvasNode& node);
    virtual void nodeAdded          (CanvasNode& node);
    virtual void nodeRemoving       (CanvasNode& node);
    virtual void prepareArrow       (CanvasArrow& arrow);
    virtual void connectionCreated  (CanvasArrow& arrow);
    virtual void updateApplied      (const AsyncUpdate& update);
    virtual void treePropertyChanged(const juce::ValueTree& tree, const juce::Identifier& propertyIdentifier);

    juce::Point<int>         snapPointToGrid(juce::Point<int> point) const;
    virtual juce::Point<int> drawnPosition  (const juce::ValueTree& nodeTree) const;

    virtual std::unique_ptr<CanvasNode> makeNode(const juce::ValueTree& nodeTree) = 0;

    virtual std::unique_ptr<CanvasArrow> makeArrow        (CanvasNode* startNode, CanvasNode* endNode) = 0;
    virtual std::unique_ptr<CanvasArrow> makeDanglingArrow(CanvasNode* startNode, juce::Point<int> tipOffset) = 0;

    enum class AsyncUpdateType
    {
        None,
        NodeAdded,
        NodeRemoved,
        NodeMoved,
        ValueChanged,
        DanglingArrowsChanged,
        ArrowAdded,
        ArrowRemoved,
        ArrowInfoChanged,
        PropertyChanged
    };

    enum class GridDisplay { WhileDragging, Always };

    struct AsyncUpdate
    {
        AsyncUpdateType type = AsyncUpdateType::None;

        int nodeId      = -1;
        int childNodeId = -1;

        juce::Identifier property;
    };

    struct NodePair
    {
        int parentNodeId;
        int childNodeId;
    };

    CanvasDocument& document;

    juce::AffineTransform viewTransform;
    juce::AffineTransform modelTransform;

    juce::Rectangle<int> selectionBounds;

    static constexpr float selectionFillAlpha = 0.15f;

    bool gridVisible   = false;
    bool gridOriginSet = false;

    GridDisplay gridDisplay = GridDisplay::WhileDragging;

    juce::Point<float> gridOrigin { 0.0f, 0.0f };

    float gridSpacing = 50.0f;

    std::vector<AsyncUpdate> asyncUpdates;

    CanvasTreeListener treeListener { *this };

    FrameClock frameClock { *this };

    NodeManager  nodeManager;
    ArrowManager arrowManager;

    CanvasHitTester hitTester { *this };
};

}
