export module JuceKit.Core:ContextMenu;

import "JuceKit/JuceInterface.h";
import std;

/*
    ContextMenu shows a list of actions and settings in a popup. Some options keep the menu open
    so the user can change several settings at once. Choosing one option can also turn another
    off. The menu therefore checks all the visible selection marks again after the change.
*/

export namespace KitUI
{

class ContextMenu
{
public:

    enum class ItemKind;

    void addItem     (juce::String label, ItemKind kind, std::function<void()> action, bool isEnabled = true, bool isOn = false);
    void addLiveToggle(juce::String label, std::function<void()> action, std::function<bool()> isOn);
    void addSubMenu  (juce::String label, ContextMenu subMenu);
    void addComponent(juce::Component& component, int idealWidth, int idealHeight);
    void addSeparator ();

    void show(juce::Component& target);

    static juce::Component* insideHost(juce::Component& target);

    enum class ItemKind {
        Action,
        Toggle,
        Component,
        Separator,
        SubMenu,
        LiveToggle
    };

    enum class Placement {
        AtMouse,
        BelowAnchorRightAligned
    };

    enum class Hosting {
        Desktop,
        InsideWindow
    };

    std::function<void()> onDismissed;

    Placement placement = Placement::AtMouse;

    Hosting hosting = Hosting::InsideWindow;

    juce::Rectangle<int> anchor;

private:

    struct Item;

    juce::Rectangle<int> screenAreaBelowAnchor(juce::Component& target, const juce::PopupMenu::Options& options) const;

    static void fillMenu(juce::PopupMenu& menu, const std::vector<Item>& source, std::vector<std::function<void()>>& actions, juce::Colour toggleTextColour,
                         juce::LookAndFeel& lookAndFeel);

    struct Item
    {
        juce::String          label;
        ItemKind              kind;
        std::function<void()> action;
        bool                  isEnabled;
        bool                  isOn;
        juce::Component*      component   = nullptr;
        int                   idealWidth  = 0;
        int                   idealHeight = 0;

        std::vector<Item> subItems = {};

        std::function<bool()> isOnNow = nullptr;
    };

    std::vector<Item> items;
};

}
