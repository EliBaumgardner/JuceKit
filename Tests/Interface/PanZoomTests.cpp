import "JuceKit/Catch2.h";
import "JuceKit/JuceInterface.h";
import JuceKit.Core;
import std;

TEST_CASE("a wheel move pans the canvas the way it moves a list, whether or not the system reverses scrolling, and zooms by the way the wheel was turned", "[jucekit][canvas]")
{
    constexpr float minimumZoom = 0.1f;
    constexpr float maximumZoom = 10.0f;
    constexpr float wheelStep   = 0.2f;

    KitUI::PanZoom plain(minimumZoom, maximumZoom);
    KitUI::PanZoom reversed(minimumZoom, maximumZoom);
    KitUI::PanZoom zoomedPlain(minimumZoom, maximumZoom);
    KitUI::PanZoom zoomedReversed(minimumZoom, maximumZoom);

    const juce::Point<float> pivot { 0.0f, 0.0f };

    const juce::MouseWheelDetails plainWheel    { .deltaX = wheelStep, .deltaY = wheelStep, .isReversed = false, .isSmooth = false, .isInertial = false };
    const juce::MouseWheelDetails reversedWheel { .deltaX = wheelStep, .deltaY = wheelStep, .isReversed = true, .isSmooth = false, .isInertial = false };
    const juce::MouseWheelDetails turnedBack    { .deltaX = 0.0f, .deltaY = -wheelStep, .isReversed = true, .isSmooth = false, .isInertial = false };

    const float pannedDistance = wheelStep * KitUI::PanZoom::wheelScrollDistance;

    plain.scroll(plainWheel, false, pivot);
    reversed.scroll(reversedWheel, false, pivot);

    zoomedPlain.scroll(plainWheel, true, pivot);
    zoomedReversed.scroll(turnedBack, true, pivot);

    CHECK(plain.translation.y == Catch::Approx(pannedDistance));
    CHECK(plain.translation.x == Catch::Approx(pannedDistance));
    CHECK(reversed.translation.y == Catch::Approx(pannedDistance));
    CHECK(zoomedPlain.zoom > 1.0f);
    CHECK(zoomedReversed.zoom == Catch::Approx(zoomedPlain.zoom));
}
