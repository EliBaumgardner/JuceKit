export module JuceKit.Core:LabeledEditor;

import "JuceKit/JuceInterface.h";
import std;

import :CaptionLabel;
import :ValueEditor;

/*
    LabeledEditor places a caption beside a field for editing a value. It passes the document's
    undo manager to the field so the user can undo a change here in the same sequence as edits
    made elsewhere in the document.
*/

export namespace KitUI
{


class LabeledEditor : public juce::Component
{
public:

    explicit LabeledEditor(juce::UndoManager& undoManager)
        : editor(undoManager)
    {
        editor.backdrop = ValueEditor::Backdrop::Field;

        addAndMakeVisible(label);
        addAndMakeVisible(editor);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();

        bounds.removeFromLeft(leftInset);

        label.setBounds(bounds.removeFromLeft(labelWidth));

        bounds.removeFromLeft(gap);

        editor.setBounds(bounds);
    }

    CaptionLabel label;
    ValueEditor  editor;

    int leftInset  = 0;
    int labelWidth = 0;
    int gap        = 0;
};

}
