export module JuceKit.Core:BottomDrawer;

import "JuceKit/JuceInterface.h";
import std;

import :PanelResizer;

/*
    BottomDrawer shows a row of tabs along the bottom of a window. Clicking a tab opens its panel
    above the row. Clicking it again hides the panel. The window keeps the panel alive while
    hidden so returning to a console, for example, preserves its previous messages. heightFor
    tells the window how much space to leave for the drawer.
*/

export namespace KitUI
{

class BottomDrawer : public juce::Component
{
public:

    struct Tab;

    explicit BottomDrawer(std::vector<Tab> drawerTabs);

    void paint  (juce::Graphics& graphics) override;
    void resized() override;

    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;

    void showTab   (int tabIndex);
    void collapse  ();
    void tabClicked(int tabIndex);

    int heightFor(int parentHeight) const;

    enum class State      { Collapsed, Expanded };
    enum class StatusTone { Neutral, Success, Error };

    struct Tab
    {
        juce::String name;

        juce::Component* pane = nullptr;

        int badgeCount = 0;

        bool hasActivity = false;
    };

    static constexpr int barHeight         = 22;
    static constexpr int defaultPaneHeight = 180;
    static constexpr int minPaneHeight     = 60;

    static constexpr int tabPadding        = 10;
    static constexpr int minTabWidth       = 64;
    static constexpr int badgeReserve      = 28;
    static constexpr int badgeHeight       = 14;
    static constexpr int badgeMinWidth     = 14;
    static constexpr int badgeTextInset    = 4;
    static constexpr int badgeGap          = 6;
    static constexpr int maxBadgeCount     = 99;
    static constexpr int activityDotSize   = 5;
    static constexpr int accentHeight      = 2;
    static constexpr int statusPadding     = 8;
    static constexpr int caretWidth        = 90;

    static constexpr float maxPaneRatio    = 0.7f;
    static constexpr float tabFontHeight   = 11.0f;
    static constexpr float badgeFontHeight = 9.0f;

    std::function<void()>    onLayoutChanged;
    std::function<void()>    onStatusClicked;
    std::function<void(int)> onTabShown;

    std::vector<Tab> tabs;

    PanelResizer resizer { PanelResizer::Edge::Top };

    juce::String statusText;
    juce::String caretText;

    State      state      = State::Collapsed;
    StatusTone statusTone = StatusTone::Neutral;

    int activeTab = -1;

private:

    void showPaneOf        (int tabIndex);
    void layoutBar         (juce::Rectangle<int> barArea);
    void paintTab          (juce::Graphics& graphics, int tabIndex) const;
    void paintTabIndicators(juce::Graphics& graphics, int tabIndex, int indicatorLeft) const;
    void paintActivityDot  (juce::Graphics& graphics, juce::Rectangle<int> tabArea, int dotLeft) const;
    void paintStatus       (juce::Graphics& graphics, juce::Rectangle<int> barArea) const;

    int paintTabBadge(juce::Graphics& graphics, juce::Rectangle<int> tabArea, int badgeCount, int badgeLeft) const;
    int tabIndexAt   (juce::Point<int> position) const;

    juce::Colour paintTabBackdrop(juce::Graphics& graphics, juce::Rectangle<int> area, bool isOpen, bool isHovered) const;

    std::vector<juce::Rectangle<int>> tabAreas;

    juce::Rectangle<int> statusArea;

    int hoveredTab = -1;
};

}
