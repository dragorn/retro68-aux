cmake_minimum_required(VERSION 3.20)
project(AuxSamples C CXX)

add_executable(hello hello.c)

# exercises the calling convention against A/UX's libc and the libaux pieces
add_executable(abitest abitest.c)
target_link_libraries(abitest m)

if(EXISTS "${AUX_PREFIX}/m68k-apple-aux/lib/libstdc++.a")
    add_executable(hellocxx hellocxx.cc)
    add_executable(cxxtest cxxtest.cc)
    set_target_properties(cxxtest PROPERTIES CXX_STANDARD 20)
endif()
