#pragma once

#include <tiny_ecs/tuple>

#include <type_traits>
#include <utility>

namespace tiny_ecs::bits {

    // Meta: is_one_of<T, Ts...>
    template<typename T, typename... Ts>
    struct is_one_of : std::bool_constant<(std::is_same_v<T, Ts> || ...)> {};

    template<typename T, typename... Ts>
    inline constexpr bool is_one_of_v = is_one_of<T, Ts...>::value;

    // Invoke a callable with a selected subset of Args... by indices
    template<typename F, std::size_t... Is, typename... Args>
    constexpr decltype(auto) forward_select(F&& f, std::index_sequence<Is...>, Args&&... args) {
        auto tup = tiny_ecs::forward_as_tuple(std::forward<Args>(args)...);
        return std::forward<F>(f)(std::forward<decltype(tiny_ecs::get<Is>(tup))>(tiny_ecs::get<Is>(tup))...);
    }

    // Build an index_sequence with an added offset
    template<std::size_t Offset, std::size_t... Is>
    constexpr auto make_offset_index_sequence(std::index_sequence<Is...>) {
        return std::index_sequence<Offset + Is...>{};
    }

    // Check if T is constructible from the tuple's element types at the given indices
    template<typename T, typename Tuple, typename IndexSeq>
    struct is_constructible_from_tuple_indices;

    template<typename T, typename Tuple, std::size_t... Is>
    struct is_constructible_from_tuple_indices<T, Tuple, std::index_sequence<Is...>> {
        static constexpr bool value = std::is_constructible_v<T, decltype(tiny_ecs::get<Is>(std::declval<Tuple>()))...>;
    };

    template<typename T, std::size_t Offset, typename Tuple, std::size_t K>
    struct is_constructible_from_prefix {
        using OffSeq = decltype(make_offset_index_sequence<Offset>(std::make_index_sequence<K>{}));
        static constexpr bool value = is_constructible_from_tuple_indices<T, Tuple, OffSeq>::value;
    };

    // Greedily find the largest K in [0, Remaining] such that T is constructible
    template<typename T, std::size_t Offset, typename Tuple, std::size_t Remaining, std::size_t K = Remaining>
    struct greedy_k_finder {
        static constexpr std::size_t value = is_constructible_from_prefix<T, Offset, Tuple, K>::value
                ? K
                : greedy_k_finder<T, Offset, Tuple, Remaining, K - 1>::value;
    };

    template<typename T, std::size_t Offset, typename Tuple, std::size_t Remaining>
    struct greedy_k_finder<T, Offset, Tuple, Remaining, 0> {
        static constexpr std::size_t value = 0;
    };

} // namespace tiny_ecs::bits
