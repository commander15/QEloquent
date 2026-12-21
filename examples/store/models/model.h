#ifndef MODEL_H
#define MODEL_H

#include <QEloquent/model.h>

template<typename Model>
using Relation = QEloquent::Relation<Model>;

class SimpleModel : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)

    QELOQUENT_MODEL(SimpleModel)

public:
    virtual ~SimpleModel() = default;

    int id = 0;
};

class SmartModel : public SimpleModel
{
    Q_GADGET
    Q_PROPERTY(QDateTime createdAt MEMBER createdAt)
    Q_PROPERTY(QDateTime updatedAt MEMBER updatedAt)

    QELOQUENT_MODEL(SmartModel)

public:
    virtual ~SmartModel() = default;

    QDateTime createdAt;
    QDateTime updatedAt;
};

class TestModel : public QEloquent::SmartModel
{
    Q_GADGET
    Q_CLASSINFO("orm:table", "Products")

    QELOQUENT_MODEL(TestModel)

public:
    TestModel() : SmartModel(IntegerID) {}
};

#endif // MODEL_H
