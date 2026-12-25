export module JuceKit.Core:OwnedWindows;

import "JuceKit/JuceInterface.h";
import std;

import :PopupWindow;

/*
    OwnedWindows keeps a popup in front of the particular window that opened it. On macOS it
    attaches the popup as a child window and releases that relationship when the popup is replaced
    or closed.
*/

export namespace KitUI
{

namespace OwnedWindows
{

void show   (KitUI::PopupWindowLauncher& launcher, juce::Component& origin);
void show   (KitUI::PopupWindowLauncher& launcher, juce::Component& origin, const KitUI::PopupWindowLauncher::ContentFactory& factory);
void release(KitUI::PopupWindowLauncher& launcher);

void keepInFront(juce::Component& window, juce::Component& owner);
void release    (juce::Component& window);

}

}
