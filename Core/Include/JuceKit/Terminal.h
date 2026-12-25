#pragma once

import std;

#include <vterm.h>

/*
    Terminal.h gives TerminalEmulator access to libvterm, the library that interprets a program's
    terminal output. That output can tell the text cursor to move or replace part of a line.
    Treating it as plain text would display those instructions instead of the screen the program
    intended.
*/
