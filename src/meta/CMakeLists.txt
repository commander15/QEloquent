target_headers(QEloquent
    PUBLIC
        metanamespace.h
        metaobject.h metaproperty.h
        metaregistry.h
    PRIVATE
        metaobject_p.h metaproperty_p.h
        generation/metaobjectgeneration_p.h
        generation/metainfoextractor_p.h
)

target_sources(QEloquent
    PRIVATE
        metanamespace.cpp
        metaobject.cpp metaproperty.cpp
        metaregistry.cpp
        generation/metaobjectgeneration.cpp
        generation/metainfoextractor.cpp
)
