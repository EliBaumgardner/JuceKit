#include "ContextMenu.h"
#include "../Theme/CustomLookAndFeel.h"

namespace JuceKitUI
{

namespace
{

/*
    A ticked menu item that runs its action on a click and leaves the menu open. It fills its whole
    menu row, as an ordinary item does, so it is drawn by the same look-and-feel call in the same
    place, and after its action the menu window is redrawn so every live toggle shows its new tick.
*/
class LiveToggleItem : public juce::PopupMenu::CustomComponent
{
public:

    LiveToggleItem(juce::String label, std::function<void()> action, std::function<bool()> isOn, juce::Colour textColour, juce::LookAndFeel& lookAndFeel)
        : juce::PopupMenu::CustomComponent(false),
          label     (std::move(label)),
          action    (std::move(action)),
          isOn      (std::move(isOn)),
          textColour(textColour)
    {
        setLookAndFeel(&lookAndFeel);
    }

    ~LiveToggleItem() override
    {
        setLookAndFeel(nullptr);
    }

    void getIdealSize(int& idealWidth, int& idealHeight) override
    {
        constexpr int standardHeight = -1;

        getLookAndFeel().getIdealPopupMenuItemSize(label, false, standardHeight, idealWidth, idealHeight);
    }

    void resized() override
    {
        fillRow();
    }

    void moved() override
    {
        fillRow();
    }

    void paint(juce::Graphics& graphics) override
    {
        const bool ticked = isOn != nullptr && isOn();

        getLookAndFeel().drawPopupMenuItem(graphics, getLocalBounds(), false, true, isItemHighlighted(), ticked, false, label, {}, nullptr, &textColour);
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (! getLocalBounds().contains(event.getPosition())) {
            return;
        }

        if (action) {
            action();
        }

        juce::Component* const row        = getParentComponent();
        juce::Component* const menuWindow = row != nullptr ? row->getParentComponent() : nullptr;

        if (menuWindow != nullptr) {
            menuWindow->repaint();
        }
    }

private:

    void fillRow()
    {
        juce::Component* const row = getParentComponent();

        if (row != nullptr && getBounds() != row->getLocalBounds()) {
            setBounds(row->getLocalBounds());
        }
    }

    juce::String          label;
    std::function<void()> action;
    std::function<bool()> isOn;
    juce::Colour          textColour;
};

}

void ContextMenu::addItem(juce::String label, ItemKind kind, std::function<void()> action,
                          bool isEnabled, bool isOn)
{
    items.push_back({ std::move(label), kind, std::move(action), isEnabled, isOn });
}

void ContextMenu::addLiveToggle(juce::String label, std::function<void()> action, std::function<bool()> isOn)
{
    items.push_back({ std::move(label), ItemKind::LiveToggle, std::move(action), true, false });

    items.back().isOnNow = std::move(isOn);
}

void ContextMenu::addSubMenu(juce::String label, ContextMenu subMenu)
{
    items.push_back({ std::move(label), ItemKind::SubMenu, nullptr, true, false });

    items.back().subItems = std::move(subMenu.items);
}

void ContextMenu::addComponent(juce::Component& component, int idealWidth, int idealHeight)
{
    items.push_back({ {}, ItemKind::Component, nullptr, true, false, &component, idealWidth, idealHeight });
}

void ContextMenu::addSeparator()
{
    items.push_back({ {}, ItemKind::Separator, nullptr, false, false });
}

void ContextMenu::show(juce::Component& target)
{
    juce::PopupMenu menu;

    juce::Component::SafePointer<juce::Component> safeTarget(&target);

    std::vector<std::function<void()>> actions;

    const juce::Colour toggleTextColour = CustomLookAndFeel::get(target).captionColour;

    menu.setLookAndFeel(&target.getLookAndFeel());

    fillMenu(menu, items, actions, toggleTextColour, target.getLookAndFeel());

    juce::PopupMenu::Options options = juce::PopupMenu::Options().withTargetComponent(target).withMousePosition();

    if (placement == Placement::BelowAnchorRightAligned) {
        const juce::Rectangle<int> screenArea = screenAreaBelowAnchor(target, options);

        options = options.withTargetScreenArea(screenArea);
    }

    if (hosting == Hosting::InsideWindow) {
        options = options.withParentComponent(insideHost(target));
    }

    menu.showMenuAsync(options, [safeTarget, actions, dismissed = onDismissed](int result) {
        if (safeTarget == nullptr) {
            return;
        }

        if (dismissed) {
            dismissed();
        }

        if (result <= 0 || result > static_cast<int>(actions.size())) {
            return;
        }

        const std::function<void()>& chosen = actions[static_cast<size_t>(result - 1)];

        if (chosen) {
            chosen();
        }
    });
}

juce::Component* ContextMenu::insideHost(juce::Component& target)
{
    juce::Component* host = target.getTopLevelComponent();

    for (juce::Component* ancestor = target.getParentComponent(); ancestor != nullptr; ancestor = ancestor->getParentComponent()) {
        if (ancestor->isTransformed()) {
            host = ancestor;
        }
    }

    return host;
}

juce::Rectangle<int> ContextMenu::screenAreaBelowAnchor(juce::Component& target, const juce::PopupMenu::Options& options) const
{
    juce::LookAndFeel& lookAndFeel = target.getLookAndFeel();

    const juce::Rectangle<int> anchorOnScreen = target.localAreaToGlobal(anchor);

    const float scale = juce::Component::getApproximateScaleFactorForComponent(&target);

    int widestItem = 0;

    for (const Item& item : items) {
        const bool isSeparator = item.kind == ItemKind::Separator;

        int itemWidth  = item.idealWidth;
        int itemHeight = item.idealHeight;

        if (item.kind != ItemKind::Component) {
            lookAndFeel.getIdealPopupMenuItemSizeWithOptions(item.label, isSeparator, options.getStandardItemHeight(), itemWidth, itemHeight, options);
        }

        widestItem = std::max(widestItem, itemWidth);
    }

    const int border      = lookAndFeel.getPopupMenuBorderSizeWithOptions(options);
    const int menuWidth   = widestItem + border * 2;
    const int screenWidth = juce::roundToInt(menuWidth * scale);
    const int shadowWidth = juce::roundToInt(Theme::popupMenuShadowRadius * scale);
    const int screenLeft  = anchorOnScreen.getRight() + shadowWidth - screenWidth;

    const juce::Rectangle<int> alignedArea = anchorOnScreen.withLeft(screenLeft);

    return alignedArea.translated(0, -shadowWidth);
}

void ContextMenu::fillMenu(juce::PopupMenu& menu, const std::vector<Item>& source, std::vector<std::function<void()>>& actions, juce::Colour toggleTextColour,
                           juce::LookAndFeel& lookAndFeel)
{
    for (const Item& item : source) {
        actions.push_back(item.action);

        const int itemId = static_cast<int>(actions.size());

        switch (item.kind) {
            case ItemKind::Action: {
                menu.addItem(itemId, item.label, item.isEnabled, false);
                break;
            }
            case ItemKind::Toggle: {
                juce::PopupMenu::Item toggleItem(item.label);

                toggleItem.setID(itemId).setEnabled(item.isEnabled).setTicked(item.isOn).setColour(toggleTextColour);

                menu.addItem(toggleItem);
                break;
            }
            case ItemKind::Component: {
                menu.addCustomItem(itemId, *item.component, item.idealWidth, item.idealHeight, false);
                break;
            }
            case ItemKind::LiveToggle: {
                auto liveToggle = std::make_unique<LiveToggleItem>(item.label, item.action, item.isOnNow, toggleTextColour, lookAndFeel);

                menu.addCustomItem(itemId, std::move(liveToggle));
                break;
            }
            case ItemKind::Separator: {
                menu.addSeparator();
                break;
            }
            case ItemKind::SubMenu: {
                juce::PopupMenu subMenu;

                fillMenu(subMenu, item.subItems, actions, toggleTextColour, lookAndFeel);

                menu.addSubMenu(item.label, subMenu, item.isEnabled);
                break;
            }
        }
    }
}

}
