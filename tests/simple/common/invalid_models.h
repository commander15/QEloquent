#ifndef SIMPLE_INVALID_MODELS_H
#define SIMPLE_INVALID_MODELS_H

#include <QEloquent/model.h>

class NoGadgetModel : public QEloquent::Model,
                      public QEloquent::ModelHelpers<NoGadgetModel>
{};

class NoPropertiesModel : public QEloquent::Model,
                          public QEloquent::ModelHelpers<NoPropertiesModel>
{ Q_GADGET };

class NoIdModel : public QEloquent::Model, public QEloquent::ModelHelpers<NoIdModel>
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name)

public:
    QString name;
};

#endif // SIMPLE_INVALID_MODELS_H
