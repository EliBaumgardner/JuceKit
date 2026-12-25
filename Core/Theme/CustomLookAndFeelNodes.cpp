module JuceKit.Core;

import "JuceKit/JuceInterface.h";

namespace KitUI
{

void CustomLookAndFeel::drawCircleNode(juce::Graphics& graphics, const NodeVisual& visual)
{
    auto circleBounds    = getNodeCircleBounds(visual.bounds);
    auto circleFill      = circleBounds.reduced(0.5f);
    auto circleSelect    = circleBounds.expanded(selectionRingGap + selectionRingWidth * 0.5f);
    auto circleOuterRing = circleFill.expanded(outerRingWidth * 0.5f);
    auto circleOutline   = circleBounds.expanded(outlineRingGap + outlineRingWidth * 0.5f);

    juce::Colour fill    = visual.colour;
    juce::Colour outline = borderStrongColour;

    if (visual.isHovered) {
        fill    = fill.brighter(hoverFillBrightness);
        outline = hoverRingColour;
    }

    if (! visual.highlights.empty()) {
        fill = fill.interpolatedWith(visual.highlights.begin()->second, highlightTintAmount);
    }

    paintNodeShadow(graphics, circleBounds, visual.toTopLevel);

    graphics.setColour(fill);
    graphics.fillEllipse(circleFill);

    graphics.setColour(outline);
    graphics.drawEllipse(circleFill, borderThickness);

    if (visual.hasInnerRim) {
        graphics.setColour(visual.colour.brighter(0.35f));
        graphics.drawEllipse(circleFill.reduced(innerRimInset), innerRimWidth);
    }

    if (visual.hasOuterRing) {
        graphics.setColour(visual.outerRingColour);
        graphics.drawEllipse(circleOuterRing, outerRingWidth);
    }

    float ringInset = highlightRingWidth * 0.5f;

    for (const auto& highlight : visual.highlights) {
        graphics.setColour(highlight.second);
        graphics.drawEllipse(circleFill.reduced(ringInset), highlightRingWidth);

        ringInset += highlightRingSpacing;
    }

    if (visual.isSelected) {
        graphics.setColour(selectionRingColour);
        graphics.drawEllipse(circleSelect, selectionRingWidth);
    }

    if (visual.isOutlined) {
        graphics.setColour(outlineRingColour);
        graphics.drawEllipse(circleOutline, outlineRingWidth);
    }
}

void CustomLookAndFeel::drawSquareNode(juce::Graphics& graphics, const NodeVisual& visual)
{
    auto squareBounds = visual.bounds;
    auto squareFill   = squareBounds.reduced(0.5f);
    auto squareSelect = squareBounds.expanded(selectionRingGap + selectionRingWidth * 0.5f);

    const float cornerRadius       = squareBounds.getWidth() * squareNodeCornerRatio;
    const float selectCornerRadius = cornerRadius + selectionRingGap;

    juce::Colour fill    = visual.colour;
    juce::Colour outline = borderStrongColour;

    if (visual.isHovered) {
        fill    = fill.brighter(hoverFillBrightness);
        outline = hoverRingColour;
    }

    if (! visual.highlights.empty()) {
        fill = fill.interpolatedWith(visual.highlights.begin()->second, highlightTintAmount);
    }

    paintNodeShadow(graphics, squareBounds, visual.toTopLevel);

    graphics.setColour(fill);
    graphics.fillRoundedRectangle(squareFill, cornerRadius);

    graphics.setColour(outline);
    graphics.drawRoundedRectangle(squareFill, cornerRadius, borderThickness);

    float ringInset = highlightRingWidth * 0.5f;

    for (const auto& highlight : visual.highlights) {
        const float ringCornerRadius = juce::jmax(0.0f, cornerRadius - ringInset);

        graphics.setColour(highlight.second);
        graphics.drawRoundedRectangle(squareFill.reduced(ringInset), ringCornerRadius, highlightRingWidth);

        ringInset += highlightRingSpacing;
    }

    if (visual.isSelected) {
        graphics.setColour(selectionRingColour);
        graphics.drawRoundedRectangle(squareSelect, selectCornerRadius, selectionRingWidth);
    }
}

void CustomLookAndFeel::drawRaisedPanel(juce::Graphics& graphics, juce::Rectangle<float> bounds)
{
    const auto area = bounds.reduced(borderThickness * 0.5f);

    graphics.setColour(raisedColour);
    graphics.fillRoundedRectangle(area, paneCornerRadius);

    graphics.setColour(borderStrongColour);
    graphics.drawRoundedRectangle(area, paneCornerRadius, borderThickness);
}

juce::Rectangle<float> CustomLookAndFeel::getNodeCircleBounds(juce::Rectangle<float> componentBounds)
{
    float diameter = componentBounds.getWidth() - nodeCirclePad - nodeShadowOffsetX - nodeShadowBlur;
    return juce::Rectangle<float>(diameter, diameter)
               .withPosition(componentBounds.getX() + nodeCirclePad, componentBounds.getY() + nodeCirclePad);
}

juce::AffineTransform CustomLookAndFeel::transformToTopLevel(const juce::Component& component)
{
    const juce::Component* const topLevel = component.getTopLevelComponent();

    const juce::Point<float> origin = topLevel->getLocalPoint(&component, juce::Point<float>(0.0f, 0.0f));
    const juce::Point<float> xUnit  = topLevel->getLocalPoint(&component, juce::Point<float>(1.0f, 0.0f));
    const juce::Point<float> yUnit  = topLevel->getLocalPoint(&component, juce::Point<float>(0.0f, 1.0f));

    return juce::AffineTransform::fromTargetPoints(origin.x, origin.y, xUnit.x, xUnit.y, yUnit.x, yUnit.y);
}

static juce::Image renderNodeShadow(float innerRadius, float outerRadius, float pixelScale)
{
    const float shadowDiameter = outerRadius * 2.0f;
    const float pixelDiameter  = shadowDiameter * pixelScale;
    const float rimPosition    = innerRadius / outerRadius;
    const float rimAlpha       = Theme::nodeShadowAlpha * Theme::nodeShadowRimAlphaRatio;

    const int imageSize = static_cast<int>(std::ceil(pixelDiameter));

    const juce::Colour centreColour = juce::Colours::black.withAlpha(Theme::nodeShadowAlpha);
    const juce::Colour rimColour    = juce::Colours::black.withAlpha(rimAlpha);

    juce::Image shadow(juce::Image::ARGB, imageSize, imageSize, true);

    juce::Graphics shadowGraphics(shadow);

    juce::ColourGradient gradient(centreColour, outerRadius, outerRadius, juce::Colours::transparentBlack, shadowDiameter, outerRadius, true);

    gradient.addColour(rimPosition, rimColour);

    shadowGraphics.addTransform(juce::AffineTransform::scale(pixelScale));
    shadowGraphics.setGradientFill(gradient);
    shadowGraphics.fillEllipse(0.0f, 0.0f, shadowDiameter, shadowDiameter);

    return shadow;
}

void CustomLookAndFeel::paintNodeShadow(juce::Graphics& graphics, juce::Rectangle<float> shapeBounds, const juce::AffineTransform& toTopLevel)
{
    const float innerRadius    = shapeBounds.getWidth() * 0.5f;
    const float outerRadius    = innerRadius + nodeShadowBlur;
    const float shadowDiameter = outerRadius * 2.0f;
    const float pixelScale     = graphics.getInternalContext().getPhysicalPixelScaleFactor();
    const float nodeScale      = std::sqrt(std::abs(toTopLevel.getDeterminant()));

    const juce::Point<float> shadowOffset { nodeShadowOffsetX, nodeShadowOffsetY };
    const juce::Point<float> shadowCentre = shapeBounds.getCentre() + shadowOffset;

    const juce::Rectangle<float> shadowBounds = juce::Rectangle<float>(shadowDiameter, shadowDiameter).withCentre(shadowCentre);

    const juce::AffineTransform toDevice = toTopLevel.scaled(pixelScale / nodeScale);

    const juce::Point<float> deviceCorner = shadowBounds.getTopLeft().transformedBy(toDevice);
    const juce::Point<float> pixelCorner { std::round(deviceCorner.x), std::round(deviceCorner.y) };

    const juce::AffineTransform shadowToNode = juce::AffineTransform::translation(pixelCorner).followedBy(toDevice.inverted());

    const std::pair<float, float> shadowKey { shapeBounds.getWidth(), pixelScale };

    juce::Graphics::ScopedSaveState savedState(graphics);

    if (! nodeShadows.contains(shadowKey) && nodeShadows.size() >= nodeShadowCacheLimit) {
        nodeShadows.clear();
    }

    juce::Image& shadow = nodeShadows[shadowKey];

    if (! shadow.isValid()) {
        shadow = renderNodeShadow(innerRadius, outerRadius, pixelScale);
    }

    if (frostedGlass.paintingBackdrop) {
        graphics.drawImage(shadow, shadowBounds);

        return;
    }

    graphics.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    graphics.drawImageTransformed(shadow, shadowToNode);
}

}
