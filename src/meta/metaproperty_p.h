#ifndef METAPROPERTY_P_H
#define METAPROPERTY_P_H

#include "metaproperty.h"

#include <QEloquent/data.h>
#include <QEloquent/private/metaobject_p.h>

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

    QExplicitlySharedDataPointer<MetaObjectPrivate> metaObjectData;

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
    static bool matchString(const QVariant &val, const QMetaType &propMetaType)
    { return matchTypes<PropType, QString, QByteArray>(val, propMetaType); }

    template<typename PropType>
    static bool matchBasicString(const QVariant &val, const QMetaType &propMetaType)
    { return matchBasicTypes<PropType, QString, QByteArray>(val, propMetaType); }

    template<typename PropType, typename... ValTypes>
    static bool matchTypes(const QVariant &val, const QMetaType &propMetaType)
    {
        return matchBasicTypes<PropType, ValTypes..., Data<ValTypes>...>(val, propMetaType)
        || matchBasicTypes<Data<PropType>, ValTypes..., Data<ValTypes>...>(val, propMetaType);
    }

    template<typename PropType, typename... ValTypes>
    static bool matchBasicTypes(const QVariant &val, const QMetaType &propMetaType)
    {
        if (!matchesMetaType<PropType>(propMetaType))
            return false;

        const QMetaType valType = val.metaType();
        if (!valType.isValid() || !propMetaType.isValid())
            return false;

        return ((matchesMetaType<ValTypes>(valType)) || ...);
    }

    template<typename T>
    static bool matchesMetaType(const QMetaType &valType)
    {
        const QMetaType candidate = QMetaType::fromType<T>();
        return candidate.isValid() && valType == candidate;
    }

    template<typename T, typename B>
    static bool matchesMultiMetaType(const QMetaType &valType) {
        QMetaType candidate = QMetaType::fromType<T>();
        if (candidate.isValid() && valType == candidate) return true;

        candidate = QMetaType::fromType<B>();
        if (candidate.isValid() && valType == candidate) return true;

        return false;
    }
};


template<>
inline bool MetaValue::matchesMetaType<Timestamp>(const QMetaType &valType)
{ return matchesMultiMetaType<Timestamp, Data<QDateTime>>(valType); }

template<>
inline bool MetaValue::matchesMetaType<Data<QDateTime>>(const QMetaType &valType)
{ return matchesMultiMetaType<Timestamp, Data<QDateTime>>(valType); }

}

#endif // METAPROPERTY_P_H
