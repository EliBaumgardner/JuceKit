export module JuceKit.Core:ValueEditor;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;
import :ValueFormat;

/*
    ValueEditor lets the user change a value in place. Its format determines how to display and
    interpret the text. When the field is bound to a document property, undo and edits made
    elsewhere also update the field. A handler that writes to the document belongs on
    `onValueEntered`, which runs only after the user changed the value here by typing, dragging
    or the wheel. `onValueChange` also runs when the field merely shows a value that changed
    elsewhere, and writing from it would turn every undo or load into a new edit.
*/

export namespace KitUI
{

class ValueEditor : public juce::Component,
                    public juce::SettableTooltipClient,
                    public juce::TextEditor::Listener,
                    public juce::Value::Listener
{
public:

    explicit ValueEditor(juce::UndoManager& undoManager);
    ~ValueEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void bindEditor(juce::ValueTree tree, const juce::Identifier& propertyID);
    void setFormat (std::unique_ptr<ValueFormat> newFormat);

    void setFontHeight      (float newFontHeight);
    void setJustification   (juce::Justification newJustification);
    void setPersistentEditor(bool shouldStayVisible);

    void beginEditing   (bool selectAllText = true);
    void setNumericValue(double newValue);
    void commitText     (const juce::String& enteredText);
    void commitValue    ();

    void mouseDown     (const juce::MouseEvent& event) override;
    void mouseDrag     (const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    void valueChanged(juce::Value&) override;

    enum class WheelResponse { PassToParent, StepValue };
    enum class Backdrop      { None, Badge, Field, Gauge, Underline };

    struct TextOutlineKey
    {
        juce::String         text;
        juce::Rectangle<int> bounds;
        float                fontHeight        = 0.0f;
        float                autoFitInsetRatio = 0.0f;
        juce::Justification  justification { juce::Justification::centred };
        Theme::FontStyle     fontStyle   = Theme::FontStyle::Mono;
        bool                 autoFitText = false;

        bool operator==(const TextOutlineKey&) const = default;
    };

    static constexpr float  defaultAutoFitInsetRatio = 0.25f;
    static constexpr float  baseFontHeight           = 9.0f;
    static constexpr double wheelRangeFraction       = 1.0;
    static constexpr int    pixelsPerScrubStep       = 3;
    static constexpr float  fontSmoothingPerPixel    = 0.028f;
    static constexpr float  fontSmoothingLimit       = 0.8f;
    static constexpr float  underlineOffsetRatio     = 0.55f;

    std::function<void()> onValueChange;
    std::function<void()> onValueEntered;
    std::function<void()> onEditFinished;

    std::unique_ptr<juce::TextEditor> textEditor;
    std::unique_ptr<ValueFormat>      format;

    juce::Value boundValue;

    juce::Justification justification { juce::Justification::centred };

    float fontHeight        = baseFontHeight;
    float autoFitInsetRatio = defaultAutoFitInsetRatio;

    WheelResponse    wheelResponse = WheelResponse::PassToParent;
    Backdrop         backdrop      = Backdrop::None;
    Theme::FontStyle fontStyle     = Theme::FontStyle::Mono;

    bool autoFitText = false;
    bool editable    = true;

protected:

    void textEditorReturnKeyPressed(juce::TextEditor& editor) override;
    void textEditorFocusLost       (juce::TextEditor& editor) override;

    juce::Font displayFont(const juce::String& text) const;

private:

    void bindSecondaryProperties();

    juce::UndoManager& undoManager;

    juce::ValueTree  boundTree;
    juce::Identifier boundIdentifier;

    std::vector<juce::Value> secondaryValues;

    ValueBinding binding { boundValue, secondaryValues };

    TextOutlineKey textOutlineKey;
    juce::Path     textOutline;
    float          textOutlineHeight = 0.0f;

    double scrubStartValue = 0.0;

    bool isEditing        = false;
    bool persistentEditor = false;
};

}
