#ifndef COLLECTION_TEST_H
#define COLLECTION_TEST_H

#include <QEloquent/model.h>
#include <QEloquent/serializable.h>

#include <QString>
#include <QVariant>

namespace CollectionTestUtils {

// Standalone Serializable types (NOT inheriting from QEloquent::Model)
class Tag : public QEloquent::Serializable
{
public:
    Tag() = default;
    explicit Tag(QString slug, QString label = {})
        : m_slug(std::move(slug))
        , m_label(label.isEmpty() ? m_slug : std::move(label))
    {}

    bool operator==(const Tag &other) const
    {
        return m_slug == other.m_slug && m_label == other.m_label;
    }

    const QString &slug() const { return m_slug; }
    const QString &label() const { return m_label; }

    QString serializationContext() const override
    {
        return QStringLiteral("CollectionTestUtils::Tag");
    }

    bool isListSerializable() const override { return false; }

    QList<QEloquent::DataMap> serialize(bool all = false) const override
    {
        QEloquent::DataMap map;
        map.insert(QStringLiteral("slug"), m_slug);
        if (all) {
            map.insert(QStringLiteral("label"), m_label);
        }
        return {map};
    }

private:
    QString m_slug;
    QString m_label;
};

class AuditEntry : public QEloquent::Serializable
{
public:
    AuditEntry() = default;
    AuditEntry(QString action, int code)
        : m_action(std::move(action))
        , m_code(code)
    {}

    bool operator==(const AuditEntry &other) const
    {
        return m_action == other.m_action && m_code == other.m_code;
    }

    const QString &action() const { return m_action; }
    int code() const { return m_code; }

    QString serializationContext() const override
    {
        return QStringLiteral("CollectionTestUtils::AuditEntry");
    }

    bool isListSerializable() const override { return false; }

    QList<QEloquent::DataMap> serialize(bool all = false) const override
    {
        QEloquent::DataMap map;
        map.insert(QStringLiteral("action"), m_action);
        if (all) {
            map.insert(QStringLiteral("code"), m_code);
        }
        return {map};
    }

private:
    QString m_action;
    int m_code = 0;
};

class Model : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)

    QELOQUENT_MODEL_BASE(Model)

public:
    int id = 0;
};

// Concrete QEloquent::Model subclasses for store tables
class Product : public Model
{
    Q_GADGET
    Q_CLASSINFO("orm:table", "Products")

    QELOQUENT_MODEL(Product)
};

class Category : public Model
{
    Q_GADGET
    Q_CLASSINFO("orm:table", "Categories")

    QELOQUENT_MODEL(Category)
};

class Stock : public Model
{
    Q_GADGET
    Q_CLASSINFO("orm:table", "Stocks")

    QELOQUENT_MODEL(Stock)
};

} // namespace CollectionTestUtils

#endif // COLLECTION_TEST_H
