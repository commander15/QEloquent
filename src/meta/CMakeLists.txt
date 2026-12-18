target_headers(QEloquent
    PUBLIC
        metaobjectregistry.h
        metaobject.h metaproperty.h
    PRIVATE
        metaobject_p.h metaproperty_p.h
        generation/metaobjectgeneration_p.h
        generation/metainfoextractor_p.h
)

target_sources(QEloquent
    PRIVATE
        metaobjectregistry.cpp
        metaobject.cpp metaproperty.cpp
        generation/metaobjectgeneration.cpp
        generation/metainfoextractor.cpp
)
