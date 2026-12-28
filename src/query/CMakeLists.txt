target_headers(QEloquent
    PUBLIC
        query.h queryview.h queryable.h
        query_types.h queryvalue.h
        querygenerator.h
        queryrunner.h
    PRIVATE
        query_p.h
)

target_sources(QEloquent
    PRIVATE
        query.cpp queryview.cpp query.dox
        query_types.cpp queryvalue.cpp
        querygenerator.cpp
        queryrunner.cpp
)
