export module JuceKit.Core:FilePage;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    FilePage holds the text of one open file and displays it in a code editor. It reports movement
    of the text cursor separately from changes to the text. The editor can update the current line
    number without marking the file as edited just because the user moved to another line.
*/

export namespace KitUI
{

class FilePage : private juce::CodeDocument,
                 public juce::CodeEditorComponent,
                 private juce::CodeDocument::Listener
{
public:

    explicit FilePage(const Theme& theme);
    ~FilePage() override;

    void paintOverChildren(juce::Graphics& graphics) override;

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    void mouseMagnify  (const juce::MouseEvent& event, float scaleFactor) override;

    void caretPositionMoved() override;

    std::function<void()> onTextChanged;
    std::function<void()> onCaretMoved;

    std::vector<int> errorLines;

    bool suppressTextChanged = false;

private:

    void setZoom(float newZoom);

    void codeDocumentTextInserted(const juce::String& newText, int insertIndex) override;
    void codeDocumentTextDeleted (int startIndex, int endIndex) override;

    static constexpr float minZoom         = 0.5f;
    static constexpr float maxZoom         = 3.0f;
    static constexpr float zoomSensitivity = 0.15f;

    static constexpr float baseFontHeight = 12.0f;
    static constexpr int   indentSize     = 4;
    static constexpr float errorLineAlpha = 0.14f;

    float zoom = 1.0f;
};

}
