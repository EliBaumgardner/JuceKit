#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <utility>
#include <vector>
#include "Icon.h"
#include "Theme.h"
#include "Visuals.h"

/*
    The drawing code for every surface of the interface: the canvas and its nodes and arrows,
    buttons, menus, sliders and panes, all in the colours and sizes of the theme. Components hand
    it a plain record of what to draw and it paints it.

    Its costly results are kept between paints: node shadows as images copied onto whole screen
    pixels, and the frosted glass of the bars as a blurred small copy of the canvas, rebuilt only
    when the canvas under it has changed, and enlarged once into screen-sized copies that each
    paint lays down unchanged. One instance is installed on the editor and runs on the message
    thread.
*/

namespace JuceKitUI
{

class FileLabel;

class IconButton;

class ValueSlider;

struct ButtonState;

class CustomLookAndFeel : public juce::LookAndFeel_V4, public Theme
{
public:

    CustomLookAndFeel();

    void applyThemeColour(juce::Colour themeColour);

    static CustomLookAndFeel& get(const juce::Component& component)
    {
        return static_cast<CustomLookAndFeel&>(component.getLookAndFeel());
    }

    void drawPopupMenuBackgroundWithOptions(juce::Graphics& graphics, int width, int height, const juce::PopupMenu::Options& options) override;
    void drawResizableFrame                (juce::Graphics& graphics, int width, int height, const juce::BorderSize<int>& border) override;
    void getIdealPopupMenuItemSize         (const juce::String& text, bool isSeparator, int standardMenuItemHeight, int& idealWidth, int& idealHeight) override;

    void drawPopupMenuItem(juce::Graphics& graphics, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText, const juce::Drawable* icon,
                           const juce::Colour* textColourToUse) override;

    void drawScrollbar(juce::Graphics& graphics, juce::ScrollBar& scrollBar, int x, int y, int width, int height, bool isScrollbarVertical,
                       int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;

    void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& graphics, const juce::Path& path, juce::Image& cachedShadow) override;

    virtual void drawCanvas      (juce::Graphics& graphics, const CanvasGrid& grid);
    virtual void drawPane        (juce::Graphics& graphics, juce::Rectangle<float> bounds);
    virtual void drawDialog      (juce::Graphics& graphics, juce::Rectangle<float> area, juce::Rectangle<float> box);

    virtual void drawFrostedGlass(juce::Graphics& graphics, juce::Component& surface, juce::Component& backdrop, juce::Rectangle<int> area);
    void blurFrostedImage        (juce::Image& frosted);
    void repaintFrostChanges     (juce::Component& backdrop, juce::Point<int> backdropOrigin);

    virtual void drawCircleNode (juce::Graphics& graphics, const NodeVisual& visual);
    virtual void drawSquareNode (juce::Graphics& graphics, const NodeVisual& visual);
    virtual void drawRaisedPanel(juce::Graphics& graphics, juce::Rectangle<float> bounds);
    virtual void drawArrow      (juce::Graphics& graphics, const ArrowVisual& visual);

    virtual void drawIcon(juce::Graphics& graphics, juce::Rectangle<float> bounds, const Icon& icon, const ButtonState& state);

    virtual void drawArrowButton(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);

    virtual void drawStrokeSymbol(juce::Graphics& graphics, juce::Rectangle<float> bounds, const std::vector<SymbolStroke>& strokes);
    virtual void drawSymbolMark  (juce::Graphics& graphics, juce::Rectangle<float> bounds, SymbolMark mark, const std::vector<SymbolStroke>& strokes);

    virtual void drawTextButton(juce::Graphics& graphics, const IconButton& button);
    virtual void drawDotToggle (juce::Graphics& graphics, const IconButton& button);
    virtual void drawCodeButton(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state, float fontHeight = labelFontHeight);

    virtual void drawIncrementIcon(juce::Graphics& graphics, juce::Rectangle<float> bounds, bool pointsUp);

    virtual void drawValueSlider(juce::Graphics& graphics, const ValueSlider& slider);
    virtual void drawFileLabel  (juce::Graphics& graphics, const FileLabel& fileLabel);

    int getPopupMenuBorderSize  () override;
    int getDefaultScrollbarWidth() override;

    int dotToggleWidth(const juce::String& text) const;

    juce::Font getPopupMenuFont() override;

    juce::CaretComponent* createCaretComponent(juce::Component* keyFocusOwner) override;

    virtual juce::Rectangle<float> drawButtonTile(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);

    juce::Colour pressableButtonColour(const ButtonState& state) const;

    static juce::Rectangle<float> getNodeCircleBounds(juce::Rectangle<float> componentBounds);

    static juce::AffineTransform transformToTopLevel(const juce::Component& component);

    juce::Rectangle<int> unfrostedArea;
    juce::MouseCursor    pencilCursor;
    juce::MouseCursor    eraserCursor;
    bool                 frostedBackdropStale = true;

private:

    void paintNodeShadow      (juce::Graphics& graphics, juce::Rectangle<float> shapeBounds, const juce::AffineTransform& toTopLevel);
    void rebuildFrostedBackdrop(juce::Component& backdrop, juce::Rectangle<int> backdropArea);

    static constexpr size_t nodeShadowCacheLimit = 32;

    std::map<std::pair<float, float>, juce::Image> nodeShadows;

    juce::Image frostedBackdrop;
    juce::Image shownFrostedBackdrop;

    bool paintingFrostedBackdrop = false;
};

}
