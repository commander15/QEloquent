#include "sale.h"

namespace Store {

QEloquent::Relation<User> Sale::seller() const
{
    return belongsTo<User>("seller_id");
}

QEloquent::Relation<SaleItem> Sale::items() const
{
    return hasMany<SaleItem>();
}

QEloquent::Relation<Sale> SaleItem::sale() const
{
    return belongsTo<Sale>();
}

QEloquent::Relation<Product> SaleItem::product() const
{
    return belongsTo<Product>();
}

} // namespace Store
