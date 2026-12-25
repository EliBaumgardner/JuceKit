#pragma once

/*
    TRUSTED_NONBLOCKING marks a call whose behaviour on the audio thread has been checked beyond
    what Clang can prove. It suppresses the compiler diagnostic and changes nothing at runtime.
    Verify that the entire call path avoids allocation, locking and waiting before using it.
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
