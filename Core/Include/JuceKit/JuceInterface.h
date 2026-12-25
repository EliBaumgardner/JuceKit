#pragma once

import std;

export import "JuceKit/JuceProcessor.h";

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

/*
    JuceInterface.h is the JUCE import for code that creates windows and controls. It adds the
    interface modules to the audio and data types in JuceProcessor.h, letting a project keep
    processor code independent of the window libraries.
*/
