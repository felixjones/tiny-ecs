#pragma once

#include <tiny_ecs/bits/population_enumerator.hpp>
#include <tiny_ecs/vector>
#include <tiny_ecs/population>

namespace tiny_ecs { template<typename T, std::size_t> struct sparse_vector; }

namespace tiny_ecs::bits {

    template<typename T, std::size_t SizeHint, bool IsConst>
    struct sparse_vector_enumerator {
        using iterator_category = std::input_iterator_tag;
    private:
        using owner_type = std::conditional_t<IsConst, const sparse_vector<T, SizeHint>&, sparse_vector<T, SizeHint>&>;
    public:
        struct value_type {
            std::size_t index;
            std::conditional_t<IsConst, const T&, T&> value;
        };

        explicit sparse_vector_enumerator(owner_type owner) : m_iter(owner.m_data.begin()), m_population(owner.m_population) {}

        value_type operator*() const noexcept {
            return { *m_population, *m_iter };
        }

        sparse_vector_enumerator& operator++() noexcept {
            ++m_population;
            ++m_iter;
            return *this;
        }

        sparse_vector_enumerator operator++(int) noexcept {
            sparse_vector_enumerator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const sparse_vector_enumerator& other) const noexcept {
            return m_population == other.m_population;
        }

        bool operator!=(const sparse_vector_enumerator& other) const noexcept {
            return !(*this == other);
        }

        sparse_vector_enumerator begin() const noexcept { return *this; }
        sparse_vector_enumerator end() const noexcept { return sparse_vector_enumerator(m_iter, m_population.end()); }
    private:
        using iterator_type = std::conditional_t<IsConst, typename vector<T>::const_iterator, typename vector<T>::iterator>;

        sparse_vector_enumerator(iterator_type iter, const population_enumerator<SizeHint>& population) : m_iter(iter), m_population(population) {}

        iterator_type m_iter;
        population_enumerator<SizeHint> m_population;
    };

}
