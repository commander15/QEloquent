#include "product.h"

namespace Store {

Relation<Stock> Product::stock() const
{
    return hasOne<Stock>();
}

Relation<Category> Product::category() const
{
    return belongsTo<Category>();
}

Relation<Product> Category::products() const
{
    return hasMany<Product>();
}

Relation<Product> Stock::product() const
{
    return belongsTo<Product>();
}

} // namespace Store
