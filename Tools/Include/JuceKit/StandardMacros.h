#pragma once

#if defined(__clang__) && __clang_major__ >= 23
import std;
#endif

#include <cassert>
#include <cerrno>
#include <cfloat>
#include <cinttypes>
#include <climits>
#include <clocale>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <version>

#ifdef _MSC_VER
import std;
#endif

/*
    StandardMacros is the standard library's macros, which `import std;` cannot carry: a named
    module exports declarations only. It holds every C++ header whose macros a program names -
    assert, errno and the E codes, the limits (INT_MAX, DBL_EPSILON), the printf formats (PRId64),
    the locale categories (LC_ALL), HUGE_VAL and NAN, setjmp, the signal numbers, va_start,
    offsetof, EOF, EXIT_SUCCESS and the library's feature macros. A file takes it with
    `import "JuceKit/StandardMacros.h";`: the folder holding it is on the include path of every
    target JuceKit reads, and JuceKit compiles it once as a header unit, like any header a file
    imports.

    The unit also imports std where the compiler allows it, after the headers on MSVC and before
    them on Clang 23 and later. Clang 22 and earlier reject a library header that follows import std
    in a header unit, so there it includes the headers only.

    assert follows NDEBUG as the unit was compiled, so it is on in a Debug build and off in a
    Release build, the same for every file of the build.
*/
