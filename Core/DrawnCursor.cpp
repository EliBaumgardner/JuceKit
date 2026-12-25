module JuceKit.Core;

namespace KitUI
{

juce::MouseCursor drawnCursor(int size, const std::function<void(juce::Graphics&, juce::Rectangle<int>)>& draw)
{
    const int hotspot = size / 2;

    juce::Image image(juce::Image::ARGB, size, size, true);

    juce::Graphics graphics(image);

    graphics.setColour(juce::Colours::black);

    draw(graphics, image.getBounds());

    return juce::MouseCursor(image, hotspot, hotspot);
}

}
