qeloquent_test(
    Core
    connection_test.cpp
    querygenerator_test.cpp
    datetime_test.cpp
)

qeloquent_use(
    Core
    ../simple/common/models.h
)