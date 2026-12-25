#pragma once

#ifndef _MSC_VER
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
    StandardMacros.h supplies standard library macros such as assert and errno that a named module
    cannot export. The build compiles the header unit once, so the assertion setting in effect then
    applies to its importers.
*/
