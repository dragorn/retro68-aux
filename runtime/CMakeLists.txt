# libaux: the ANSI/POSIX pieces A/UX 3.1's libc declares or lacks.
cmake_minimum_required(VERSION 3.20)
project(AuxRuntime C)

add_library(aux STATIC
    src/ctype.c
    src/exit.c
    src/fnmatch.c
    src/snprintf.c
    src/ssp.c
    src/string.c
    src/strptime.c
    src/stdlib.c
    src/inet.c
    src/malloc.c
    src/math.c
    src/matherr.c
    src/mb.c
    src/mbtowc.c
    src/netdb.c
    src/poll.c
    src/random.c
    src/resource.c
    src/scanf.c
    src/syslog.c
    src/time.c
    src/uid.c
    src/unistd.c
)
# -fexcess-precision: float and double results must be rounded off the 68881
target_compile_options(aux PRIVATE -O2 -Wall -Wextra -fno-builtin -fexcess-precision=standard)
set_source_files_properties(src/ssp.c PROPERTIES COMPILE_OPTIONS -fno-stack-protector)

install(TARGETS aux ARCHIVE DESTINATION lib)
