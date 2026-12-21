# The compiler a project of C++20 named modules is built with, named by a project's root
# CMakeLists.txt as its toolchain before project() unless another toolchain file is given. CMake can
# order a build of named modules only with a compiler whose dependency scanner it supports, and
# JuceKit's header units need Clang or MSVC, so each system is given one:
#   - macOS: upstream LLVM Clang 19 or later (the first to accept -fmodules-reduced-bmi), from
#     Homebrew. Apple's clang cannot scan named modules and Xcode ships no clang-scan-deps.
#   - Linux: LLVM Clang 19 or later with LLVM's libc++ 18.1.2 or later, the first libc++ CMake builds
#     `import std;` from.
#   - Windows: MSVC (cl.exe) from Visual Studio 2022 17.6 or later, run from a developer prompt so
#     the compiler and its std module source are found. JUCE does not build with MinGW.
# LLVM_ROOT points at another LLVM install than the one found. The generator is Ninja (the presets
# that Init.cmake writes choose it); when Ninja is not on PATH, the copies Homebrew and CLion
# install are looked for.
#
# macOS. A program is compiled against LLVM's own C++ library headers and still runs against the C++
# library macOS ships (/usr/lib/libc++.1.dylib). The headers mark what each macOS release's library
# has, so naming something the deployment target's library lacks fails to compile, never at run
# time. LLVM also brings the std module's source, which the SDK does not;
# CMAKE_CXX_STDLIB_MODULES_JSON names the file that says where it is, and jucekit_standard_library
# in JuceKit.cmake builds the module from it. The linker is the system's, named outright so that no
# other ld on PATH is picked up. The archiver is LLVM's, named outright too: a Release build links
# with LTO, and an archive of LLVM bitcode written by another ar on PATH (a GNU ar writes a symbol
# table the system linker cannot read) fails to link.
#
# Linux. A compiler, std manifest or flags passed on the command line (or in CXX) are kept; otherwise
# the newest clang++ on PATH is used. The compiler is told to use libc++ (-stdlib=libc++), and the
# std module's manifest is the one that compiler reports for it, or the one in the lib folder beside
# it. LLVM's archiver is used when it sits beside the compiler.

if(CMAKE_GENERATOR MATCHES "Ninja" AND NOT CMAKE_MAKE_PROGRAM)
    file(GLOB clion_ninja LIST_DIRECTORIES true "/Applications/CLion*.app/Contents/bin/ninja/mac/*")
    find_program(JUCEKIT_NINJA ninja PATHS /opt/homebrew/bin /usr/local/bin ${clion_ninja})
    if(JUCEKIT_NINJA)
        set(CMAKE_MAKE_PROGRAM "${JUCEKIT_NINJA}" CACHE FILEPATH "Ninja, found by JuceKit's toolchain")
    endif()
endif()

if(CMAKE_HOST_APPLE)
    if(NOT DEFINED LLVM_ROOT)
        foreach(candidate IN ITEMS /opt/homebrew/opt/llvm /usr/local/opt/llvm)
            if(EXISTS "${candidate}/bin/clang++")
                set(LLVM_ROOT "${candidate}")
                break()
            endif()
        endforeach()
    endif()
    if(NOT EXISTS "${LLVM_ROOT}/bin/clang++")
        message(FATAL_ERROR "No LLVM found: install it with `brew install llvm`, or set LLVM_ROOT to an LLVM install.")
    endif()

    set(CMAKE_C_COMPILER      ${LLVM_ROOT}/bin/clang)
    set(CMAKE_CXX_COMPILER    ${LLVM_ROOT}/bin/clang++)
    set(CMAKE_OBJC_COMPILER   ${LLVM_ROOT}/bin/clang)
    set(CMAKE_OBJCXX_COMPILER ${LLVM_ROOT}/bin/clang++)

    set(CMAKE_AR     ${LLVM_ROOT}/bin/llvm-ar     CACHE FILEPATH "Archiver for the LLVM bitcode a Release build makes" FORCE)
    set(CMAKE_RANLIB ${LLVM_ROOT}/bin/llvm-ranlib CACHE FILEPATH "Index writer for those archives" FORCE)

    execute_process(COMMAND xcrun --show-sdk-path OUTPUT_VARIABLE sdk_path OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(CMAKE_OSX_SYSROOT ${sdk_path} CACHE PATH "macOS SDK the program is built against")

    set(CMAKE_CXX_STDLIB_MODULES_JSON ${LLVM_ROOT}/lib/c++/libc++.modules.json)

    set(CMAKE_EXE_LINKER_FLAGS_INIT    "--ld-path=/usr/bin/ld")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT "--ld-path=/usr/bin/ld")
    set(CMAKE_MODULE_LINKER_FLAGS_INIT "--ld-path=/usr/bin/ld")
elseif(CMAKE_HOST_UNIX)
    if(DEFINED CMAKE_CXX_COMPILER)
        set(compiler "${CMAKE_CXX_COMPILER}")
    elseif(DEFINED ENV{CXX})
        set(compiler "$ENV{CXX}")
    else()
        if(DEFINED LLVM_ROOT)
            set(llvm_bin "${LLVM_ROOT}/bin")
        endif()
        find_program(compiler NAMES clang++-23 clang++-22 clang++-21 clang++-20 clang++-19 clang++ HINTS ${llvm_bin} NO_CACHE)
        if(NOT compiler)
            message(FATAL_ERROR "No clang++ found: install LLVM Clang 19 or later with libc++, or set LLVM_ROOT to an LLVM install.")
        endif()
        string(REGEX REPLACE "\\+\\+(-[0-9]+)?$" "\\1" clang "${compiler}")
        set(CMAKE_C_COMPILER   "${clang}")
        set(CMAKE_CXX_COMPILER "${compiler}")
        cmake_path(GET compiler PARENT_PATH compiler_directory)
        if(EXISTS "${compiler_directory}/llvm-ar")
            set(CMAKE_AR     "${compiler_directory}/llvm-ar"     CACHE FILEPATH "Archiver for the LLVM bitcode a Release build makes")
            set(CMAKE_RANLIB "${compiler_directory}/llvm-ranlib" CACHE FILEPATH "Index writer for those archives")
        endif()
    endif()

    set(CMAKE_CXX_FLAGS_INIT "-stdlib=libc++")
    set(CMAKE_EXE_LINKER_FLAGS_INIT    "-stdlib=libc++")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT "-stdlib=libc++")
    set(CMAKE_MODULE_LINKER_FLAGS_INIT "-stdlib=libc++")

    if(NOT DEFINED CMAKE_CXX_STDLIB_MODULES_JSON)
        execute_process(COMMAND "${compiler}" -stdlib=libc++ -print-file-name=libc++.modules.json
                OUTPUT_VARIABLE manifest OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(NOT IS_ABSOLUTE "${manifest}")
            find_program(found_compiler "${compiler}" NO_CACHE)
            file(REAL_PATH "${found_compiler}" real_compiler)
            cmake_path(GET real_compiler PARENT_PATH real_directory)
            foreach(candidate IN ITEMS "${real_directory}/../lib/libc++.modules.json" "${real_directory}/../lib/c++/libc++.modules.json")
                if(EXISTS "${candidate}")
                    cmake_path(SET manifest NORMALIZE "${candidate}")
                    break()
                endif()
            endforeach()
        endif()
        if(NOT IS_ABSOLUTE "${manifest}" OR NOT EXISTS "${manifest}")
            message(FATAL_ERROR "${compiler} names no libc++.modules.json: install LLVM's libc++ 18.1.2 or later beside it, or pass CMAKE_CXX_STDLIB_MODULES_JSON.")
        endif()
        set(CMAKE_CXX_STDLIB_MODULES_JSON "${manifest}")
    endif()
endif()
