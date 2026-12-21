#include "CustomLookAndFeel.h"

namespace JuceKitUI
{

static void strokeArrowShaft(juce::Graphics& graphics, const juce::Path& shaft, bool emphasised, float alpha, juce::Colour colour)
{
    float strokeWidth = Theme::arrowShaftThickness;

    if (emphasised) {
        strokeWidth = Theme::arrowShaftHoverThickness;
    }

    graphics.setColour(colour.withAlpha(alpha));
    graphics.strokePath(shaft, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static float measurePathLength(const juce::Path& source)
{
    juce::PathFlatteningIterator measuring(source);
    float                        totalLength = 0.0f;

    while (measuring.next()) {
        const float segmentX = measuring.x2 - measuring.x1;
        const float segmentY = measuring.y2 - measuring.y1;

        totalLength += std::sqrt(segmentX * segmentX + segmentY * segmentY);
    }

    return totalLength;
}

static juce::Path trimPathToLength(const juce::Path& source, const juce::AffineTransform& offset, float targetLength)
{
    juce::PathFlatteningIterator tracing(source, offset);
    juce::Path                   trimmed;
    float                        accumulated = 0.0f;
    bool                         started     = false;

    while (tracing.next()) {
        const float segmentX      = tracing.x2 - tracing.x1;
        const float segmentY      = tracing.y2 - tracing.y1;
        const float segmentLength = std::sqrt(segmentX * segmentX + segmentY * segmentY);

        if (!started) {
            trimmed.startNewSubPath(tracing.x1, tracing.y1);

            started = true;
        }

        if (accumulated + segmentLength >= targetLength) {
            float alongSegment = 0.0f;

            if (segmentLength > 0.0f) {
                alongSegment = (targetLength - accumulated) / segmentLength;
            }

            const float trimmedEndX = tracing.x1 + segmentX * alongSegment;
            const float trimmedEndY = tracing.y1 + segmentY * alongSegment;

            trimmed.lineTo(trimmedEndX, trimmedEndY);

            return trimmed;
        }

        trimmed.lineTo(tracing.x2, tracing.y2);

        accumulated += segmentLength;
    }

    return trimmed;
}

static void drawArrowProgress(juce::Graphics& graphics, const std::vector<ArrowTrail>& trails, const juce::Path& shaft, juce::Point<float> chord)
{
    static constexpr float baseOffset   = 0.0f;
    static constexpr float trailSpacing = Theme::arrowTrailThickness;

    if (trails.empty()) {
        return;
    }

    const float shaftLength = measurePathLength(shaft);

    int drawnCount = 0;

    for (const ArrowTrail& trail : trails) {
        if (trail.progress <= 0.0f) {
            continue;
        }

        const float offsetDistance = baseOffset + static_cast<float>(drawnCount) * trailSpacing;

        const juce::AffineTransform offsetTransform = juce::AffineTransform::translation(-chord.y * offsetDistance, chord.x * offsetDistance);

        juce::Path progressPath;

        if (trail.progress >= 1.0f) {
            progressPath = shaft;
            progressPath.applyTransform(offsetTransform);
        }
        else if (shaftLength > 0.0f) {
            progressPath = trimPathToLength(shaft, offsetTransform, shaftLength * trail.progress);
        }

        if (! progressPath.isEmpty()) {
            const juce::PathStrokeType progressStroke(Theme::arrowTrailThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

            graphics.setColour(trail.colour);

            if (trail.stroke == ArrowTrail::Stroke::Dashed) {
                float dashLengths[] = { 4.0f, 3.0f };
                progressStroke.createDashedStroke(progressPath, progressPath, dashLengths, 2);
                graphics.fillPath(progressPath);
            }
            else {
                graphics.strokePath(progressPath, progressStroke);
            }
        }
        ++drawnCount;
    }
}

static juce::Path buildArrowHeadPath(juce::Point<float> tip, juce::Point<float> direction,
                              float headLength, float headWidth)
{
    const juce::Point<float> base        { tip - direction * headLength };
    const juce::Point<float> side        { -direction.y * headWidth, direction.x * headWidth };
    const juce::Point<float> leftCorner  = base - side;
    const juce::Point<float> rightCorner = base + side;

    juce::Path head;

    head.startNewSubPath(leftCorner);
    head.lineTo(tip);
    head.lineTo(rightCorner);
    head.closeSubPath();

    return head;
}

static void drawArrowHead(juce::Graphics& graphics, juce::Point<float> tip, juce::Point<float> direction,
                          float headLength, float headWidth, float alpha, juce::Colour colour,
                          float thickness, juce::Colour fillColour)
{
    const juce::Path head = buildArrowHeadPath(tip, direction, headLength, headWidth);

    graphics.setColour(fillColour.withAlpha(alpha));
    graphics.fillPath(head);

    graphics.setColour(colour.withAlpha(alpha));
    graphics.strokePath(head, juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static void drawArrowLabel(juce::Graphics& graphics, const ArrowVisual& visual, const Theme& theme)
{
    static constexpr float textW = 60.0f;
    static constexpr float textH = 12.0f;

    if (! visual.showsLabel) {
        return;
    }

    const juce::Point<float> mid = visual.label.centre - visual.origin;

    const float textX = -textW * 0.5f;
    const float textY = -textH;

    const juce::Graphics::ScopedSaveState savedState(graphics);

    graphics.addTransform(juce::AffineTransform::rotation(visual.label.angle).translated(mid.x, mid.y));

    graphics.setFont(theme.font(Theme::FontStyle::Mono, 9.5f));
    graphics.setColour(theme.mutedTextColour);

    graphics.drawText(visual.labelText, textX, textY, textW, textH, juce::Justification::centredBottom, true);
}

static void addRulerTicks(const juce::Path& shaft, float tickSpacing, juce::Path& minorTicks, juce::Path& majorTicks)
{
    juce::PathFlatteningIterator segments(shaft);

    float segmentStart = 0.0f;
    float tickDistance = tickSpacing;

    int tick = 1;

    while (segments.next()) {
        const juce::Line<float> segment(segments.x1, segments.y1, segments.x2, segments.y2);

        const float segmentEnd = segmentStart + segment.getLength();

        while (tickDistance <= segmentEnd) {
            const float alongSegment = tickDistance - segmentStart;

            juce::Path* ticks = &minorTicks;

            float halfLength = Theme::rulerMinorTickHalfLength;

            if (tick % Theme::rulerTicksPerGridSpace == 0) {
                ticks      = &majorTicks;
                halfLength = Theme::rulerMajorTickHalfLength;
            }

            const float otherSideLength = -halfLength;

            const juce::Point<float> tickStart = segment.getPointAlongLine(alongSegment, halfLength);
            const juce::Point<float> tickEnd   = segment.getPointAlongLine(alongSegment, otherSideLength);

            ticks->startNewSubPath(tickStart);
            ticks->lineTo(tickEnd);

            tick         += 1;
            tickDistance  = static_cast<float>(tick) * tickSpacing;
        }

        segmentStart = segmentEnd;
    }
}

static void drawArrowRuler(juce::Graphics& graphics, const juce::Path& shaft, float tickSpacing, juce::Colour rulerColour)
{
    const juce::Colour spineColour = rulerColour.withMultipliedAlpha(Theme::rulerSpineAlpha);

    const juce::PathStrokeType spineStroke    (Theme::rulerSpineThickness);
    const juce::PathStrokeType minorTickStroke(Theme::rulerMinorTickThickness, juce::PathStrokeType::mitered, juce::PathStrokeType::butt);
    const juce::PathStrokeType majorTickStroke(Theme::rulerMajorTickThickness, juce::PathStrokeType::mitered, juce::PathStrokeType::butt);

    juce::Path minorTicks;
    juce::Path majorTicks;

    addRulerTicks(shaft, tickSpacing, minorTicks, majorTicks);

    graphics.setColour(spineColour);
    graphics.strokePath(shaft, spineStroke);

    graphics.setColour(rulerColour);
    graphics.strokePath(minorTicks, minorTickStroke);
    graphics.strokePath(majorTicks, majorTickStroke);
}

static juce::Path drawArrowShaft(juce::Graphics& graphics, const ArrowVisual& visual, float alpha, const Theme& theme)
{
    const float rulerOpacity = visual.rulerOpacity;
    const float tickSpacing  = visual.rulerSpacing / static_cast<float>(Theme::rulerTicksPerGridSpace);
    const float shaftAlpha   = alpha * (1.0f - rulerOpacity);

    const juce::Colour rulerColour = theme.arrowColour.withAlpha(alpha * rulerOpacity);

    juce::Path shaft = visual.shaft;

    if (rulerOpacity > 0.0f) {
        drawArrowRuler(graphics, shaft, tickSpacing, rulerColour);
    }

    if (visual.shaftStyle == ArrowVisual::ShaftStyle::Dashed) {
        juce::PathStrokeType dashStroke(Theme::arrowShaftThickness);

        float dashLengths[] = { 6.0f, 7.0f };

        dashStroke.createDashedStroke(shaft, shaft, dashLengths, 2);
    }

    if (visual.shaftStyle != ArrowVisual::ShaftStyle::Ruler) {
        strokeArrowShaft(graphics, shaft, visual.emphasised, shaftAlpha, theme.arrowColour);
    }

    return shaft;
}

static void drawVisualArrowHead(juce::Graphics& graphics, const ArrowVisual& visual, float alpha, const Theme& theme)
{
    const ArrowGeometry& geometry = visual.geometry;

    const juce::Point<float> headTip = geometry.tip - visual.origin;

    const float filledHeadOutlineThickness = Theme::arrowShaftThickness * 0.5f;

    float headWidth = 4.25f;

    if (visual.emphasised) {
        headWidth = 5.25f;
    }

    if (visual.head == ArrowVisual::HeadStyle::Outlined) {
        drawArrowHead(graphics, headTip, geometry.direction, visual.headLength, headWidth, alpha, theme.arrowHeadColour, Theme::arrowHeadOutlineThickness, theme.canvasColour);
    }
    else {
        drawArrowHead(graphics, headTip, geometry.direction, visual.headLength, headWidth, alpha, theme.arrowHeadColour, filledHeadOutlineThickness, theme.arrowHeadColour);
    }
}

void CustomLookAndFeel::drawArrow(juce::Graphics& graphics, const ArrowVisual& visual)
{
    const ArrowGeometry& geometry = visual.geometry;

    juce::Path shaft;

    float alpha = 1.0f;

    if (! geometry.valid) {
        return;
    }

    if (visual.ghost) {
        alpha = 0.5f;
    }

    shaft = drawArrowShaft(graphics, visual, alpha, *this);

    if (! visual.ghost && ! visual.trails.empty()) {
        drawArrowProgress(graphics, visual.trails, shaft, geometry.chord);
    }

    if (geometry.drawHead) {
        drawVisualArrowHead(graphics, visual, alpha, *this);
    }

    drawArrowLabel(graphics, visual, *this);
}

}
