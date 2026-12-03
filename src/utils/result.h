#ifndef QELOQUENT_RESULT_H
#define QELOQUENT_RESULT_H

#include <QEloquent/tl/expected/expected.hpp>
#include <QEloquent/error.h>

namespace QEloquent {

/**
 * @brief Type alias for a result that can be either a value or an error.
 * @tparam Value The type of the value on success.
 * @tparam Error The type of the error on failure.
 */
template<typename Value, typename Error = Error>
using Result = tl::expected<Value, Error>;

/**
 * @brief Helper to create an unexpected result (error).
 * @tparam Error The error type.
 */
template<typename Error>
using failWith = tl::unexpected<Error>;

} // namespace QEloquent

#endif // QELOQUENT_RESULT_H
