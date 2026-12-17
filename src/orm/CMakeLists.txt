target_headers(QEloquent
    PUBLIC
        data.h id.h
        model.h model_a.h smartmodel.h
        modelhelpers.h modelmaker.h querybuilder.h
        relation.h relationbuilder.h
    PRIVATE
        model_p.h
        relation_p.h relation_impl.h
)

target_sources(QEloquent
    PRIVATE
        data.cpp id.cpp
        model.cpp smartmodel.cpp
        relation.cpp relationbuilder.cpp
)
