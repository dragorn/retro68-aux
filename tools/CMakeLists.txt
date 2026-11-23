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
