export module JuceKit.Core:PanelResizer;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    PanelResizer turns a drag on a panel edge into a width or height within the limits set by the
    surrounding view. The view can temporarily show less than the chosen size when space is tight
    and restore that size when the window grows.
*/

export namespace KitUI
{

class PanelResizer : public juce::Component, public juce::SettableTooltipClient
{
public:

    enum class Edge;

    explicit PanelResizer(Edge edge);

    void paint(juce::Graphics& graphics) override;

    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp   (const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

    void dragTo(int draggedSize);

    int shownSize() const;

    enum class Edge { Left, Right, Top, Bottom };
    enum class Grip { Handle, Line };

    static constexpr int thickness = static_cast<int>(Theme::barHeight * Theme::resizerThicknessRatio + 0.5f);

    std::function<void()> onResized;

    Grip grip = Grip::Handle;

    int panelSize = 0;

    juce::Range<int> limits { 0, std::numeric_limits<int>::max() };

private:

    int currentSize() const;

    juce::Rectangle<float> lineBounds() const;

    enum class Dimension { Width, Height };

    static constexpr float activeLineThickness = 2.0f;

    const Edge edge;

    Dimension dimension = Dimension::Width;

    int dragStartSize = 0;

    bool isHovered  = false;
    bool isDragging = false;
};

}
