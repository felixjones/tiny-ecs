#pragma once

#include <tiny_ecs/tuple>

#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>

namespace tiny_ecs::bits {

    template<SparseVector... Vectors>
    struct sparse_vector_intersection_enumerator {
        using iterator_category = std::input_iterator_tag;

        template<typename V>
        using span_element_type = std::conditional_t<std::is_const_v<V>, const typename V::value_type, typename V::value_type>;

        using value_type = tuple<std::size_t, std::span<span_element_type<Vectors>>...>;

        // derive a compact index type across all vector populations
        template <typename Vec>
        using population_type_for = decltype(std::remove_const_t<Vec>::m_population);
        using index_type = std::common_type_t<typename population_type_for<Vectors>::size_type...>;
        static constexpr std::size_t N = sizeof...(Vectors);

        explicit sparse_vector_intersection_enumerator(Vectors&... vs) :
            m_iter(tiny_ecs::make_tuple(vs.m_data.begin()...)),
            m_runIter(tiny_ecs::make_tuple(vs.m_population.m_runs.begin()...)),
            m_offsets{},
            m_runsLeft{} {
            // initialize runs remaining from container sizes
            const auto sizes = tiny_ecs::make_tuple(vs.m_population.m_runs.size()...);
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ((m_runsLeft[Is] = static_cast<run_count_type>(tiny_ecs::get<Is>(sizes))), ...);
            }(std::index_sequence_for<Vectors...>{});
            advance(true);
        }

        value_type operator*() const noexcept {
            const auto first = std::ranges::max(m_offsets);
            const auto last = min_current_ends();

            auto pointers = m_iter;
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ((tiny_ecs::get<Is>(pointers) += static_cast<std::size_t>(first - m_offsets[Is])), ...);
            }(std::index_sequence_for<Vectors...>{});

            const auto len = static_cast<std::size_t>(last - first);

            return tiny_ecs::tuple_cat(
                make_tuple(static_cast<std::size_t>(first)),
                tiny_ecs::apply(
                    [&](auto&&... ptrs) {
                        return tiny_ecs::make_tuple(std::span{ptrs, len}...);
                    },
                    pointers
                )
            );
        }

        sparse_vector_intersection_enumerator& operator++() noexcept {
            advance();
            return *this;
        }

        sparse_vector_intersection_enumerator operator++(int) noexcept {
            sparse_vector_intersection_enumerator tmp = *this;
            ++*this;
            return tmp;
        }

        bool operator==(const sparse_vector_intersection_enumerator& other) const noexcept {
            return at_end() && other.at_end();
        }

        bool operator!=(const sparse_vector_intersection_enumerator& other) const noexcept {
            return !(*this == other);
        }

        sparse_vector_intersection_enumerator begin() const noexcept { return *this; }
        sparse_vector_intersection_enumerator end() const noexcept { return sparse_vector_intersection_enumerator(m_iter, true); }
    private:
        template <typename Vec>
        using run_container_type_for = decltype(decltype(std::remove_const_t<Vec>::m_population)::m_runs);

        template <typename Vec>
        using run_iter_for = std::conditional_t<
            std::is_const_v<Vec>,
            typename run_container_type_for<Vec>::const_iterator,
            typename run_container_type_for<Vec>::iterator
        >;

        using run_iter_type = tuple<run_iter_for<Vectors>...>;
        using iterator_type = tuple<std::conditional_t<std::is_const_v<Vectors>, typename decltype(Vectors::m_data)::const_iterator, typename decltype(Vectors::m_data)::iterator>...>;
        using run_count_type = std::uint8_t; // capacity observed is small (e.g., 16), fits in u8

        // End-constructor: marks as end by setting runsLeft=0 for all
        sparse_vector_intersection_enumerator(iterator_type iter, bool) : m_iter(iter), m_runIter{}, m_offsets{} {
            m_runsLeft.fill(0);
        }

        [[nodiscard]] bool at_end() const noexcept {
            for (auto rl : m_runsLeft) if (rl == 0) return true;
            return false;
        }

        // Helper: true if any vector is exhausted
        [[nodiscard]] bool any_at_end() const noexcept { return at_end(); }

        // Helper: initialize absolute offsets from the first run of each vector
        void set_initial_offsets() noexcept {
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ([&] {
                    if (m_runsLeft[Is] == 0) return;
                    m_offsets[Is] = static_cast<index_type>(tiny_ecs::get<Is>(m_runIter)->offset());
                }(), ...);
            }(std::index_sequence_for<Vectors...>{});
        }

        // Helper: compute end of current runs (min across vectors)
        [[nodiscard]] index_type min_current_ends() const noexcept {
            index_type last = std::numeric_limits<index_type>::max();
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ([&] {
                    if (m_runsLeft[Is] == 0) return;
                    const auto end_i = static_cast<index_type>(m_offsets[Is] + tiny_ecs::get<Is>(m_runIter)->length());
                    if (end_i < last) last = end_i;
                }(), ...);
            }(std::index_sequence_for<Vectors...>{});
            return last;
        }

        // Helper: consume data up to boundary
        void consume_to(std::size_t boundary) noexcept {
            const index_type b = static_cast<index_type>(boundary);
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ([&] {
                    if (m_runsLeft[Is] == 0) return;
                    if (m_offsets[Is] >= b) return;
                    const auto current_end = static_cast<index_type>(m_offsets[Is] + tiny_ecs::get<Is>(m_runIter)->length());
                    const auto consume = static_cast<std::size_t>(std::min(current_end, b) - m_offsets[Is]);
                    tiny_ecs::get<Is>(m_iter) += consume;
                    m_offsets[Is] = static_cast<index_type>(m_offsets[Is] + consume);
                    if (m_offsets[Is] == current_end) {
                        ++tiny_ecs::get<Is>(m_runIter);
                        --m_runsLeft[Is];
                        if (m_runsLeft[Is] == 0) {
                            return;
                        }
                        m_offsets[Is] = static_cast<index_type>(current_end + tiny_ecs::get<Is>(m_runIter)->offset());
                    }
                }(), ...);
            }(std::index_sequence_for<Vectors...>{});
        }

        // Helper: advance vectors that end earliest
        void advance_smallest_ends() noexcept {
            if (any_at_end()) return;
            const auto current_last = min_current_ends();
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ([&] {
                    if (m_runsLeft[Is] == 0) return;
                    const auto end_i = static_cast<index_type>(m_offsets[Is] + tiny_ecs::get<Is>(m_runIter)->length());
                    if (end_i != current_last) return;
                    const auto consume = static_cast<std::size_t>(end_i - m_offsets[Is]);
                    tiny_ecs::get<Is>(m_iter) += consume;
                    ++tiny_ecs::get<Is>(m_runIter);
                    --m_runsLeft[Is];
                    if (m_runsLeft[Is] == 0) {
                        return;
                    }
                    m_offsets[Is] = static_cast<index_type>(end_i + tiny_ecs::get<Is>(m_runIter)->offset());
                }(), ...);
            }(std::index_sequence_for<Vectors...>{});
        }

        void advance(bool initialize = false) {
            // Initialization: compute initial ends and seek the first overlap
            if (initialize) {
                if (any_at_end()) {
                    // Mark as end
                    [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                        ((m_runsLeft[Is] = 0), ...);
                    }(std::index_sequence_for<Vectors...>{});
                    return;
                }
                set_initial_offsets();
                while (!any_at_end()) {
                    const auto first = std::ranges::max(m_offsets);
                    const auto last = min_current_ends();
                    if (last > first) {
                        return; // Found [first,last)
                    }
                    advance_smallest_ends();
                }
                // No overlap
                [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                    ((m_runsLeft[Is] = 0), ...);
                }(std::index_sequence_for<Vectors...>{});
                return;
            }

            if (any_at_end()) return;
            const auto prev_last = min_current_ends();
            consume_to(static_cast<std::size_t>(prev_last));
            if (any_at_end()) {
                [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                    ((m_runsLeft[Is] = 0), ...);
                }(std::index_sequence_for<Vectors...>{});
                return;
            }

            // Seek next overlap window
            while (!any_at_end()) {
                const auto first = std::ranges::max(m_offsets);
                const auto last = min_current_ends();
                if (last > first) {
                    return; // Found [first,last)
                }
                advance_smallest_ends();
            }

            // No overlap
            [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                ((m_runsLeft[Is] = 0), ...);
            }(std::index_sequence_for<Vectors...>{});
        }

        run_iter_type m_runIter;
        iterator_type m_iter;
        std::array<index_type, N> m_offsets;
        std::array<run_count_type, N> m_runsLeft;
    };

}
