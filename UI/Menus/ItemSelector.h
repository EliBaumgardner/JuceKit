#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

#include "../Editors/ValueEditor.h"
#include "../Buttons/IconButton.h"
#include "ContextMenu.h"

namespace JuceKitUI
{

class ItemSelector : public juce::Component, public juce::SettableTooltipClient
{
public:

    using Action = std::function<void()>;

    explicit ItemSelector(juce::UndoManager& undoManager);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

    void addItem   (int itemId, juce::String label, Action onChosen = nullptr, bool isEnabled = true);
    void removeItem(int itemId);
    void clearItems();

    void setSelectedItem(int itemId);

    enum class Look { Pane, Header, Flat };

    std::function<void(int)> onItemSelected;

    juce::String selectedLabel;

    ValueEditor labelEditor;

    const Icon* leadingIcon = nullptr;

    Look look = Look::Pane;

    static constexpr float selectorInsetRatio = Theme::contentInsetRatio;
    static constexpr float dividerInsetRatio  = 0.2f;

private:

    struct Item;

    void showMenu    ();
    void handleResult(int itemId);

    const Item* findItem(int itemId) const;

    struct Item
    {
        int          id;
        juce::String label;
        Action       action;
        bool         isEnabled;
    };

    IconButton button;

    std::vector<Item> items;

    std::optional<int> selectedItemId;
};

}
