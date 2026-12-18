#ifndef QELOQUENT_RESULT_H
#define QELOQUENT_RESULT_H

#include <QEloquent/tl/expected/expected.hpp>
#include <QEloquent/error.h>

#include <QString>
#include <type_traits>
#include <utility>

namespace QEloquent {

/**
 * @brief Ergonomic wrapper around @c tl::expected with safe value access,
 *        documented @c camelCase methods, and functional utility helpers.
 * @tparam Value Type of the value stored on success.
 * @tparam Error Type of the error stored on failure.
 */
template<typename Value, typename Error = QEloquent::Error>
class Result
{
public:
    using value_type = Value;
    using error_type = Error;

    /**
     * @brief Constructs a failed @c Result with a default-constructed @p Error.
     */
    Result() : m_expected(tl::expected<Value, Error>(tl::unexpect, Error{})) {}

    /**
     * @brief Constructs a successful @c Result by copying @p val.
     * @param val Success value.
     */
    Result(const Value &val) : m_expected(tl::expected<Value, Error>(val)) {}

    /**
     * @brief Constructs a successful @c Result by moving @p val.
     * @param val Success value.
     */
    Result(Value &&val) : m_expected(tl::expected<Value, Error>(std::move(val))) {}

    /**
     * @brief Constructs a @c Result from an existing @c tl::expected instance.
     * @param exp Expected value or error.
     */
    Result(const tl::expected<Value, Error> &exp) : m_expected(exp) {}

    /**
     * @brief Move-constructs a @c Result from a @c tl::expected instance.
     * @param exp Expected value or error.
     */
    Result(tl::expected<Value, Error> &&exp) noexcept : m_expected(std::move(exp)) {}

    /**
     * @brief Constructs a failed @c Result by copying a @c tl::unexpected error.
     * @tparam E Error type convertible to @c Error.
     * @param unexp Unexpected error wrapper.
     */
    template<typename E, typename = std::enable_if_t<std::is_constructible_v<Error, const E &>>>
    Result(const tl::unexpected<E> &unexp)
        : m_expected(tl::expected<Value, Error>(tl::unexpect, unexp.value()))
    {}

    /**
     * @brief Constructs a failed @c Result by moving a @c tl::unexpected error.
     * @tparam E Error type convertible to @c Error.
     * @param unexp Unexpected error wrapper.
     */
    template<typename E, typename = std::enable_if_t<std::is_constructible_v<Error, E &&>>>
    Result(tl::unexpected<E> &&unexp)
        : m_expected(tl::expected<Value, Error>(tl::unexpect, std::move(unexp).value()))
    {}

    Result(const Result &) = default;
    Result(Result &&) noexcept = default;
    Result &operator=(const Result &) = default;
    Result &operator=(Result &&) noexcept = default;
    ~Result() = default;

    /**
     * @brief Creates a successful @c Result by copying @p val.
     * @param val Success value.
     * @return Result containing @p val.
     */
    static Result ok(const Value &val)
    {
        return Result(tl::expected<Value, Error>(val));
    }

    /**
     * @brief Creates a successful @c Result by moving @p val.
     * @param val Success value.
     * @return Result containing moved @p val.
     */
    static Result ok(Value &&val)
    {
        return Result(tl::expected<Value, Error>(std::move(val)));
    }

    /**
     * @brief Creates a failed @c Result by copying @p err.
     * @param err Error value.
     * @return Result containing @p err.
     */
    static Result fail(const Error &err)
    {
        return Result(tl::expected<Value, Error>(tl::unexpect, err));
    }

    /**
     * @brief Creates a failed @c Result by moving @p err.
     * @param err Error value.
     * @return Result containing moved @p err.
     */
    static Result fail(Error &&err)
    {
        return Result(tl::expected<Value, Error>(tl::unexpect, std::move(err)));
    }

    /**
     * @brief Returns @c true if the result holds a success value.
     */
    bool hasValue() const noexcept { return m_expected.has_value(); }

    /**
     * @brief Alias for @c hasValue().
     */
    bool isOk() const noexcept { return m_expected.has_value(); }

    /**
     * @brief Returns @c true if the result holds an error.
     */
    bool hasError() const noexcept { return !m_expected.has_value(); }

    /**
     * @brief Alias for @c hasError().
     */
    bool isError() const noexcept { return !m_expected.has_value(); }

    /**
     * @brief Contextual boolean conversion; returns @c true when a value is present.
     */
    constexpr explicit operator bool() const noexcept { return m_expected.has_value(); }

    /**
     * @brief Returns a const reference to the stored value, or @c m_fallbackValue if in error state.
     */
    constexpr const Value &value() const & noexcept
    {
        return m_expected.has_value() ? m_expected.value() : m_fallbackValue;
    }

    /**
     * @brief Returns a mutable reference to the stored value, or @c m_fallbackValue if in error state.
     */
    constexpr Value &value() & noexcept
    {
        return m_expected.has_value() ? m_expected.value() : m_fallbackValue;
    }

    /**
     * @brief Moves out the stored value, or @c m_fallbackValue if in error state.
     */
    constexpr Value &&value() && noexcept
    {
        return m_expected.has_value() ? std::move(m_expected.value()) : std::move(m_fallbackValue);
    }

    /**
     * @brief Returns the stored value or @p fallback when in error state.
     * @param fallback Fallback value used if no success value is present.
     */
    template<typename U>
    Value valueOr(U &&fallback) const &
    {
        return m_expected.value_or(std::forward<U>(fallback));
    }

    /**
     * @brief Moves out the stored value or returns @p fallback when in error state.
     * @param fallback Fallback value used if no success value is present.
     */
    template<typename U>
    Value valueOr(U &&fallback) &&
    {
        return std::move(m_expected).value_or(std::forward<U>(fallback));
    }

    /**
     * @brief Returns the stored error by copy, or a default-constructed @c Error if successful.
     */
    Error error() const &
    {
        if (m_expected.has_value()) {
            return Error{};
        }
        return m_expected.error();
    }

    /**
     * @brief Moves out the stored error, or returns a default-constructed @c Error if successful.
     */
    Error error() &&
    {
        if (m_expected.has_value()) {
            return Error{};
        }
        return std::move(m_expected).error();
    }

    /**
     * @brief Safely returns a pointer to the contained value, or to a fallback
     *        default-constructed @c Value when no value is present.
     */
    Value *operator->() noexcept
    {
        return m_expected.has_value() ? &(*m_expected) : &m_fallbackValue;
    }

    /**
     * @brief Safely returns a const pointer to the contained value, or to a fallback
     *        default-constructed @c Value when no value is present.
     */
    const Value *operator->() const noexcept
    {
        return m_expected.has_value() ? &(*m_expected) : &m_fallbackValue;
    }

    template<typename T = Value> requires(!std::is_same_v<std::decay_t<T>, bool>)
    operator const Value &() const { return m_expected.has_value() ? *m_expected : m_fallbackValue; }

    template<typename T = Value> requires(!std::is_same_v<std::decay_t<T>, bool>)
    operator Value &() { return m_expected.has_value() ? *m_expected : m_fallbackValue; }

    /**
     * @brief Dereferences the contained value.
     */
    Value &operator*() & noexcept { return m_expected.has_value() ? *m_expected : m_fallbackValue; }
    const Value &operator*() const & noexcept { return m_expected.has_value() ? *m_expected : m_fallbackValue; }
    Value &&operator*() && noexcept { return m_expected.has_value() ? std::move(*m_expected) : std::move(m_fallbackValue); }
    const Value &&operator*() const && noexcept { return m_expected.has_value() ? std::move(*m_expected) : std::move(m_fallbackValue); }

    /**
     * @brief Transforms a contained success value with @p fn into a new @c Result type.
     * @param fn Callable taking `const Value &` and returning a mapped value `U`.
     * @return @c Result<U, Error> holding the transformed value or propagated error.
     */
    template<typename Fn>
    auto transform(Fn &&fn) const & -> Result<std::invoke_result_t<Fn, const Value &>, Error>
    {
        using Mapped = std::invoke_result_t<Fn, const Value &>;
        using NextResult = Result<Mapped, Error>;
        if (!m_expected.has_value()) {
            return NextResult::fail(m_expected.error());
        }
        return NextResult::ok(std::invoke(std::forward<Fn>(fn), *m_expected));
    }

    /**
     * @brief Transforms a moved success value with @p fn into a new @c Result type.
     * @param fn Callable taking `Value &&` and returning a mapped value `U`.
     * @return @c Result<U, Error> holding the transformed value or propagated error.
     */
    template<typename Fn>
    auto transform(Fn &&fn) && -> Result<std::invoke_result_t<Fn, Value &&>, Error>
    {
        using Mapped = std::invoke_result_t<Fn, Value &&>;
        using NextResult = Result<Mapped, Error>;
        if (!m_expected.has_value()) {
            return NextResult::fail(std::move(m_expected).error());
        }
        return NextResult::ok(std::invoke(std::forward<Fn>(fn), std::move(*m_expected)));
    }

    /**
     * @brief Chains an operation @p fn that itself returns a @c Result<NextVal, Error>.
     * @param fn Callable taking `const Value &` and returning `Result<NextVal, Error>`.
     * @return Result from @p fn on success, or propagated error on failure.
     */
    template<typename Fn>
    auto andThen(Fn &&fn) const & -> std::invoke_result_t<Fn, const Value &>
    {
        using NextResult = std::invoke_result_t<Fn, const Value &>;
        if (!m_expected.has_value()) {
            return NextResult::fail(m_expected.error());
        }
        return std::invoke(std::forward<Fn>(fn), *m_expected);
    }

    /**
     * @brief Chains an operation @p fn on a moved value that returns a @c Result<NextVal, Error>.
     * @param fn Callable taking `Value &&` and returning `Result<NextVal, Error>`.
     * @return Result from @p fn on success, or propagated error on failure.
     */
    template<typename Fn>
    auto andThen(Fn &&fn) && -> std::invoke_result_t<Fn, Value &&>
    {
        using NextResult = std::invoke_result_t<Fn, Value &&>;
        if (!m_expected.has_value()) {
            return NextResult::fail(std::move(m_expected).error());
        }
        return std::invoke(std::forward<Fn>(fn), std::move(*m_expected));
    }

    /**
     * @brief Transforms a contained error with @p fn into a new error type @c MappedError.
     * @param fn Callable taking `const Error &` and returning a mapped error.
     * @return @c Result<Value, MappedError>.
     */
    template<typename Fn>
    auto transformError(Fn &&fn) const & -> Result<Value, std::invoke_result_t<Fn, const Error &>>
    {
        using MappedError = std::invoke_result_t<Fn, const Error &>;
        using NextResult = Result<Value, MappedError>;
        if (m_expected.has_value()) {
            return NextResult::ok(*m_expected);
        }
        return NextResult::fail(std::invoke(std::forward<Fn>(fn), m_expected.error()));
    }

    /**
     * @brief Provides a fallback @c Result when this instance is in an error state.
     * @param fn Callable taking `const Error &` and returning a recovery @c Result<Value, Error>.
     * @return Existing @c Result on success, or result of @p fn on failure.
     */
    template<typename Fn>
    Result orElse(Fn &&fn) const &
    {
        if (m_expected.has_value()) {
            return *this;
        }
        return std::invoke(std::forward<Fn>(fn), m_expected.error());
    }

    /**
     * @brief Direct mutable access to the underlying @c tl::expected instance.
     */
    tl::expected<Value, Error> &raw() noexcept { return m_expected; }

    /**
     * @brief Direct const access to the underlying @c tl::expected instance.
     */
    const tl::expected<Value, Error> &raw() const noexcept { return m_expected; }

private:
    tl::expected<Value, Error> m_expected;
    mutable Value m_fallbackValue{};
};

/**
 * @brief Convenience alias for constructing an unexpected error payload of type @p Error.
 * @tparam Error Error payload type wrapped by @c tl::unexpected.
 */
template<typename Error>
using failWith = tl::unexpected<Error>;

} // namespace QEloquent

#endif // QELOQUENT_RESULT_H