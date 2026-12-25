export module JuceKit.Core:Icon;

import "JuceKit/JuceProcessor.h";
import std;

/*
    Icon describes a button's picture as a sequence of shapes and how to paint each one. A selected
    button can substitute a second picture when its action changes, such as a play button that now
    offers pause.
*/

export namespace KitUI
{

enum class GlyphPaint { Stroked, Dashed, Filled, Tinted };

enum class IconColour { Pressable, Accent };

struct IconLayer
{
    juce::Path path;

    GlyphPaint paint = GlyphPaint::Stroked;
};

struct Icon
{
    std::vector<IconLayer> layers;
    std::vector<IconLayer> selectedLayers;

    IconColour colour = IconColour::Pressable;
};

}
