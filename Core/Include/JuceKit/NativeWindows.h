#pragma once

/*
    NativeWindows.h lets C++ code attach a popup to its parent window and run the macOS event loop
    during tests. It keeps the native window operations in Objective-C++ so callers can work with
    ordinary C++ declarations.
*/

namespace NativeWindows
{

void keepInFront (void* childView, void* parentView);
void release     (void* childView);
void runEventLoop(double seconds);

}
