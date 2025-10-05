#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace tiny_ecs {

// Forward declarations needed by bits
template<class... Ts>
struct tuple;

namespace bits {

    template<class T>
    constexpr bool use_ebo_v = std::is_empty_v<T> && !std::is_final_v<T> && !std::is_reference_v<T>;

    // nth_type: type at index I in Ts...
    template<std::size_t I, class... Ts>
    struct nth_type;

    template<std::size_t I, class Head, class... Tail>
    struct nth_type<I, Head, Tail...> : nth_type<I - 1, Tail...> {};

    template<class Head, class... Tail>
    struct nth_type<0, Head, Tail...> { using type = Head; };

    // tuple_leaf: stores one element; uses EBO when possible
    template<std::size_t I, class T, bool EBO = use_ebo_v<T>>
    struct tuple_leaf {
        T value;

        constexpr tuple_leaf() requires std::is_default_constructible_v<T> = default;

        template<class U>
        constexpr explicit tuple_leaf(U&& u) noexcept(std::is_nothrow_constructible_v<T, U&&>)
            : value(static_cast<U&&>(u)) {}

        constexpr T& leaf_get() & noexcept { return value; }
        constexpr const T& leaf_get() const & noexcept { return value; }
        constexpr T&& leaf_get() && noexcept { return static_cast<T&&>(value); }
        constexpr const T&& leaf_get() const && noexcept { return static_cast<const T&&>(value); }
    };

    template<std::size_t I, class T>
    struct tuple_leaf<I, T, true> : private T {
        constexpr tuple_leaf() requires std::is_default_constructible_v<T> = default;

        template<class U>
        constexpr explicit tuple_leaf(U&& u) noexcept(std::is_nothrow_constructible_v<T, U&&>)
            : T(static_cast<U&&>(u)) {}

        constexpr T& leaf_get() & noexcept { return *this; }
        constexpr const T& leaf_get() const & noexcept { return *this; }
        constexpr T&& leaf_get() && noexcept { return static_cast<T&&>(*this); }
        constexpr const T&& leaf_get() const && noexcept { return static_cast<const T&&>(*this); }
    };

    template<class Indices, class... Ts>
    struct tuple_impl;

    template<std::size_t... Is, class... Ts>
    struct tuple_impl<std::index_sequence<Is...>, Ts...> : tuple_leaf<Is, Ts>... {
        constexpr tuple_impl() requires (std::is_default_constructible_v<Ts> && ...) = default;

        template<class... Us>
        constexpr explicit tuple_impl(Us&&... us)
            requires (sizeof...(Us) == sizeof...(Ts))
            : tuple_leaf<Is, Ts>(static_cast<Us&&>(us))... {}

        static constexpr std::size_t size() noexcept { return sizeof...(Ts); }
    };

    template<class... Ts>
    using make_impl_t = tuple_impl<std::make_index_sequence<sizeof...(Ts)>, Ts...>;

    // get helpers
    template<std::size_t I, class... Ts>
    constexpr auto& get_ref(tuple<Ts...>& t) noexcept {
        using impl_t = make_impl_t<Ts...>;
        using T = typename nth_type<I, Ts...>::type;
        return static_cast<tuple_leaf<I, T>&>(static_cast<impl_t&>(t)).leaf_get();
    }
    template<std::size_t I, class... Ts>
    constexpr const auto& get_ref(const tuple<Ts...>& t) noexcept {
        using impl_t = make_impl_t<Ts...>;
        using T = typename nth_type<I, Ts...>::type;
        return static_cast<const tuple_leaf<I, T>&>(static_cast<const impl_t&>(t)).leaf_get();
    }
    template<std::size_t I, class... Ts>
    constexpr auto&& get_ref(tuple<Ts...>&& t) noexcept {
        using impl_t = make_impl_t<Ts...>;
        using T = typename nth_type<I, Ts...>::type;
        return static_cast<tuple_leaf<I, T>&&>(static_cast<impl_t&&>(t)).leaf_get();
    }
    template<std::size_t I, class... Ts>
    constexpr const auto&& get_ref(const tuple<Ts...>&& t) noexcept {
        using impl_t = make_impl_t<Ts...>;
        using T = typename nth_type<I, Ts...>::type;
        return static_cast<const tuple_leaf<I, T>&&>(static_cast<const impl_t&&>(t)).leaf_get();
    }

    // Type index: find unique index of T within Ts...
    template<class T, class... Ts>
    struct type_index;

    template<class T, class U, class... Rest>
    struct type_index<T, U, Rest...> {
        static constexpr std::size_t next = type_index<T, Rest...>::value;
        static constexpr std::size_t value = std::is_same_v<T, U> ? 0 : (next == static_cast<std::size_t>(-1) ? static_cast<std::size_t>(-1) : next + 1);
        static constexpr std::size_t count = (std::is_same_v<T, U> ? 1 : 0) + type_index<T, Rest...>::count;
    };

    template<class T>
    struct type_index<T> {
        static constexpr std::size_t value = static_cast<std::size_t>(-1);
        static constexpr std::size_t count = 0;
    };

    template<class T, class... Ts>
    struct get_type_index_helper {
        static constexpr std::size_t idx = type_index<T, Ts...>::value;
        static constexpr std::size_t cnt = type_index<T, Ts...>::count;
        static_assert(cnt == 1, "tiny_ecs::get<T>: T must appear exactly once in tuple");
    };

    // apply
    template<class F, class Tuple, std::size_t... Is>
    constexpr decltype(auto) apply_impl(F&& f, Tuple&& t, std::index_sequence<Is...>) {
        return static_cast<F&&>(f)(get_ref<Is>(static_cast<Tuple&&>(t))...);
    }

} // namespace bits

} // namespace tiny_ecs
