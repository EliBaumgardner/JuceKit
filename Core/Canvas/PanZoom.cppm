export module JuceKit.Core:PanZoom;

import "JuceKit/JuceInterface.h";
import std;

/*
    PanZoom calculates where to draw the canvas and how large to make it. Enlarging the view from
    the top left would move the detail under the pointer. zoomBy shifts the canvas as it changes
    the scale so that detail stays under the pointer.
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
