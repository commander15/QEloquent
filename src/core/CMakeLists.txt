target_headers(QEloquent
    PUBLIC
        global.h config.h
        data.h datamap.h
        connection.h
        transactionguard.h
    PRIVATE
        debug_p.h
        connection_p.h
)

target_sources(QEloquent
    PRIVATE
        data.cpp datamap.cpp
        debug.cpp
        connection.cpp
        transactionguard.cpp
)

configure_file(config.h.in ${CMAKE_CURRENT_SOURCE_DIR}/config.h @ONLY)
