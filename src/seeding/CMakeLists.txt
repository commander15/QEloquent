target_headers(QEloquent
    PUBLIC
        seeder.h
    PRIVATE
        seeder_p.h
)

target_sources(QEloquent
    PRIVATE
        seeder.cpp
)

target_compile_definitions(QEloquent
    PUBLIC
        QELOQUENT_SEEDING_SUPPORT
)