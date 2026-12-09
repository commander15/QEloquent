#include "metaproperty.h"
#include "metaproperty_p.h"

#include <QEloquent/model_a.h>
#include <QEloquent/data.h>
#include "../orm/model_p.h"

#include <QMetaType>
#include <QVariant>
#include <QDateTime>
#include <QTimeZone>

namespace QEloquent {

MetaProperty::MetaProperty()
    : data(new MetaPropertyData)
{}

MetaProperty::MetaProperty(MetaPropertyData *data)
    : data(data)
{}

MetaProperty::MetaProperty(const MetaProperty &rhs)
    : data{rhs.data}
{}

MetaProperty::MetaProperty(MetaProperty &&rhs)
    : data{std::move(rhs.data)}
{}

MetaProperty &MetaProperty::operator=(const MetaProperty &rhs)
{
    if (this != &rhs)
        data = rhs.data;
    return *this;
}

MetaProperty &MetaProperty::operator=(MetaProperty &&rhs)
{
    if (this != &rhs)
        data = std::move(rhs.data);
    return *this;
}

MetaProperty::~MetaProperty() {}

QString MetaProperty::propertyName() const
{
    return data->propertyName;
}

QString MetaProperty::fieldName() const
{
    return data->fieldName;
}

QMetaType MetaProperty::metaType() const
{
    return data->metaType;
}

bool MetaProperty::hasAttribute(PropertyAttributeFlag flag) const
{
    return data->attributes.testFlag(flag);
}

MetaProperty::PropertyAttributes MetaProperty::attributes() const
{
    return data->attributes;
}

MetaProperty::PropertyType MetaProperty::propertyType() const
{
    return data->propertyType;
}

bool MetaProperty::isDirty(const Model *model) const
{
    if (model == nullptr)
        return false;

    const QVariant raw = readRaw(model);
    const AbstractData *d = AbstractData::fromVariant(raw);
    if (d != nullptr)
        return d->isDirty();

    return true;
}

bool MetaProperty::isNull(const Model *model) const
{
    if (model == nullptr)
        return true;

    const QVariant raw = readRaw(model);
    if (raw.isNull())
        return true;

    const AbstractData *d = AbstractData::fromVariant(raw);
    if (d != nullptr)
        return d->isNull();

    return false;
}

QVariant MetaProperty::read(const Model *model) const
{
    QVariant value = readRaw(model);

    const AbstractData *d = AbstractData::fromVariant(value);
    if (d != nullptr)
        value = d->value();

    return value;
}

bool MetaProperty::write(Model *model, const QVariant &value) const
{
    if (model == nullptr)
        return false;

    auto fixValue = [this](const QVariant &value) {
        // When parsing datetime from string, we consider it as UTC time
        if (matchTypes<QDateTime, QString>(value)) {
            const QString str = value.toString();
            if (str.isEmpty())
                return QVariant();

            QDateTime time = QDateTime::fromString(str, Qt::ISODate);
            time.setTimeZone(QTimeZone::utc());
            return QVariant(time);
        }

        return value;
    };

    QVariant val;

    if (data->dataProp) {
        if (AbstractData::inside(value))
            return writeRaw(model, value);

        val = QVariant(data->metaType);
        AbstractData *d = AbstractData::fromVariant(val);
        if (d == nullptr)
            return false;

        if (value.isNull())
            d->clear();
        else if (!d->setValue(fixValue(value)))
            return false;
    } else {
        val = fixValue(value);
    }

    return writeRaw(model, val);
}

bool MetaProperty::generate(Model *model, bool overwrite) const
{
    if (model == nullptr)
        return false;

    QVariant raw = readRaw(model);
    AbstractData *d = AbstractData::fromVariant(raw);

    if (d == nullptr)
        return false;

    if (!overwrite && !d->isNull())
        return true;

    const DataContext context = {
        .connectionName = model->metaObject().connectionName()
    };

    if (!d->generate(context))
        return false;

    return writeRaw(model, raw);
}

bool MetaProperty::isWritable() const
{
    return data->isWritable();
}

bool MetaProperty::isValid() const
{
    return !data->propertyName.isEmpty() && data->metaType.isValid() && data->isReadable();
}

QVariant MetaProperty::readRaw(const Model *model) const
{
    QVariant value;

    if (model == nullptr)
        return value;

    if (data->propertyType == StandardProperty && data->metaProperty.isValid()) {
        value = data->metaProperty.readOnGadget(model);
    }

    if (data->propertyType == DynamicProperty && model->data->dynamicProperties.contains(data->propertyName)) {
        value = model->data->dynamicProperties.value(data->propertyName);
    }

    if (data->propertyType == ComputedProperty && data->getter.isValid()) {
        void *val = data->metaType.create();
        data->getter.invokeOnGadget(const_cast<Model *>(model), QGenericReturnArgument(data->metaType.name(), val));
        value = QVariant(data->metaType, val);
        data->metaType.destroy(val);
    }

    if (data->propertyType == RelationProperty && data->getter.isValid()) {
        void *val = data->metaType.create();
        data->getter.invokeOnGadget(const_cast<Model *>(model), QGenericReturnArgument(data->metaType.name(), val));
        value = QVariant(data->metaType, val);
        data->metaType.destroy(val);
    }

    return value;
}

bool MetaProperty::writeRaw(Model *model, const QVariant &value) const
{
    if (model == nullptr)
        return false;

    if (data->propertyType == StandardProperty && data->metaProperty.isValid()) {
        if (value.isNull() && data->metaProperty.isResettable())
            return data->metaProperty.resetOnGadget(model);
        else
            return data->metaProperty.writeOnGadget(model, value);
    }

    if (data->propertyType == DynamicProperty) {
        DataMap &dynamic = model->data->dynamicProperties;
        dynamic.insert(data->propertyName, value);
        return true;
    }

    return false;
}

} // namespace QEloquent
