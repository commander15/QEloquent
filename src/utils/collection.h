#ifndef QELOQUENT_COLLECTION_H
#define QELOQUENT_COLLECTION_H

#include <QEloquent/serializable.h>

#include <QList>
#include <QString>
#include <QVariant>
#include <QVariantList>

#include <algorithm>
#include <iterator>
#include <type_traits>
#include <typeinfo>

namespace QEloquent {

/**
*   @brief A list-backed collection of objects implementing @c Serializable with
*   model lookup and filtering helpers.
*   @tparam Object Element type stored in the collection.
**/
template<typename Object>
class Collection : public QList<Object>, public Serializable
{
    static_assert(std::is_default_constructible_v<Object>,
                  "Collection<Object> requires Object to be default-constructible.");

public:
    /** Constructs an empty collection. **/
    Collection() : m_objects(*this) {}

    /** Constructs a collection with @p objects. **/
    Collection(const QList<Object> &objects) : m_objects(*this) { m_objects = objects; }

    /*!
        Constructs a copy of @p other bound to this container.
    */
    Collection(const Collection &other)
        : QList<Object>(other)
        , m_objects(*this)
    {}

    /*!
        Move-constructs a collection from @p other bound to this container.
    */
    Collection(Collection &&other) noexcept
        : QList<Object>(std::move(other))
        , m_objects(*this)
    {}

    /*!
        Destroys the collection.
    */
    ~Collection() override = default;

    /*!
        Copy-assigns @p other while keeping @c m_objects bound to this instance.
    */
    Collection &operator=(const Collection &other)
    {
        if (this != &other) {
            QList<Object>::operator=(other);
            m_objects = *this;
        }
        return *this;
    }

    /** Move-assigns @p other while keeping @c m_objects bound to this instance. **/
    Collection &operator=(Collection &&other) noexcept
    {
        if (this != &other) {
            QList<Object>::operator=(std::move(other));
            m_objects = *this;
        }
        return *this;
    }


    /*!
        Copy-assigns @p other while keeping @c m_objects bound to this instance.
    */
    Collection &operator=(const QList<Object> &other)
    {
        if (this != &other) {
            QList<Object>::operator=(other);
            m_objects = *this;
        }
        return *this;
    }

    /** Move-assigns @p other while keeping @c m_objects bound to this instance. **/
    Collection &operator=(const QList<Object> &&other) noexcept
    {
        if (this != &other) {
            QList<Object>::operator=(std::move(other));
            m_objects = *this;
        }
        return *this;
    }

    /*!
        Compares two collections using @c QList element ordering.
    */
    bool operator<=>(const Collection &other) const
    {
        return m_objects <=> m_objects;
    }

    /*!
        Finds and returns the first element whose primary key matches @p key,
        or a default-constructed @c Object if none matches.
    */
    Object find(const QVariant &key) const
    {
        checkModel();

        const auto it = std::find_if(m_objects.cbegin(), m_objects.cend(), [&key](const Object &object) {
            return object.primary() == key;
        });

        return (it == m_objects.cend()) ? Object() : *it;
    }

    /*!
        Returns a collection containing all elements whose primary key is present in @p keys.
    */
    Collection<Object> only(const QVariantList &keys) const
    {
        checkModel();

        Collection<Object> objects;
        objects.reserve(m_objects.size());

        std::copy_if(m_objects.cbegin(), m_objects.cend(), std::back_inserter(objects),
                     [&keys](const Object &object) {
                         return keys.contains(object.primary());
        });

        return objects;
    }

    /*!
        Returns a collection containing all elements whose primary key is absent in @p keys.
    */
    Collection<Object> except(const QVariantList &keys) const
    {
        checkModel();

        Collection<Object> objects;
        objects.reserve(m_objects.size());

        std::copy_if(m_objects.cbegin(), m_objects.cend(), std::back_inserter(objects),
                     [&keys](const Object &object) {
                         return !keys.contains(object.primary());
        });

        return objects;
    }

    /*!
        Returns a fresh copy of the collection with each model reloaded from
        storage (and @p relations eager-loaded when supported by @c Model).
    */
    Collection<Object> fresh(const QStringList &relations = QStringList()) const
    {
        checkModel();

        Collection<Object> objects = *this;
        std::for_each(objects.begin(), objects.end(), [&relations](Object &model) {
            if (model.get() && !relations.isEmpty())
                model.load(relations);
        });
        return objects;
    }

    /** The load method eager loads the given relationships for all models in the collection. **/
    void load(const QStringList &relations)
    {
        checkModel();

        std::for_each(m_objects.begin(), m_objects.end(), [&relations](Object &model) {
            model.load(relations);
        });
    }

    /*!
        Returns the serialization context name for this collection.
    */
    QString serializationContext() const override
    {
        return QStringLiteral("Collection<%1>").arg(QString::fromUtf8(typeid(Object).name()));
    }

    /*!
        Indicates that this serializable represents a list of items.
    */
    bool isListSerializable() const override { return true; }

    /*!
        Serializes all elements in the collection into a list of @c DataMap objects.
    */
    QList<DataMap> serialize(bool all) const override
    {
        checkSerializable();

        QList<DataMap> maps;
        maps.reserve(m_objects.size());

        std::transform(m_objects.cbegin(), m_objects.cend(), std::back_inserter(maps),
                       [all](const Object &obj) {
                           return obj.serialize(all).first();
        });

        return maps;
    }

    static Collection fromList(const QList<Object> &objects)
    { Collection c; c.m_objects = objects; return c; }

private:
    static constexpr void checkSerializable()
    {
        static_assert(std::is_base_of_v<Serializable, Object>,
                      "Collection<Object>::serialize requires Object to inherit from Serializable.");
    }

    static constexpr void checkModel()
    {
        static_assert(std::is_base_of_v<class Model, Object>,
                      "Collection<Object> model operations require Object to inherit from Model.");
    }

    QList<Object> &m_objects;
};

} // namespace QEloquent

#endif // QELOQUENT_COLLECTION_H