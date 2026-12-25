export module JuceKit.Core:ArrowAnimation;

import "JuceKit/JuceInterface.h";
import std;

/*
    ArrowAnimation tracks an arrow as its tip moves into place on a node. The ruler showing the
    arrow's length may still be fading when the tip arrives. advance tells the canvas to keep
    updating the display until the movement, fading and any extra animation have all finished.
*/

export namespace KitUI
{

class ArrowAnimation
{
public:

    bool advance(double frameSec, bool otherRunning);

    static constexpr float snapSpringRateHz    = 60.0f;
    static constexpr float snapSpringStiffness = 0.20f;
    static constexpr float snapSpringDamping   = 0.30f;
    static constexpr float snapSettledEpsilon  = 0.001f;
    static constexpr float hoverFadePerSecond  = 4.8f;
    static constexpr float hoverFadeEpsilon    = 0.001f;
    static constexpr float rulerFadePerSecond  = 8.0f;
    static constexpr float rulerFadeStartGap   = 0.02f;

    float snapProgress = 1.0f;
    float snapVelocity = 0.0f;

    float alpha       = 1.0f;
    float alphaTarget = 1.0f;

    float rulerFade = 0.0f;

    double lastFrameSec = 0.0;

private:

    bool advanceSnap (float elapsedSec);
    bool advanceHover(float elapsedSec);

    bool snapSettled();
};

}
