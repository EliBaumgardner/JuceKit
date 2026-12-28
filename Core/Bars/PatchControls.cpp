module JuceKit.Core;

namespace KitUI
{

PatchControls::PatchControls(JuceKit::PatchStore& patchStore, JuceKit::PatchFiles& patchFiles)
    : patchStore(patchStore),
      patchFiles(patchFiles),
      nameEditor(nameUndoManager)
{
    configureComponents();

    addAndMakeVisible(nameEditor);
    addAndMakeVisible(saveButton);
    addAndMakeVisible(openButton);

    nameEditor.bindEditor(patchFiles.patch, JuceKit::PatchIdentifiers::PatchName);
    saveButton.setEnabled(patchFiles.unsavedChanges.hasChanges.load());

    patchFiles.unsavedChanges.addChangeListener(this);
}

PatchControls::~PatchControls()
{
    patchFiles.unsavedChanges.removeChangeListener(this);
}

void PatchControls::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const float separatorX     = saveButton.getX() - separatorGap * 0.5f - Theme::borderThickness * 0.5f;
    const float separatorInset = saveButton.getHeight() * separatorInsetRatio;

    const auto separator = saveButton.getBounds().toFloat().reduced(0.0f, separatorInset).withX(separatorX).withWidth(Theme::borderThickness);

    graphics.setColour(lookAndFeel.borderColour);
    graphics.fillRect(separator);
}

void PatchControls::resized()
{
    const int contentInset = juce::roundToInt(getHeight() * Theme::contentInsetRatio);

    auto contentBounds = getLocalBounds().reduced(contentInset);

    const int buttonWidth = juce::roundToInt(contentBounds.getHeight() * Theme::buttonAspectRatio);

    saveButton.setBounds(contentBounds.removeFromRight(buttonWidth));

    contentBounds.removeFromRight(separatorGap);

    openButton.setBounds(contentBounds.removeFromRight(buttonWidth));
    nameEditor.setBounds(contentBounds);
}

int PatchControls::idealWidth(int height) const
{
    const int inset       = juce::roundToInt(height * Theme::contentInsetRatio);
    const int buttonWidth = juce::roundToInt((height - inset * 2) * Theme::buttonAspectRatio);

    const juce::String sampleName = "Untitled" + juce::String::repeatedString("0", nameExtraCharacterCount);
    const juce::Font   nameFont   = CustomLookAndFeel::get(*this).font(nameEditor.fontStyle, nameEditor.fontHeight);

    const int nameWidth = juce::GlyphArrangement::getStringWidthInt(nameFont, sampleName);

    return inset * 2 + nameWidth + buttonWidth * 2 + separatorGap;
}

void PatchControls::leavePatch(std::function<void()> proceed)
{
    const juce::String patchName = patchFiles.patch[JuceKit::PatchIdentifiers::PatchName].toString();

    const bool hasChanges = patchFiles.unsavedChanges.hasChanges.load();

    const juce::Component::SafePointer<PatchControls> safeThis(this);

    Dialog dialog;

    if (! hasChanges) {
        proceed();

        return;
    }

    dialog.title   = "Unsaved changes";
    dialog.message = "Save the changes to " + patchName + " before leaving it?";

    dialog.addButton("Save", [safeThis, proceed]() {
        if (safeThis != nullptr) {
            safeThis->savePatch(proceed);
        }
    });

    dialog.addButton("Don't save", [safeThis, proceed]() {
        if (safeThis != nullptr) {
            proceed();
        }
    });

    dialog.addButton("Save as", [safeThis, proceed]() {
        if (safeThis != nullptr) {
            safeThis->saveAs(proceed);
        }
    });

    dialog.show(*this);
}

void PatchControls::configureComponents()
{
    nameEditor.setFormat(std::make_unique<TextFormat>(TextFormat::labelTextLength, TextFormat::labelCharacters));
    nameEditor.setJustification(juce::Justification::centred);

    nameEditor.fontStyle = Theme::FontStyle::Regular;
    openButton.icon      = &IconLibrary::get().chevronDown;
    saveButton.icon      = &IconLibrary::get().save;

    nameEditor.onEditFinished = [this]() { renamePatch(); };
    saveButton.onClick        = [this]() { savePatch(nullptr); };
    openButton.onClick        = [this]() { showPatchMenu(); };

    nameEditor.setTooltip("Rename the patch");
    saveButton.setTooltip("Save the patch");
    openButton.setTooltip("Open a saved patch");
}

void PatchControls::showPatchMenu()
{
    const juce::File openFile = patchFiles.currentFile();

    const int anchorHeight = getHeight() + menuGap;
    const juce::Rectangle<int> chevronColumn = openButton.getBounds().withY(0).withHeight(anchorHeight);

    ContextMenu menu;

    if (openFile.existsAsFile()) {
        patchFiles.recentPatches.record(openFile);
    }

    const juce::Array<juce::File> recentFiles = patchFiles.recentPatches.files();

    for (const juce::File& recentFile : recentFiles) {
        const juce::String recentName = recentFile.getFileNameWithoutExtension();

        const bool isOpen = recentFile == openFile;

        menu.addItem(recentName, ContextMenu::ItemKind::Toggle, [this, recentFile]() { openPatch(recentFile); }, true, isOpen);
    }

    if (! recentFiles.isEmpty()) {
        menu.addSeparator();
    }

    menu.addItem("open from finder...", ContextMenu::ItemKind::Action, [this]() { chooseFileToOpen(); });
    menu.addItem("save as...",          ContextMenu::ItemKind::Action, [this]() { saveAs(nullptr); });
    menu.addItem("new patch",           ContextMenu::ItemKind::Action, [this]() { leavePatch([this]() { clearPatch(); }); });

    menu.placement = ContextMenu::Placement::BelowAnchorRightAligned;
    menu.anchor    = chevronColumn;

    menu.onDismissed = [this]() {
        openButton.state.isDown = false;

        openButton.repaint();
    };

    openButton.state.isDown = true;

    openButton.repaint();

    menu.show(*this);
}

void PatchControls::chooseFileToOpen()
{
    const int chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser = std::make_unique<juce::FileChooser>("Open patch", patchFiles.patchFolder, "*" + patchFiles.patchExtension);

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& chooser) {
        const juce::File chosen = chooser.getResult();

        openPatch(chosen);
    });
}

bool PatchControls::writePatch(std::function<void()> proceed, JuceKit::PatchFiles::Replacing replacing)
{
    const JuceKit::PatchFiles::WriteResult result = patchStore.savePatchFile(replacing);

    if (result == JuceKit::PatchFiles::WriteResult::ChangedOnDisk) {
        askToReplace(proceed);

        return false;
    }

    if (result == JuceKit::PatchFiles::WriteResult::Failed) {
        Dialog::showNotice(*this, "Could not save patch", "The patch file could not be written.");

        return false;
    }

    if (proceed) {
        proceed();
    }

    return true;
}

bool PatchControls::refuseSharedFile(const juce::File& chosen)
{
    if (! patchFiles.isOpenElsewhere(chosen)) {
        return false;
    }

    const juce::String chosenName = chosen.getFileNameWithoutExtension();
    const juce::String reason     = "\"" + chosenName + "\" is open in another " + patchFiles.pluginName + " window. Close it there or choose another file.";

    Dialog::showNotice(*this, "Patch is open elsewhere", reason);

    return true;
}

void PatchControls::savePatch(std::function<void()> proceed)
{
    const juce::File patchFile = patchFiles.currentFile();

    const juce::String fileName = patchFile.getFileNameWithoutExtension();

    const bool isUnnamed = ! patchFile.existsAsFile() && fileName.startsWith(JuceKit::PatchFiles::untitledName);

    if (isUnnamed) {
        saveAs(proceed);

        return;
    }

    writePatch(proceed, JuceKit::PatchFiles::Replacing::KnownVersion);
}

void PatchControls::askToReplace(std::function<void()> proceed)
{
    const juce::String patchName = patchFiles.patch[JuceKit::PatchIdentifiers::PatchName].toString();

    const juce::Component::SafePointer<PatchControls> safeThis(this);

    Dialog dialog;

    dialog.title   = "Patch file changed";
    dialog.message = "The file of " + patchName + " no longer holds what this patch last opened or saved. Replace it, or save this patch under another name?";

    dialog.addButton("Save as", [safeThis, proceed]() {
        if (safeThis != nullptr) {
            safeThis->saveAs(proceed);
        }
    });

    dialog.addButton("Replace", [safeThis, proceed]() {
        if (safeThis != nullptr) {
            safeThis->writePatch(proceed, JuceKit::PatchFiles::Replacing::AnyVersion);
        }
    });

    dialog.addButton("Cancel", nullptr);

    dialog.show(*this);
}

void PatchControls::saveAs(std::function<void()> proceed)
{
    const juce::File currentFile = patchFiles.currentFile();

    const int chooserFlags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser = std::make_unique<juce::FileChooser>("Save patch as", currentFile, "*" + patchFiles.patchExtension);

    fileChooser->launchAsync(chooserFlags, [this, proceed](const juce::FileChooser& chooser) {
        const juce::File chosen = chooser.getResult();

        const juce::String extendedPath = chosen.getFullPathName() + patchFiles.patchExtension;

        juce::File savedFile = chosen;

        if (chosen == juce::File()) {
            return;
        }

        if (! chosen.hasFileExtension(patchFiles.patchExtension)) {
            savedFile = juce::File(extendedPath);
        }

        if (savedFile != chosen && savedFile.exists()) {
            askToReplaceFile(savedFile, proceed);

            return;
        }

        saveToFile(savedFile, proceed);
    });
}

void PatchControls::saveToFile(const juce::File& savedFile, std::function<void()> proceed)
{
    const juce::File currentFile = patchFiles.currentFile();

    if (refuseSharedFile(savedFile)) {
        return;
    }

    patchFiles.setCurrentFile(savedFile);

    if (! writePatch(proceed, JuceKit::PatchFiles::Replacing::AnyVersion)) {
        patchFiles.setCurrentFile(currentFile);
    }
}

void PatchControls::askToReplaceFile(const juce::File& savedFile, std::function<void()> proceed)
{
    const juce::Component::SafePointer<PatchControls> safeThis(this);

    Dialog dialog;

    dialog.title   = "Replace patch?";
    dialog.message = savedFile.getFileName() + " already exists. Replace it with this patch?";

    dialog.addButton("Replace", [safeThis, savedFile, proceed]() {
        if (safeThis != nullptr) {
            safeThis->saveToFile(savedFile, proceed);
        }
    });

    dialog.addButton("Cancel", nullptr);

    dialog.show(*this);
}

void PatchControls::openPatch(const juce::File& chosen)
{
    if (chosen == juce::File()) {
        return;
    }

    leavePatch([this, chosen]() { loadPatch(chosen); });
}

void PatchControls::loadPatch(const juce::File& chosen)
{
    juce::MemoryBlock incomingState;

    if (refuseSharedFile(chosen) || ! chosen.loadFileAsData(incomingState)) {
        return;
    }

    const juce::String loadError = patchStore.loadPatchData(incomingState, chosen);

    if (loadError.isNotEmpty()) {
        Dialog::showNotice(*this, "Could not open patch", loadError);

        return;
    }

    patchFiles.adopt(chosen, incomingState);
}

void PatchControls::renamePatch()
{
    const juce::String typedName = patchFiles.patch[JuceKit::PatchIdentifiers::PatchName].toString();
    const juce::String requested = juce::File::createLegalFileName(typedName).trim();

    const juce::File current = patchFiles.currentFile();

    juce::File renamed = current.getSiblingFile(requested + patchFiles.patchExtension);

    if (requested.isEmpty() || renamed.getParentDirectory() != current.getParentDirectory() || current.isSymbolicLink()) {
        renamed = current;
    }
    else if (renamed.exists() && renamed != current) {
        renamed = current.getParentDirectory().getNonexistentChildFile(requested, patchFiles.patchExtension, true);
    }

    if (patchFiles.isOpenElsewhere(renamed)) {
        renamed = current;
    }

    if (current.existsAsFile() && ! current.moveFileTo(renamed)) {
        renamed = current;
    }

    patchFiles.setCurrentFile(renamed);
}

void PatchControls::clearPatch()
{
    patchFiles.startUntitledPatch();

    patchStore.clearState();

    patchFiles.unsavedChanges.setHasChanges(patchFiles.currentFile().existsAsFile());
}

void PatchControls::changeListenerCallback(juce::ChangeBroadcaster*)
{
    const bool hasChanges = patchFiles.unsavedChanges.hasChanges.load();

    saveButton.setEnabled(hasChanges);
}

}
