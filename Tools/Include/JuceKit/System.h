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
    System.h makes operating system services available to the parts of JuceKit that need them. The
    terminal can use native calls to launch a program and communicate with it while ordinary JUCE
    components stay independent of those platform headers.
*/
