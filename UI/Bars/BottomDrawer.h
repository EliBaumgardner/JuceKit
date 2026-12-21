#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>
#include "../PanelResizer.h"

/*
    The drawer along the bottom of a window, as in a code editor: a short bar of named tabs with a
    status line on its right, and above the bar, while the drawer is open, the pane of the chosen
    tab. Clicking a closed tab opens the drawer on that tab, clicking the open tab closes it, and the
    open drawer's top edge is a line the user drags to make it taller or shorter. The line lies over
    the top of the pane rather than taking a strip of its own, so the pane starts at the very top.

    The panes belong to the drawer's owner, which hands them over when it builds the drawer; the
    drawer only shows and hides them and gives the shown one its place. The owner asks the drawer
    how tall it wants to be and lays it out, and is told whenever that answer changes. A tab can
    carry a count badge and an activity dot, and the status line a tone, which the owner sets and
    repaints.
*/

namespace JuceKitUI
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
    static constexpr int resizerThickness  = 4;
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

    int activeTab  = -1;
    int paneHeight = defaultPaneHeight;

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
