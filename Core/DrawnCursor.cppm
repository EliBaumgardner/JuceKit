export module JuceKit.Core:DrawnCursor;

import "JuceKit/JuceInterface.h";
import std;

/*
    The drawnCursor function lets a tool draw its own mouse pointer. The centre of the drawing is
    the point that acts on the document, so a brush can show the area it will paint around the next
    click.
*/

export namespace KitUI
{

juce::MouseCursor drawnCursor(int size, const std::function<void(juce::Graphics&, juce::Rectangle<int>)>& draw);

}
