#include "ItemSelector.h"
#include "../Theme/CustomLookAndFeel.h"
#include "../Theme/IconLibrary.h"

namespace JuceKitUI
{

ItemSelector::ItemSelector(juce::UndoManager& undoManager)
    : labelEditor(undoManager)
{
    button.icon = &IconLibrary::get().chevronDown;

    labelEditor.autoFitText = true;
    labelEditor.editable    = false;
    labelEditor.fontStyle   = Theme::FontStyle::Regular;

    labelEditor.setFormat(std::make_unique<TextFormat>(TextFormat::labelTextLength, TextFormat::labelCharacters));
    labelEditor.setInterceptsMouseClicks(false, false);
    labelEditor.setJustification(juce::Justification::centredLeft);

    button.setTooltip("Display Options");

    button.onClick = [this]() { showMenu(); };

    addAndMakeVisible(button);
    addAndMakeVisible(labelEditor);
}

void ItemSelector::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const float dividerX = button.getX() - Theme::borderThickness * 2.0f;

    const auto contentBounds = getLocalBounds().reduced(juce::roundToInt(getHeight() * selectorInsetRatio));
    const auto divider       = button.getBounds().toFloat().reduced(0.0f, button.getHeight() * dividerInsetRatio).withX(dividerX).withWidth(Theme::borderThickness);

    if (look == Look::Pane) {
        lookAndFeel.drawPane(graphics, getLocalBounds().toFloat());
    }

    if (look == Look::Header) {
        graphics.setColour(lookAndFeel.borderColour);
        graphics.fillRect(divider);
    }

    if (leadingIcon != nullptr) {
        const juce::Rectangle<float> leadingBounds = contentBounds.withWidth(contentBounds.getHeight()).toFloat();

        lookAndFeel.drawIcon(graphics, leadingBounds, *leadingIcon, ButtonState {});
    }
}

void ItemSelector::resized()
{
    auto contentBounds = getLocalBounds().reduced(juce::roundToInt(getHeight() * selectorInsetRatio));

    const int buttonSide = contentBounds.getHeight();

    button.setBounds(contentBounds.removeFromRight(buttonSide));

    if (leadingIcon != nullptr || look == Look::Header) {
        contentBounds.removeFromLeft(buttonSide);
    }

    if (look == Look::Header) {
        labelEditor.setJustification(juce::Justification::centred);
    }

    labelEditor.setBounds(contentBounds);
    labelEditor.commitText(selectedLabel);
}

void ItemSelector::addItem(int itemId, juce::String label, Action onChosen, bool isEnabled)
{
    items.push_back({ itemId, std::move(label), std::move(onChosen), isEnabled });
}

void ItemSelector::removeItem(int itemId)
{
    std::erase_if(items, [itemId](const Item& item) { return item.id == itemId; });

    if (selectedItemId == itemId) {
        selectedItemId.reset();

        selectedLabel.clear();

        resized();
    }
}

void ItemSelector::clearItems()
{
    selectedItemId.reset();

    items.clear();
    selectedLabel.clear();

    resized();
}

void ItemSelector::setSelectedItem(int itemId)
{
    const Item* const item = findItem(itemId);

    if (item == nullptr) {
        return;
    }

    selectedItemId = item->id;
    selectedLabel  = item->label;

    resized();
    repaint();
}

void ItemSelector::showMenu()
{
    ContextMenu menu;

    button.setSelected(true);

    repaint();

    for (const Item& item : items) {
        menu.addItem(item.label, ContextMenu::ItemKind::Action, [this, itemId = item.id]() { handleResult(itemId); }, item.isEnabled);
    }

    menu.onDismissed = [this]() {
        button.setSelected(false);

        repaint();
    };

    menu.show(button);
}

void ItemSelector::handleResult(int itemId)
{
    const Item* const item = findItem(itemId);

    if (item == nullptr) {
        return;
    }

    selectedItemId = item->id;
    selectedLabel  = item->label;

    if (item->action) {
        item->action();
    }

    if (onItemSelected) {
        onItemSelected(itemId);
    }

    resized();
}

const ItemSelector::Item* ItemSelector::findItem(int itemId) const
{
    for (const Item& item : items) {
        if (item.id == itemId) {
            return &item;
        }
    }

    return nullptr;
}

}
