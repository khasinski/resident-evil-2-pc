cmake_minimum_required(VERSION 3.21..3.31)
if(CMAKE_HOST_APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET
   AND (NOT DEFINED CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Darwin"))
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum supported macOS version")
endif()
# Native PC port of Resident Evil 2 Dual Shock Version: the decompiled game compiled for a 64-bit
# host and linked against PsyZ (third_party/psyz). The PS1 build stays in Makefile. See pc/README.md.
project(bio2-pc VERSION 0.1.0 LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(BIO2_DISC "1" CACHE STRING "Game executable to build: 1 = Leon (SLUS-00748), 2 = Claire (SLUS-00756)")

set(PSYZ_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/psyz)
add_subdirectory(${PSYZ_DIR}/psyz ${CMAKE_CURRENT_BINARY_DIR}/psyz)
target_compile_definitions(psyz PRIVATE __psyz)

# The game compile recipes (sources, overlays, per-unit -D flags) come from the PS1 Makefile
# (pc/tools/units.awk).
execute_process(COMMAND awk -f ${CMAKE_CURRENT_SOURCE_DIR}/pc/tools/units.awk ${CMAKE_CURRENT_SOURCE_DIR}/Makefile
                OUTPUT_VARIABLE _units RESULT_VARIABLE _units_rc)
if(NOT _units_rc EQUAL 0)
    message(FATAL_ERROR "could not read the game units from Makefile")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${CMAKE_CURRENT_SOURCE_DIR}/Makefile ${CMAKE_CURRENT_SOURCE_DIR}/pc/tools/units.awk)
string(REPLACE "\n" ";" _units "${_units}")
set(BIO2_UNITS)
foreach(_line IN LISTS _units)
    if(_line MATCHES "^UNITS \\+= (.+)$")
        list(APPEND BIO2_UNITS ${CMAKE_MATCH_1})
    elseif(_line MATCHES "^SRC_([^ ]+) := (.+)$")
        set(_src_${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
    elseif(_line MATCHES "^DEFS_([^ ]+) := (.+)$")
        string(REPLACE "-D" "" _d "${CMAKE_MATCH_2}")
        separate_arguments(_d UNIX_COMMAND "${_d}")
        set(_defs_${CMAKE_MATCH_1} ${_d})
    endif()
endforeach()

# Decompiled PS1 code: type punning, two's-complement wraparound and K&R declarations are part of
# the source. Warnings are off unless BIO2_WARN is set; the 64-bit audit uses BIO2_WARN.
option(BIO2_WARN "Show compiler warnings for the game code" OFF)
set(BIO2_GAME_OPTIONS -Wno-nonportable-include-path -fno-strict-aliasing -fwrapv -fcommon -fno-builtin-catan -fno-builtin-csin
    -fno-builtin-ccos -Wno-error=incompatible-pointer-types -Wno-error=int-conversion
    -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=return-type)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # a few decompiled loops index one element past their array (EM25.C, STATUS.C) and PS1 code
    # reads through NULL-initialised pointers before testing them; GCC would otherwise use both as
    # licence to rewrite the code
    list(APPEND BIO2_GAME_OPTIONS -fno-aggressive-loop-optimizations -fno-delete-null-pointer-checks)
    # GCC 14 made a value-less return in a non-void function an error; older GCC lacks the option
    include(CheckCCompilerFlag)
    check_c_compiler_flag(-Wreturn-mismatch BIO2_HAS_RETURN_MISMATCH)
    if(BIO2_HAS_RETURN_MISMATCH)
        list(APPEND BIO2_GAME_OPTIONS -Wno-error=return-mismatch)
    endif()
endif()
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    list(APPEND BIO2_GAME_OPTIONS -Wno-error=incompatible-function-pointer-types)
endif()
if(NOT BIO2_WARN)
    list(APPEND BIO2_GAME_OPTIONS -w)
endif()
set(BIO2_GAME_DEFINES __psyz PLATFORM_PC)
# the game's main() (MAIN.C) runs from the host entry point in pc/src/main.c
set(BIO2_UNIT_DEFINES main=bio2_main)
# the script opcode Sleep (SCE1.C) would clash with the Win32 Sleep in kernel32
list(APPEND BIO2_UNIT_DEFINES Sleep=Sce_sleep)
if(BIO2_DISC STREQUAL "2")
    list(APPEND BIO2_GAME_DEFINES DISC2)
endif()
set(BIO2_GAME_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/pc/include/psyq ${PSYZ_DIR}/psyz/include)

# Units that compile the same source with different flags become separate object libraries, so
# each gets its own definitions.
set(BIO2_GAME_OBJECTS)
foreach(_u IN LISTS BIO2_UNITS)
    add_library(unit_${_u} OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/${_src_${_u}})
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/${_src_${_u}} PROPERTIES LANGUAGE C)
    target_compile_options(unit_${_u} PRIVATE -x c ${BIO2_GAME_OPTIONS}
        -include ${CMAKE_CURRENT_SOURCE_DIR}/pc/include/psyq/psx_game.h)
    target_compile_definitions(unit_${_u} PRIVATE ${BIO2_GAME_DEFINES} ${BIO2_UNIT_DEFINES} ${_defs_${_u}})
    target_include_directories(unit_${_u} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Bio2/prog ${BIO2_GAME_INCLUDES})
    list(APPEND BIO2_GAME_OBJECTS $<TARGET_OBJECTS:unit_${_u}>)
endforeach()

file(GLOB BIO2_PC_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/pc/src/*.c)
add_executable(bio2-pc ${BIO2_PC_SOURCES} ${BIO2_GAME_OBJECTS})
target_compile_definitions(bio2-pc PRIVATE ${BIO2_GAME_DEFINES} BIO2_VERSION="${PROJECT_VERSION}")
# PsyZ's own headers include <stdio.h> & co., which a case-insensitive file system resolves to the
# upper-case PSY-Q wrappers in pc/include/psyq (they forward with #include_next).
target_compile_options(bio2-pc PRIVATE -fno-strict-aliasing -fwrapv -Wno-error=incompatible-pointer-types
    -Wno-nonportable-include-path)
target_include_directories(bio2-pc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pc/src ${CMAKE_CURRENT_SOURCE_DIR}/pc/include
    ${CMAKE_CURRENT_SOURCE_DIR}/Bio2/prog ${BIO2_GAME_INCLUDES})
target_link_libraries(bio2-pc PRIVATE psyz)
if(PSYZ_RENDERER STREQUAL "sdl3_gl")
    # the host menu draws through its own SDL renderer window on the OpenGL backend
    target_compile_definitions(bio2-pc PRIVATE BIO2_RENDERER_OPENGL)
endif()
set_target_properties(bio2-pc PROPERTIES OUTPUT_NAME resident-evil-2-pc)
