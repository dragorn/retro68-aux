# Build the A/UX sysroot for the cross compiler:
#   SYSROOT/usr/include     A/UX headers + patches/aux-headers + runtime/include
#   SYSROOT/lib, /usr/lib   crt files and libraries converted to ELF
#
# SOURCE is an A/UX disk/partition image (read with auxfs) or a directory
# with a copy of an A/UX root.  Profiled (libp) and shared-library (*_s.a)
# variants are not imported.

foreach(v SOURCE SYSROOT STAGING AUXFS COFF2ELF RANLIB PATCH HEADER_PATCHES EXTRA_INCLUDE)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "ImportSysroot: ${v} not set")
    endif()
endforeach()

set(auxfs_args ${AUXFS})
if(PARTITION)
    list(APPEND auxfs_args --part ${PARTITION})
endif()
list(APPEND auxfs_args ${SOURCE})

function(aux_run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        list(JOIN ARGN " " cmd)
        message(FATAL_ERROR "failed (${rc}): ${cmd}\n${out}${err}")
    endif()
    set(aux_run_output "${out}" PARENT_SCOPE)
endfunction()

# list regular files in an A/UX directory
function(aux_list dir outvar)
    if(IS_DIRECTORY ${SOURCE})
        file(GLOB entries LIST_DIRECTORIES false RELATIVE ${SOURCE}${dir} ${SOURCE}${dir}/*)
    else()
        aux_run(${auxfs_args} ls ${dir})
        string(REPLACE "\n" ";" lines "${aux_run_output}")
        set(entries "")
        foreach(l ${lines})
            if(l MATCHES "^10[0-7][0-7][0-7][0-7] +[0-9]+  (.+)$")
                list(APPEND entries "${CMAKE_MATCH_1}")
            endif()
        endforeach()
    endif()
    set(${outvar} ${entries} PARENT_SCOPE)
endfunction()

# copy one file or tree out of the A/UX root into the staging area
function(aux_get path)
    get_filename_component(parent ${STAGING}${path} DIRECTORY)
    file(MAKE_DIRECTORY ${parent})
    if(IS_DIRECTORY ${SOURCE})
        if(NOT EXISTS ${SOURCE}${path})
            message(FATAL_ERROR "${SOURCE}${path} not found")
        endif()
        file(COPY ${SOURCE}${path} DESTINATION ${parent})
    else()
        aux_run(${auxfs_args} get ${path} ${STAGING}${path})
    endif()
endfunction()

message(STATUS "Reading A/UX files from ${SOURCE}")
file(MAKE_DIRECTORY ${STAGING} ${SYSROOT}/usr ${SYSROOT}/lib ${SYSROOT}/usr/lib)

##### headers

aux_get(/usr/include)
file(COPY ${STAGING}/usr/include DESTINATION ${SYSROOT}/usr)

file(GLOB header_patches ${HEADER_PATCHES}/*.patch)
list(SORT header_patches)
foreach(p ${header_patches})
    message(STATUS "Applying ${p}")
    aux_run(${PATCH} -p1 -d ${SYSROOT}/usr/include -i ${p})
endforeach()

file(GLOB extra RELATIVE ${EXTRA_INCLUDE} ${EXTRA_INCLUDE}/*)
foreach(e ${extra})
    file(COPY ${EXTRA_INCLUDE}/${e} DESTINATION ${SYSROOT}/usr/include)
endforeach()

##### startup files and libraries

set(converted 0)
foreach(dir /lib /usr/lib)
    aux_list(${dir} names)
    foreach(n ${names})
        if(dir STREQUAL "/lib" AND n MATCHES "^m?crt[0-9n]\\.o$")
        elseif(n MATCHES "\\.a$" AND NOT n MATCHES "_s\\.a$")
        else()
            continue()
        endif()
        aux_get(${dir}/${n})
        execute_process(COMMAND ${COFF2ELF} ${STAGING}${dir}/${n} ${SYSROOT}${dir}/${n}
            RESULT_VARIABLE rc ERROR_VARIABLE err)
        if(NOT rc EQUAL 0)
            message(WARNING "skipping ${dir}/${n}: ${err}")
            continue()
        endif()
        if(n MATCHES "\\.a$")
            aux_run(${RANLIB} ${SYSROOT}${dir}/${n})
        endif()
        math(EXPR converted "${converted} + 1")
    endforeach()
endforeach()

foreach(required lib/crt1.o lib/crt2.o lib/crtn.o lib/libc.a lib/libm.a)
    if(NOT EXISTS ${SYSROOT}/${required})
        message(FATAL_ERROR "the A/UX root has no usable /${required}")
    endif()
endforeach()
message(STATUS "Converted ${converted} A/UX libraries and startup files into ${SYSROOT}")

# gcc keeps fixed copies of some A/UX headers; when the sysroot is imported again
# after gcc is installed, regenerate them so they match the new headers.
if(MKHEADERS AND EXISTS ${MKHEADERS})
    # fixinc.sh needs a Bourne shell; mkheaders would otherwise use $SHELL
    aux_run(${CMAKE_COMMAND} -E env CONFIG_SHELL=/bin/sh ${MKHEADERS})
    message(STATUS "Regenerated gcc's fixed headers")
endif()
# gcc's build tree has its own copy, used to build the target libraries;
# removing the stamp makes the next gcc build fix the headers again.
if(GCC_FIXINC_STAMP AND EXISTS ${GCC_FIXINC_STAMP})
    file(REMOVE ${GCC_FIXINC_STAMP})
endif()
