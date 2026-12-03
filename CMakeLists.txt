cmake_minimum_required(VERSION 3.30)

project(
    QEloquent
    VERSION 2.1.0
    DESCRIPTION "Qt most flexible ORM."
    HOMEPAGE_URL "commander15.github.io/QEloquent"
    LANGUAGES CXX C
)

option(QELOQUENT_BUILD_TESTS    "Build tests"         OFF)
option(QELOQUENT_BUILD_DOC      "Build documentation" ON)
option(QELOQUENT_BUILD_EXAMPLES "Build examples"      ON)

option(QELOQUENT_MIGRATIONS_SUPPORT "Enable migration support" ON)

# Qt specifics
set(CMAKE_AUTOMOC ON)

# Outputs
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# C++ 20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(cmake/Utils.cmake)

# Finding Qt
set(REQUIRED_MODULES Core Sql)
if (QELOQUENT_BUILD_EXAMPLES)
    list(APPEND OPTIONAL_MODULES Widgets)
endif()

find_package(Qt6 REQUIRED COMPONENTS ${REQUIRED_MODULES} OPTIONAL_COMPONENTS ${OPTIONAL_MODULES})

qt_standard_project_setup(REQUIRES 6.9.0)
qt_policy(SET QTP0003 NEW)

set(QT_DEPLOY_USE_PATCHELF ON)

# Findind expected
set(EXPECTED_BUILD_PACKAGE OFF)
set(EXPECTED_BUILD_TESTS   OFF)
include(FetchContent)
FetchContent_Declare(
    Expected
    GIT_REPOSITORY https://github.com/TartanLlama/expected.git
    GIT_TAG v1.3.1
)
FetchContent_MakeAvailable(Expected)

add_subdirectory(src)

if (QELOQUENT_BUILD_TESTS)
    set(ENV{CTEST_OUTPUT_ON_FAILURE} ON)
    enable_testing()
    add_subdirectory(tests)
endif()

if (QELOQUENT_BUILD_DOC)
    add_subdirectory(doc)
endif()

if (QELOQUENT_BUILD_EXAMPLES)
    if (Qt6Widgets_FOUND)
        add_subdirectory(examples/store)
    endif()
endif()

# CI/CD workflow

set(QT_VERSION 6.9.0)
set(LINUX_ARCH linux_gcc_64)
set(WINDOWS_ARCH win64_msvc2022_64)

set(CMAKE_CONFIG_ARGS
    -DBUILD_SHARED_LIBS=ON
    -DQELOQUENT_BUILD_TESTS=ON
    -DQELOQUENT_BUILD_DOC=ON
    -DQELOQUENT_BUILD_EXAMPLES=ON
)
string(JOIN " " CMAKE_CONFIG_ARGS ${CMAKE_CONFIG_ARGS})

file(READ notes/RELEASE-${PROJECT_VERSION}.md MAIL_TEXT)
string(JOIN "\\n\\n" MAIL_TEXT ${MAIL_TEXT})
string(REPLACE "\"" "\\\"" MAIL_TEXT ${MAIL_TEXT})
string(REPLACE "\n" "\\n" MAIL_TEXT ${MAIL_TEXT})

# Packaging
set(CPACK_PACKAGE_NAME qeloquent)
set(CPACK_PACKAGE_VENDOR Amadou Benjamain)
set(CPACK_PACKAGE_DIRECTORY packages)
set(CPACK_GENERATOR ZIP)

if (LINUX)
    list(APPEND CPACK_GENERATOR TGZ)
endif()

include(CPack)

# Generate CI/CD workflow file
configure_file(.github/workflows/ci-cd.yml.in ${CMAKE_CURRENT_SOURCE_DIR}/.github/workflows/ci-cd.yml @ONLY)