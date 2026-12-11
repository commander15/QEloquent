#ifndef QELOQUENT_METAOBJECTBUILDER_H
#define QELOQUENT_METAOBJECTBUILDER_H

#include <QEloquent/global.h>
#include <QEloquent/metaobject.h>

namespace QEloquent {

class MetaPropertyBuilder;

class MetaObjectBuilderPrivate;
class QELOQUENT_EXPORT MetaObjectBuilder
{
    Q_DISABLE_COPY_MOVE(MetaObjectBuilder)

public:
    MetaObjectBuilder(const QString &className);
    ~MetaObjectBuilder();

    MetaObjectBuilder &table(const QString &name);

    MetaObjectBuilder &primary(const QString &property);
    MetaObjectBuilder &foreign(const QString &property);

    MetaObjectBuilder &timestamps(const QString &creationProperty, const QString &updateProperty);
    MetaObjectBuilder &timestamps(const QString &creationProperty, const QString &updateProperty, const QString &deletionProperty);

    MetaPropertyBuilder property(const QString &name, const QMetaType &type);
    MetaPropertyBuilder property(const QString &name, const QString &field, const QMetaType &type);

    MetaObjectBuilder &naming(const QString &name);
    MetaObjectBuilder &connection(const QString &name);

    MetaObject build();

private:
    QExplicitlySharedDataPointer<MetaObjectBuilderPrivate> d;
};

class QELOQUENT_EXPORT MetaPropertyBuilder
{
public:
    enum Timestamp {
        CreatedAt = MetaProperty::CreationTimestamp,
        UpdatedAt = MetaProperty::UpdateTimestamp,
        DeletedAt = MetaProperty::DeletionTimestamp
    };

    MetaPropertyBuilder &field(const QString &name);

    MetaPropertyBuilder &primary(bool on = true) { return attribute(MetaProperty::PrimaryProperty, on); }
    MetaPropertyBuilder &label(bool on = true);
    MetaPropertyBuilder &generated(bool on = true);

    MetaPropertyBuilder &hidden(bool on = true);
    MetaPropertyBuilder &fillable(bool on = true);
    MetaPropertyBuilder &database(bool on = true);

    MetaPropertyBuilder &timestamp(Timestamp timestamp, bool on = true)
    { return attribute(static_cast<MetaProperty::PropertyAttributeFlag>(timestamp), on); }

    MetaPropertyBuilder &attribute(MetaProperty::PropertyAttributeFlag attribute, bool on = true);

private:
    MetaPropertyBuilder(const QString &name, const QMetaType &type, class MetaObjectBuilderPrivate *builderData);

    MetaPropertyData *data;

    friend class MetaObjectBuilder;
};

} // namespace QEloquent

#endif // QELOQUENT_METAOBJECTBUILDER_H
