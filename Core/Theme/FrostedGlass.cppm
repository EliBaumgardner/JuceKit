export module JuceKit.Core:FrostedGlass;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    FrostedGlass fills part of a bar or menu with a blurred picture of the component behind it,
    so the canvas shows through as frosted glass. Blurring every frame would slow a drag, so the
    picture is kept until the application sets backdropStale. After a rebuild only the tiles
    whose pixels changed are repainted, so a node moving under one menu does not redraw the others.
    unfrostedArea is the part of the backdrop nothing covers, which is left out of the picture.
*/

export namespace KitUI
{

class FrostedGlass
{
public:

    explicit FrostedGlass(const Theme& theme);

    void draw(juce::Graphics& graphics, juce::Component& surface, juce::Component& backdrop, juce::Rectangle<int> area);

    static constexpr float imageScale = 0.2f;
    static constexpr float blurRadius = 1.5f;

    static constexpr int kernelSize = 2 * static_cast<int>(3.0f * blurRadius + 0.5f) + 1;
    static constexpr int reach      = static_cast<int>(kernelSize / imageScale + 0.5f);
    static constexpr int tileSize   = 4;

    juce::Rectangle<int> unfrostedArea;

    bool backdropStale    = true;
    bool paintingBackdrop = false;

private:

    void rebuildBackdrop(juce::Component& backdrop, juce::Rectangle<int> backdropArea);
    void blur           (juce::Image& frosted);
    void repaintChanges (juce::Component& backdrop, juce::Point<int> backdropOrigin);

    const Theme& theme;

    juce::Image backdropImage;
    juce::Image shownBackdrop;
};

}
