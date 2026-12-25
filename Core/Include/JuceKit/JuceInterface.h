#pragma once

import std;

export import "JuceKit/JuceProcessor.h";

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

/*
    JuceInterface.h imports the processor's audio and data types and adds the JUCE modules for
    windows and controls. Keeping these imports separate lets processor code use JuceProcessor.h
    without depending on the editor. The KitUI controls themselves are part of JuceKit.Core.
*/
