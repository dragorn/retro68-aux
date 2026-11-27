# CMake platform description for Apple A/UX 3.x: a static-only Unix.
include(Platform/UnixPaths)

set(CMAKE_DL_LIBS "")
set(CMAKE_SHARED_LIBRARY_C_FLAGS "")
set(CMAKE_SHARED_LIBRARY_CXX_FLAGS "")
set(CMAKE_SHARED_LIBRARY_LINK_C_FLAGS "")
set(CMAKE_SHARED_LIBRARY_LINK_CXX_FLAGS "")

# A/UX executables can't have a GOT: no -fPIC/-fPIE even when a project asks
foreach(lang C CXX)
    set(CMAKE_${lang}_COMPILE_OPTIONS_PIC "")
    set(CMAKE_${lang}_COMPILE_OPTIONS_PIE "")
    set(CMAKE_${lang}_LINK_OPTIONS_PIE "")
    set(CMAKE_${lang}_LINK_OPTIONS_NO_PIE "")
endforeach()
