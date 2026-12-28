module JuceKit.Core;

import "JuceKit/JuceInterface.h";
import "KitUIFonts.h";

namespace KitUI
{

CustomLookAndFeel::CustomLookAndFeel()
{
    regularTypeface  = juce::Typeface::createSystemTypefaceFor(KitUIFonts::GeistRegular_ttf, KitUIFonts::GeistRegular_ttfSize);
    semiBoldTypeface = juce::Typeface::createSystemTypefaceFor(KitUIFonts::GeistSemiBold_ttf, KitUIFonts::GeistSemiBold_ttfSize);
    monoTypeface     = juce::Typeface::createSystemTypefaceFor(KitUIFonts::GeistMonoRegular_ttf, KitUIFonts::GeistMonoRegular_ttfSize);

    applyThemeColour(accentColour);
}

void CustomLookAndFeel::applyThemeColour(juce::Colour themeColour)
{
    recolour(themeColour);

    setColour(juce::PopupMenu::backgroundColourId,            juce::Colours::transparentBlack);
    setColour(juce::PopupMenu::textColourId,                  popupMenuTextColour);
    setColour(juce::PopupMenu::headerTextColourId,            popupMenuTextColour);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, popupMenuHighlightColour);
    setColour(juce::PopupMenu::highlightedTextColourId,       popupMenuHighlightTextColour);
    setColour(juce::CaretComponent::caretColourId,            accentColour);
    setColour(juce::TextEditor::highlightColourId,            accentSoftColour);
    setColour(juce::TextEditor::highlightedTextColourId,      textColour);
    setColour(juce::TooltipWindow::backgroundColourId,        raisedColour);
    setColour(juce::TooltipWindow::textColourId,              textColour);
    setColour(juce::TooltipWindow::outlineColourId,           juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId,                      captionColour);
    setColour(juce::TextEditor::textColourId,                 textColour);
    setColour(juce::CodeEditorComponent::backgroundColourId,  surfaceColour);
    setColour(juce::CodeEditorComponent::defaultTextColourId, textColour);
    setColour(juce::CodeEditorComponent::highlightColourId,   accentColour.withAlpha(codeSelectionAlpha));
    setColour(juce::CodeEditorComponent::lineNumberTextId,    lineNumberColour);
}

CustomLookAndFeel& CustomLookAndFeel::get(const juce::Component& component)
{
    auto* const installed = dynamic_cast<CustomLookAndFeel*>(&component.getLookAndFeel());

    jassert(installed != nullptr);

    if (installed == nullptr) {
        static CustomLookAndFeel fallback;

        return fallback;
    }

    return *installed;
}

void CustomLookAndFeel::drawScrollbar(juce::Graphics& graphics, juce::ScrollBar&, int x, int y, int width, int height,
                                      bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                                      bool isMouseOver, bool isMouseDown)
{
    graphics.setColour(scrollBarTrackColour);
    graphics.fillRect(juce::Rectangle<int>(x, y, width, height));

    if (thumbSize <= 0) {
        return;
    }

    juce::Rectangle<int> thumb(thumbStartPosition, y, thumbSize, height);

    if (isScrollbarVertical) {
        thumb = juce::Rectangle<int>(x, thumbStartPosition, width, thumbSize);
    }

    graphics.setColour(scrollBarThumbColour);

    if (isMouseOver || isMouseDown) {
        graphics.setColour(scrollBarThumbHoverColour);
    }

    graphics.fillRoundedRectangle(thumb.toFloat().reduced(scrollBarThumbInset), scrollBarCornerRadius);
}

void CustomLookAndFeel::drawCanvas(juce::Graphics& graphics, const CanvasGrid& grid)
{
    const float                     spacing = grid.spacing;
    const auto                      bounds  = grid.bounds.transformedBy(grid.modelTransform);
    const auto                      visible = graphics.getClipBounds().toFloat().transformedBy(grid.modelTransform).expanded(gridDotDiameter).getIntersection(bounds);
    const auto                      dot     = juce::Rectangle<float>(gridDotDiameter, gridDotDiameter);
    float                           originX = bounds.getCentreX();
    float                           originY = bounds.getCentreY();
    juce::Graphics::ScopedSaveState savedState(graphics);

    graphics.fillAll(canvasColour);

    if (!grid.visible || spacing < 15.0f) {
        return;
    }

    graphics.addTransform(grid.viewTransform);

    if (grid.originSet) {
        originX = grid.origin.x;
        originY = grid.origin.y;
    }

    const float firstX = originX - std::ceil((originX - visible.getX()) / spacing) * spacing;
    const float firstY = originY - std::ceil((originY - visible.getY()) / spacing) * spacing;

    graphics.setColour(gridColour);

    for (float dotX = firstX; dotX <= visible.getRight(); dotX += spacing) {
        for (float dotY = firstY; dotY <= visible.getBottom(); dotY += spacing) {
            graphics.fillEllipse(dot.withCentre({ dotX, dotY }));
        }
    }
}

void CustomLookAndFeel::drawPane(juce::Graphics& graphics, juce::Rectangle<float> bounds)
{
    const auto area = bounds.reduced(borderThickness * 0.5f);

    graphics.setColour(surfaceColour);
    graphics.fillRoundedRectangle(area, groupCornerRadius);

    graphics.setColour(borderColour);
    graphics.drawRoundedRectangle(area, groupCornerRadius, borderThickness);
}

void CustomLookAndFeel::drawDialog(juce::Graphics& graphics, juce::Rectangle<float> area, juce::Rectangle<float> box)
{
    const juce::Colour shadowColour = dropShadowColour.withAlpha(callOutShadowAlpha);

    const juce::DropShadow shadow(shadowColour, callOutShadowRadius, {});

    juce::Path outline;

    outline.addRoundedRectangle(box, paneCornerRadius);

    graphics.setColour(dialogScrimColour);
    graphics.fillRect(area);

    shadow.drawForPath(graphics, outline);

    graphics.setColour(popupMenuColour);
    graphics.fillPath(outline);

    graphics.setColour(popupMenuBorderColour);
    graphics.strokePath(outline, juce::PathStrokeType(popupMenuBorderThickness));
}

int CustomLookAndFeel::getDefaultScrollbarWidth()
{
    return scrollBarThickness;
}

juce::CaretComponent* CustomLookAndFeel::createCaretComponent(juce::Component* keyFocusOwner)
{
    auto caret = std::make_unique<CustomTextCaret>(keyFocusOwner);
    caret->caretWidth = 1.0f;
    return caret.release();
}

}
