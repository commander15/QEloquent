target_headers(QEloquent
    PUBLIC
        query.h queryview.h queryable.h
        grammar.h
        querygenerator.h
        queryrunner.h
    PRIVATE
        query_p.h
        grammar_p.h
)

target_sources(QEloquent
    PRIVATE
        query.cpp queryview.cpp query.dox
        grammar.cpp
        querygenerator.cpp
        queryrunner.cpp
)
