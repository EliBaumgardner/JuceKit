export module JuceKit.Core:Visuals;

import "JuceKit/JuceProcessor.h";
import std;

/*
    Visuals defines the data CustomLookAndFeel draws from. For example, NodeVisual carries the
    shape, colour and highlights of one node, and ButtonState says whether a button is hovered,
    held down or selected. The drawing code reads neither the application's document nor a
    control, so different editors share it and a control's folder never has to be visible to the
    theme.
*/

export namespace KitUI
{

enum class SymbolMark { None, Symbol, Missing };

struct ButtonState
{
    enum class Look { Tinted, Accent, Raised, Dot };

    Look look = Look::Tinted;

    bool isHovered  = false;
    bool isDown     = false;
    bool isSelected = false;

    juce::String text;
};

struct SliderVisual
{
    juce::Rectangle<float> bounds;

    juce::String label;
    juce::String suffix;

    double value      = 0.0;
    float  proportion = 0.0f;
    bool   isActive   = false;
};

struct FileLabelVisual
{
    juce::Rectangle<float> bounds;

    bool isSelected = false;
    bool isGrabbed  = false;
};

struct CanvasGrid
{
    juce::Rectangle<float> bounds;
    juce::AffineTransform  modelTransform;
    juce::AffineTransform  viewTransform;
    juce::Point<float>     origin;
    float                  spacing   = 0.0f;
    bool                   visible   = false;
    bool                   originSet = false;
};

struct NodeVisual
{
    juce::Rectangle<float>             bounds;
    juce::Colour                       colour;
    const std::map<int, juce::Colour>& highlights;
    bool                               isHovered    = false;
    bool                               isSelected   = false;
    bool                               isOutlined   = false;
    bool                               hasOuterRing = false;
    bool                               hasInnerRim  = false;
    juce::Colour                       outerRingColour;

    juce::AffineTransform toTopLevel;
};

struct ArrowGeometry
{
    juce::Point<float> centre;
    juce::Point<float> start;
    juce::Point<float> tip;
    juce::Point<float> direction;
    juce::Point<float> chord;
    juce::Point<float> control1;
    juce::Point<float> control2;

    float length   = 0.0f;
    bool  straight = true;
    bool  drawHead = false;
    bool  valid    = false;
};

struct ArrowLabel
{
    juce::Point<float> centre;
    float              angle = 0.0f;
};

struct ArrowTrail
{
    enum class Stroke { Solid, Dashed };

    juce::Colour colour;
    float        progress = 0.0f;
    Stroke       stroke   = Stroke::Solid;
};

struct ArrowVisual
{
    enum class ShaftStyle { Solid, Dashed, Ruler };
    enum class HeadStyle  { Filled, Outlined };

    ArrowGeometry           geometry;
    ArrowLabel              label;
    juce::Path              shaft;
    juce::Point<float>      origin;
    juce::String            labelText;
    std::vector<ArrowTrail> trails;
    ShaftStyle              shaftStyle   = ShaftStyle::Solid;
    HeadStyle               head         = HeadStyle::Filled;
    float                   headLength   = 0.0f;
    float                   rulerOpacity = 0.0f;
    float                   rulerSpacing = 0.0f;
    bool                    emphasised   = false;
    bool                    ghost        = false;
    bool                    showsLabel   = false;
};

}
