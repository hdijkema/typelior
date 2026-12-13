cmake_minimum_required(VERSION 3.24)
project(typelior-libreoffice-import-targets LANGUAGES NONE)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
set(TYPELIOR_DOCX_CORPUS_DIR "" CACHE PATH "Explicit pre-fetched pinned fixture cache")
set(TYPELIOR_DOCX_IO_EXECUTABLE "" CACHE FILEPATH "Built headless Typelior DOCX test consumer")
if(NOT IS_DIRECTORY "${TYPELIOR_DOCX_CORPUS_DIR}" OR NOT EXISTS "${TYPELIOR_DOCX_IO_EXECUTABLE}")
    message(FATAL_ERROR "Supply the fetched corpus cache and matching built DOCX consumer; no downloads/fallback")
endif()
enable_testing()
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" inventory)
string(JSON count LENGTH "${inventory}" cases)
math(EXPR last "${count}-1")
foreach(index RANGE ${last})
    string(JSON identity GET "${inventory}" cases ${index} id)
    add_test(NAME typelior-${identity} COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/campaign.py" "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json"
        "${TYPELIOR_DOCX_CORPUS_DIR}" "${TYPELIOR_DOCX_IO_EXECUTABLE}"
        "${CMAKE_CURRENT_BINARY_DIR}/results" --case "${identity}")
    set_tests_properties(typelior-${identity} PROPERTIES TIMEOUT 110 LABELS "docx;import-roundtrip;compatibility-target")
endforeach()
add_test(NAME typelior-word-target-contracts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/contracts.py")
set_tests_properties(typelior-word-target-contracts PROPERTIES TIMEOUT 20 LABELS "harness")
