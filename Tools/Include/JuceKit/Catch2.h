#pragma once

import std;

#include <catch2/catch_approx.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

/*
    Catch2.h makes the Catch2 test framework available through a single C++ import. The build
    compiles the header as a unit because tests use macros such as TEST_CASE and REQUIRE.
    Importing a named module that exported only the framework's declarations would leave those
    macros unavailable.
*/
