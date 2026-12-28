export module JuceKit.Core:PanZoom;

import "JuceKit/JuceInterface.h";
import std;

/*
    PanZoom calculates the scale and offset for drawing a document in a scrollable view. When the
    user zooms around the pointer, it adjusts the offset so the same point in the document stays
    under the pointer. A wheel move pans the document by what the system reports, as a list does,
    so the canvas follows the system's scrolling direction. Zooming undoes a reversed direction,
    so turning the wheel one way always zooms in.
*/

export namespace KitUI
{

class PanZoom
{
public:

    PanZoom(float minimumZoom, float maximumZoom);

    void scroll(const juce::MouseWheelDetails& wheel, bool zooming, juce::Point<float> pivot);
    void zoomBy(float factor, juce::Point<float> pivot);

    juce::AffineTransform transform() const;

    static constexpr float wheelZoomStep       = 0.15f;
    static constexpr float wheelScrollDistance = 100.0f;

    juce::Point<float> translation;

    float minimumZoom;
    float maximumZoom;
    float zoom = 1.0f;
};

}
