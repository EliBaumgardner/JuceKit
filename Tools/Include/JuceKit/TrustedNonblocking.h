#pragma once

/*
    TRUSTED_NONBLOCKING silences a Clang warning when the compiler cannot determine whether a call
    might make the audio thread wait. The macro leaves the call unchanged. Before using it, verify
    that the actual path through the function cannot allocate memory, acquire a lock or wait for
    another thread.
*/

#if defined(__clang__)
#define TRUSTED_NONBLOCKING(...)                                         \
    _Pragma("clang diagnostic push")                                     \
    _Pragma("clang diagnostic ignored \"-Wunknown-warning-option\"")     \
    _Pragma("clang diagnostic ignored \"-Wfunction-effects\"")           \
    __VA_ARGS__                                                          \
    _Pragma("clang diagnostic pop")
#else
#define TRUSTED_NONBLOCKING(...) __VA_ARGS__
#endif
