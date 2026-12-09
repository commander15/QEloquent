#ifndef QELOQUENT_MODEL_H
#define QELOQUENT_MODEL_H

#include <QEloquent/model_a.h>
#include <QEloquent/smartmodel.h>
#include <QEloquent/modelhelpers.h>

#define QELOQUENT_MODEL_GET_MACRO(_1, _2, NAME, ...) NAME

/*!
    @macro QELOQUENT_MODEL(Class[, ID])
    @brief Dispatches to @c QELOQUENT_MODEL_BASE(Class) when given one argument,
    or @c QELOQUENT_MODEL_SMART(Class, ID) when given two arguments.
*/
#define QELOQUENT_MODEL(...) \
    QELOQUENT_MODEL_GET_MACRO(__VA_ARGS__, QELOQUENT_MODEL_SMART, QELOQUENT_MODEL_BASE)(__VA_ARGS__)

/*!
    @macro QELOQUENT_MODEL_BASE(Class)
    @brief Generates a templated constructor accepting a pointer to any type @c T
    derived from @a Class, forwarding its @c QMetaObject to @c Class(const QMetaObject &).
*/
#define QELOQUENT_MODEL_BASE(Class) \
    protected: \
        template<typename T, typename = std::enable_if_t<std::is_base_of_v<Class, T>>> \
        explicit Class(T *) : Class(T::staticMetaObject) {} \
    QELOQUENT_MODEL_HELPERS(Class)

/*!
    @macro QELOQUENT_MODEL_SMART(Class, ID)
    @brief Generates a templated constructor accepting a pointer to any type @c T
    derived from @a Class along with an @c IDType defaulting to @a ID, forwarding
    @c T::staticMetaObject and the ID mode to @a Class.
*/
#define QELOQUENT_MODEL_SMART(Class, ID) \
    protected: \
        template<typename T, typename = std::enable_if_t<std::is_base_of_v<Class, T>>> \
        explicit Class(T *, IDType idType = ID) : Class(T::staticMetaObject, idType) {} \
    QELOQUENT_MODEL_HELPERS(Class)

#endif // QELOQUENT_MODEL_H
