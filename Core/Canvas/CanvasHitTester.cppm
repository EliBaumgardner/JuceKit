export module JuceKit.Core:CanvasHitTester;

import "JuceKit/JuceProcessor.h";
import std;

/*
    CanvasHitTester finds the visible node or arrow closest to a point on the canvas. At a
    crossing, the tip of one arrow can sit beside the line of another. A search such as
    arrowHeadNear considers only tips so dragging a tip cannot accidentally select the nearby
    line. No match within the requested distance returns nullptr.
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
