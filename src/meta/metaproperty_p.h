#ifndef METAPROPERTY_P_H
#define METAPROPERTY_P_H

#include "metaproperty.h"

#include <QEloquent/data.h>

#include <QMetaType>
#include <QMetaProperty>
#include <QMetaMethod>
#include <QTimeZone>

namespace QEloquent {

class MetaPropertyData : public QSharedData
{
public:
    QString propertyName;
    QString fieldName;
    QMetaType metaType;
    MetaProperty::PropertyAttributes attributes;
    MetaProperty::PropertyType propertyType;
    bool dataProp = false;

    QTimeZone timeZone;

    QMetaProperty metaProperty;
    QMetaMethod getter;
    QMetaMethod setter;

    bool isReadable() const {
        if (propertyType == MetaProperty::DynamicProperty) return true;
        return (metaProperty.isValid() && metaProperty.isReadable())
               || getter.isValid();
    }

    bool isWritable() const {
        if (propertyType == MetaProperty::DynamicProperty) return true;
        return (metaProperty.isValid() && metaProperty.isWritable())
               || setter.isValid();
    }
};

class MetaValue
{
public:
    template<typename PropType>
    static bool matchString(const QVariant &val, const QExplicitlySharedDataPointer<MetaPropertyData> &data)
    { return matchTypes<PropType, QString, QByteArray>(val, data); }

    template<typename PropType>
    static bool matchBasicString(const QVariant &val, const QExplicitlySharedDataPointer<MetaPropertyData> &data)
    { return matchBasicTypes<PropType, QString, QByteArray>(val, data); }

    template<typename PropType, typename... ValTypes>
    static bool matchTypes(const QVariant &val, const QExplicitlySharedDataPointer<MetaPropertyData> &data)
    {
        return matchBasicTypes<PropType, ValTypes..., Data<ValTypes>...>(val, data)
        || matchBasicTypes<Data<PropType>, ValTypes..., Data<ValTypes>...>(val, data);
    }

    template<typename PropType, typename... ValTypes>
    static bool matchBasicTypes(const QVariant &val, const QExplicitlySharedDataPointer<MetaPropertyData> &data)
    {
        if (!matchesMetaType<PropType>(data->metaType))
            return false;

        const QMetaType valType = val.metaType();
        if (!valType.isValid() || !data->metaType.isValid())
            return false;

        return ((matchesMetaType<ValTypes>(valType)) || ...);
    }

    template<typename T>
    static bool matchesMetaType(const QMetaType &valType)
    {
        const QMetaType candidate = QMetaType::fromType<T>();
        return candidate.isValid() && valType == candidate;
    }
};

}

#endif // METAPROPERTY_P_H
