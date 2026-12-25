#pragma once

import std;

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>

#if JUCE_IOS || JUCE_LINUX || JUCE_BSD
#include <signal.h>
#endif

/*
    JuceProcessor.h supplies the JUCE audio, data and graphics types used by a processor without
    importing window controls. The header unit also supplies JUCE macros. Place the import before
    any platform check that uses them, or the compiler can silently skip the platform's code.
*/
