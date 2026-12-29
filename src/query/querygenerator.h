#ifndef QELOQUENT_QUERYGENERATOR_H
#define QELOQUENT_QUERYGENERATOR_H

#include <QEloquent/global.h>

class QIODevice;

namespace QEloquent {

class Query;
class QueryView;
class DataMap;
class Statement;
class Connection;

class QELOQUENT_EXPORT QueryGenerator
{
public:
    static Statement selectStatement(QueryView query);
    static Statement insertStatement(const DataMap &data, QueryView query);
    static Statement updateStatement(const DataMap &data, QueryView query);
    static Statement deleteStatement(QueryView query);

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    static QList<Statement> createTableStatements(const class TableBlueprint &blueprint, const Connection &connection);
    static QList<Statement> alterTableStatements(const TableBlueprint &blueprint, const Connection &connection);
#endif

    static QString escapeColumnName(const QString &name, const Connection &connection);
    static QString escapeTableName(const QString &name, const Connection &connection);

    static QString formatValue(const QVariant &value, const Connection &connection);
    static QString formatValue(const QVariant &value, const QMetaType &type, const Connection &connection);

    static QList<Statement> statementsFromScriptFile(const QString &fileName);
    static QList<Statement> statementsFromScriptDevice(QIODevice *device);
    static QList<Statement> statementsFromScriptContent(const QByteArray &content);
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYGENERATOR_H
