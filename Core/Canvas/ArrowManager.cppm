export module JuceKit.Core:ArrowManager;

import "JuceKit/JuceInterface.h";
import std;

/*
    ArrowManager owns the arrows shown on a graph canvas and keeps their ends attached as nodes
    move. It uses the incoming and outgoing arrows recorded on each node to refresh both ends of a
    path through that node without scanning the whole graph.
*/

export namespace KitUI
{

class EditCanvas;
class CanvasNode;
class CanvasArrow;

class ArrowManager
{
public:

    explicit ArrowManager(EditCanvas& canvas);
    ~ArrowManager();

    const juce::OwnedArray<CanvasArrow>& all() const
    {
        return arrows;
    }

    CanvasArrow* find                (int parentNodeId, int childNodeId) const;
    CanvasArrow* connect             (CanvasNode* startNode, CanvasNode* endNode);
    CanvasArrow* connectParentToChild(CanvasNode* parentNode, CanvasNode* childNode);

    void adopt(std::unique_ptr<CanvasArrow> arrow);

    void refreshFor            (const CanvasNode* movedNode);
    void rebuildDanglingForNode(int nodeId);
    void beginNodeDrag         ();
    void endNodeDrag           ();

    void remove        (CanvasArrow* arrow);
    void removeForNode (const CanvasNode* node);
    void removeMatching(const std::function<bool(CanvasArrow*)>& predicate);
    void clear ();

    void handleArrowAdded      (int parentNodeId, int childNodeId);
    void handleArrowInfoChanged(int parentNodeId, int childNodeId);

    void updatePreview(CanvasNode* node, juce::Point<int> tipOffset);
    void commitPreview ();

    void showSnapGhost           (CanvasNode* from, CanvasNode* to);
    void triggerSnapForNode      (int nodeId);
    void connectWithSnapAnimation(int parentNodeId, int childNodeId);
    void hideSnapGhost ();

    void setSelected(CanvasArrow* arrow);
    void clearSelection ();

    std::unique_ptr<CanvasArrow> preview;

    bool nodesDragging = false;

private:

    void detach      (CanvasArrow* arrow);
    void refreshArrow(CanvasArrow& arrow);

    juce::ValueTree connectionTreeFor(int startNodeId, int endNodeId) const;

    static int arrowKey(const CanvasArrow& arrow);

    EditCanvas& canvas;

    juce::OwnedArray<CanvasArrow> arrows;
    std::unique_ptr<CanvasArrow>  snapGhostArrow;
};

}
