#include "user.h"

namespace Store {

QEloquent::Relation<UserRole> User::role() const
{
    return belongsTo<UserRole>("role_id");
}

} // namespace Store
