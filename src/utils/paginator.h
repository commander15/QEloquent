#ifndef QELOQUENT_PAGINATOR_H
#define QELOQUENT_PAGINATOR_H

#include <QEloquent/collection.h>
#include <QEloquent/datamap.h>

namespace QEloquent {

template<typename T>
class Paginator : public Collection<T>
{
public:
    Paginator(const Collection<T> &items, int page = 1, int itemsPerPage = 20, int totalCount = 0)
        : Collection<T>(items)
        , m_page(page > 0 ? page : 1)
        , m_perPage(itemsPerPage > 0 ? itemsPerPage : 20)
        , m_total(totalCount > 0 ? totalCount : 0) {}

    int page() const { return m_page; }
    int perPage() const { return m_perPage; }
    int lastPage() const { return static_cast<int>(qCeil(static_cast<double>(m_total) / m_perPage)); }
    int total() const { return m_total; }

    bool isListSerializable() const override { return false; }

    QList<DataMap> serialize(bool all) const override {
        const QList<DataMap> maps = Collection<T>::serialize(all);

        DataMap map = {
            { "current_page", m_page },
            { "data", maps },
            { "from", m_page * m_perPage },
            { "last_page", lastPage() },
            { "per_page", m_perPage },
            { "to", (m_page * m_perPage) + m_perPage },
            { "total", m_total },
        };

        return { map };
    }

private:
    int m_page;
    int m_perPage;
    int m_total;
};

} // namespace QEloquent

#endif // QELOQUENT_PAGINATOR_H
