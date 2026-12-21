option(QELOQUENT_TESTS_USE_IN_MEMORY_DB "Use in memory DB for tests" ON)
if (QELOQUENT_TESTS_USE_IN_MEMORY_DB)
    set(TEST_DB ":memory:")
else()
    set(TEST_DB "${CMAKE_CURRENT_SOURCE_DIR}/database.db")
endif()

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(TEST_DATA ${PROJECT_SOURCE_DIR}/testdata)

# Get Google Test
set(GTest_VERSION 1.14.0)
set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
include(FetchContent)

set(GTest_find_args "")
if (LINUX)
    set(GTest_find_args FIND_PACKAGE_ARGS NAMES GTest ${GTest_VERSION})
endif()

FetchContent_Declare(GTest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v${GTest_VERSION}
    ${GTest_find_args}
)

FetchContent_MakeAvailable(GTest)

if (TARGET gtest AND NOT TARGET GTest::gtest)
    add_library(GTest::gtest ALIAS gtest)
endif()

include(GoogleTest)

add_subdirectory(support)

macro(qeloquent_test name)
    string(TOLOWER ${name} micro_name)
    set(exec_name qeloquent_${micro_name}_test)

    qt_add_executable(${exec_name} ${ARGN})
    target_link_libraries(${exec_name} PRIVATE qeloquent_test_support)

    if (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/common)
        file(GLOB HEADERS common/*.h)
        set(INCLUDE_DIR ${CMAKE_BINARY_DIR}/include/qeltest/${micro_name})
        file(GLOB SOURCES CONFIGURE_DEPENDS "common/*.cpp")
        file(GLOB HEADERS CONFIGURE_DEPENDS "common/*.h")
        set(ORIGINAL_HEADERS)

        set(MERGED_DIR "${CMAKE_CURRENT_BINARY_DIR}/merged_headers")
        file(MAKE_DIRECTORY "${MERGED_DIR}")

        foreach(SOURCE ${SOURCES})
            get_filename_component(BASE_NAME "${SOURCE}" NAME_WE)
            set(HEADER_PATH "${CMAKE_CURRENT_SOURCE_DIR}/common/${BASE_NAME}.h")

            # Check if the matching header exists in the HEADERS list
            if("${HEADER_PATH}" IN_LIST HEADERS)
                # 1. Remove the original files from your build lists so they aren't compiled twice
                # list(REMOVE_ITEM SOURCES "${SOURCE}")
                list(REMOVE_ITEM HEADERS "${HEADER_PATH}")

                # 2. Read contents of both files
                file(READ "${HEADER_PATH}" HEADER_CONTENT)
                file(READ "${SOURCE}" SOURCE_CONTENT)

                # Optional: Strip the local #include "${BASE_NAME}.h" from the .cpp content
                string(REGEX REPLACE "#include[ \t]+[\"<]${BASE_NAME}\\.h[\">]" "" SOURCE_CONTENT "${SOURCE_CONTENT}")

                # 3. Write the combined file to the build directory
                set(MERGED_FILE "${MERGED_DIR}/${BASE_NAME}.h")
                file(WRITE "${MERGED_FILE}" "${HEADER_CONTENT}\n")
                file(APPEND "${MERGED_FILE}" "// ${BASE_NAME}.cpp")
                file(APPEND "${MERGED_FILE}" "${SOURCE_CONTENT}\n")

                # 4. Add headers for display in IDE
                list(APPEND ORIGINAL_HEADERS ${HEADER_PATH})
            endif()
        endforeach()

        generate_nested_headers(${INCLUDE_DIR} ${HEADERS})

        target_sources(${exec_name} PRIVATE ${HEADERS} ${ORIGINAL_HEADERS} ${SOURCES})
    endif()

    gtest_discover_tests(${exec_name} DISCOVERY_MODE PRE_TEST)

    # add_test(NAME QEloquent${name}Test COMMAND ${exec_name})
endmacro()

macro(qeloquent_use name file)
    string(TOLOWER ${name} micro_name)
    set(exec_name qeloquent_${micro_name}_test)
    target_sources(${exec_name} PRIVATE ${file})
endmacro()

# Tests
add_subdirectory(core)
if (QELOQUENT_SUPPORT_MIGRATIONS)
    add_subdirectory(migrations)
endif()
add_subdirectory(simple)
add_subdirectory(complex)