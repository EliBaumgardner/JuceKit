# Picks the compiler for a project of C++20 named modules. A project names this file as its
# toolchain before project(), unless another toolchain is given. CMake can build named modules only
# with a compiler whose dependency scanner it supports, and header units need Clang or MSVC:
#   - macOS: Homebrew's LLVM Clang 23 or later. Apple's clang cannot scan named modules.
#   - Linux: Clang 23 or later with its libc++ (apt.llvm.org has both).
#   - Windows: MSVC (cl.exe) from Visual Studio 2022 17.6 or later, run from a developer prompt.
#     JUCE does not build with MinGW.
# LLVM_ROOT points at a different LLVM install. Ninja is the generator; when it is not on PATH, the
# copies Homebrew and CLion install are used.
#
# macOS: programs compile against LLVM's C++ headers and run against the C++ library macOS ships;
# the headers reject anything the deployment target's library lacks. LLVM also ships the std
# module's source, which CMAKE_CXX_STDLIB_MODULES_JSON points to. The system linker and LLVM's
# archiver are named outright, so another ld or ar on PATH is not used (a GNU ar breaks LTO links).
#
# Linux: a compiler, std manifest or flags given on the command line (or in CXX) are kept;
# otherwise the newest clang++ on PATH that has libc++'s std manifest beside it is used, with
# -stdlib=libc++. LLVM's archiver is used when it is next to the compiler.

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
        # The newest clang++ whose LLVM folder has libc++'s module manifest, since a newer compiler
        # may be installed without its libc++; the newest clang++ found when none has one.
        set(compiler "")
        foreach(name IN ITEMS clang++-26 clang++-25 clang++-24 clang++-23 clang++)
            find_program(candidate_compiler ${name} HINTS ${llvm_bin} NO_CACHE)
            if(NOT candidate_compiler)
                continue()
            endif()
            if(NOT compiler)
                set(compiler "${candidate_compiler}")
            endif()
            file(REAL_PATH "${candidate_compiler}" real_candidate)
            cmake_path(GET real_candidate PARENT_PATH candidate_directory)
            if(EXISTS "${candidate_directory}/../lib/libc++.modules.json" OR EXISTS "${candidate_directory}/../lib/c++/libc++.modules.json")
                set(compiler "${candidate_compiler}")
                break()
            endif()
            unset(candidate_compiler)
        endforeach()
        if(NOT compiler)
            message(FATAL_ERROR "No clang++ found: install LLVM Clang 23 or later with libc++, or set LLVM_ROOT to an LLVM install.")
        endif()
        set(CMAKE_CXX_COMPILER "${compiler}")
        cmake_path(GET compiler PARENT_PATH compiler_directory)
        if(EXISTS "${compiler_directory}/llvm-ar")
            set(CMAKE_AR     "${compiler_directory}/llvm-ar"     CACHE FILEPATH "Archiver for the LLVM bitcode a Release build makes")
            set(CMAKE_RANLIB "${compiler_directory}/llvm-ranlib" CACHE FILEPATH "Index writer for those archives")
        endif()
    endif()

    # The C compiler is the clang beside the C++ compiler, also when the caller named the C++
    # compiler: CMake would otherwise take /usr/bin/cc, usually GCC, which refuses the
    # -stdlib=libc++ of the link flags below. The name is rewritten as text, clang++-23 to clang-23
    # and clang++ to clang, since CMake 3.28 stops on a regular expression whose optional group
    # matched nothing.
    if(NOT DEFINED CMAKE_C_COMPILER)
        cmake_path(GET compiler FILENAME compiler_name)
        string(REPLACE "clang++" "clang" c_compiler_name "${compiler_name}")
        set(clang "${compiler}")
        cmake_path(REPLACE_FILENAME clang "${c_compiler_name}")
        set(CMAKE_C_COMPILER "${clang}")
    endif()

    set(CMAKE_CXX_FLAGS_INIT "-stdlib=libc++")
    set(CMAKE_EXE_LINKER_FLAGS_INIT    "-stdlib=libc++")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT "-stdlib=libc++")
    set(CMAKE_MODULE_LINKER_FLAGS_INIT "-stdlib=libc++")

    if(NOT DEFINED CMAKE_CXX_STDLIB_MODULES_JSON)
        # The manifest in the compiler's own LLVM folder comes first: Debian and Ubuntu also put a
        # copy in the multiarch lib folder, which the compiler reports, whose relative paths point
        # nowhere from there.
        set(manifest "")
        find_program(found_compiler "${compiler}" NO_CACHE)
        if(found_compiler)
            file(REAL_PATH "${found_compiler}" real_compiler)
            cmake_path(GET real_compiler PARENT_PATH real_directory)
            foreach(candidate IN ITEMS "${real_directory}/../lib/libc++.modules.json" "${real_directory}/../lib/c++/libc++.modules.json")
                if(EXISTS "${candidate}")
                    cmake_path(SET manifest NORMALIZE "${candidate}")
                    break()
                endif()
            endforeach()
        endif()
        if(NOT manifest)
            execute_process(COMMAND "${compiler}" -stdlib=libc++ -print-file-name=libc++.modules.json
                    OUTPUT_VARIABLE manifest OUTPUT_STRIP_TRAILING_WHITESPACE)
        endif()
        if(NOT IS_ABSOLUTE "${manifest}" OR NOT EXISTS "${manifest}")
            message(FATAL_ERROR "${compiler} names no libc++.modules.json: install LLVM's libc++ 18.1.2 or later beside it, or pass CMAKE_CXX_STDLIB_MODULES_JSON.")
        endif()
        set(CMAKE_CXX_STDLIB_MODULES_JSON "${manifest}")
    endif()
endif()
