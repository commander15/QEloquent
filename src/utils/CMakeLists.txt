target_headers(QEloquent
    PUBLIC
        dictionary.h
        result.h error.h
        namingconvention.h
        listproxy.h itemproxy.h
        collection.h paginator.h
        type_traits.h
    PRIVATE
        dictionary_p.h
        namingconvention_p.h
)

target_sources(QEloquent
    PRIVATE
        dictionary.cpp
        error.cpp
        namingconvention.cpp
)
