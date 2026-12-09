# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# Reading SOFA files (AES69: the heads' impulse responses, HDF5 inside), with libmysofa (BSD 3-clause, Symonics GmbH;
# its Speex resampler BSD 3-clause) on zlib (zlib licence). Their CMake projects are not run: libmysofa's needs nuget
# under MSVC, and of zlib only inflation is used. Their sources are fetched at a fixed version and compiled here,
# without the studio's warnings.
#
#   target grms_mysofa: #include <mysofa.h>
include(FetchContent)
include(GenerateExportHeader)

FetchContent_Declare(zlib
    GIT_REPOSITORY https://github.com/madler/zlib.git
    GIT_TAG        v1.3.1
    GIT_SHALLOW    ON
    SOURCE_SUBDIR  no-cmake-project)
FetchContent_Declare(libmysofa
    GIT_REPOSITORY https://github.com/hoene/libmysofa.git
    GIT_TAG        v1.3.5
    GIT_SHALLOW    ON
    SOURCE_SUBDIR  no-cmake-project)
FetchContent_MakeAvailable(zlib libmysofa)

# zlib, what libmysofa calls of it: inflateInit, inflate, inflateEnd
add_library(grms_zlib_inflate STATIC
    ${zlib_SOURCE_DIR}/adler32.c
    ${zlib_SOURCE_DIR}/crc32.c
    ${zlib_SOURCE_DIR}/inffast.c
    ${zlib_SOURCE_DIR}/inflate.c
    ${zlib_SOURCE_DIR}/inftrees.c
    ${zlib_SOURCE_DIR}/zutil.c)
target_include_directories(grms_zlib_inflate SYSTEM PUBLIC ${zlib_SOURCE_DIR})
set_target_properties(grms_zlib_inflate PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(GRMS_MYSOFA_SRC ${libmysofa_SOURCE_DIR}/src)
add_library(grms_mysofa STATIC
    ${GRMS_MYSOFA_SRC}/hrtf/reader.c
    ${GRMS_MYSOFA_SRC}/hdf/superblock.c
    ${GRMS_MYSOFA_SRC}/hdf/dataobject.c
    ${GRMS_MYSOFA_SRC}/hdf/btree.c
    ${GRMS_MYSOFA_SRC}/hdf/fractalhead.c
    ${GRMS_MYSOFA_SRC}/hdf/gunzip.c
    ${GRMS_MYSOFA_SRC}/hdf/gcol.c
    ${GRMS_MYSOFA_SRC}/hrtf/check.c
    ${GRMS_MYSOFA_SRC}/hrtf/spherical.c
    ${GRMS_MYSOFA_SRC}/hrtf/lookup.c
    ${GRMS_MYSOFA_SRC}/hrtf/tools.c
    ${GRMS_MYSOFA_SRC}/hrtf/kdtree.c
    ${GRMS_MYSOFA_SRC}/hrtf/neighbors.c
    ${GRMS_MYSOFA_SRC}/hrtf/interpolate.c
    ${GRMS_MYSOFA_SRC}/hrtf/resample.c
    ${GRMS_MYSOFA_SRC}/hrtf/loudness.c
    ${GRMS_MYSOFA_SRC}/hrtf/minphase.c
    ${GRMS_MYSOFA_SRC}/hrtf/easy.c
    ${GRMS_MYSOFA_SRC}/hrtf/cache.c
    ${GRMS_MYSOFA_SRC}/resampler/speex_resampler.c)
set_target_properties(grms_mysofa PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON)

# what libmysofa's own build generates: its version (config.h) and its export macro, static here
set(CPACK_PACKAGE_VERSION_MAJOR 1)
set(CPACK_PACKAGE_VERSION_MINOR 3)
set(CPACK_PACKAGE_VERSION_PATCH 5)
set(GRMS_MYSOFA_GENERATED ${CMAKE_BINARY_DIR}/generated/mysofa)
configure_file(${GRMS_MYSOFA_SRC}/config.h.in ${GRMS_MYSOFA_GENERATED}/config.h)
generate_export_header(grms_mysofa BASE_NAME mysofa EXPORT_FILE_NAME ${GRMS_MYSOFA_GENERATED}/mysofa_export.h)
target_compile_definitions(grms_mysofa PUBLIC MYSOFA_STATIC_DEFINE)
if(MSVC)
    # the C library functions libmysofa calls (strcpy, fopen...) are the standard ones on every system
    target_compile_definitions(grms_mysofa PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
target_include_directories(grms_mysofa PRIVATE ${GRMS_MYSOFA_GENERATED})
target_include_directories(grms_mysofa SYSTEM PUBLIC ${GRMS_MYSOFA_SRC}/hrtf ${GRMS_MYSOFA_GENERATED})
find_library(GRMS_MATH_LIBRARY m)
target_link_libraries(grms_mysofa PRIVATE grms_zlib_inflate $<$<BOOL:${GRMS_MATH_LIBRARY}>:${GRMS_MATH_LIBRARY}>)
