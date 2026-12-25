export module JuceKit.Core:Bar;

import "JuceKit/JuceInterface.h";
import std;

import :IconButton;
import :Theme;

/*
    Bar places controls along the edge of a panel or window. It groups related buttons and can
    attach groups to opposite ends. Extra space then opens between the groups as the window grows,
    keeping the buttons within each group together. layoutLength tells the containing view how
    much room to reserve.
*/

export namespace KitUI
{

class Bar : public juce::Component
{
public:

    struct Item;
    struct Layout;

    enum class Orientation;

    using Group = std::vector<Item>;

    Bar(Orientation orientation, float contentInsetRatio);
    Bar(juce::Component& backdrop, Orientation orientation, float contentInsetRatio);

    void paint(juce::Graphics& graphics) final;

    enum class Orientation { Horizontal, Vertical };
    enum class Surface     { Solid, Frosted, Flat };
    enum class MarkerEdge  { Left, Right };

    struct Item
    {
        juce::Component* component;

        int length;
        int spaceAfter = 0;
    };

    struct Layout
    {
        std::vector<Group> start;
        std::vector<Group> end;

        int startPadding = edgePadding;
        int endPadding   = edgePadding;
        int itemGap      = relatedItemSpace;
        int sideGap      = groupSeparation;
    };

    static constexpr int contentSpacing     = 12;
    static constexpr int unrelatedItemSpace = 6;

    Surface surface = Surface::Solid;

protected:

    virtual void paintOverBar(juce::Graphics& graphics) {}

    void placeLayout(const Layout& layout);

    int layoutLength(const Layout& layout) const;

    juce::Rectangle<int> getContentBounds() const;

    std::vector<const IconButton*> markedIcons;

    MarkerEdge markerEdge = MarkerEdge::Left;

private:

    void paintDividers(juce::Graphics& graphics) const;
    void paintMarkers (juce::Graphics& graphics) const;

    void placeGroups(const std::vector<Group>& groups, int start, int itemGap);

    static int groupLength(const Group& group, int itemGap);
    static int sideLength (const std::vector<Group>& groups, int itemGap);

    static constexpr int edgePadding      = 6;
    static constexpr int groupPadding     = 6;
    static constexpr int relatedItemSpace = 2;
    static constexpr int dividerThickness = 1;
    static constexpr int groupSeparation  = groupPadding * 2 + dividerThickness;

    static constexpr float dividerLengthRatio = 0.6f;
    static constexpr float markerInsetRatio   = 0.22f;

    Orientation      orientation;
    float            contentInsetRatio;
    juce::Component* backdrop = nullptr;

    std::vector<int> dividerPositions;
};

}
