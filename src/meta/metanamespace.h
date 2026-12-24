#ifndef QELOQUENT_METANAMESPACE_H
#define QELOQUENT_METANAMESPACE_H

#include <QEloquent/global.h>

#include <QSharedData>

namespace QEloquent {

class NamingConvention;
class Connection;

class MetaNamespaceData;
class QELOQUENT_EXPORT MetaNamespace
{
public:
    MetaNamespace();
    MetaNamespace(const MetaNamespace &);
    MetaNamespace(MetaNamespace &&);
    MetaNamespace &operator=(const MetaNamespace &);
    MetaNamespace &operator=(MetaNamespace &&);
    ~MetaNamespace();

    bool operator==(const MetaNamespace &);

    QByteArray namespaceName() const;
    QString schemaName() const;
    QString tablePrefix() const;

    QString namingConventionName() const;
    NamingConvention *namingConvention() const;

    QString connectionName() const;
    Connection connection() const;

    const MetaNamespace *parent() const;

    const QMetaObject *qtMetaObject() const;

    bool isValid() const;

    static const MetaNamespace *defaultNamespace();
    template<typename T>
    static const MetaNamespace *from() { return fromQtMetaObject(&T::staticMetaObject); }
    static const MetaNamespace *fromName(const QByteArrayView &name);
    static const MetaNamespace *fromQtMetaObject(const QMetaObject *metaObject);

private:
    MetaNamespace(MetaNamespaceData *data);

    QExplicitlySharedDataPointer<MetaNamespaceData> d;
};

} // namespace QEloquent

#endif // QELOQUENT_METANAMESPACE_H
