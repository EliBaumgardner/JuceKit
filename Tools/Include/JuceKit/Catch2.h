#pragma once

import std;

#include <catch2/catch_approx.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

/*
    Catch2.h makes the Catch2 test framework available to test files through a header unit. Tests
    need its macros to register cases and check results. An ordinary named module cannot export
    those macros.
*/
