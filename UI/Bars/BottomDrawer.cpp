#include "BottomDrawer.h"
#include "../Theme/CustomLookAndFeel.h"

namespace JuceKitUI
{

BottomDrawer::BottomDrawer(std::vector<Tab> drawerTabs)
    : tabs(std::move(drawerTabs))
{
    for (const Tab& tab : tabs) {
        if (tab.pane != nullptr) {
            tab.pane->setVisible(false);

            addChildComponent(tab.pane);
        }
    }

    resizer.grip = PanelResizer::Grip::Line;

    resizer.setVisible(false);

    addChildComponent(resizer);

    resizer.onHeightDragged = [this](int draggedHeight) {
        const int requestedPane = draggedHeight - barHeight;

        paneHeight = juce::jmax(minPaneHeight, requestedPane);

        if (onLayoutChanged != nullptr) {
            onLayoutChanged();
        }
    };
}

void BottomDrawer::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const int borderHeight = juce::roundToInt(Theme::borderThickness);
    const int tabCount     = static_cast<int>(tabs.size());
    const int areaCount    = static_cast<int>(tabAreas.size());
    const int limit        = juce::jmin(tabCount, areaCount);

    juce::Rectangle<int> bounds = getLocalBounds();

    const juce::Rectangle<int> barArea   = bounds.removeFromBottom(barHeight);
    const juce::Rectangle<int> barBorder = barArea.withHeight(borderHeight);

    graphics.setColour(lookAndFeel.surfaceColour);
    graphics.fillRect(barArea);

    graphics.setColour(lookAndFeel.borderColour);
    graphics.fillRect(barBorder);

    for (int index = 0; index < limit; ++index) {
        paintTab(graphics, index);
    }

    paintStatus(graphics, barArea);
}

void BottomDrawer::resized()
{
    const int tabCount = static_cast<int>(tabs.size());

    size_t activePosition = 0;

    juce::Rectangle<int> bounds  = getLocalBounds();
    juce::Rectangle<int> barArea = bounds.removeFromBottom(barHeight);

    if (state == State::Expanded) {
        resizer.setBounds(bounds.withHeight(resizerThickness));

        if (activeTab >= 0 && activeTab < tabCount) {
            activePosition = static_cast<size_t>(activeTab);

            if (tabs[activePosition].pane != nullptr) {
                tabs[activePosition].pane->setBounds(bounds);
            }
        }
    }

    layoutBar(barArea);

    hoveredTab = -1;
}

void BottomDrawer::mouseMove(const juce::MouseEvent& event)
{
    const int index = tabIndexAt(event.getPosition());

    if (index != hoveredTab) {
        hoveredTab = index;

        repaint();
    }
}

void BottomDrawer::mouseExit(const juce::MouseEvent&)
{
    hoveredTab = -1;

    repaint();
}

void BottomDrawer::mouseDown(const juce::MouseEvent& event)
{
    const juce::Point<int> position = event.getPosition();

    const int index = tabIndexAt(position);

    if (index >= 0) {
        tabClicked(index);

        return;
    }

    if (statusArea.contains(position) && statusText.isNotEmpty() && onStatusClicked != nullptr) {
        onStatusClicked();
    }
}

void BottomDrawer::showTab(int tabIndex)
{
    const int tabCount = static_cast<int>(tabs.size());

    if (tabIndex < 0 || tabIndex >= tabCount) {
        return;
    }

    activeTab = tabIndex;
    state     = State::Expanded;

    showPaneOf(tabIndex);

    resized();

    repaint();

    if (onLayoutChanged != nullptr) {
        onLayoutChanged();
    }

    if (onTabShown != nullptr) {
        onTabShown(tabIndex);
    }
}

void BottomDrawer::collapse()
{
    if (state == State::Collapsed) {
        return;
    }

    state = State::Collapsed;

    showPaneOf(-1);

    repaint();

    if (onLayoutChanged != nullptr) {
        onLayoutChanged();
    }
}

void BottomDrawer::tabClicked(int tabIndex)
{
    const int tabCount = static_cast<int>(tabs.size());

    if (tabIndex < 0 || tabIndex >= tabCount) {
        return;
    }

    if (state == State::Expanded && tabIndex == activeTab) {
        collapse();
    }
    else {
        showTab(tabIndex);
    }
}

int BottomDrawer::heightFor(int parentHeight) const
{
    const float maxTotalHeight = static_cast<float>(parentHeight) * maxPaneRatio;

    const int roundedMaxTotal = juce::roundToInt(maxTotalHeight);
    const int availablePane   = roundedMaxTotal - barHeight;
    const int largestPane     = juce::jmax(minPaneHeight, availablePane);
    const int clampedPane     = juce::jlimit(minPaneHeight, largestPane, paneHeight);
    const int expandedHeight  = barHeight + clampedPane;

    if (state == State::Collapsed) {
        return barHeight;
    }

    return expandedHeight;
}

void BottomDrawer::showPaneOf(int tabIndex)
{
    const bool showsAnyPane = tabIndex >= 0;

    for (size_t index = 0; index < tabs.size(); ++index) {
        juce::Component* const pane = tabs[index].pane;

        const bool isShown = static_cast<int>(index) == tabIndex;

        if (pane != nullptr) {
            pane->setVisible(isShown);
        }
    }

    resizer.setVisible(showsAnyPane);
}

void BottomDrawer::layoutBar(juce::Rectangle<int> barArea)
{
    const juce::Font tabFont = CustomLookAndFeel::get(*this).font(Theme::FontStyle::Regular, tabFontHeight);

    const int barTop   = barArea.getY();
    const int barSpan  = barArea.getHeight();
    const int barRight = barArea.getRight();

    int cursorX     = 0;
    int textWidth   = 0;
    int paddedWidth = 0;
    int tabWidth    = 0;
    int statusLeft  = 0;
    int statusRight = 0;
    int statusSpan  = 0;
    int statusWidth = 0;

    juce::Rectangle<int> tabArea;

    tabAreas.clear();
    tabAreas.reserve(tabs.size());

    for (const Tab& tab : tabs) {
        textWidth   = juce::GlyphArrangement::getStringWidthInt(tabFont, tab.name);
        paddedWidth = textWidth + tabPadding + tabPadding + badgeReserve;
        tabWidth    = juce::jmax(minTabWidth, paddedWidth);
        tabArea     = { cursorX, barTop, tabWidth, barSpan };

        tabAreas.push_back(tabArea);

        cursorX += tabWidth;
    }

    statusLeft  = cursorX + statusPadding;
    statusRight = barRight - statusPadding - caretWidth;
    statusSpan  = statusRight - statusLeft;
    statusWidth = juce::jmax(0, statusSpan);
    statusArea  = { statusLeft, barTop, statusWidth, barSpan };
}

void BottomDrawer::paintTab(juce::Graphics& graphics, int tabIndex) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const juce::Font tabFont = lookAndFeel.font(Theme::FontStyle::Regular, tabFontHeight);

    const size_t tabPosition = static_cast<size_t>(tabIndex);

    const Tab& tab = tabs[tabPosition];

    const juce::Rectangle<int> area    = tabAreas[tabPosition];
    const juce::Rectangle<int> content = area.reduced(tabPadding, 0);

    const bool isOpen    = state == State::Expanded && tabIndex == activeTab;
    const bool isHovered = tabIndex == hoveredTab;

    const int textWidth     = juce::GlyphArrangement::getStringWidthInt(tabFont, tab.name);
    const int indicatorLeft = content.getX() + textWidth + badgeGap;

    juce::Colour textColour;

    if (area.isEmpty()) {
        return;
    }

    textColour = paintTabBackdrop(graphics, area, isOpen, isHovered);

    graphics.setColour(textColour);
    graphics.setFont(tabFont);
    graphics.drawText(tab.name, content, juce::Justification::centredLeft, true);

    paintTabIndicators(graphics, tabIndex, indicatorLeft);
}

void BottomDrawer::paintTabIndicators(juce::Graphics& graphics, int tabIndex, int indicatorLeft) const
{
    const size_t tabPosition = static_cast<size_t>(tabIndex);

    const Tab& tab = tabs[tabPosition];

    const juce::Rectangle<int> area = tabAreas[tabPosition];

    const bool isOpen = state == State::Expanded && tabIndex == activeTab;

    int dotLeft    = indicatorLeft;
    int badgeRight = 0;

    if (tab.badgeCount > 0) {
        badgeRight = paintTabBadge(graphics, area, tab.badgeCount, dotLeft);
        dotLeft    = badgeRight + badgeGap;
    }

    if (tab.hasActivity && ! isOpen) {
        paintActivityDot(graphics, area, dotLeft);
    }
}

void BottomDrawer::paintActivityDot(juce::Graphics& graphics, juce::Rectangle<int> tabArea, int dotLeft) const
{
    const Theme& theme = CustomLookAndFeel::get(*this);

    const float dotSize     = static_cast<float>(activityDotSize);
    const float dotX        = static_cast<float>(dotLeft);
    const float areaTop     = static_cast<float>(tabArea.getY());
    const float areaHeight  = static_cast<float>(tabArea.getHeight());
    const float verticalGap = areaHeight - dotSize;
    const float dotY        = areaTop + verticalGap / 2.0f;

    const juce::Rectangle<float> dotBounds { dotX, dotY, dotSize, dotSize };

    graphics.setColour(theme.accentColour);
    graphics.fillEllipse(dotBounds);
}

void BottomDrawer::paintStatus(juce::Graphics& graphics, juce::Rectangle<int> barArea) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const juce::Font statusFont = lookAndFeel.font(Theme::FontStyle::Regular, tabFontHeight);
    const juce::Font caretFont  = lookAndFeel.font(Theme::FontStyle::Mono, tabFontHeight);

    juce::Rectangle<int> caretBounds = barArea;

    const juce::Rectangle<int> caretArea = caretBounds.removeFromRight(caretWidth).withTrimmedRight(statusPadding);

    juce::Colour statusColour = lookAndFeel.mutedTextColour;

    switch (statusTone) {
        case StatusTone::Neutral: statusColour = lookAndFeel.mutedTextColour; break;
        case StatusTone::Success: statusColour = lookAndFeel.successColour;   break;
        case StatusTone::Error:   statusColour = lookAndFeel.errorColour;     break;
    }

    if (statusText.isNotEmpty()) {
        graphics.setColour(statusColour);
        graphics.setFont(statusFont);
        graphics.drawText(statusText, statusArea, juce::Justification::centredRight, true);
    }

    if (caretText.isNotEmpty()) {
        graphics.setColour(lookAndFeel.mutedTextColour);
        graphics.setFont(caretFont);
        graphics.drawText(caretText, caretArea, juce::Justification::centredRight, false);
    }
}

int BottomDrawer::paintTabBadge(juce::Graphics& graphics, juce::Rectangle<int> tabArea, int badgeCount, int badgeLeft) const
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    const juce::Font badgeFont = lookAndFeel.font(Theme::FontStyle::SemiBold, badgeFontHeight);

    const float badgeCorner = static_cast<float>(badgeHeight) / 2.0f;

    const int badgeY = tabArea.getY() + (tabArea.getHeight() - badgeHeight) / 2;

    int textWidth        = 0;
    int paddedBadgeWidth = 0;
    int badgeWidth       = 0;
    int badgeRight       = 0;

    juce::String badgeText(badgeCount);

    juce::Rectangle<int> badgeRect;

    if (badgeCount > maxBadgeCount) {
        badgeText = juce::String(maxBadgeCount) + "+";
    }

    textWidth        = juce::GlyphArrangement::getStringWidthInt(badgeFont, badgeText);
    paddedBadgeWidth = textWidth + badgeTextInset + badgeTextInset;
    badgeWidth       = juce::jmax(badgeMinWidth, paddedBadgeWidth);
    badgeRight       = badgeLeft + badgeWidth;
    badgeRect        = { badgeLeft, badgeY, badgeWidth, badgeHeight };

    graphics.setColour(lookAndFeel.errorColour);
    graphics.fillRoundedRectangle(badgeRect.toFloat(), badgeCorner);

    graphics.setColour(lookAndFeel.textColour);
    graphics.setFont(badgeFont);
    graphics.drawText(badgeText, badgeRect, juce::Justification::centred, false);

    return badgeRight;
}

int BottomDrawer::tabIndexAt(juce::Point<int> position) const
{
    const int tabCount  = static_cast<int>(tabs.size());
    const int areaCount = static_cast<int>(tabAreas.size());
    const int limit     = juce::jmin(tabCount, areaCount);

    size_t areaIndex = 0;

    for (int index = 0; index < limit; ++index) {
        areaIndex = static_cast<size_t>(index);

        if (tabAreas[areaIndex].contains(position)) {
            return index;
        }
    }

    return -1;
}

juce::Colour BottomDrawer::paintTabBackdrop(juce::Graphics& graphics, juce::Rectangle<int> area, bool isOpen, bool isHovered) const
{
    const Theme& theme = CustomLookAndFeel::get(*this);

    const juce::Rectangle<int> accentStrip = area.withHeight(accentHeight);

    if (isOpen) {
        graphics.setColour(theme.selectedColour);
        graphics.fillRect(area);

        graphics.setColour(theme.accentColour);
        graphics.fillRect(accentStrip);

        return theme.textColour;
    }

    if (isHovered) {
        graphics.setColour(theme.hoverColour);
        graphics.fillRect(area);

        return theme.softTextColour;
    }

    return theme.mutedTextColour;
}

}
