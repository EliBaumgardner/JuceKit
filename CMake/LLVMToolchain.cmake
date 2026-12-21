# Forwards to Tools/Toolchain.cmake. A build folder records its toolchain file's path when it is
# first configured and reads that path again at every configure, so the folders configured before
# the tools moved to Tools/ still name this file. A new project names Tools/Toolchain.cmake.
include("${CMAKE_CURRENT_LIST_DIR}/../Tools/Toolchain.cmake")
