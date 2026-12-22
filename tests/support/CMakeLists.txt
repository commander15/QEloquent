qt_add_library(qeloquent_test_support STATIC
    main.cpp
    test.h test.cpp
    print.h print.cpp
)

target_link_libraries(qeloquent_test_support PUBLIC GTest::gtest QEloquent)

set(INCLUDE_DIR ${CMAKE_BINARY_DIR}/include)
file(GLOB HEADERS *.h)
generate_nested_headers(${INCLUDE_DIR}/qeltest ${HEADERS})
target_include_directories(qeloquent_test_support PUBLIC ${INCLUDE_DIR})

target_compile_definitions(
    qeloquent_test_support
    PRIVATE
        TEST_DATA_DIR="${TEST_DATA}"
        TEST_DB_NAME="${TEST_DB}"
)