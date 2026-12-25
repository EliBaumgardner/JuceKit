export module JuceKit.Core:LabeledEditor;

import "JuceKit/JuceInterface.h";
import std;

import :CaptionLabel;
import :ValueEditor;

/*
    LabeledEditor pairs a value field with a caption explaining what the user is changing. The
    caller supplies the undo manager, so edits in the field can share a history with changes made
    elsewhere in the document.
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
