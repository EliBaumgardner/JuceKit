#include "OwnedWindows.h"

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

}
