#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

/*
    A thin grip on one edge of a panel that the user drags to resize the panel. It sits inside the
    panel it resizes, remembers the panel's size when the drag starts and reports the size the drag
    asks for, in unscaled pixels, through the callback for the dimension its edge moves: the width
    for a left or right edge, the height for a top or bottom edge. The panel's owner decides what
    size it actually takes.

    Its grip is a short rounded handle in its middle, or with Grip::Line a line along the edge it
    moves, for a panel whose edge is the handle. Either brightens while hovered and turns accent
    while dragged, and a line also thickens.
*/

namespace JuceKitUI
{

class PanelResizer : public juce::Component, public juce::SettableTooltipClient
{
public:

    enum class Edge;

    explicit PanelResizer(Edge edge);

    void paint(juce::Graphics& graphics) override;

    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp   (const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

    enum class Edge { Left, Right, Top, Bottom };
    enum class Grip { Handle, Line };

    std::function<void(int)> onWidthDragged;
    std::function<void(int)> onHeightDragged;

    Grip grip = Grip::Handle;

private:

    juce::Rectangle<float> lineBounds() const;

    enum class Dimension { Width, Height };

    static constexpr float activeLineThickness = 2.0f;

    const Edge edge;

    Dimension dimension = Dimension::Width;

    int dragStartSize = 0;

    bool isHovered  = false;
    bool isDragging = false;
};

}
