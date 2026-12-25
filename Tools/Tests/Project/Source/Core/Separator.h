#pragma once

/*
    Separator.h supplies the word separator for JuceKit's module build test. Counting words depends
    on a macro imported from this header unit, so the test fails to compile if the build exposes
    declarations but loses macros.
*/

#define SMOKE_SEPARATOR ' '
