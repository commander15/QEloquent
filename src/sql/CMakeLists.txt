target_headers(QEloquent
    PUBLIC
        statement.h
        grammar.h
    PRIVATE
        grammar_p.h
)

target_sources(QEloquent
    PRIVATE
        statement.cpp
        grammar.cpp
)