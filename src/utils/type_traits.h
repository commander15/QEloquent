#ifndef QELOQUENT_TYPE_TRAITS_H
#define QELOQUENT_TYPE_TRAITS_H

#include <concepts>
#include <type_traits>

namespace QEloquent {

template<typename V>
constexpr bool is_truthy(const V &value)
{
    if constexpr (std::is_same_v<std::decay_t<V>, bool>) {
        return value;
    } else if constexpr (requires { value.isEmpty(); }) {
        return !value.isEmpty();
    } else if constexpr (requires { value.empty(); }) {
        return !value.empty();
    } else if constexpr (std::equality_comparable<V> && std::is_default_constructible_v<V>) {
        return value == V();
    } else if constexpr (requires { value.isValid(); }) {
        return value.isValid();
    } else if constexpr (requires { value.isNull(); }) {
        return !value.isNull();
    } else if constexpr (requires { value.hasValue(); }) {
        return value.hasValue();
    } else if constexpr (std::is_pointer_v<std::decay_t<V>> ||
                         std::is_null_pointer_v<std::decay_t<V>>) {
        return value != nullptr;
    } else if constexpr (std::is_arithmetic_v<std::decay_t<V>>) {
        return value != 0; // careful: 0 / 0.0 -> false, non-zero -> true
    } else if constexpr (std::is_constructible_v<bool, const V &>) {
        return static_cast<bool>(value);
    } else {
        return true; // fallback for structs/tags that have no emptiness/bool notion
    }
}

} // namespace QEloquent

#endif // QELOQUENT_TYPE_TRAITS_H
