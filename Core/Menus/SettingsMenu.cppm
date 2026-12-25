export module JuceKit.Core:SettingsMenu;

import "JuceKit/JuceInterface.h";
import std;

import :ColourSelector;
import :PropertyPanel;
import :ValueEditor;

/*
    SettingsMenu lets the user choose the interface colour and zoom. A large zoom could push
    controls off the edge of the screen even with the window at its smallest size. zoomFits checks
    that size before the menu saves the setting. If the window would not fit, the field shows the
    previous zoom again.
*/

export namespace KitUI
{

class CustomLookAndFeel;
class ScaledView;

class SettingsMenu : public juce::Component
{
public:

    SettingsMenu(CustomLookAndFeel& lookAndFeel, ScaledView& scaledView, juce::ValueTree colourPresets, juce::UndoManager& undoManager);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    ValueEditor& addNumberRow(const juce::String& caption, const NumberRange& range);

    juce::Point<int> narrowestSize() const;

    static constexpr int horizontalPaddingCount = 3;

    static constexpr float selectorWidthRatio = 1.6f;
    static constexpr float editorWidthRatio   = 3.0f;
    static constexpr float controlInsetRatio  = 0.15f;

    static constexpr juce::Point<float> openingScale { 1.3f, 1.3f };

private:

    void applyColour(juce::Colour pickedColour);
    void applyZoom  (ValueEditor& zoomEditor);

    CustomLookAndFeel& lookAndFeel;
    ScaledView&        scaledView;
    juce::UndoManager& undoManager;

    PropertyPanel panel;

    ColourSelector themeColourSelector;

    std::vector<std::unique_ptr<ValueEditor>> numberEditors;
};

}
