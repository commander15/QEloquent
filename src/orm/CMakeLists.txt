target_headers(QEloquent
    PUBLIC
        entity.h
        id.h
        namespace.h
        model.h model_a.h smartmodel.h
        modelhelpers.h modelmaker.h querybuilder.h
        relation.h relationbuilder.h
        relation_impl/relation_data.h
        relation_impl/relation_base_impl.h
        relation_impl/relation_has_impl.h
        relation_impl/relation_belongsto_impl.h
    PRIVATE
        model_p.h
)

target_sources(QEloquent
    PRIVATE
        entity.cpp 
        id.cpp
        namespace.cpp
        model.cpp smartmodel.cpp
        relationbuilder.cpp
        relation_impl/relation_data.cpp
)
