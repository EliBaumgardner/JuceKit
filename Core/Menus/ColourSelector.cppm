export module JuceKit.Core:ColourSelector;

import "JuceKit/JuceInterface.h";
import std;

/*
    ColourSelector lets the user pick a colour or recall one from a palette of presets. It reports
    the chosen colour to the application, which decides whether the change belongs to the current
    document or to the user's interface preferences. A preset slot is added to the saved presets
    only when a colour is stored in it, so opening the picker never changes a document. A swatch
    bound to a document property follows it, so after an undone pick it shows the colour the
    document has again.
*/

export namespace KitUI
{

class ColourPicker : public juce::Component, public juce::TooltipClient
{
public:

    ColourPicker(juce::ValueTree colourPresets, juce::UndoManager& undoManager);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void renderSaturationBrightnessImage();
    void showColour                     (juce::Colour colour);

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp  (const juce::MouseEvent& event) override;

    juce::String getTooltip() override;

    enum class DragTarget { None, SaturationBrightness, Hue };

    static constexpr int   pickerWidth          = 220;
    static constexpr int   presetCount          = 8;
    static constexpr float heightToWidthRatio   = 1.41f;
    static constexpr float paddingRatio         = 0.05f;
    static constexpr float sectionGapRatio      = 0.04f;
    static constexpr float hueStripHeightRatio  = 0.08f;
    static constexpr float swatchRowHeightRatio = 0.14f;
    static constexpr float presetRowHeightRatio = 0.1f;
    static constexpr float presetGapRatio       = 0.02f;
    static constexpr float presetGlyphRatio     = 0.4f;
    static constexpr float cursorRadiusRatio    = 0.035f;
    static constexpr float cursorRingWidth      = 1.5f;
    static constexpr float hexTextHeightRatio   = 0.45f;

    std::function<void(juce::Colour)> onColourPicked;

    juce::Colour originalColour = juce::Colours::white;

    float hue        = 0.0f;
    float saturation = 0.0f;
    float brightness = 1.0f;

    DragTarget dragTarget = DragTarget::None;

    juce::Rectangle<int> saturationBrightnessArea;
    juce::Rectangle<int> hueArea;
    juce::Rectangle<int> originalArea;
    juce::Rectangle<int> currentArea;
    juce::Rectangle<int> presetArea;

    juce::Image saturationBrightnessImage;
    juce::Image hueImage;

private:

    juce::ValueTree    colourPresets;
    juce::UndoManager& undoManager;
};

class ColourSelector : public juce::Component, public juce::SettableTooltipClient, public juce::Value::Listener
{
public:

    ColourSelector(juce::ValueTree colourPresets, juce::UndoManager& undoManager);
    ~ColourSelector() override;

    void paint(juce::Graphics& graphics) override;

    void bindColour(juce::ValueTree tree, const juce::Identifier& propertyID, juce::Colour colourWhenUnset);

    void mouseDown(const juce::MouseEvent& event) override;

    void valueChanged(juce::Value&) override;

    enum class Shape { Square, Circle };

    std::function<void(juce::Colour)> onColourPicked;

    juce::Value boundColour;

    juce::Colour colour      = juce::Colours::white;
    juce::Colour unsetColour = juce::Colours::white;

    Shape shape = Shape::Square;

    ColourPicker                      picker;
    std::unique_ptr<juce::CallOutBox> pickerBox;
};

}
