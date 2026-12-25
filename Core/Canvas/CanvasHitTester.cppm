export module JuceKit.Core:CanvasHitTester;

import "JuceKit/JuceProcessor.h";
import std;

/*
    CanvasHitTester finds the part of a graph the pointer is close enough to act on. A gesture can
    target a node, an arrow's line, its label or its tip. At a crossing, a search restricted to tips
    can still find the intended handle even when a different arrow's line is closer.
*/

export namespace KitUI
{

class EditCanvas;
class CanvasArrow;
class CanvasNode;

class CanvasHitTester
{
public:

    explicit CanvasHitTester(EditCanvas& canvas) : canvas(canvas)
    {
    }

    CanvasArrow* arrowNear       (juce::Point<float> point, float radius) const;
    CanvasArrow* arrowHeadNear   (juce::Point<float> point, float radius) const;
    CanvasArrow* danglingHeadNear(juce::Point<float> point, float radius) const;
    CanvasArrow* arrowLabelNear  (juce::Point<float> point, float radius) const;

    CanvasNode* nodeNear      (juce::Point<float> point, float radius, int excludeId) const;
    CanvasNode* rootNear      (juce::Point<float> point, float radius, int excludeId) const;
    CanvasNode* nodeContaining(juce::Point<float> point, int excludeId) const;

    static float distanceToSegment(juce::Point<float> point, juce::Point<float> segmentStart, juce::Point<float> segmentEnd);

private:

    EditCanvas& canvas;
};

}
