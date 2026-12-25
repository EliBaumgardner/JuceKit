#pragma once

/*
    SMOKE_SEPARATOR defines the space that the build test uses to separate words. countWords
    obtains the macro by importing this header. Writing a literal space inside the function would
    give the same count without testing whether the compiler made the macro available.
*/

#define SMOKE_SEPARATOR ' '
