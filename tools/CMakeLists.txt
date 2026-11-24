# also builds on its own (cmake -S tools), for extract-auxroot.py's auxfs
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.20)
    project(AuxTools CXX)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED TRUE)
    set(AUX_PREFIX "${CMAKE_BINARY_DIR}/toolchain")
endif()

add_library(AuxFormats STATIC common/AuxFormats.cc common/AuxFormats.h)
target_include_directories(AuxFormats PUBLIC common)

add_executable(coff2elf coff2elf/coff2elf.cc)
target_link_libraries(coff2elf AuxFormats)

add_executable(elf2aux elf2aux/elf2aux.cc)
target_link_libraries(elf2aux AuxFormats)

add_executable(auxfs auxfs/auxfs.cc)
target_link_libraries(auxfs AuxFormats)

foreach(t coff2elf elf2aux auxfs)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
    add_custom_command(TARGET ${t} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${AUX_PREFIX}/bin
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${t}> ${AUX_PREFIX}/bin/
        VERBATIM)
endforeach()
