export module JuceKit.Core:CanvasDocument;

import "JuceKit/JuceInterface.h";
import std;

/*
    CanvasDocument is the interface through which a graph editor applies canvas gestures to its own
    document. The application decides where a branch may start and which nodes may connect. This
    lets editors share the mechanics of dragging an arrow while enforcing different rules for the
    graph it creates.
*/

export namespace KitUI
{

class CanvasNode;

class CanvasDocument
{
public:

    enum class ConnectionGesture;

    CanvasDocument(juce::ValueTree nodes, juce::UndoManager& undoManager) : nodes(nodes), undoManager(undoManager)
    {
    }

    virtual ~CanvasDocument() = default;

    virtual juce::ValueTree findNode    (int nodeId) const = 0;
    virtual juce::ValueTree addChildNode(int parentNodeId, juce::Point<int> position, const juce::ModifierKeys& mods) = 0;

    virtual std::optional<int> growFrom(int nodeId) const = 0;

    virtual void addRootNode(juce::Point<int> position) = 0;
    virtual void moveNode   (juce::ValueTree nodeTree, juce::Point<int> position) = 0;
    virtual void removeNode (int nodeId) = 0;

    virtual void addDanglingArrow   (juce::ValueTree nodeTree, juce::Point<int> tipOffset) = 0;
    virtual void setDanglingArrowTip(juce::ValueTree arrowTree, juce::Point<int> tipOffset) = 0;
    virtual void removeDanglingArrow(juce::ValueTree arrowTree) = 0;

    virtual void connect   (int parentNodeId, int childNodeId, ConnectionGesture gesture) = 0;
    virtual void disconnect(int startNodeId, int endNodeId) = 0;

    virtual bool canConnect(const CanvasNode& startNode, const CanvasNode& endNode) const = 0;

    enum class ConnectionGesture { TipOntoNode, NodeOntoRoot };

    juce::ValueTree    nodes;
    juce::UndoManager& undoManager;
};

}
