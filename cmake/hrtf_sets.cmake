# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# The heads the listener hears through (docs/hrtf-set.md): SADIE II V2-2 (University of York, Apache 2.0), its KU100
# (D1) and its KEMAR (D2), each at 44.1, 48 and 96 kHz, with its licence. Downloaded at configure time from the Zenodo
# record, each file checked against its SHA-256 (a file already there with the right hash is not downloaded again).
#
#   target grms_sadie2: GRMS_SADIE2_DIR, the folder holding LICENSE.txt and <head>_HRIR_SOFA/<head>_*.sofa
set(GRMS_SADIE2_RECORD https://zenodo.org/records/12092466/files)
set(GRMS_SADIE2_DIR ${CMAKE_BINARY_DIR}/hrtf/sadie2)

# downloads `file` of the record into the folder, checked; an archive is unpacked beside it
function(grms_fetch_sadie2 file sha256)
    set(destination ${GRMS_SADIE2_DIR}/${file})
    file(DOWNLOAD ${GRMS_SADIE2_RECORD}/${file}?download=1 ${destination}
        EXPECTED_HASH SHA256=${sha256}
        TLS_VERIFY ON
        STATUS status)
    list(GET status 0 code)
    if(NOT code EQUAL 0)
        list(GET status 1 reason)
        message(FATAL_ERROR "SADIE II: ${file} could not be downloaded (${reason})")
    endif()
    if(file MATCHES "\\.zip$")
        string(REGEX REPLACE "\\.zip$" "" folder ${file})
        if(NOT EXISTS ${GRMS_SADIE2_DIR}/${folder})
            file(ARCHIVE_EXTRACT INPUT ${destination} DESTINATION ${GRMS_SADIE2_DIR})
        endif()
    endif()
endfunction()

grms_fetch_sadie2(LICENSE.txt      49bbe9114e49214df2ccc324cb3ac8d1d1aa1c3a0947f94c286765e86647b32e)
grms_fetch_sadie2(D1_HRIR_SOFA.zip 366321fa78f211bacc0ec6bea96701625b196a5db54ec16748b0eab0b9705f75)
grms_fetch_sadie2(D2_HRIR_SOFA.zip 2561af2c09688c95f3909303cd2ac51cb8c15abb574903f17f635e1376cbce94)

add_library(grms_sadie2 INTERFACE)
target_compile_definitions(grms_sadie2 INTERFACE GRMS_SADIE2_DIR="${GRMS_SADIE2_DIR}")
