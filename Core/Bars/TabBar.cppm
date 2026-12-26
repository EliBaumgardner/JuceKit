export module JuceKit.Core:TabBar;

import "JuceKit/JuceInterface.h";
import std;

/*
    TabBar lets the user switch between open pages and request that a page close. It identifies the
    page by its tab ID, so closing an earlier tab does not change which page a later request refers
    to.
*/

export namespace KitUI
{

class TabBar : public juce::Component,
               public juce::TooltipClient
{
public:

    void paint(juce::Graphics& graphics) override;
    void resized () override;

    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;

    juce::String getTooltip() override;

    struct Tab
    {
        int id = 0;

        juce::String name;

        bool marked = false;
    };

    static constexpr int tabPadding     = 10;
    static constexpr int closeSize      = 16;
    static constexpr int markWidth      = 10;
    static constexpr int accentHeight   = 2;
    static constexpr int minTabWidth    = 64;
    static constexpr int maxTabWidth    = 170;
    static constexpr int minShrunkWidth = 44;

    static constexpr float tabFontHeight = 11.0f;

    std::function<void(int)> onTabClicked;
    std::function<void(int)> onTabClosed;

    std::vector<Tab> tabs;

    std::optional<int> activeTabId;

private:

    std::optional<int> tabIndexAt(juce::Point<int> position) const;

    std::vector<juce::Rectangle<int>> tabAreas;
    std::vector<juce::Rectangle<int>> closeAreas;

    std::optional<int> hoveredTab;

    bool closeHovered = false;
};

}
