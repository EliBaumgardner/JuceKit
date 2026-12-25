#include "JuceKit/NativeWindows.h"

#import <AppKit/AppKit.h>

void NativeWindows::keepInFront(void* childView, void* parentView)
{
    NSWindow* const child  = [static_cast<NSView*>(childView) window];
    NSWindow* const parent = [static_cast<NSView*>(parentView) window];

    if (child == nil || parent == nil || child == parent || [child parentWindow] == parent) {
        return;
    }

    if ([child parentWindow] != nil) {
        [[child parentWindow] removeChildWindow: child];
    }

    [parent addChildWindow: child ordered: NSWindowAbove];
}

void NativeWindows::release(void* childView)
{
    NSWindow* const child = [static_cast<NSView*>(childView) window];

    if (child == nil || [child parentWindow] == nil) {
        return;
    }

    [[child parentWindow] removeChildWindow: child];
}

void NativeWindows::runEventLoop(double seconds)
{
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, seconds, true);
}
