module JuceKit.Core;

import "JuceKit/JuceInterface.h";

namespace KitUI
{

CanvasTreeListener::CanvasTreeListener(EditCanvas& canvas) : canvas(canvas)
{
}

void CanvasTreeListener::valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child)
{
    if (parent == canvas.document.nodes) {
        jassert(child.hasProperty(JuceKit::CanvasIdentifiers::Id));

        canvas.asyncUpdates.push_back({ .type = EditCanvas::AsyncUpdateType::NodeAdded, .nodeId = JuceKit::CanvasTree::idOf(child) });
    }
    else if (parent.getType() == JuceKit::CanvasIdentifiers::NodeChildrenIds) {
        canvas.asyncUpdates.push_back({ .type        = EditCanvas::AsyncUpdateType::ArrowAdded,
                                        .nodeId      = JuceKit::CanvasTree::idOf(parent.getParent()),
                                        .childNodeId = JuceKit::CanvasTree::idOf(child) });
    }
    else if (child.getType() == JuceKit::CanvasIdentifiers::DanglingArrows) {
        enqueueDanglingArrowsChanged(parent);
    }
    else if (child.getType() == JuceKit::CanvasIdentifiers::DanglingArrow) {
        enqueueDanglingArrowsChanged(parent.getParent());
    }
}

void CanvasTreeListener::valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int childIndex)
{
    if (parent == canvas.document.nodes) {
        canvas.asyncUpdates.push_back({ .type = EditCanvas::AsyncUpdateType::NodeRemoved, .nodeId = JuceKit::CanvasTree::idOf(child) });
    }
    else if (parent.getType() == JuceKit::CanvasIdentifiers::NodeChildrenIds) {
        canvas.asyncUpdates.push_back({ .type        = EditCanvas::AsyncUpdateType::ArrowRemoved,
                                        .nodeId      = JuceKit::CanvasTree::idOf(parent.getParent()),
                                        .childNodeId = JuceKit::CanvasTree::idOf(child) });
    }
    else if (child.getType() == JuceKit::CanvasIdentifiers::DanglingArrows) {
        enqueueDanglingArrowsChanged(parent);
    }
    else if (child.getType() == JuceKit::CanvasIdentifiers::DanglingArrow) {
        enqueueDanglingArrowsChanged(parent.getParent());
    }
}

void CanvasTreeListener::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& propertyIdentifier)
{
    if (propertyIdentifier == JuceKit::CanvasIdentifiers::XPosition || propertyIdentifier == JuceKit::CanvasIdentifiers::YPosition) {
        jassert(tree.hasProperty(JuceKit::CanvasIdentifiers::Id));

        canvas.asyncUpdates.push_back({ .type = EditCanvas::AsyncUpdateType::NodeMoved, .nodeId = JuceKit::CanvasTree::idOf(tree) });
    }
    else if (propertyIdentifier == JuceKit::CanvasIdentifiers::ArrowTipX || propertyIdentifier == JuceKit::CanvasIdentifiers::ArrowTipY) {
        enqueueDanglingArrowsChanged(tree.getParent().getParent());
    }
    else {
        canvas.treePropertyChanged(tree, propertyIdentifier);
    }
}

void CanvasTreeListener::enqueueDanglingArrowsChanged(const juce::ValueTree& nodeTree) const
{
    if (! nodeTree.isValid()) {
        return;
    }

    canvas.asyncUpdates.push_back({ .type = EditCanvas::AsyncUpdateType::DanglingArrowsChanged, .nodeId = JuceKit::CanvasTree::idOf(nodeTree) });
}

}
