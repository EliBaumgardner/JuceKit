module JuceKit.Core;

namespace KitUI
{

ValueSlider::ValueSlider()
{
    setRepaintsOnMouseActivity(true);
}

void ValueSlider::paint(juce::Graphics& graphics)
{
    const double value = range.snapToLegalValue(static_cast<double>(boundValue.getValue()));

    SliderVisual visual;

    visual.bounds     = getLocalBounds().toFloat();
    visual.label      = label;
    visual.suffix     = suffix;
    visual.value      = value;
    visual.proportion = static_cast<float>(range.convertTo0to1(value));
    visual.isActive   = isMouseOverOrDragging();

    CustomLookAndFeel::get(*this).drawValueSlider(graphics, visual);
}

void ValueSlider::mouseDown(const juce::MouseEvent& event)
{
    const auto  track      = getLocalBounds().toFloat().reduced(Theme::popupMenuItemInset, Theme::popupMenuItemGap);
    const float proportion = juce::jlimit(0.0f, 1.0f, (event.position.x - track.getX()) / juce::jmax(1.0f, track.getWidth()));

    boundValue.setValue(range.snapToLegalValue(range.convertFrom0to1(proportion)));

    repaint();

    if (onValueChange) {
        onValueChange();
    }
}

void ValueSlider::mouseDrag(const juce::MouseEvent& event)
{
    const auto  track      = getLocalBounds().toFloat().reduced(Theme::popupMenuItemInset, Theme::popupMenuItemGap);
    const float proportion = juce::jlimit(0.0f, 1.0f, (event.position.x - track.getX()) / juce::jmax(1.0f, track.getWidth()));
    const auto  dragged    = range.snapToLegalValue(range.convertFrom0to1(proportion));

    if (dragged == static_cast<double>(boundValue.getValue())) {
        return;
    }

    boundValue.setValue(dragged);

    repaint();

    if (onValueChange) {
        onValueChange();
    }
}

}
