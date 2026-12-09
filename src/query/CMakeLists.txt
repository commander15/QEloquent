target_headers(QEloquent
    PUBLIC
        query.h error.h
        querygenerator.h
        queryrunner.h
        queryable.h
)

target_sources(QEloquent
    PRIVATE
        query.cpp error.cpp
        querygenerator.cpp
        queryrunner.cpp
)
