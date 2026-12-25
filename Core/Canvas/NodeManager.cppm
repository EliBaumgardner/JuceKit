export module JuceKit.Core:NodeManager;

import "JuceKit/JuceInterface.h";
import std;

/*
    NodeManager owns the components that show the nodes in a document. It finds each component by
    the saved node ID, so a change still reaches the right node after other nodes move or
    disappear. A panel listening for selection changes must stop listening before it closes
    because the canvas can outlive the panel.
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
