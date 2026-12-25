export module JuceKit.Core:CustomLookAndFeel;

import "JuceKit/JuceInterface.h";
import std;

import :FrostedGlass;
import :Icon;
import :SymbolStroke;
import :Theme;
import :Visuals;

/*
    CustomLookAndFeel draws KitUI controls and graph components using one theme. A control hands
    it a record of what to draw, such as a button's state or a node's shape and colours, so the
    drawing code reads neither a control nor the application's document. Set one as the
    window's look-and-feel before any child calls get. That function treats the look-and-feel
    JUCE gives the component as a CustomLookAndFeel, and a debug build stops there when a
    component asks before any ancestor has one.
*/

export namespace KitUI
{

class CustomLookAndFeel : public juce::LookAndFeel_V4, public Theme
{
public:

    CustomLookAndFeel();

    void applyThemeColour(juce::Colour themeColour);

    static CustomLookAndFeel& get(const juce::Component& component)
    {
        juce::LookAndFeel& installed = component.getLookAndFeel();

        jassert(dynamic_cast<CustomLookAndFeel*>(&installed) != nullptr);

        return static_cast<CustomLookAndFeel&>(installed);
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

    virtual void drawCanvas(juce::Graphics& graphics, const CanvasGrid& grid);
    virtual void drawPane  (juce::Graphics& graphics, juce::Rectangle<float> bounds);
    virtual void drawDialog(juce::Graphics& graphics, juce::Rectangle<float> area, juce::Rectangle<float> box);

    virtual void drawCircleNode (juce::Graphics& graphics, const NodeVisual& visual);
    virtual void drawSquareNode (juce::Graphics& graphics, const NodeVisual& visual);
    virtual void drawRaisedPanel(juce::Graphics& graphics, juce::Rectangle<float> bounds);
    virtual void drawArrow      (juce::Graphics& graphics, const ArrowVisual& visual);

    virtual void drawIcon(juce::Graphics& graphics, juce::Rectangle<float> bounds, const Icon& icon, const ButtonState& state);

    virtual void drawArrowButton(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);

    virtual void drawStrokeSymbol(juce::Graphics& graphics, juce::Rectangle<float> bounds, const std::vector<JuceKit::SymbolStroke>& strokes);
    virtual void drawSymbolMark  (juce::Graphics& graphics, juce::Rectangle<float> bounds, SymbolMark mark, const std::vector<JuceKit::SymbolStroke>& strokes);

    virtual void drawTextButton(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);
    virtual void drawDotToggle (juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);
    virtual void drawCodeButton(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state, float fontHeight = labelFontHeight);

    virtual void drawIncrementIcon(juce::Graphics& graphics, juce::Rectangle<float> bounds, bool pointsUp);

    virtual void drawValueSlider(juce::Graphics& graphics, const SliderVisual& visual);
    virtual void drawFileLabel  (juce::Graphics& graphics, const FileLabelVisual& visual);

    int getPopupMenuBorderSize  () override;
    int getDefaultScrollbarWidth() override;

    int dotToggleWidth(const juce::String& text) const;

    juce::Font getPopupMenuFont() override;

    juce::CaretComponent* createCaretComponent(juce::Component* keyFocusOwner) override;

    virtual juce::Rectangle<float> drawButtonTile(juce::Graphics& graphics, juce::Rectangle<float> bounds, const ButtonState& state);

    juce::Colour pressableButtonColour(const ButtonState& state) const;

    static juce::Rectangle<float> getNodeCircleBounds(juce::Rectangle<float> componentBounds);

    static juce::AffineTransform transformToTopLevel(const juce::Component& component);

    FrostedGlass frostedGlass { *this };

private:

    void paintNodeShadow(juce::Graphics& graphics, juce::Rectangle<float> shapeBounds, const juce::AffineTransform& toTopLevel);

    static constexpr size_t nodeShadowCacheLimit = 32;

    std::map<std::pair<float, float>, juce::Image> nodeShadows;
};

}
