#pragma once

import std;

#if ! defined(_WIN32)
#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <crt_externs.h>
#include <util.h>
#include <xlocale.h>
#elif ! defined(_WIN32)
#include <locale.h>
#include <pty.h>
#include <stdlib.h>
#include <string.h>
#endif

/*
    System.h gathers operating system functions that JuceKit calls directly. For example,
    PtySession needs them to start a program and give it a terminal connection. Keeping them in a
    separate header lets components that only use JUCE avoid importing those platform-specific
    declarations.
*/
