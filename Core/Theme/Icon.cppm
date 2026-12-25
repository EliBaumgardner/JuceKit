export module JuceKit.Core:Icon;

import "JuceKit/JuceProcessor.h";
import std;

/*
    Icon describes a button picture as a set of shapes drawn in order. Selecting a button can
    change what the next click will do. For example, a play button can show the pause symbol while
    music plays. selectedLayers supplies the replacement shapes when changing colour alone would
    not explain the new action.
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
