#pragma once

/*
    NativeWindows.h gives C++ components access to macOS window and event handling. For example,
    OwnedWindows uses keepInFront to attach a popup to the window that opened it. The operating
    system calls stay in an Objective-C++ file so callers can use ordinary C++.
*/

namespace NativeWindows
{

void keepInFront (void* childView, void* parentView);
void release     (void* childView);
void runEventLoop(double seconds);

}
