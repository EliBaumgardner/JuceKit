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
    JuceProcessor.h collects the JUCE audio, graphics and data headers used by the processor. The
    build compiles the header once for other files to import. This form of import also makes
    macros such as jassert available. An ordinary named C++ module cannot export those macros.
*/
