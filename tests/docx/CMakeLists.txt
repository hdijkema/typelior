cmake_minimum_required(VERSION 3.24)
project(typelior-docx-io-tests LANGUAGES CXX)
set(TYPELIOR_DOCX_ENGINE_SOURCE "" CACHE PATH "Optional source checkout instead of installed engine")
if(TYPELIOR_DOCX_ENGINE_SOURCE AND NOT TARGET turjan::docx)
    set(TURJAN_BUILD_DOCX ON)
    set(TURJAN_BUILD_TESTS OFF)
    add_subdirectory("${TYPELIOR_DOCX_ENGINE_SOURCE}" "${CMAKE_CURRENT_BINARY_DIR}/engine")
elseif(NOT TARGET turjan::docx)
    find_package(turjan-docengine 0.42.0 CONFIG REQUIRED COMPONENTS docx)
endif()
add_executable(typelior-docx-io contracts.cpp)
target_link_libraries(typelior-docx-io PRIVATE turjan::docx)
if(MSVC)
    target_compile_options(typelior-docx-io PRIVATE /W4 /utf-8)
endif()
enable_testing()
add_test(NAME typelior-docx-roundtrip COMMAND typelior-docx-io "${CMAKE_CURRENT_BINARY_DIR}/generated")
set_tests_properties(typelior-docx-roundtrip PROPERTIES TIMEOUT 30)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_test(NAME typelior-docx-independent-contracts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/packages.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/packages")
set_tests_properties(typelior-docx-independent-contracts PROPERTIES TIMEOUT 40)
add_test(NAME typelior-docx-notes COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/notes.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/notes")
set_tests_properties(typelior-docx-notes PROPERTIES TIMEOUT 60)
set(TYPELIOR_DOCX_CORPUS_DIR "" CACHE PATH "Explicit pre-fetched pinned fixture cache")
set(typelior_mutation_corpus "")
if(TYPELIOR_DOCX_CORPUS_DIR)
    set(typelior_mutation_corpus --corpus "${TYPELIOR_DOCX_CORPUS_DIR}")
endif()
add_test(NAME typelior-docx-mutations COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/mutations.py" "$<TARGET_FILE:typelior-docx-io>"
    "${CMAKE_CURRENT_BINARY_DIR}/mutations" ${typelior_mutation_corpus})
set_tests_properties(typelior-docx-mutations PROPERTIES TIMEOUT 240)
if(TYPELIOR_DOCX_CORPUS_DIR)
    add_test(NAME typelior-docx-corpus-diagnostics COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/corpora.py" "$<TARGET_FILE:typelior-docx-io>"
        "${TYPELIOR_DOCX_CORPUS_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/corpus-converted")
    set_tests_properties(typelior-docx-corpus-diagnostics PROPERTIES TIMEOUT 40 LABELS "diagnostic-contract;not-word-parity")
endif()

add_test(NAME typelior-docx-header-images COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/headers.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/header-images")
set_tests_properties(typelior-docx-header-images PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-review-profile COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/review.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/review-profile")
set_tests_properties(typelior-docx-review-profile PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-book-profile COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/book.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/book-profile")
set_tests_properties(typelior-docx-book-profile PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-structured-profile COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/structured.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/structured-profile")
set_tests_properties(typelior-docx-structured-profile PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-text-columns COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/columns.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/text-columns")
set_tests_properties(typelior-docx-text-columns PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-science-profile COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/science.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/science-profile")
set_tests_properties(typelior-docx-science-profile PROPERTIES TIMEOUT 60)

add_test(NAME typelior-docx-margin-frames COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/margin_frames.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/margin-frames")
set_tests_properties(typelior-docx-margin-frames PROPERTIES TIMEOUT 60)
add_test(NAME typelior-docx-stress-profile COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/stress_profiles.py" "$<TARGET_FILE:typelior-docx-io>" "${CMAKE_CURRENT_BINARY_DIR}/stress-profile")
set_tests_properties(typelior-docx-stress-profile PROPERTIES TIMEOUT 60)
