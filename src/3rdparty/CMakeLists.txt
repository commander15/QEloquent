# Common Ground
set(QELOQUENT_INCLUDE_DIR ${CMAKE_INSTALL_INCLUDEDIR}/QEloquent)

# tl/expected
set(TL_EXPECTED_INCLUDE_DIR ${QELOQUENT_INCLUDE_DIR}/tl/expected)
generate_nested_headers(${CMAKE_BINARY_DIR}/${TL_EXPECTED_INCLUDE_DIR} tl/expected/include/tl/expected.hpp)
install(FILES tl/expected/include/tl/expected.hpp DESTINATION ${TL_EXPECTED_INCLUDE_DIR})