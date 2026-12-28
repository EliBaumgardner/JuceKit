export module JuceKit.Core:NodeManager;

import "JuceKit/JuceInterface.h";
import std;

/*
    NodeManager owns the component for each node on the canvas and finds it by the node's document
    ID. When undo brings back a deleted node, arrows may already point to that ID. The manager
    reconnects those incoming arrows as well as the restored node's own outgoing arrows. A node
    that is removed, alone or with the whole canvas, is deselected first, so a panel that shows the
    selected node hears that it is gone instead of going on editing it.
*/

export namespace KitUI
{

class EditCanvas;
class CanvasNode;

class NodeManager
{
public:

    explicit NodeManager(EditCanvas& canvas);
    ~NodeManager();

    const std::unordered_map<int, std::unique_ptr<CanvasNode>>& all() const
    {
        return nodes;
    }

    CanvasNode* find               (int nodeId) const;
    CanvasNode* instantiateFromTree(const juce::ValueTree& nodeValueTree);

    void add   (int nodeId);
    void remove(int nodeId);
    void clear ();

    void setPosition(int nodeId);

    void selectAll () const;
    void clearAll () const;
    void deselectAllExcept(const CanvasNode& keptNode) const;

    class Listener
    {
    public:

        virtual ~Listener() = default;

        virtual void nodeSelectionChanged(CanvasNode* node, bool selected) = 0;
    };

    juce::ListenerList<Listener> nodeSelectedListeners;

private:

    void connectIncomingArrows(int nodeId, CanvasNode* node);
    void connectOutgoingArrows(const juce::ValueTree& nodeValueTree, CanvasNode* node);

    EditCanvas& canvas;

    std::unordered_map<int, std::unique_ptr<CanvasNode>> nodes;
};

}
