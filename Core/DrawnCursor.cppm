export module JuceKit.Core:DrawnCursor;

import "JuceKit/JuceInterface.h";
import std;

/*
    drawnCursor creates a mouse pointer from a drawing supplied by the tool. The centre of the
    image is the point where a click takes effect. A brush can therefore show the area it will
    paint around the actual editing position.
*/

export namespace KitUI
{

juce::MouseCursor drawnCursor(int size, const std::function<void(juce::Graphics&, juce::Rectangle<int>)>& draw);

}
