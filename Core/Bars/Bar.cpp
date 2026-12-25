module JuceKit.Core;

namespace KitUI
{

Bar::Bar(Orientation orientation, float contentInsetRatio)
    : orientation      (orientation),
      contentInsetRatio(contentInsetRatio)
{
}

Bar::Bar(juce::Component& backdrop, Orientation orientation, float contentInsetRatio)
    : surface          (Surface::Frosted),
      orientation      (orientation),
      contentInsetRatio(contentInsetRatio),
      backdrop         (&backdrop)
{
}

void Bar::paint(juce::Graphics& graphics)
{
    CustomLookAndFeel& lookAndFeel = CustomLookAndFeel::get(*this);

    switch (surface) {
        case Surface::Frosted:
            lookAndFeel.frostedGlass.draw(graphics, *this, *backdrop, getLocalBounds());
            break;

        case Surface::Flat:
            graphics.fillAll(lookAndFeel.windowColour);
            break;

        case Surface::Solid:
            graphics.setColour(lookAndFeel.barColour);
            graphics.fillRect(getLocalBounds());
            break;
    }

    paintDividers(graphics);

    paintMarkers(graphics);

    paintOverBar(graphics);
}

void Bar::placeLayout(const Layout& layout)
{
    const juce::Rectangle<int> content = getContentBounds();

    int contentStart = content.getX();
    int contentEnd   = content.getRight();

    if (orientation == Orientation::Vertical) {
        contentStart = content.getY();
        contentEnd   = content.getBottom();
    }

    const int startPosition = contentStart + layout.startPadding;
    const int endPosition   = contentEnd - layout.endPadding - sideLength(layout.end, layout.itemGap);

    dividerPositions.clear();

    placeGroups(layout.start, startPosition, layout.itemGap);
    placeGroups(layout.end, endPosition, layout.itemGap);

    repaint();
}

int Bar::layoutLength(const Layout& layout) const
{
    const juce::Rectangle<int> content = getContentBounds();

    int insets = getWidth() - content.getWidth();

    if (orientation == Orientation::Vertical) {
        insets = getHeight() - content.getHeight();
    }

    const int startLength = layout.startPadding + sideLength(layout.start, layout.itemGap);
    const int endLength   = layout.endPadding + sideLength(layout.end, layout.itemGap);

    return insets + startLength + layout.sideGap + endLength;
}

juce::Rectangle<int> Bar::getContentBounds() const
{
    if (orientation == Orientation::Horizontal) {
        return getLocalBounds().reduced(juce::roundToInt(getHeight() * contentInsetRatio));
    }

    return getLocalBounds().reduced(juce::roundToInt(getWidth() * contentInsetRatio));
}

void Bar::paintDividers(juce::Graphics& graphics) const
{
    const float breadth       = static_cast<float>(juce::jmin(getWidth(), getHeight()));
    const float dividerLength = breadth * dividerLengthRatio;
    const float dividerInset  = (breadth - dividerLength) * 0.5f;
    const float thickness     = static_cast<float>(dividerThickness);

    graphics.setColour(CustomLookAndFeel::get(*this).borderStrongColour);

    for (const int dividerPosition : dividerPositions) {
        const float position = static_cast<float>(dividerPosition);

        juce::Rectangle<float> divider(position, dividerInset, thickness, dividerLength);

        if (orientation == Orientation::Vertical) {
            divider = { dividerInset, position, dividerLength, thickness };
        }

        graphics.fillRect(divider);
    }
}

void Bar::paintMarkers(juce::Graphics& graphics) const
{
    const float markerWidth  = Theme::selectedMarkerWidth;
    const float markerRadius = markerWidth * 0.5f;

    float markerX = 0.0f;

    if (markerEdge == MarkerEdge::Right) {
        markerX = getWidth() - markerWidth;
    }

    graphics.setColour(CustomLookAndFeel::get(*this).accentColour);

    for (const IconButton* icon : markedIcons) {
        const juce::Rectangle<float> iconBounds = icon->getBounds().toFloat();

        const float markerInset = iconBounds.getHeight() * markerInsetRatio;

        const juce::Rectangle<float> marker = iconBounds.withX(markerX).withWidth(markerWidth).reduced(0.0f, markerInset);

        if (icon->state.isSelected) {
            graphics.fillRoundedRectangle(marker, markerRadius);
        }
    }
}

void Bar::placeGroups(const std::vector<Group>& groups, int start, int itemGap)
{
    const juce::Rectangle<int> content = getContentBounds();

    int cursor = start;

    for (const Group& group : groups) {
        for (const Item& item : group) {
            juce::Rectangle<int> itemBounds(cursor, content.getY(), item.length, content.getHeight());

            if (orientation == Orientation::Vertical) {
                itemBounds = { content.getX(), cursor, content.getWidth(), item.length };
            }

            item.component->setBounds(itemBounds);

            cursor += item.length + itemGap + item.spaceAfter;
        }

        cursor -= itemGap + group.back().spaceAfter;

        if (&group != &groups.back()) {
            cursor += groupPadding;

            dividerPositions.push_back(cursor);

            cursor += dividerThickness + groupPadding;
        }
    }
}

int Bar::groupLength(const Group& group, int itemGap)
{
    int length = 0;

    for (const Item& item : group) {
        length += item.length + itemGap + item.spaceAfter;
    }

    return length - itemGap - group.back().spaceAfter;
}

int Bar::sideLength(const std::vector<Group>& groups, int itemGap)
{
    int length = 0;

    for (const Group& group : groups) {
        length += groupLength(group, itemGap) + groupSeparation;
    }

    return length - groupSeparation;
}

}
