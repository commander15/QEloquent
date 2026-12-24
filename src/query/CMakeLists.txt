target_headers(QEloquent
    PUBLIC
        query.h queryable.h
        querygenerator.h
        queryrunner.h
    PRIVATE
        query_p.h
)

target_sources(QEloquent
    PRIVATE
        query.cpp query.dox
        querygenerator.cpp
        queryrunner.cpp
)
