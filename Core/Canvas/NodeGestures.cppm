export module JuceKit.Core:NodeGestures;

import "JuceKit/JuceInterface.h";
import std;

/*
    NodeGestures handles dragging an existing node and growing a new branch from it. A new child
    follows the pointer while the user drags. If the user joins the branch to another tree's root,
    the temporary child gives way to a direct connection so no extra node remains in the path.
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

    std::optional<int> snapSourceNodeId;

    bool isDragStart = true;
};

}
