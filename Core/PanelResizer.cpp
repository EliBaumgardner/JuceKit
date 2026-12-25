module JuceKit.Core;

namespace KitUI
{

PanelResizer::PanelResizer(Edge edge) : edge(edge)
{
    juce::MouseCursor::StandardCursorType cursor = juce::MouseCursor::LeftRightResizeCursor;

    if (edge == Edge::Top || edge == Edge::Bottom) {
        dimension = Dimension::Height;
        cursor    = juce::MouseCursor::UpDownResizeCursor;
    }

    setMouseCursor(cursor);

    setTooltip("Resize panel");
}

void PanelResizer::paint(juce::Graphics& graphics)
{
    const Theme& theme = CustomLookAndFeel::get(*this);

    const juce::Rectangle<float> bounds = getLocalBounds().toFloat();

    const float alongHeightLength = bounds.getHeight() * Theme::resizerGripHeightRatio;
    const float alongWidthLength  = bounds.getWidth() * Theme::resizerGripHeightRatio;
    const float gripCorner        = Theme::resizerGripWidth * 0.5f;

    juce::Rectangle<float> gripBounds = bounds.withSizeKeepingCentre(Theme::resizerGripWidth, alongHeightLength);

    juce::Colour fill = theme.borderStrongColour;

    if (dimension == Dimension::Height) {
        gripBounds = bounds.withSizeKeepingCentre(alongWidthLength, Theme::resizerGripWidth);
    }

    if (isDragging) {
        fill = theme.accentColour;
    }
    else if (isHovered) {
        fill = theme.mutedTextColour;
    }

    graphics.setColour(fill);

    if (grip == Grip::Line) {
        graphics.fillRect(lineBounds());

        return;
    }

    graphics.fillRoundedRectangle(gripBounds, gripCorner);
}

void PanelResizer::mouseDown(const juce::MouseEvent&)
{
    dragStartSize = currentSize();
    isDragging    = true;

    repaint();
}

void PanelResizer::mouseDrag(const juce::MouseEvent& event)
{
    const juce::Point<int> screenDelta = event.getScreenPosition() - event.getMouseDownScreenPosition();

    const float scale = juce::Component::getApproximateScaleFactorForComponent(this);

    int screenDistance = screenDelta.getX();

    if (dimension == Dimension::Height) {
        screenDistance = screenDelta.getY();
    }

    if (edge == Edge::Left || edge == Edge::Top) {
        screenDistance = -screenDistance;
    }

    const float distance = static_cast<float>(screenDistance) / scale;

    const int draggedSize = dragStartSize + juce::roundToInt(distance);

    dragTo(draggedSize);
}

void PanelResizer::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;

    repaint();
}

void PanelResizer::mouseEnter(const juce::MouseEvent&)
{
    isHovered = true;

    repaint();
}

void PanelResizer::mouseExit(const juce::MouseEvent&)
{
    isHovered = false;

    repaint();
}

void PanelResizer::dragTo(int draggedSize)
{
    panelSize = draggedSize;
    panelSize = shownSize();

    if (panelSize != currentSize() && onResized != nullptr) {
        onResized();
    }
}

int PanelResizer::shownSize() const
{
    return juce::jlimit(limits.getStart(), limits.getEnd(), panelSize);
}

int PanelResizer::currentSize() const
{
    if (dimension == Dimension::Height) {
        return getParentHeight();
    }

    return getParentWidth();
}

juce::Rectangle<float> PanelResizer::lineBounds() const
{
    const juce::Rectangle<float> bounds = getLocalBounds().toFloat();

    float thickness = Theme::borderThickness;

    if (isHovered || isDragging) {
        thickness = activeLineThickness;
    }

    switch (edge) {
        case Edge::Left:   return bounds.withWidth(thickness);
        case Edge::Right:  return bounds.withLeft(bounds.getRight() - thickness);
        case Edge::Top:    return bounds.withHeight(thickness);
        case Edge::Bottom: return bounds.withTop(bounds.getBottom() - thickness);
    }

    return bounds;
}

}
