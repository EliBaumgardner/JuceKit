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
    StandardMacros.h supplies standard library macros such as assert and errno that import std
    cannot provide. The compiler builds this header once for all files that import it. Whether
    assertions run therefore depends on the NDEBUG setting used to compile this header, even if a
    later file defines it differently.
*/
