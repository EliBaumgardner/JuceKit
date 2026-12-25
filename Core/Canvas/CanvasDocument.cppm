export module JuceKit.Core:CanvasDocument;

import "JuceKit/JuceInterface.h";
import std;

/*
    CanvasDocument defines how the canvas can edit an application's graph. The application decides
    which nodes can have children and which pairs an arrow may connect. The canvas asks the
    document to make the changes so a shared drag gesture can follow different rules in different
    editors. The document also supplies the undo manager that groups the drag into one edit.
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

    virtual int growFrom(int nodeId) const = 0;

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
