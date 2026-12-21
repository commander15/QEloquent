#ifndef QELOQUENT_MODEL_H
#define QELOQUENT_MODEL_H

#include <QEloquent/model_a.h>
#include <QEloquent/smartmodel.h>
#include <QEloquent/modelhelpers.h>
#include <QEloquent/relation.h>

/*!
    @macro QELOQUENT_MODEL(Class)
*/
#define QELOQUENT_MODEL(Class) _QELOQUENT_MODEL_A(Class)
#define QELOQUENT_MODEL_X(...) _QELOQUENT_MODEL_M(__VA_ARGS__, _QELOQUENT_MODEL_X, _QELOQUENT_MODEL_A)(__VA_ARGS__)
#define _QELOQUENT_MODEL_M(_1, _2, NAME, ...) NAME
#define _QELOQUENT_MODEL_A(Class) \
    QELOQUENT_MODEL_HELPERS_A(Class) \
    QELOQUENT_MODEL_BASE(Class)
#define _QELOQUENT_MODEL_X(Class, Base) \
    QELOQUENT_MODEL_HELPERS_A(Class) \
    QELOQUENT_MODEL_BASE(Class)

/*!
    @macro QELOQUENT_MODEL_BASE(Class)
*/
#define QELOQUENT_MODEL_BASE(Class)  \
public: \
    const QEloquent::MetaObject *metaObject() const override \
    { return buildMetaObject(&Class::staticMetaObject); } \
private:

#endif // QELOQUENT_MODEL_H
