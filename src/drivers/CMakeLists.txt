target_headers(QEloquent
    PUBLIC
        driver.h driverfactory.h
    PRIVATE
        driver_p.h
        impl/sqlitedriver_p.h
        #impl/mysqldriver_p.h
        #impl/postgresdriver_p.h
)

target_sources(QEloquent
    PRIVATE
        driver.cpp driverfactory.cpp
        impl/sqlitedriver.cpp
        #impl/mysqldriver.cpp
        #impl/postgresdriver.cpp
)
