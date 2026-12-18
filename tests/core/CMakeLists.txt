qeloquent_test(
    Core
    connection_test.cpp
    querygenerator_test.cpp
    datetime_test.cpp
    metadata_test.h metadata_test.cpp
    collection_test.h collection_test.cpp
)

qeloquent_use(
    Core
    ../simple/common/models.h
)