export module JuceKit.Core:PatchControls;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;
import :PatchFiles;
import :PatchStore;
import :ValueEditor;

/*
    PatchControls lets the user name, open and save a plugin's work as a patch file. Before
    replacing a patch with unsaved edits, it asks whether to save them. Dismissing the question or
    failing to save leaves the current patch open. Save asks for a name while the patch is still
    untitled and has no file, and asks before replacing a file that holds other contents than the
    patch last read or wrote, which is how two songs that remember one path keep both patches.
    Save as keeps a name that already ends in the patch extension, and when it had to add the
    extension it asks before replacing a file of that name, which the system's own question never
    saw. An opened file becomes the patch's file whatever path is stored inside it.
*/

export namespace KitUI
{

class PatchControls : public juce::Component, private juce::ChangeListener
{
public:

    PatchControls(JuceKit::PatchStore& patchStore, JuceKit::PatchFiles& patchFiles);
    ~PatchControls() override;

    void paint  (juce::Graphics& graphics) override;
    void resized() override;

    int idealWidth(int height) const;

    void leavePatch(std::function<void()> proceed);

private:

    void configureComponents();

    void showPatchMenu   ();
    void chooseFileToOpen();

    bool writePatch      (std::function<void()> proceed, JuceKit::PatchFiles::Replacing replacing);
    bool refuseSharedFile(const juce::File& chosen);

    void savePatch       (std::function<void()> proceed);
    void askToReplace    (std::function<void()> proceed);
    void saveAs          (std::function<void()> proceed);
    void saveToFile      (const juce::File& savedFile, std::function<void()> proceed);
    void askToReplaceFile(const juce::File& savedFile, std::function<void()> proceed);

    void openPatch(const juce::File& chosen);
    void loadPatch(const juce::File& chosen);

    void renamePatch();
    void clearPatch ();

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    static constexpr int nameExtraCharacterCount = 5;
    static constexpr int separatorGap            = 7;
    static constexpr int menuGap                 = 2;

    static constexpr float separatorInsetRatio = 0.2f;

    JuceKit::PatchStore& patchStore;
    JuceKit::PatchFiles& patchFiles;

    juce::UndoManager nameUndoManager;

    ValueEditor nameEditor;

    IconButton saveButton;
    IconButton openButton;

    std::unique_ptr<juce::FileChooser> fileChooser;
};

}
