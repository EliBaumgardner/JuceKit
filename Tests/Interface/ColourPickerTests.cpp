import "JuceKit/JuceInterface.h";
import "JuceKit/Catch2.h";
import JuceKit.Core;

TEST_CASE("showing a colour leaves the saved presets as they were, and storing one makes the slots up to the one clicked", "[colour]")
{
    juce::ValueTree presets { JuceKit::InterfaceIdentifiers::ColourPresets };

    juce::UndoManager undoManager;

    KitUI::ColourPicker picker(presets, undoManager);

    const int pickerHeight = juce::roundToInt(KitUI::ColourPicker::pickerWidth * KitUI::ColourPicker::heightToWidthRatio);
    const int clickedSlot  = 2;

    picker.setSize(KitUI::ColourPicker::pickerWidth, pickerHeight);
    picker.showColour(juce::Colours::red);

    const int slotsAfterShowing = presets.getNumChildren();

    const float slotWidth = static_cast<float>(picker.presetArea.getWidth()) / KitUI::ColourPicker::presetCount;
    const float clickX    = picker.presetArea.getX() + slotWidth * (clickedSlot + 0.5f);
    const float clickY    = static_cast<float>(picker.presetArea.getCentreY());

    const juce::Point<float> insideSlot(clickX, clickY);

    const juce::MouseEvent click(juce::Desktop::getInstance().getMainMouseSource(), insideSlot, juce::ModifierKeys::leftButtonModifier,
                                 juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
                                 juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, &picker, &picker,
                                 juce::Time::getCurrentTime(), insideSlot, juce::Time::getCurrentTime(), 1, false);

    picker.mouseDown(click);

    CHECK(slotsAfterShowing == 0);
    CHECK(presets.getNumChildren() == clickedSlot + 1);
    CHECK(presets.getChild(clickedSlot).hasProperty(JuceKit::InterfaceIdentifiers::PresetColour));
}
