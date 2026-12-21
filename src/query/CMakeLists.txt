target_headers(QEloquent
    PUBLIC
        query.h queryable.h
        querygenerator.h
        queryrunner.h
)

target_sources(QEloquent
    PRIVATE
        query.cpp
        querygenerator.cpp
        queryrunner.cpp
)
