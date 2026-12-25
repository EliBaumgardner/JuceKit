module JuceKit.Core;

import "JuceKit/JuceInterface.h";
import "JuceKit/NativeWindows.h";

namespace KitUI
{

static void attach(KitUI::PopupWindowLauncher& launcher, juce::Component& origin)
{
    if (launcher.window == nullptr) {
        return;
    }

    OwnedWindows::keepInFront(*launcher.window, origin);

    launcher.window->onClosed = [&launcher, closed = launcher.onClosed]() {
        OwnedWindows::release(launcher);

        if (closed) {
            closed();
        }
    };
}

void OwnedWindows::show(KitUI::PopupWindowLauncher& launcher, juce::Component& origin)
{
    launcher.show(origin);

    attach(launcher, origin);
}

void OwnedWindows::show(KitUI::PopupWindowLauncher& launcher, juce::Component& origin, const KitUI::PopupWindowLauncher::ContentFactory& factory)
{
    release(launcher);

    launcher.show(origin, factory);

    attach(launcher, origin);
}

void OwnedWindows::release(KitUI::PopupWindowLauncher& launcher)
{
    if (launcher.window != nullptr) {
        release(*launcher.window);
    }
}

void OwnedWindows::keepInFront([[maybe_unused]] juce::Component& window, [[maybe_unused]] juce::Component& owner)
{
#if JUCE_MAC
    juce::ComponentPeer* const windowPeer = window.getPeer();
    juce::ComponentPeer* const ownerPeer  = owner.getPeer();

    if (windowPeer == nullptr || ownerPeer == nullptr) {
        return;
    }

    NativeWindows::keepInFront(windowPeer->getNativeHandle(), ownerPeer->getNativeHandle());
#endif
}

void OwnedWindows::release([[maybe_unused]] juce::Component& window)
{
#if JUCE_MAC
    juce::ComponentPeer* const windowPeer = window.getPeer();

    if (windowPeer != nullptr) {
        NativeWindows::release(windowPeer->getNativeHandle());
    }
#endif
}

}
