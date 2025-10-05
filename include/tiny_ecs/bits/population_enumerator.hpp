#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace tiny_ecs { template<std::size_t> struct population; }

namespace tiny_ecs::bits {

    template<std::size_t SizeHint>
    struct population_enumerator {
        using iterator_category = std::input_iterator_tag;
        using value_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using pointer = const std::size_t*;
        using reference = const std::size_t&;

        explicit population_enumerator(const population<SizeHint>& owner) : m_owner(owner.m_runs), m_runIter(owner.m_runs.cbegin()), m_current(0), m_remainingInRun(0) {
            advance_to_next_bit();
        }

        std::size_t operator*() const noexcept {
            return static_cast<std::size_t>(m_current);
        }

        population_enumerator& operator++() noexcept {
            ++m_current;
            --m_remainingInRun;
            advance_to_next_bit();
            return *this;
        }

        population_enumerator operator++(int) noexcept {
            population_enumerator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const population_enumerator& other) const noexcept {
            return at_end() && other.at_end();
        }

        bool operator!=(const population_enumerator& other) const noexcept {
            return !(*this == other);
        }

        population_enumerator begin() const noexcept { return *this; }
        population_enumerator end() const noexcept { return population_enumerator(m_owner, true); }
    private:
        using run_container = decltype(population<SizeHint>::m_runs);
        using small_size = typename population<SizeHint>::size_type;

        population_enumerator(const run_container& owner, bool) : m_owner(owner), m_runIter(owner.cend()), m_current(0), m_remainingInRun(0) {}

        [[nodiscard]] bool at_end() const noexcept {
            return m_runIter == m_owner.cend() && m_remainingInRun == 0;
        }

        void advance_to_next_bit() noexcept {
            while (m_remainingInRun == 0 && m_runIter != m_owner.cend()) {
                m_current = static_cast<small_size>(m_current + m_runIter->offset());
                m_remainingInRun = static_cast<small_size>(m_runIter->length());
                ++m_runIter;
            }

            if (m_remainingInRun == 0) {
                // Mark as end iterator
                m_runIter = m_owner.cend();
            }
        }

        const run_container& m_owner;
        typename run_container::const_iterator m_runIter;
        small_size m_current;
        small_size m_remainingInRun;
    };

}
