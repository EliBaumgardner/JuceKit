export module JuceKit.Core:FrostedGlass;

import "JuceKit/JuceInterface.h";
import std;

import :Theme;

/*
    FrostedGlass draws the blurred background visible through a bar or menu. It reuses the image
    until the application marks the scene behind it as changed. After rebuilding the image it
    repaints only the parts that differ, so dragging a node under one menu need not redraw every
    menu.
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
