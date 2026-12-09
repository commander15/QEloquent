#ifndef QELOQUENT_METAPROPERTY_H
#define QELOQUENT_METAPROPERTY_H

#include <QEloquent/global.h>

#include <QVariant>
#include <QSharedDataPointer>

class QMetaProperty;
class QMetaMethod;

namespace QEloquent {

class Model;
class AbstractData;

class MetaPropertyData;
class QELOQUENT_EXPORT MetaProperty
{
public:
    enum PropertyAttributeFlag {
        NoAttibutes = 0x0,
        PrimaryProperty = 0x1,
        LabelProperty = 0x2,
        GeneratedProperty = 0x4,
        CreationTimestamp = 0x20,
        UpdateTimestamp = 0x40,
        DeletionTimestamp = 0x80,
        HiddenProperty = 0x1000,
        FillableProperty = 0x2000,
        DatabaseField = 0x4000
    };
    Q_DECLARE_FLAGS(PropertyAttributes, PropertyAttributeFlag)

    enum PropertyType {
        StandardProperty = 0x0,
        DynamicProperty = 0x2,
        ComputedProperty = 0x10,
        RelationProperty = 0x80,
        AppendedProperty = ComputedProperty
    };

    MetaProperty();
    MetaProperty(const MetaProperty &);
    MetaProperty(MetaProperty &&);
    MetaProperty &operator=(const MetaProperty &);
    MetaProperty &operator=(MetaProperty &&);
    ~MetaProperty();

    QString propertyName() const;
    QString fieldName() const;
    QMetaType metaType() const;

    bool hasAttribute(PropertyAttributeFlag flag) const;
    PropertyAttributes attributes() const;

    PropertyType propertyType() const;

    bool isDirty(const Model *model) const;
    bool isNull(const Model *model) const;
    QVariant read(const Model *model) const;
    bool write(Model *model, const QVariant &value) const;
    bool generate(Model *model, bool overwrite = true) const;

    bool isWritable() const;
    bool isValid() const;

    bool operator==(const MetaProperty &other) const;

private:
    MetaProperty(MetaPropertyData *data);

    QVariant readRaw(const Model *model) const;
    bool writeRaw(Model *model, const QVariant &value) const;

    template<typename PropType, typename ValType>
    bool matchTypes(const QVariant &val) const
    {
        const QMetaType propType = this->metaType();
        if (!propType.isValid() || propType != QMetaType::fromType<PropType>())
            return false;

        const QMetaType valType = val.metaType();
        if (!valType.isValid() || valType != QMetaType::fromType<ValType>())
            return false;

        return true;
    }

    QExplicitlySharedDataPointer<MetaPropertyData> data;

    friend class MetaObject;
    friend class MetaObjectGeneration;
};

} // namespace QEloquent

Q_DECLARE_OPERATORS_FOR_FLAGS(QEloquent::MetaProperty::PropertyAttributes)

#endif // QELOQUENT_METAPROPERTY_H
