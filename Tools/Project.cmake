# A project's modules listed in JuceKit.json instead of declared one by one. Includes Modules.cmake.
#
#   jucekit_project([CONFIG <file>] [SETUP <function>])
#       Every module JuceKit.json (or <file>) lists under "modules", each declared with
#       jucekit_module, with the std module built by jucekit_standard_library as
#       <project>Standard and linked by each. A module is listed by its name with "folder", the
#       folder its files are in, and may add "uses" (modules or targets it imports and its users
#       see), "privateUses" (the same, hidden from its users) and "exclude" (files of the folder
#       left out). Its target is its name without the dots (App.Core is AppCore). A module taken out
#       of the file is no longer built; its files are left as they are. Editing the file re-runs
#       CMake at the next build. SETUP is applied to each module after C++23 is asked for.
#       Tools/Init.cmake writes a starting file from the modules a project already has.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Modules.cmake")

set(JUCEKIT_TOOLS_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "Directory of JuceKit's tools")

function(jucekit_project)
    cmake_parse_arguments(PARSE_ARGV 0 project "" "CONFIG;SETUP" "")
    if(NOT project_CONFIG)
        set(project_CONFIG JuceKit.json)
    endif()
    cmake_path(ABSOLUTE_PATH project_CONFIG BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE OUTPUT_VARIABLE config_file)
    if(NOT EXISTS "${config_file}")
        message(FATAL_ERROR "${config_file} does not exist; `cmake -P ${JUCEKIT_TOOLS_DIR}/Init.cmake`, run in the project folder, writes it.")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${config_file}")
    set_property(GLOBAL PROPERTY JUCEKIT_PROJECT_SETUP "${project_SETUP}")
    file(READ "${config_file}" config)

    string(JSON count ERROR_VARIABLE problem LENGTH "${config}" modules)
    if(problem)
        message(FATAL_ERROR "${config_file}: ${problem}")
    endif()
    set(names "")
    if(count GREATER 0)
        math(EXPR last "${count} - 1")
        foreach(index RANGE ${last})
            string(JSON name MEMBER "${config}" modules ${index})
            list(APPEND names "${name}")
        endforeach()
    endif()

    set(standard ${PROJECT_NAME}Standard)
    jucekit_standard_library(${standard} SETUP jucekit_project_setup)
    set(CMAKE_CXX_MODULE_STD OFF PARENT_SCOPE)

    foreach(name IN LISTS names)
        string(JSON fields LENGTH "${config}" modules "${name}")
        set(index 0)
        while(index LESS fields)
            string(JSON field MEMBER "${config}" modules "${name}" ${index})
            if(NOT field MATCHES "^(folder|uses|privateUses|exclude)$")
                message(WARNING "${config_file}: module ${name} has \"${field}\", which JuceKit does not read; a module takes folder, uses, privateUses and exclude.")
            endif()
            math(EXPR index "${index} + 1")
        endwhile()
        string(JSON folder ERROR_VARIABLE problem GET "${config}" modules "${name}" folder)
        if(problem OR NOT IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${folder}")
            message(FATAL_ERROR "${config_file}: module ${name} names no folder that exists (\"folder\": \"${folder}\").")
        endif()
        jucekit_config_list("${config}" "${name}" uses     "${names}" uses)
        jucekit_config_list("${config}" "${name}" privateUses "${names}" private)
        jucekit_config_list("${config}" "${name}" exclude  "" exclude)

        string(REPLACE "." "" target "${name}")
        if(TARGET ${target})
            message(FATAL_ERROR "${config_file}: module ${name} would be built as target ${target}, which already exists; rename the module or the other target.")
        endif()
        jucekit_module(${target} MODULE ${name} DIRECTORY "${folder}" EXCLUDE ${exclude} SETUP jucekit_project_setup)
        target_link_libraries(${target} PUBLIC ${standard} ${uses} PRIVATE ${private})
    endforeach()
endfunction()

function(jucekit_project_setup target)
    target_compile_features(${target} PUBLIC cxx_std_23)
    get_property(setup GLOBAL PROPERTY JUCEKIT_PROJECT_SETUP)
    if(setup)
        cmake_language(CALL ${setup} ${target})
    endif()
endfunction()

function(jucekit_config_list config name key modules output)
    string(JSON type ERROR_VARIABLE missing TYPE "${config}" modules "${name}" ${key})
    set(values "")
    if(type STREQUAL "STRING")
        string(JSON values GET "${config}" modules "${name}" ${key})
    elseif(type STREQUAL "ARRAY")
        string(JSON count LENGTH "${config}" modules "${name}" ${key})
        if(count GREATER 0)
            math(EXPR last "${count} - 1")
            foreach(index RANGE ${last})
                string(JSON value GET "${config}" modules "${name}" ${key} ${index})
                list(APPEND values "${value}")
            endforeach()
        endif()
    endif()
    set(named "")
    foreach(value IN LISTS values)
        if(value IN_LIST modules)
            string(REPLACE "." "" value "${value}")
        endif()
        list(APPEND named "${value}")
    endforeach()
    set(${output} "${named}" PARENT_SCOPE)
endfunction()
