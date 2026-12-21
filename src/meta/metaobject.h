#ifndef QELOQUENT_METAOBJECT_H
#define QELOQUENT_METAOBJECT_H

#include <QEloquent/global.h>
#include <QEloquent/metaproperty.h>

#include <QSharedDataPointer>

class QMetaObject;
class QMetaProperty;
class QMetaMethod;

class QSqlRecord;
class QSqlField;

namespace QEloquent {

class MetaProperty;
class MetaNamespace;
class DataMap;
class Model;
class NamingConvention;
class Connection;

class MetaObjectPrivate;
class QELOQUENT_EXPORT MetaObject
{
public:
    enum PropertyNameResolution {
        ResolveByPropertyName,
        ResolveByFieldName
    };

    enum PropertyFilterFlag {
        StandardProperties = 0x1,
        DynamicProperties = 0x2,
        AppendedProperties = 0x4,
        RelationProperties = 0x8,
        DirtyPropertiesOnly = 0x16,
        NonNullProperiesOnly = 0x32,
        AllProperties = StandardProperties | DynamicProperties | AppendedProperties | RelationProperties
    };
    Q_DECLARE_FLAGS(PropertyFilters, PropertyFilterFlag)

    MetaObject();
    MetaObject(const MetaObject &);
    MetaObject(MetaObject &&);
    MetaObject &operator=(const MetaObject &);
    MetaObject &operator=(MetaObject &&);
    ~MetaObject();

    bool operator==(const MetaObject &rhs) const;

    QByteArray className() const;
    QString tableName() const;
    QString fullTableName() const;

    MetaProperty primaryProperty() const;
    MetaProperty foreignProperty() const;

    bool hasLabelProperty() const;
    MetaProperty labelProperty() const;

    bool hasCreationTimestamp() const;
    MetaProperty creationTimestamp() const;

    bool hasUpdateTimestamp() const;
    MetaProperty updateTimestamp() const;

    bool hasDeletionTimestamp() const;
    MetaProperty deletionTimestamp() const;

    MetaProperty property(const QString &name, PropertyNameResolution resolution = ResolveByPropertyName) const;
    QList<MetaProperty> properties(MetaProperty::PropertyAttributes attributes,
                                   PropertyFilters filters = AllProperties) const;
    QList<MetaProperty> properties(PropertyFilters filters = AllProperties) const;
    QList<MetaProperty> properties(const std::function<bool(const MetaProperty &prop)> &pred) const;

    const MetaNamespace *schema() const;

    DataMap read(const Model *model,
                 MetaProperty::PropertyAttributes attributes,
                PropertyFilters filters = AllProperties,
                PropertyNameResolution resolution = ResolveByPropertyName) const;

    DataMap read(const Model *model,
                 const QList<MetaProperty> &properties,
                 PropertyNameResolution resolution = ResolveByPropertyName) const;

    DataMap read(const Model *model,
                 PropertyNameResolution resolution = ResolveByPropertyName) const;

    int write(Model *model,
              const DataMap &data,
              PropertyNameResolution resolution = ResolveByPropertyName) const;

    int generate(Model *model, bool overwrite = true) const;

    DataMap readFillableFields(const Model *model) const;
    bool writeFillableFields(Model *model, const DataMap &data);

    QStringList hiddenFieldNames() const;
    QStringList fillableFieldNames() const;
    QStringList appendFieldNames() const;
    QStringList relations() const;

    NamingConvention *namingConvention() const;
    QString nammingConventionName() const;

    QString connectionName() const;
    Connection connection() const;

    bool isValid() const;

    template<typename T, std::enable_if<std::is_base_of<Model, T>::value>::type* = nullptr>
    static const MetaObject *from() { return fromQtMetaObject(&T::staticMetaObject, true); }
    static const MetaObject *fromQtMetaObject(const QMetaObject *metaObject, bool cache = true);

private:
    MetaObject(MetaObjectPrivate *data);
    MetaObject(const QExplicitlySharedDataPointer<MetaObjectPrivate> &data);

    QExplicitlySharedDataPointer<MetaObjectPrivate> d;

    friend class MetaObjectGeneration;
    friend class MetaProperty;
};

}

Q_DECLARE_OPERATORS_FOR_FLAGS(QEloquent::MetaObject::PropertyFilters)

#endif // QELOQUENT_METAOBJECT_H
