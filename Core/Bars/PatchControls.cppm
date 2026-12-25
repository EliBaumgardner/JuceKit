export module JuceKit.Core:PatchControls;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;
import :PatchFiles;
import :PatchStore;
import :ValueEditor;

/*
    PatchControls lets the user name, save and open patches, the files that hold a plugin's
    settings and work. Before switching files, leavePatch checks for unsaved changes. If the user
    closes the prompt without choosing what to do, the current patch stays open. Continuing the
    switch would discard edits without permission.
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

    bool savePatch       (std::function<void()> proceed);
    bool refuseSharedFile(const juce::File& chosen);

    void saveAs   (std::function<void()> proceed);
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
