export module JuceKit.Core:NodeGestures;

import "JuceKit/JuceInterface.h";
import std;

/*
    NodeGestures lets the user drag from a node to create a child connected by an arrow. Dropping
    that child onto the starting node of another tree can connect the trees directly. finishDrag
    removes the temporary child so it does not leave an extra node in the path.
*/

export namespace KitUI
{

class CanvasNode;
class EditCanvas;
class CanvasDocument;

class NodeGestures
{
public:

    NodeGestures(EditCanvas& canvas, CanvasDocument& document);

    void createRootNode(juce::Point<float> clickPoint);

    void respondToDrag(CanvasNode& node, juce::Point<int> cursor, const juce::ModifierKeys& mods);
    void finishDrag ();

    void dragArrowHead(juce::Point<int> cursor);
    void finishArrowHeadDrag ();

    std::function<void(int, const juce::ValueTree&)> onChildCreated;

    juce::Component::SafePointer<CanvasNode> arrowHeadNode;

private:

    void handleNodeDrag     (int nodeId, juce::Point<int> cursor);
    void handleNodeDragStart(int nodeId, juce::Point<int> cursor, const juce::ModifierKeys& mods);

    void checkRootNodeSnap    (juce::Point<int> canvasPoint);
    void setDraggedNodeVisible(bool shouldBeVisible);
    void connectDraggedNodeToRoot ();

    juce::Point<int> snapToGrid(juce::Point<int> position, const juce::ValueTree& nodeTree) const;

    static constexpr float rootSnapThreshold = 20.0f;

    EditCanvas&        canvas;
    CanvasDocument&    document;
    juce::UndoManager& undoManager;

    juce::Component::SafePointer<CanvasNode> snapTargetRoot;

    juce::ValueTree draggedNodeTree;

    int snapSourceNodeId = -1;

    bool isDragStart = true;
};

}
