#include "metaproperty.h"
#include "metaproperty_p.h"

#include <QEloquent/model_a.h>
#include <QEloquent/data.h>
#include <QEloquent/private/model_p.h>

#include <QMetaType>
#include <QVariant>
#include <QDateTime>
#include <QTimeZone>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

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

QTimeZone MetaProperty::timeZone() const
{
    return data->timeZone;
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

bool MetaProperty::write(Model *model, const QVariant &value, bool dirty) const
{
    if (model == nullptr)
        return false;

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

        if (!dirty)
            d->setDirty(false);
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

    if (!d->generate(*this))
        return false;

    return writeRaw(model, raw);
}

QVariant MetaProperty::fixValue(const QVariant &value) const
{
    if (!value.metaType().isValid() || !data->metaType.isValid())
        return value;

    if (value.metaType() == data->metaType)
        return value;

    auto transform = [&value](const std::function<QVariant(const QString &)> &callback) {
        const QString &str = value.toString();
        if (str.isEmpty())
            return value;

        const QVariant fixed = callback(str);
        return (fixed.isNull() ? value : fixed);
    };

    // Auto parse datetime (UTC if no tz data available)
    if (MetaValue::matchString<QDateTime>(value, data->metaType)) {
        return transform([this](const QString &str) {
            static const QList<Qt::DateFormat> formats =
                { Qt::ISODateWithMs, Qt::ISODate, Qt::RFC2822Date, Qt::TextDate };

            QDateTime dt;
            for (const Qt::DateFormat &format : formats) {
                dt = QDateTime::fromString(str, format);
                if (dt.isValid())
                    break;
            }

            if (!dt.isValid())
                return QVariant();

            Qt::TimeSpec spec = dt.timeSpec();
            if (spec == Qt::UTC || spec == Qt::OffsetFromUTC || spec == Qt::TimeZone)
                dt = dt.toTimeZone(data->timeZone);
            else
                dt = QDateTime(dt.date(), dt.time(), data->timeZone);

            return QVariant::fromValue(dt);
        });
    }

    // Auto parse date
    if (MetaValue::matchString<QDate>(value, data->metaType)) {
        return transform([](const QString &str) {
            const QDate date = QDate::fromString(str, Qt::ISODate);
            return date.isValid() ? QVariant::fromValue(date) : QVariant();
        });
    }

    // Auto parse time
    if (MetaValue::matchString<QTime>(value, data->metaType)) {
        return transform([](const QString &str) {
            const QTime time = QTime::fromString(str, Qt::ISODate);
            return time.isValid() ? QVariant::fromValue(time) : QVariant();
        });
    }

    // Auto parse JSON Object
    if (MetaValue::matchBasicString<QJsonObject>(value, data->metaType)) {
        return transform([](const QString &str) {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8(), &error);
            if (error.error == QJsonParseError::NoError && doc.isObject())
                return QVariant::fromValue(doc.object());
            else
                return QVariant();
        });
    }

    // Auto parse JSON Array
    if (MetaValue::matchBasicString<QJsonArray>(value, data->metaType)) {
        return transform([](const QString &str) {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8(), &error);
            if (error.error == QJsonParseError::NoError && doc.isArray())
                return QVariant::fromValue(doc.array());
            else
                return QVariant();
        });
    }

    // If we can't fix, we return as is
    return value;
}

QVariant MetaProperty::generateValue(const Model *model) const
{
    if (model == nullptr)
        return QVariant();

    QVariant raw = readRaw(model);
    AbstractData *d = AbstractData::fromVariant(raw);

    if (d == nullptr)
        return QVariant();

    return d->generateValue(*this);
}

MetaObject MetaProperty::metaObject() const
{
    return MetaObject(data->metaObjectData);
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

    auto &dynamicProperties = static_cast<const ModelPrivate *>(model->data.get())->dynamicProperties;
    if (data->propertyType == DynamicProperty && dynamicProperties.contains(data->propertyName)) {
        value = dynamicProperties.value(data->propertyName);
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
        if (value.isNull() && (!AbstractData::inside(value) && data->metaProperty.isResettable()))
            return data->metaProperty.resetOnGadget(model);
        else
            return data->metaProperty.writeOnGadget(model, value);
    }

    if (data->propertyType == DynamicProperty) {
        DataMap &dynamic = static_cast<ModelPrivate *>(model->data.get())->dynamicProperties;
        dynamic.insert(data->propertyName, value);
        return true;
    }

    return false;
}

} // namespace QEloquent
