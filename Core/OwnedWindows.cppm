export module JuceKit.Core:OwnedWindows;

import "JuceKit/JuceInterface.h";
import std;

import :PopupWindow;

/*
    OwnedWindows keeps a popup in front of the window that opened it. On macOS it asks the window
    system to attach the popup as a child of that window. Closing or replacing the popup removes
    the attachment so the original window no longer controls the old popup.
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
