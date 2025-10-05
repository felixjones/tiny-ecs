#pragma once

#include <span>
#include <tiny_ecs/vector>
#include <tiny_ecs/population>

namespace tiny_ecs { template<typename T, std::size_t> struct sparse_vector; }

namespace tiny_ecs::bits {

    template<typename T, std::size_t SizeHint, bool IsConst>
    struct sparse_vector_span_enumerator {
        using iterator_category = std::input_iterator_tag;
    private:
        using owner_type = std::conditional_t<IsConst, const sparse_vector<T, SizeHint>&, sparse_vector<T, SizeHint>&>;
    public:
        struct value_type {
            std::size_t index;
            std::span<std::conditional_t<IsConst, const T, T>> span;
        };

        explicit sparse_vector_span_enumerator(owner_type owner) : m_iter(owner.m_data.begin()), m_runs(owner.m_population.m_runs), m_runIter{m_runs.begin()}, m_offset{static_cast<offset_type>(m_runIter->offset())} {}

        value_type operator*() const noexcept {
            return { static_cast<std::size_t>(m_offset), { &*m_iter, m_runIter->length() } };
        }

        sparse_vector_span_enumerator& operator++() noexcept {
            m_offset = static_cast<offset_type>(m_offset + m_runIter->length());
            m_iter += m_runIter->length();
            ++m_runIter;
            m_offset = static_cast<offset_type>(m_offset + m_runIter->offset());
            return *this;
        }

        sparse_vector_span_enumerator operator++(int) noexcept {
            sparse_vector_span_enumerator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const sparse_vector_span_enumerator& other) const noexcept {
            return m_runIter == other.m_runIter;
        }

        bool operator!=(const sparse_vector_span_enumerator& other) const noexcept {
            return !(*this == other);
        }

        sparse_vector_span_enumerator begin() const noexcept { return *this; }
        sparse_vector_span_enumerator end() const noexcept { return sparse_vector_span_enumerator(m_iter, m_runs, true); }
    private:
        using run_vector_type = decltype(decltype(sparse_vector<T, SizeHint>::m_population)::m_runs);
        using run_iter_type = std::conditional_t<IsConst, typename run_vector_type::const_iterator, typename run_vector_type::iterator>;
        using run_ref_type = std::conditional_t<IsConst, const run_vector_type&, run_vector_type&>;
        using iterator_type = std::conditional_t<IsConst, typename vector<T>::const_iterator, typename vector<T>::iterator>;
        using offset_type = typename population<SizeHint>::size_type;

        sparse_vector_span_enumerator(iterator_type iter, run_ref_type runs, bool) : m_iter(iter), m_runs(runs), m_runIter(m_runs.end()), m_offset(0) {}

        iterator_type m_iter;
        run_ref_type m_runs;
        run_iter_type m_runIter;
        offset_type m_offset;
    };

}
