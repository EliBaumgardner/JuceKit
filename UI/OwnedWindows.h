#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <UI/PopupWindow.h>

/*
    Keeps pop-up windows in front of the window containing their owner. On macOS a pop-up
    attaches as a native child until it closes or its launcher releases it. Other platforms
    use the launcher's usual window ordering.
*/

namespace JuceKitUI
{

namespace OwnedWindows
{

void show   (JuceKitUI::PopupWindowLauncher& launcher, juce::Component& origin);
void show   (JuceKitUI::PopupWindowLauncher& launcher, juce::Component& origin, const JuceKitUI::PopupWindowLauncher::ContentFactory& factory);
void release(JuceKitUI::PopupWindowLauncher& launcher);

void keepInFront(juce::Component& window, juce::Component& owner);
void release    (juce::Component& window);

}

}
